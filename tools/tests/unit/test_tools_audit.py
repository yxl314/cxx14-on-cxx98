# -*- coding: utf-8 -*-
"""Unit tests for ``tools/tools_audit.py`` (CPD + PMD-lite audit).

All external CPD tools (jscpd / pmd) are faked: the suite never depends on
real binaries, network access or the real repository layout.
"""
from __future__ import print_function

import ast
import io
import json
import os
import runpy
import sys
import types

import pytest

_TOOLS_DIR = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))


def _load_tool_module():
    """Import ``tools/tools_audit.py`` under its mandated coverage source name.

    ``pytest --cov=tools/tools_audit.py`` makes coverage.py treat the argument
    as an *importable module name*.  Loading the file with exactly that
    ``__name__`` is what lets the required coverage invocation record it
    (``tools/tests/coverage.ini`` itself only declares ``source = tools``).
    """
    import importlib.util

    path = os.path.join(_TOOLS_DIR, "tools_audit.py")
    spec = importlib.util.spec_from_file_location("tools/tools_audit.py", path)
    # Force the module's own sys.path bootstrap (tools/ normally already on
    # sys.path via conftest.py) so that branch is covered deterministically.
    removed = [entry for entry in sys.path
               if os.path.abspath(entry or os.curdir) == _TOOLS_DIR]
    for entry in removed:
        sys.path.remove(entry)
    try:
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    finally:
        for entry in removed:
            sys.path.insert(0, entry)
    return module


tools_audit = _load_tool_module()


# ---------------------------------------------------------------------------
# helpers
# ---------------------------------------------------------------------------
def _write(path, text):
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)
    return path


def _parse(source):
    return ast.parse(source)


def _tools_tree(tmp_path):
    tools = tmp_path / "tools"
    _write(tools / "good.py", '"""good."""\n\n\ndef add(a, b):\n    return a + b\n')
    _write(tools / "gate" / "shared.py", "VALUE = 1\n")
    return tools


def _payload(**overrides):
    payload = {
        "profile": "gate",
        "tools_dir": "tools",
        "files": 1,
        "pmd_files": 2,
        "violations": [],
        "excepted": [],
        "cpd": ("PASS", "jscpd：0 处重复块"),
        "cpd_policy": {"missing_tool_exit_code": 77},
        "thresholds": dict(tools_audit.GATE_THRESHOLDS),
    }
    payload.update(overrides)
    return payload


# ---------------------------------------------------------------------------
# file iteration / AST helpers
# ---------------------------------------------------------------------------
def test_iter_python_files_skips_gate_by_default(tmp_path):
    tools = _tools_tree(tmp_path)
    _write(tools / "nested" / "deep.py", "x = 1\n")
    entries = tools_audit.iter_python_files(str(tools))
    rels = [rel for rel, _path in entries]
    assert rels == ["good.py", "nested/deep.py"]
    with_gate = [rel for rel, _path in
                 tools_audit.iter_python_files(str(tools), include_gate=True)]
    assert "gate/shared.py" in with_gate


def test_iter_python_files_skips_tests_tree(tmp_path, monkeypatch):
    tools = _tools_tree(tmp_path)
    _write(tools / "tests" / "unit" / "test_x.py", "x = 1\n")
    rels = [rel for rel, _path in tools_audit.iter_python_files(str(tools))]
    assert "tests/unit/test_x.py" not in rels
    monkeypatch.setattr(tools_audit, "rel_posix",
                        lambda _path, _root: "tests\\unit\\test_x.py")
    assert tools_audit.iter_python_files(str(tools)) == []


def test_iter_functions_includes_async_functions():
    tree = _parse("def sync():\n    pass\n\n\nasync def coro():\n    pass\n")
    names = [node.name for node in tools_audit.iter_functions(tree)]
    assert names == ["sync", "coro"]


def test_end_line_falls_back_when_end_lineno_missing():
    tree = _parse("def f():\n    x = 1\n    return x\n")
    node = tree.body[0]
    assert tools_audit._end_line(node) == 3
    node.end_lineno = None
    assert tools_audit._end_line(node) == 3
    assert tools_audit.func_length(node) == 3


