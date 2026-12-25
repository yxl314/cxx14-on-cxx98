"""tools_audit --profile tests：测试代码 PMD/CPD 门禁入口。"""

from __future__ import print_function

import os

import tools_audit


def _write(path, text):
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


def _root(tmp_path):
    root = tmp_path / "repo"
    _write(root / "gates" / "common" / "tests" / "unit" / "good.py",
           '"""good."""\n\n\ndef add(a, b):\n    return a + b\n')
    _write(root / "gates" / "common" / "tests" / "unit" / "bad.py",
           "def bad(x):\n    return eval(x)\n")
    _write(root / "gates" / "common" / "config" / "tools_audit.json",
           '{"exceptions": []}\n')
    return str(root)


def test_iter_all_python_files_sorted(tmp_path):
    root = tmp_path / "t"
    _write(root / "b.py", "")
    _write(root / "a.py", "")
    _write(root / "nested" / "c.py", "")
    got = tools_audit.iter_all_python_files(str(root))
    assert [rel for rel, _path in got] == ["a.py", "b.py", "nested/c.py"]


def test_evaluate_tests_profile_finds_test_code_violations(tmp_path):
    root = _root(tmp_path)
    payload = tools_audit.evaluate(root, "tests", do_cpd=False)
    assert payload["profile"] == "tests"
    assert payload["tools_dir"].endswith("gates/common/tests")
    assert payload["files"] == 2 and payload["pmd_files"] == 2
    rules = {item[0] for item in payload["violations"]}
    assert "PMD-EVAL" in rules
    assert "good.py" not in str([item for item in payload["violations"]
                                 if item[1] == "bad.py"])


def test_print_report_tests_profile_fails(tmp_path):
    payload = tools_audit.evaluate(_root(tmp_path), "tests", do_cpd=False)
    assert tools_audit.print_report(payload) == 1


def test_print_report_tests_profile_pass(tmp_path):
    root = tmp_path / "clean"
    _write(root / "gates" / "common" / "tests" / "unit" / "good.py",
           '"""good."""\n\n\ndef add(a, b):\n    return a + b\n')
    _write(root / "gates" / "common" / "config" / "tools_audit.json",
           '{"exceptions": []}\n')
    payload = tools_audit.evaluate(str(root), "tests", do_cpd=False)
    payload["cpd"] = ("PASS", "fake")
    assert tools_audit.print_report(payload) == 0


def test_cpd_jscpd_tests_profile_does_not_ignore_tests(monkeypatch):
    calls = []

    def fake_run(cmd, timeout=300):
        calls.append(cmd)
        return 0, "Found 0 clones"

    monkeypatch.setattr(tools_audit, "run_proc", fake_run)
    state, _detail = tools_audit._cpd_jscpd(
        "jscpd", "gates/common/tests", tools_audit.GATE_THRESHOLDS,
        ignore_tests=False)
    assert state == "PASS"
    assert "--ignore" not in calls[0] or "**/tests/**" not in calls[0]