def test_complexity_counts_branches_and_boolops():
    tree = _parse(
        "def f(x):\n"
        "    if x and x > 1 and x < 9:\n"
        "        pass\n"
        "    for i in x:\n"
        "        pass\n"
        "    while x:\n"
        "        break\n"
        "    try:\n"
        "        pass\n"
        "    except ValueError:\n"
        "        pass\n"
        "    return 1\n")
    func = tree.body[0]
    # 1 base + if + for + while + except + 2 extra bool operands = 7
    assert tools_audit.complexity(func) == 7


def test_max_nesting_counts_control_bodies_not_orelse():
    tree = _parse(
        "def f(x):\n"
        "    if x:\n"
        "        if x > 1:\n"
        "            while x:\n"
        "                for i in x:\n"
        "                    pass\n"
        "    elif x:\n"
        "        pass\n"
        "    return 1\n")
    func = tree.body[0]
    assert tools_audit.max_nesting(func) == 4


def test_max_nesting_ignores_nested_function_defs():
    tree = _parse(
        "def outer():\n"
        "    try:\n"
        "        def inner():\n"
        "            if True:\n"
        "                if True:\n"
        "                    pass\n"
        "    except ValueError:\n"
        "        pass\n"
        "    return 1\n")
    func = tree.body[0]
    # ``def`` statements nested in generic nodes are skipped entirely.
    assert tools_audit.max_nesting(func) == 0


def test_max_nesting_skips_def_inside_if_body():
    tree = _parse(
        "def outer(x):\n"
        "    if x:\n"
        "        def inner():\n"
        "            if True:\n"
        "                while True:\n"
        "                    pass\n"
        "    return 1\n")
    assert tools_audit.max_nesting(tree.body[0]) == 1


def test_is_docstring_variants():
    tree = _parse('"""doc."""\n42\nx = 1\n')
    call_expr = _parse("f()\n").body[0]
    assert tools_audit._is_docstring(tree.body[0]) is True
    assert tools_audit._is_docstring(tree.body[1]) is False
    assert tools_audit._is_docstring(tree.body[2]) is False
    assert tools_audit._is_docstring(call_expr) is False


def test_module_dump_python35_fallback(monkeypatch):
    real_module = ast.Module
    node = _parse("x = 1").body[0]

    def _compat_module(body, type_ignores=None):
        if type_ignores is not None:
            raise TypeError("type_ignores unsupported")
        return real_module(body=body)

    monkeypatch.setattr(tools_audit.ast, "Module", _compat_module)
    dumped = tools_audit._module_dump([node])
    assert "Assign" in dumped


def test_normalized_body_strips_docstring():
    tree = _parse(
        "def a():\n"
        '    """doc a."""\n'
        "    return 1\n"
        "def b():\n"
        "    return 1\n")
    func_a, func_b = tree.body
    assert tools_audit.normalized_body(func_a) == \
        tools_audit.normalized_body(func_b)
    empty = types.SimpleNamespace(body=[])
    assert ast.dump(ast.Module(body=[], type_ignores=[])) in \
        tools_audit.normalized_body(empty)


# ---------------------------------------------------------------------------
# per-file rules
# ---------------------------------------------------------------------------
def _thresholds(**overrides):
    th = dict(tools_audit.GATE_THRESHOLDS)
    th.update(overrides)
    return th


def test_function_rules_hit_all_metrics():
    body = "".join("    x = x + %d\n" % i for i in range(90))
    source = "def long_one(x):\n" + body + "    return x\n"
    tree = _parse(source)
    bad = tools_audit._function_rules("f.py", tree, _thresholds())
    rules = {item[0] for item in bad}
    assert "PMD-FUNC-LEN" in rules


def test_function_rules_complexity_and_nesting():
    complex_source = "def f(x):\n" + "".join(
        "    if x == %d:\n        return %d\n" % (i, i) for i in range(14)
    ) + "    return 0\n"
    nested_source = (
        "def g(x):\n"
        + "".join("    " * (i + 1) + "if x:\n" for i in range(6))
        + "    " * 7 + "return x\n")
    tree = _parse(complex_source + "\n\n" + nested_source)
    bad = tools_audit._function_rules("f.py", tree, _thresholds())
    rules = {item[0] for item in bad}
    assert {"PMD-COMPLEXITY", "PMD-NESTING"} <= rules


def test_function_rules_clean_function():
    tree = _parse("def add(a, b):\n    return a + b\n")
    assert tools_audit._function_rules("ok.py", tree, _thresholds()) == []


def test_node_rules_detects_bare_except_eval_exec_wildcard():
    tree = _parse(
        "import os\n"
        "from math import *\n"
        "from . import *\n"
        "def f(x):\n"
        "    try:\n"
        "        eval(x)\n"
        "        exec(x)\n"
        "    except:\n"
        "        pass\n"
        "    return obj.eval(x)\n")
    bad = tools_audit._node_rules("f.py", tree)
    rules = sorted(item[0] for item in bad)
    assert rules == ["PMD-BARE-EXCEPT", "PMD-EVAL", "PMD-EVAL",
                     "PMD-WILDCARD-IMPORT", "PMD-WILDCARD-IMPORT"]


def test_node_rules_clean_tree():
    tree = _parse("from os import path\nimport sys\n")
    assert tools_audit._node_rules("ok.py", tree) == []


def test_check_file_long_line_and_clean():
    long_text = "x = '" + "y" * 120 + "'\n"
    bad, tree = tools_audit.check_file("long.py", long_text, _thresholds())
    assert [item[0] for item in bad] == ["PMD-LONG-LINE"]
    assert tree is not None
    clean, tree = tools_audit.check_file("ok.py", "x = 1\n", _thresholds())
    assert clean == [] and tree is not None


def test_check_file_syntax_error():
    bad, tree = tools_audit.check_file("bad.py", "def broken(:\n", _thresholds())
    assert tree is None
    assert bad and bad[0][0] == "PMD-PARSE"
    assert bad[0][2] == 1


def test_duplicate_bodies_only_cross_file():
    trees = {
        "a.py": _parse('def same():\n    """a."""\n    return 1\n'),
        "b.py": _parse('def same():\n    """b."""\n    return 1\n'),
        "c.py": _parse("def other():\n    return 2\n"),
    }
    bad = tools_audit.duplicate_bodies(trees)
    assert len(bad) == 2
    assert {item[1] for item in bad} == {"a.py", "b.py"}
    assert all(item[0] == "PMD-DUP-FUNC" for item in bad)


def test_duplicate_bodies_same_file_is_not_reported():
    trees = {"a.py": _parse(
        "def same():\n    return 1\n"
        "def same():\n    return 1\n")}
    assert tools_audit.duplicate_bodies(trees) == []


# ---------------------------------------------------------------------------
# CPD
# ---------------------------------------------------------------------------
def test_find_external(monkeypatch):
    def fake_which(name):
        return "/usr/bin/" + name if name == "jscpd" else None

    monkeypatch.setattr(tools_audit.shutil, "which", fake_which)
    assert tools_audit._find_external(("jscpd", "pmd")) == "/usr/bin/jscpd"
    assert tools_audit._find_external(("pmd",)) is None
    assert tools_audit._find_external(()) is None


def test_cpd_jscpd_outcomes(monkeypatch):
    th = _thresholds()
    calls = []

    def fake_run(cmd, timeout=300):
        calls.append((cmd, timeout))
        return fake_run.result

    monkeypatch.setattr(tools_audit, "run_proc", fake_run)
    fake_run.result = (1, "\x1b[31mFound 2 clones\x1b[0m")
    state, detail = tools_audit._cpd_jscpd("jscpd", "tools", th)
    assert state == "FAIL" and "2 处重复块" in detail
    assert calls and calls[0][1] == 300

    fake_run.result = (0, "Found 0 clones")
    state, detail = tools_audit._cpd_jscpd("jscpd", "tools", th)
    assert state == "PASS" and "0 处重复块" in detail

    fake_run.result = (1, "Found 0 clones")
    state, detail = tools_audit._cpd_jscpd("jscpd", "tools", th)
    assert state == "SKIP" and "rc=1" in detail


def test_cpd_pmd_outcomes(monkeypatch):
    th = _thresholds()
    monkeypatch.setattr(tools_audit, "run_proc", lambda cmd, timeout=300: (1, "boom"))
    state, detail = tools_audit._cpd_pmd("pmd", "tools", th)
    assert state == "SKIP" and "rc=1" in detail

    monkeypatch.setattr(tools_audit, "run_proc",
                        lambda cmd, timeout=300: (0, "Found duplication in x"))
    state, detail = tools_audit._cpd_pmd("pmd", "tools", th)
    assert state == "FAIL" and "重复块" in detail

    monkeypatch.setattr(tools_audit, "run_proc",
                        lambda cmd, timeout=300: (0, "no problems"))
    state, detail = tools_audit._cpd_pmd("pmd", "tools", th)
    assert state == "PASS"


def test_run_cpd_dispatch(monkeypatch):
    calls = []
    monkeypatch.setattr(tools_audit, "_find_external",
                        lambda names: "/bin/" + names[0]
                        if names[0] == getattr(tools_audit, "_enabled", None)
                        else None)
    monkeypatch.setattr(tools_audit, "_cpd_jscpd",
                        lambda path, tools, th: calls.append("jscpd") or ("PASS", "j"))
    monkeypatch.setattr(tools_audit, "_cpd_pmd",
                        lambda path, tools, th: calls.append("pmd") or ("PASS", "p"))
    monkeypatch.setattr(tools_audit, "_enabled", "jscpd", raising=False)
    assert tools_audit.run_cpd("tools", _thresholds()) == ("PASS", "j")
    monkeypatch.setattr(tools_audit, "_enabled", "pmd", raising=False)
    assert tools_audit.run_cpd("tools", _thresholds()) == ("PASS", "p")
    monkeypatch.setattr(tools_audit, "_enabled", None, raising=False)
    state, detail = tools_audit.run_cpd("tools", _thresholds())
    assert state == "SKIP" and "未找到外部 CPD 工具" in detail
    assert calls == ["jscpd", "pmd"]


# ---------------------------------------------------------------------------
# exceptions / policy
# ---------------------------------------------------------------------------
def test_load_exceptions(tmp_path):
    assert tools_audit.load_exceptions(str(tmp_path)) == {}
    _write(tmp_path / "tools" / "config" / "tools_audit.json", json.dumps({
        "exceptions": [
            {"path": "a.py", "rules": ["PMD-EVAL", "PMD-LONG-LINE"],
             "reason": "r1"},
            {"path": "b.py", "rules": ["PMD-EVAL"]},
        ]}))
    got = tools_audit.load_exceptions(str(tmp_path))
    assert got[("a.py", "PMD-EVAL")] == "r1"
    assert got[("a.py", "PMD-LONG-LINE")] == "r1"
    assert got[("b.py", "PMD-EVAL")] == ""


def test_load_cpd_policy(tmp_path):
    default = tools_audit.load_cpd_policy(str(tmp_path))
    assert default["missing_tool_exit_code"] == tools_audit.EXIT_SKIP

    _write(tmp_path / "tools" / "config" / "tools_audit.json", "{not json")
    assert (tools_audit.load_cpd_policy(str(tmp_path))
            ["missing_tool_exit_code"]) == tools_audit.EXIT_SKIP

    _write(tmp_path / "tools" / "config" / "tools_audit.json",
           json.dumps({"cpd": {"missing_tool_exit_code": "nope"}}))
    assert (tools_audit.load_cpd_policy(str(tmp_path))
            ["missing_tool_exit_code"]) == tools_audit.EXIT_SKIP

    _write(tmp_path / "tools" / "config" / "tools_audit.json",
           json.dumps({"cpd": {"missing_tool_exit_code": 5}}))
    assert (tools_audit.load_cpd_policy(str(tmp_path))
            ["missing_tool_exit_code"]) == 5


# ---------------------------------------------------------------------------
# evaluate
# ---------------------------------------------------------------------------
def test_evaluate_report_and_gate(tmp_path, monkeypatch):
    tools = _tools_tree(tmp_path)
    _write(tools / "bad.py",
           '"""bad."""\n\n\ndef bad(x):\n'
           "    try:\n        return x\n    except:\n        return 0\n\n"
           "def dup(a):\n    return a + 1\n")
    _write(tools / "dup_a.py", "def dup(a):\n    return a + 1\n")
    _write(tools / "dup_b.py", "def dup(a):\n    return a + 1\n")
    _write(tools / "broken.py", "def oops(:\n")
    monkeypatch.setattr(tools_audit, "run_cpd",
                        lambda d, th, **kw: ("PASS", "fake"))

    report = tools_audit.evaluate(str(tmp_path), "report")
    rules = {item[0] for item in report["violations"]}
    assert "PMD-BARE-EXCEPT" in rules
    assert "PMD-PARSE" in rules
    assert "PMD-DUP-FUNC" in rules
    assert report["cpd"] == ("PASS", "fake")
    assert report["files"] == 5
    assert report["pmd_files"] >= report["files"]

    no_cpd = tools_audit.evaluate(str(tmp_path), "report", do_cpd=False)
    assert no_cpd["cpd"] == ("SKIP", "未执行（--no-cpd）")
    assert len(no_cpd["violations"]) == len(report["violations"])

    # gate profile honours registered exceptions (both PMD and DUP keys).
    _write(tmp_path / "tools" / "config" / "tools_audit.json", json.dumps({
        "exceptions": [
            {"path": "bad.py", "rules": ["PMD-BARE-EXCEPT"], "reason": "legacy"},
            {"path": "broken.py", "rules": ["PMD-PARSE"], "reason": "legacy"},
            {"path": "dup_a.py", "rules": ["PMD-DUP-FUNC"], "reason": "legacy"},
            {"path": "dup_b.py", "rules": ["PMD-DUP-FUNC"], "reason": "legacy"},
            {"path": "dup_a.py", "rules": ["PMD-DUP-FUNC"], "reason": "legacy"},
        ]}))
    gated = tools_audit.evaluate(str(tmp_path), "gate", do_cpd=False)
    excepted_rules = {item[0][0] for item in gated["excepted"]}
    assert {"PMD-BARE-EXCEPT", "PMD-PARSE", "PMD-DUP-FUNC"} <= excepted_rules
    assert "PMD-BARE-EXCEPT" not in {item[0] for item in gated["violations"]}


# ---------------------------------------------------------------------------
# reporting
# ---------------------------------------------------------------------------
def test_rule_label_formatting():
    th = dict(tools_audit.GATE_THRESHOLDS)
    assert tools_audit._rule_label("PMD-FUNC-LEN", th) == "函数过长（> 80 行）"
    assert tools_audit._rule_label("PMD-COMPLEXITY", th) == "圈复杂度过高（> 12）"
    assert tools_audit._rule_label("PMD-NESTING", th) == "控制流嵌套过深（> 4）"
    assert tools_audit._rule_label("PMD-LONG-LINE", th) == "超长行（> 100 字符）"
    assert tools_audit._rule_label("PMD-EVAL", th) == "使用 eval()/exec()"
    assert tools_audit._rule_label("PMD-PARSE", th) == "Python 语法错误（无法审计）"


def test_report_pmd_truncates_and_counts(capsys):
    th = dict(tools_audit.GATE_THRESHOLDS)
    violations = [("PMD-EVAL", "f.py", i, "eval") for i in range(1, 15)]
    payload = _payload(violations=violations)
    fails = tools_audit._report_pmd(payload, th)
    out = capsys.readouterr().out
    assert fails == 1
    assert "仅显示前 12" in out
    clean = tools_audit._report_pmd(_payload(), th)
    assert clean == 0


def test_report_cpd_states(capsys):
    fails = tools_audit._report_cpd(
        _payload(cpd=("FAIL", "第一行\n明细一\n明细二")))
    out = capsys.readouterr().out
    assert fails == 1 and "明细一" in out
    assert tools_audit._report_cpd(_payload()) == 0
    capsys.readouterr()
    assert tools_audit._report_cpd(_payload(cpd=("SKIP", ""))) == 0
    assert "CPD" in capsys.readouterr().out


def test_print_report_fail_and_report_profile(capsys):
    payload = _payload(violations=[("PMD-EVAL", "f.py", 1, "eval")],
                       excepted=[(("PMD-EVAL", "g.py", 1, "x"), "why")])
    assert tools_audit.print_report(payload) == tools_audit.EXIT_FAIL
    out = capsys.readouterr().out
    assert "[EXC]" in out and "小结：FAIL" in out

    report = _payload(profile="report",
                      violations=[("PMD-EVAL", "f.py", 1, "eval")])
    assert tools_audit.print_report(report) == tools_audit.EXIT_OK


def test_print_report_cpd_skip_exit_codes(capsys):
    payload = _payload(cpd=("SKIP", "未找到外部 CPD 工具"))
    assert tools_audit.print_report(payload) == tools_audit.EXIT_SKIP
    out = capsys.readouterr().out
    assert "小结：SKIP" in out

    assert tools_audit.print_report(payload, skip_exit_code=tools_audit.EXIT_OK) \
        == tools_audit.EXIT_OK
    out = capsys.readouterr().out
    assert "--cpd-missing-ok" in out

    # Payload policy without the key falls back to the module default (77).
    no_policy = _payload(cpd=("SKIP", "missing"), cpd_policy={})
    assert tools_audit.print_report(no_policy) == tools_audit.EXIT_SKIP


def test_print_report_pass(capsys):
    assert tools_audit.print_report(_payload()) == tools_audit.EXIT_OK
    assert "小结：PASS" in capsys.readouterr().out


# ---------------------------------------------------------------------------
# selftest + main
# ---------------------------------------------------------------------------
def test_run_selftest_skip_and_fail_paths(monkeypatch):
    monkeypatch.setattr(tools_audit, "run_cpd",
                        lambda tools_dir, th: ("SKIP", "no tool"))
    assert tools_audit.run_selftest() == tools_audit.EXIT_OK
    monkeypatch.setattr(tools_audit, "run_cpd",
                        lambda tools_dir, th: ("FAIL", "clones"))
    assert tools_audit.run_selftest() == tools_audit.EXIT_OK


def test_selftest_helpers_directly():
    checks = tools_audit.SelfChecks()
    tools_audit._selftest_clean(checks)
    tools_audit._selftest_rules(checks)
    tools_audit._selftest_cpd_exit(checks)
    assert checks.failed() == []


def test_main_selftest(monkeypatch):
    monkeypatch.setattr(sys, "argv", ["tools_audit.py", "--selftest"])
    monkeypatch.setattr(tools_audit, "run_selftest", lambda: 3)
    assert tools_audit.main() == 3


def test_main_runs_evaluate(monkeypatch, tmp_path):
    layout = types.SimpleNamespace(root=str(tmp_path))
    calls = {}
    monkeypatch.setattr(tools_audit, "resolve_repo",
                        lambda path, pkg, tool=None: layout)
    monkeypatch.setattr(tools_audit, "evaluate",
                        lambda root, profile: calls.setdefault(
                            "payload", _payload(profile=profile)))
    captured = {}

    def fake_print(payload, skip_exit_code=None):
        captured["skip"] = skip_exit_code
        return 7

    monkeypatch.setattr(tools_audit, "print_report", fake_print)

    monkeypatch.setattr(sys, "argv",
                        ["tools_audit.py", "--repo", str(tmp_path),
                         "--profile", "report", "--cpd-missing-ok"])
    assert tools_audit.main() == 7
    assert captured["skip"] == tools_audit.EXIT_OK
    assert calls["payload"]["profile"] == "report"

    monkeypatch.setattr(sys, "argv", ["tools_audit.py", "--gate"])
    assert tools_audit.main() == 7
    assert captured["skip"] is None


def test_module_main_entrypoint(monkeypatch, tmp_path):
    monkeypatch.setenv("PATH", str(tmp_path))
    monkeypatch.setattr(sys, "argv", ["tools_audit.py", "--selftest"])
    fake_out = io.StringIO()
    monkeypatch.setattr(sys, "stdout", fake_out)
    monkeypatch.setattr(sys, "stderr", io.StringIO())
    with pytest.raises(SystemExit) as excinfo:
        runpy.run_path(tools_audit.__file__, run_name="__main__")
    assert excinfo.value.code in (0, 1)
    assert "SELFTEST" in fake_out.getvalue()
