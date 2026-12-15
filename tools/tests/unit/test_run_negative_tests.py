# -*- coding: utf-8 -*-
"""Unit tests for tools/run_negative_tests.py.

目标：行/分支覆盖 100%。编译器/子进程全部用 monkeypatch 假实现
（不依赖 g++/真实编译），覆盖用例标记解析、收集、诊断判定、PASS/FAIL 各
状态、selftest 正/反例与 CLI 装配分支；文件/仓库用 tmp_path 合成。
"""
from __future__ import print_function

import os
import re
import runpy
import sys
from types import SimpleNamespace

import pytest

_TESTS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_TOOLS = os.path.dirname(_TESTS)
_REPO = os.path.dirname(_TOOLS)
for _p in (_REPO, _TOOLS):
    if _p not in sys.path:
        sys.path.insert(0, _p)

import run_negative_tests as rnt  # noqa: E402


# ---------------------------------------------------------------------------
# 合成仓库/文件辅助
# ---------------------------------------------------------------------------
def _write(path, text):
    path = os.fspath(path)
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _mk_repo(tmp_path, cases=(), include=True, name="repo"):
    """合成仓库：include/<pkg>/<pkg>.hpp + cmake 标记 + tests/negative 用例。"""
    root = str(tmp_path / name)
    if include:
        _write(os.path.join(root, "include", "cxx14", "cxx14.hpp"),
               "// umbrella\n")
    _write(os.path.join(root, "cmake", ".keep"), "")
    for rel, text in cases:
        _write(os.path.join(root, "tests", "negative", rel), text)
    if cases:
        os.makedirs(os.path.join(root, "tests", "negative"), exist_ok=True)
    return root


GOOD_CASE = (
    "// NEG-EXPECT: invalid conversion\n"
    "int main()\n"
    "{\n"
    '  int __v = "not an int"; // NEG-LINE\n'
    "  return __v;\n"
    "}\n"
)


def _args(**kwargs):
    """构造 build_parser 默认参数后覆盖字段。"""
    args = rnt.build_parser().parse_args([])
    for key, value in kwargs.items():
        setattr(args, key, value)
    return args


def _mk_ctx(tmp_path):
    root = tmp_path / "ctxroot"
    include = root / "include"
    _write(include / "cxx14" / "cxx14.hpp", "// u\n")
    os.makedirs(str(root), exist_ok=True)
    return {"root": str(root), "include": str(include), "cxx": "fakecxx",
            "flags": ["-DX"], "env": {"LC_ALL": "C"}}


# ---------------------------------------------------------------------------
# 用例目录 / 标记 lint / parse_case
# ---------------------------------------------------------------------------
def test_negative_rel_from_profile():
    assert rnt.negative_rel() == "tests/negative"


def test_negative_rel_missing_profile_key(monkeypatch):
    class _Prof(object):
        path = "/tmp/p.json"
        name = "p"

        def test(self, key, default=None):
            return None

    monkeypatch.setattr(rnt, "PROF", _Prof())
    with pytest.raises(SystemExit) as exc:
        rnt.negative_rel()
    assert "negative_dir" in str(exc.value)


def test_lint_expect_clean_and_banned():
    assert rnt.lint_expect(r"invalid conversion") is None
    assert rnt.lint_expect(r"no matching function") is None
    msg = rnt.lint_expect("gcc says invalid conversion")
    assert "绑定编译器文案" in msg and "gcc" in msg
    assert "绑定编译器文案" in rnt.lint_expect("note: whatever")
    assert "绑定编译器文案" in rnt.lint_expect("warning: whatever")


def test_parse_case_valid_with_allow(tmp_path):
    path = _write(tmp_path / "tests/negative/demo/ok.cpp",
                  "// NEG-EXPECT: invalid conversion\n"
                  "// NEG-ALLOW-LINE: 6, 8\n"
                  "int main()\n"
                  "{\n"
                  '  int __v = "x"; // NEG-LINE\n'
                  "  return __v;\n"
                  "}\n")
    case = rnt.parse_case(path, "demo/ok.cpp")
    assert case["problem"] is None
    assert case["expect"] == "invalid conversion"
    assert case["negline"] == 5
    assert case["allow"] == [6, 8]
    assert case["rel"] == "demo/ok.cpp"
    assert case["path"] == path


def test_parse_case_unreadable(monkeypatch):
    def _boom(path, default=None):
        raise OSError("权限不足")

    monkeypatch.setattr(rnt, "read_text", _boom)
    case = rnt.parse_case("whatever.cpp", "demo/x.cpp")
    assert "用例文件不可读" in case["problem"]
    assert case["expect"] is None and case["negline"] is None
    assert case["allow"] == []


@pytest.mark.parametrize("text,keyword", [
    ("int main() { return 0; }\n", "缺少 // NEG-EXPECT"),
    ("// NEG-EXPECT: a\n// NEG-EXPECT: b\n// NEG-LINE\n", "只允许一条"),
    ("// NEG-EXPECT: a\nint main() { return 0; }\n", "缺少 // NEG-LINE"),
    ("// NEG-EXPECT: a\n// NEG-LINE\n// NEG-LINE\n", "只允许一处"),
    ("// NEG-EXPECT: gcc invalid conversion\n// NEG-LINE\n",
     "绑定编译器文案"),
    ("// NEG-EXPECT: [\n// NEG-LINE\n", "不是合法正则"),
    ("// NEG-EXPECT: a\n// NEG-LINE\n// NEG-ALLOW-LINE: 1\n"
     "// NEG-ALLOW-LINE: 2\n", "多条 // NEG-ALLOW-LINE"),
    ("// NEG-EXPECT: a\n// NEG-LINE\n// NEG-ALLOW-LINE: 0\n", "行号越界"),
    ("// NEG-EXPECT: a\n// NEG-LINE\n// NEG-ALLOW-LINE: 999\n", "行号越界"),
    ("// NEG-EXPECT: a\n// NEG-LINE\n// NEG-ALLOW-LINE: 1,2,3,4,5\n",
     "超过 4 条"),
])
def test_parse_case_problems(tmp_path, text, keyword):
    path = _write(tmp_path / "tests/negative/demo/bad.cpp", text)
    case = rnt.parse_case(path, "demo/bad.cpp")
    assert case["problem"] is not None
    assert keyword in case["problem"]


def test_parse_case_negline_out_of_range_via_line_of(monkeypatch, tmp_path):
    # 真实文本里 line_of 永远落在 1..total_lines；强制越界覆盖防御分支。
    monkeypatch.setattr(rnt, "line_of", lambda text, pos: 0)
    path = _write(tmp_path / "tests/negative/demo/x.cpp",
                  "// NEG-EXPECT: a\n// NEG-LINE\nint main() { return 0; }\n")
    case = rnt.parse_case(path, "demo/x.cpp")
    assert "越界" in case["problem"]


def test_parse_case_allow_not_number(monkeypatch, tmp_path):
    # ALLOWLINE_RE 正常只捕获数字；放宽捕获以覆盖 int() 失败的防御分支。
    monkeypatch.setattr(
        rnt, "ALLOWLINE_RE",
        re.compile(r"^[ \t]*//[ \t]*NEG-ALLOW-LINE:[ \t]*(.+?)[ \t]*$",
                   re.MULTILINE))
    path = _write(tmp_path / "tests/negative/demo/x.cpp",
                  "// NEG-EXPECT: a\n// NEG-LINE\n// NEG-ALLOW-LINE: abc\n")
    case = rnt.parse_case(path, "demo/x.cpp")
    assert "不是合法行号列表" in case["problem"]


# ---------------------------------------------------------------------------
# collect_cases
# ---------------------------------------------------------------------------
def test_collect_cases_missing_dir(tmp_path):
    root = _mk_repo(tmp_path)
    layout = SimpleNamespace(root=root)
    cases, neg_dir = rnt.collect_cases(layout)
    assert cases == []
    assert neg_dir == os.path.join(root, "tests", "negative")


def test_collect_cases_flat_nested_sorting_and_filters(tmp_path):
    root = _mk_repo(tmp_path, cases=[
        ("demo/b_good.cpp", GOOD_CASE),
        ("demo/a_good.cpp", GOOD_CASE),
        ("other/thing.cpp", GOOD_CASE),
        ("flat_root.cpp", GOOD_CASE),
        ("demo/README.md", "not cpp\n"),
    ])
    layout = SimpleNamespace(root=root)
    cases, _ = rnt.collect_cases(layout)
    rels = [c["rel"] for c in cases]
    # 根目录平铺文件按旧布局 MISCONFIG 登记；最后按 rel 排序
    assert rels == ["demo/a_good.cpp", "demo/b_good.cpp",
                    "flat_root.cpp", "other/thing.cpp"]
    flat = [c for c in cases if c["rel"] == "flat_root.cpp"][0]
    assert "子目录" in flat["problem"]
    # --module 过滤
    only_demo = rnt.collect_cases(layout, module="demo")[0]
    assert {c["rel"] for c in only_demo} == {"demo/a_good.cpp",
                                             "demo/b_good.cpp",
                                             "flat_root.cpp"}
    # --filter 子串过滤
    filtered = rnt.collect_cases(layout, filt="b_good")[0]
    # 平铺在根目录的旧布局用例总是登记（不受 --filter 影响）
    assert {c["rel"] for c in filtered} == {"demo/b_good.cpp",
                                            "flat_root.cpp"}


# ---------------------------------------------------------------------------
# 子进程/诊断解析辅助
# ---------------------------------------------------------------------------
def test_spawn_passes_context(monkeypatch):
    seen = {}

    def _fake(cmd, timeout=None, cwd=None, env=None):
        seen.update(cmd=cmd, timeout=timeout, cwd=cwd, env=env)
        return 7, "out"

    monkeypatch.setattr(rnt, "run_proc", _fake)
    ctx = {"root": "/repo", "env": {"LC_ALL": "C"}}
    assert rnt._spawn(["cc", "-c"], ctx, timeout=5) == (7, "out")
    assert seen == {"cmd": ["cc", "-c"], "timeout": 5, "cwd": "/repo",
                    "env": {"LC_ALL": "C"}}
    # 默认 timeout
    assert rnt._spawn(["cc"], ctx) == (7, "out")
    assert seen["timeout"] == rnt.DEFAULT_TIMEOUT


def test_first_line_variants():
    assert rnt._first_line(None) == ""
    assert rnt._first_line("") == ""
    assert rnt._first_line("\n\n  hey\nnext") == "hey"
    long = "x" * 500
    assert rnt._first_line(long) == "x" * 200
    assert len(rnt._first_line(long)) == 200


def test_error_lines_only_error_kinds():
    diag = (
        "src/a.cpp:3:5: error: bad conversion\n"
        "src/a.cpp:4:7: fatal error: boom\n"
        "src/a.cpp:5:9: warning: ignore me\n"
        "src/a.cpp:6:9: note: context\n"
        "some unrelated linker text\n"
    )
    errs = rnt._error_lines(diag)
    assert len(errs) == 2
    assert all("error" in m.group("kind") for m in errs)
    assert rnt._error_lines("") == []
    assert rnt._error_lines(None) == []


def test_resolve_diag_file_relative_and_absolute():
    rel = rnt.DIAG_RE.match("sub/a.cpp:3:5: error: x")
    assert rnt._resolve_diag_file(rel, "/repo") == "/repo/sub/a.cpp"
    absolute = rnt.DIAG_RE.match("/abs/a.cpp:3:5: error: x")
    assert rnt._resolve_diag_file(absolute, "/repo") == "/abs/a.cpp"


def test_matches_expect_message_and_full_line():
    match = rnt.DIAG_RE.match(
        "src/a.cpp:3:5: error: invalid conversion from int")
    assert rnt._matches_expect(match, "invalid conversion") is True
    # 只在完整行（文件名）命中
    assert rnt._matches_expect(match, "a.cpp") is True
    assert rnt._matches_expect(match, "no such thing") is False


def _diag_match(line):
    match = rnt.DIAG_RE.match(line.strip())
    assert match is not None, line
    return match


def test_linked_to_negline_all_paths(tmp_path):
    root = tmp_path / "r"
    include = root / "include"
    case_path = _write(root / "tests/negative/demo/x.cpp",
                       "\n".join("// line %d" % i for i in range(1, 21)) + "\n")
    case = {"path": case_path, "rel": "demo/x.cpp", "expect": "x",
            "negline": 5, "allow": [20], "problem": None}
    ctx = {"root": str(root), "include": str(include), "cxx": "c",
           "flags": [], "env": {}}
    case_abs = os.path.abspath(case_path)

    # 1) 诊断落在库头内部
    inc_err = _diag_match("include/cxx14/h.hpp:1: error: in header")
    assert rnt._linked_to_negline(case, [inc_err], [inc_err], "", ctx) is True

    # 2) 命中行就在 NEG-LINE 窗口
    near = _diag_match("%s:6: error: near negline" % case_path)
    assert rnt._linked_to_negline(case, [near], [near], "", ctx) is True

    # 3) NEG-LINE 处存在同源 error（级联回溯关联）
    window = _diag_match("%s:5: error: at negline" % case_path)
    far = _diag_match("%s:18: error: far away" % case_path)
    diag = "%s\n%s\n" % (window.group(0), far.group(0))
    assert rnt._linked_to_negline(case, [far], [window, far], diag,
                                  ctx) is True

    # 4) NEG-LINE 窗口内存在实例化上下文帧
    ctx_line = "%s:6:   instantiated from here" % case_path
    assert rnt._linked_to_negline(case, [far], [far], ctx_line,
                                  ctx) is True
    ctx_required = "%s:7: required from here" % case_path
    assert rnt._linked_to_negline(case, [far], [far], ctx_required,
                                  ctx) is True
    ctx_inline = "%s:7: In instantiation of 'void f()'" % case_path
    assert rnt._linked_to_negline(case, [far], [far], ctx_inline,
                                  ctx) is True
    ctx_within = "%s:7: within this context" % case_path
    assert rnt._linked_to_negline(case, [far], [far], ctx_within,
                                  ctx) is True

    # 5) 用例显式声明的同源声明行（ALLOW-LINE），且不在窗口/无回溯
    allow_match = _diag_match("%s:20: error: declared here" % case_path)
    assert rnt._linked_to_negline(case, [allow_match], [allow_match], "",
                                  ctx) is True

    # 6) 都不满足 -> False（含 CTX_RE 不匹配的行）
    near_other_file = "%s:6: instantiated from here" % os.path.join(
        str(root), "other.cpp")
    assert rnt._linked_to_negline(case, [far], [far],
                                  near_other_file, ctx) is False
    assert rnt._linked_to_negline(case, [far], [far], "garbage line\n",
                                  ctx) is False
    # 7) 命中的 error 本身来自其它文件 -> 不关联
    other_file_err = _diag_match("%s:6: error: elsewhere" % os.path.join(
        str(root), "other.cpp"))
    assert rnt._linked_to_negline(case, [other_file_err],
                                  [other_file_err], "", ctx) is False
    # case_abs 用于保证路径口径一致
    assert case_abs == os.path.abspath(case_path)


# ---------------------------------------------------------------------------
# run_case：两种子进程（-E 预处理 / -c 编译）的全部状态
# ---------------------------------------------------------------------------
def _case(tmp_path, negline=4, allow=(), problem=None,
          expect="invalid conversion"):
    path = _write(tmp_path / "tests/negative/demo/x.cpp",
                  "\n".join("// line %d" % i for i in range(1, 31)) + "\n")
    return {"path": path, "rel": "demo/x.cpp", "expect": expect,
            "negline": negline, "allow": list(allow), "problem": problem}


def _spawn_responses(monkeypatch, responses):
    calls = []

    def _fake(cmd, ctx, timeout=rnt.DEFAULT_TIMEOUT):
        calls.append(list(cmd))
        return responses[len(calls) - 1]

    monkeypatch.setattr(rnt, "_spawn", _fake)
    return calls


def test_run_case_misconfig_without_spawn(monkeypatch, tmp_path):
    def _fail(*args, **kwargs):
        raise AssertionError("problem 用例不得进入编译")

    monkeypatch.setattr(rnt, "_spawn", _fail)
    case = _case(tmp_path, problem="缺少声明")
    row = rnt.run_case(case, _mk_ctx(tmp_path))
    assert row == {"rel": "demo/x.cpp", "status": rnt.MISCONFIG,
                   "detail": "缺少声明"}


@pytest.mark.parametrize("responses,want_status,want_detail", [
    ([(124, "timeout")], rnt.TIMEOUT, "预处理超时"),
    ([(127, "cannot exec")], rnt.MISCONFIG, "无法执行编译器"),
    ([(1, "fatal error: no such file")], rnt.MISCONFIG, "前置错误"),
    ([(0, "fatal error: broken include")], rnt.MISCONFIG, "前置错误"),
])
def test_run_case_preprocess_branches(monkeypatch, tmp_path, responses,
                                     want_status, want_detail):
    calls = _spawn_responses(monkeypatch, responses)
    row = rnt.run_case(_case(tmp_path), _mk_ctx(tmp_path))
    assert row["status"] == want_status
    assert want_detail in row["detail"]
    assert len(calls) == 1          # 预处理失败不再进入编译


def test_run_case_compile_timeout_and_missing_compiler(monkeypatch, tmp_path):
    _spawn_responses(monkeypatch, [(0, ""), (124, "slow")])
    row = rnt.run_case(_case(tmp_path), _mk_ctx(tmp_path))
    assert row["status"] == rnt.TIMEOUT
    assert "编译超时" in row["detail"]

    _spawn_responses(monkeypatch, [(0, ""), (127, "cannot exec")])
    row = rnt.run_case(_case(tmp_path), _mk_ctx(tmp_path))
    assert row["status"] == rnt.MISCONFIG
    assert "无法执行编译器" in row["detail"]


def test_run_case_compiled_is_failure(monkeypatch, tmp_path):
    calls = _spawn_responses(monkeypatch, [(0, ""), (0, "")])
    row = rnt.run_case(_case(tmp_path), _mk_ctx(tmp_path))
    assert row["status"] == rnt.COMPILED
    assert "本应编译失败" in row["detail"]
    # 命令形态：-E 预处理 + -c -o <devnull> 真实编译
    assert "-E" in calls[0] and calls[0][-1] == os.devnull
    assert "-c" in calls[1] and calls[1][-1] == os.devnull
    assert "-std=c++98" in calls[0] and "-I" in calls[0]


def test_run_case_wrong_reason_no_match(monkeypatch, tmp_path):
    case = _case(tmp_path)
    diag = "%s:4:5: error: something unrelated\n" % case["path"]
    _spawn_responses(monkeypatch, [(0, ""), (1, diag)])
    row = rnt.run_case(case, _mk_ctx(tmp_path))
    assert row["status"] == rnt.WRONG_REASON
    assert "未命中 NEG-EXPECT" in row["detail"]
    assert "something unrelated" in row["detail"]


def test_run_case_wrong_reason_no_error_lines(monkeypatch, tmp_path):
    _spawn_responses(monkeypatch, [(0, ""),
                                   (1, "collect2: linker exploded\n")])
    row = rnt.run_case(_case(tmp_path), _mk_ctx(tmp_path))
    assert row["status"] == rnt.WRONG_REASON
    assert "collect2" in row["detail"]


def test_run_case_wrong_reason_not_linked(monkeypatch, tmp_path):
    case = _case(tmp_path, negline=4)
    diag = "%s:28:5: error: invalid conversion from int\n" % case["path"]
    _spawn_responses(monkeypatch, [(0, ""), (1, diag)])
    row = rnt.run_case(case, _mk_ctx(tmp_path))
    assert row["status"] == rnt.WRONG_REASON
    assert "不在 NEG-LINE" in row["detail"]


def test_run_case_pass(monkeypatch, tmp_path):
    case = _case(tmp_path, negline=4)
    diag = "%s:4:5: error: invalid conversion from 'const char*' to int\n" % (
        case["path"],)
    _spawn_responses(monkeypatch, [(0, ""), (1, diag)])
    row = rnt.run_case(case, _mk_ctx(tmp_path))
    assert row == {"rel": "demo/x.cpp", "status": rnt.PASS, "detail": ""}


# ---------------------------------------------------------------------------
# _diag_env / compiler_version / run_cases
# ---------------------------------------------------------------------------
def test_diag_env_forces_c_locale():
    env = rnt._diag_env()
    assert env["LC_ALL"] == "C" and env["LANG"] == "C"


def test_compiler_version_paths(monkeypatch):
    seen = {}

    def _fake(cmd, timeout=None, env=None):
        seen.update(cmd=cmd, timeout=timeout, env=env)
        return seen.pop("ret")

    monkeypatch.setattr(rnt, "run_proc", _fake)

    seen["ret"] = (1, "not found")
    version, err = rnt.compiler_version("nope")
    assert version is None and "rc=1" in err
    assert seen["env"]["LC_ALL"] == "C" and seen["timeout"] == 120

    seen["ret"] = (0, "g++ (GCC) 4.8.5\nCopyright ...\n")
    version, err = rnt.compiler_version("g++")
    assert version == "g++ (GCC) 4.8.5" and err is None

    seen["ret"] = (0, "")
    version, err = rnt.compiler_version("g++")
    assert version == "<unknown>" and err is None

    seen["ret"] = (0, "   \n")
    version, err = rnt.compiler_version("g++")
    assert version == "<unknown>" and err is None


def test_run_cases_sequential_and_parallel(monkeypatch):
    executed = []

    def _fake(case, ctx):
        executed.append(case["rel"])
        return {"rel": case["rel"], "status": rnt.PASS, "detail": ""}

    monkeypatch.setattr(rnt, "run_case", _fake)
    ctx = {}
    cases = [{"rel": "a.cpp"}, {"rel": "b.cpp"}, {"rel": "c.cpp"}]

    # jobs==1 -> 顺序执行
    assert [r["rel"] for r in rnt.run_cases(cases, ctx, 1)] == \
        ["a.cpp", "b.cpp", "c.cpp"]
    # jobs<=0 -> 归一为 1
    executed[:] = []
    assert [r["rel"] for r in rnt.run_cases(cases, ctx, 0)] == \
        ["a.cpp", "b.cpp", "c.cpp"]
    assert executed == ["a.cpp", "b.cpp", "c.cpp"]
    # 单用例即使 jobs>1 也走顺序分支
    executed[:] = []
    assert [r["rel"] for r in rnt.run_cases(cases[:1], ctx, 4)] == ["a.cpp"]
    assert executed == ["a.cpp"]
    # 多线程并行：结果仍按输入顺序
    assert [r["rel"] for r in rnt.run_cases(cases, ctx, 2)] == \
        ["a.cpp", "b.cpp", "c.cpp"]


# ---------------------------------------------------------------------------
# report / print_list / make_context
# ---------------------------------------------------------------------------
def test_report_pass_and_fail(capsys):
    assert rnt.report([]) == rnt.EXIT_OK
    assert rnt.report([
        {"rel": "demo/a.cpp", "status": rnt.PASS, "detail": ""},
        {"rel": "demo/b.cpp", "status": rnt.COMPILED, "detail": "编译通过"},
        {"rel": "demo/c.cpp", "status": rnt.WRONG_REASON, "detail": "原因不符"},
        {"rel": "demo/d.cpp", "status": rnt.MISCONFIG, "detail": ""},
    ]) == rnt.EXIT_FAIL
    out = capsys.readouterr().out
    assert "PASS" in out and "FAIL" in out
    assert "小结" in out


def test_report_all_pass(capsys):
    assert rnt.report([
        {"rel": "demo/a.cpp", "status": rnt.PASS, "detail": ""},
    ]) == rnt.EXIT_OK
    assert "PASS" in capsys.readouterr().out


def test_print_list_with_and_without_marks(capsys):
    cases = [
        {"rel": "demo/ok.cpp", "negline": 5, "expect": "invalid conversion",
         "problem": None},
        {"rel": "demo/bad.cpp", "negline": None, "expect": None,
         "problem": "缺少声明"},
    ]
    rnt.print_list(cases, "/tmp/neg")
    out = capsys.readouterr().out
    assert "NEG-LINE=5" in out
    assert "NEG-LINE=?" in out
    assert "<缺少 NEG-EXPECT>" in out
    assert "[!] 缺少声明" in out
    assert "共 2 项（目录：/tmp/neg）" in out


def test_make_context_flags_from_cxxflags_and_explicit(tmp_path):
    layout = SimpleNamespace(root="/repo", include="/repo/include")
    args = _args(cxx="gcc", cxxflags="-O2  -g")
    ctx = rnt.make_context(layout, args)
    assert ctx["cxx"] == "gcc"
    assert ctx["flags"] == ["-O2", "-g"]
    assert ctx["env"]["LC_ALL"] == "C"
    ctx2 = rnt.make_context(layout, args, flags=["-O1"])
    assert ctx2["flags"] == ["-O1"]


# ---------------------------------------------------------------------------
# selftest：合成树 + 同一个判定路径（假编译器，无外部依赖）
# ---------------------------------------------------------------------------
def _line_with(path, needle):
    with open(path, encoding="utf-8") as fh:
        for index, line in enumerate(fh.read().splitlines(), 1):
            if needle in line:
                return index
    raise AssertionError("%r 未出现在 %s" % (needle, path))


def _fake_selftest_spawn(cmd, ctx, timeout=None):
    """按用例文件名合成「预处理/编译」输出，复现各状态的真实判定路径。"""
    path = cmd[-3]
    name = os.path.basename(path)
    if "-E" in cmd:
        if name == "missing_include.cpp":
            return (1, "%s:1:10: fatal error: no such file or directory\n"
                       % path)
        return (0, "")
    if name == "compiled.cpp":
        return (0, "")
    if name == "good.cpp":
        line = _line_with(path, "NEG-LINE")
        return (1, "%s:%d:5: error: invalid conversion from 'const char*' "
                   "to 'int'\n" % (path, line))
    if name == "line_mismatch.cpp":
        line = _line_with(path, 'int __a = "bad";')
        return (1, "%s:%d:5: error: invalid conversion from 'const char*' "
                   "to 'int'\n" % (path, line))
    if name == "wrong_reason.cpp":
        line = _line_with(path, "NEG-LINE")
        return (1, "%s:%d:5: error: '__no_such_name' was not declared in "
                   "this scope\n" % (path, line))
    return (1, "unexpected compiler invocation: %r\n" % (cmd,))


def _install_fake_compiler(monkeypatch):
    monkeypatch.setattr(rnt, "compiler_version",
                        lambda cxx: ("fake g++ 1.0", None))
    monkeypatch.setattr(rnt, "_spawn", _fake_selftest_spawn)


def test_run_selftest_happy_path(monkeypatch, capsys):
    _install_fake_compiler(monkeypatch)
    assert rnt.run_selftest(_args()) == rnt.EXIT_OK
    out = capsys.readouterr().out
    assert "SELFTEST PASS" in out
    assert "demo/good.cpp" in out


def test_run_selftest_compiler_missing(monkeypatch, capsys):
    monkeypatch.setattr(rnt, "compiler_version",
                        lambda cxx: (None, "无法执行编译器"))
    assert rnt.run_selftest(_args()) == rnt.EXIT_FAIL
    assert "SELFTEST FAIL" in capsys.readouterr().out


def test_run_selftest_missing_rows(monkeypatch, capsys):
    _install_fake_compiler(monkeypatch)
    monkeypatch.setattr(rnt, "collect_cases", lambda layout: ([], "/neg"))
    monkeypatch.setattr(rnt, "run_cases", lambda cases, ctx, jobs: [])
    assert rnt.run_selftest(_args()) == rnt.EXIT_FAIL
    out = capsys.readouterr().out
    assert "<缺失>" in out and "假绿" in out


def test_run_selftest_all_pass_rows(monkeypatch, capsys):
    _install_fake_compiler(monkeypatch)

    def _all_pass(cases, ctx, jobs):
        return [{"rel": c["rel"], "status": rnt.PASS, "detail": ""}
                for c in cases]

    monkeypatch.setattr(rnt, "run_cases", _all_pass)
    assert rnt.run_selftest(_args()) == rnt.EXIT_FAIL
    assert "假绿" in capsys.readouterr().out


def test_run_selftest_bad_exit_codes(monkeypatch, capsys):
    _install_fake_compiler(monkeypatch)
    codes = iter([rnt.EXIT_OK, rnt.EXIT_USAGE])
    monkeypatch.setattr(rnt, "report", lambda rows: next(codes))
    assert rnt.run_selftest(_args()) == rnt.EXIT_FAIL
    out = capsys.readouterr().out
    assert "退出码应为" in out


# ---------------------------------------------------------------------------
# main()/CLI 装配（无真实编译器）
# ---------------------------------------------------------------------------
@pytest.fixture
def cli_env(monkeypatch):
    monkeypatch.setattr(rnt, "configure_stdio", lambda: None)
    monkeypatch.setattr(rnt, "compiler_version",
                        lambda cxx: ("fake g++ 1.0", None))
    return monkeypatch


def test_main_selftest_path(cli_env, capsys):
    cli_env.setattr(rnt, "run_selftest", lambda args: 3)
    assert rnt.main(["--selftest"]) == 3


def test_main_bad_cxxflags(cli_env, capsys):
    assert rnt.main(["--cxxflags", '"unclosed']) == rnt.EXIT_USAGE
    assert "无法解析" in capsys.readouterr().out


def test_main_compiler_missing(cli_env, capsys):
    cli_env.setattr(rnt, "compiler_version", lambda cxx: (None, "no compiler"))
    assert rnt.main([]) == rnt.EXIT_USAGE
    assert "no compiler" in capsys.readouterr().out


def test_main_repo_resolution_failure(cli_env, capsys):
    assert rnt.main(["--repo", "/definitely/not/a/repo"]) == rnt.EXIT_USAGE
    assert "ERROR" in capsys.readouterr().out
    # --repo 缺省 -> default_repo()（这里替换为不可定位路径）
    cli_env.setattr(rnt, "default_repo", lambda: "/definitely/not/a/repo")
    assert rnt.main([]) == rnt.EXIT_USAGE


def test_main_no_cases(cli_env, tmp_path, capsys):
    root = _mk_repo(tmp_path)
    assert rnt.main(["--repo", root]) == rnt.EXIT_OK
    assert "负向用例: 0 项" in capsys.readouterr().out


def test_main_list_cases(cli_env, tmp_path, capsys):
    root = _mk_repo(tmp_path, cases=[("demo/ok.cpp", GOOD_CASE)])
    assert rnt.main(["--repo", root, "--list"]) == rnt.EXIT_OK
    out = capsys.readouterr().out
    assert "NEG-LINE=" in out
    assert "共 1 项" in out


def test_main_normal_run_with_options(cli_env, tmp_path, capsys):
    root = _mk_repo(tmp_path, cases=[("demo/ok.cpp", GOOD_CASE)])
    cli_env.setattr(rnt, "run_cases", lambda cases, ctx, jobs: [
        {"rel": c["rel"], "status": rnt.PASS, "detail": ""} for c in cases])
    rc = rnt.main(["--repo", root, "--gate", "--out", "ignored.o",
                   "--filter", "ok", "--module", "demo"])
    assert rc == rnt.EXIT_OK
    out = capsys.readouterr().out
    assert "提示：--out" in out
    assert "显式 --gate" in out
    assert "编译参数: -std=c++98 -c -o" in out
    assert "豁免: 0 项" in out


def test_main_normal_run_default_gate_and_no_out(cli_env, tmp_path, capsys):
    root = _mk_repo(tmp_path, cases=[("demo/ok.cpp", GOOD_CASE)])
    cli_env.setattr(rnt, "run_cases", lambda cases, ctx, jobs: [
        {"rel": c["rel"], "status": rnt.COMPILED, "detail": "通过"}
        for c in cases])
    assert rnt.main(["--repo", root]) == rnt.EXIT_FAIL
    out = capsys.readouterr().out
    assert "门禁模式: 默认" in out
    assert "提示：--out" not in out


def test_main_cxxflags_used_in_context(cli_env, tmp_path, capsys):
    root = _mk_repo(tmp_path, cases=[("demo/ok.cpp", GOOD_CASE)])
    seen = {}

    def _run_cases(cases, ctx, jobs):
        seen.update(ctx)
        return [{"rel": c["rel"], "status": rnt.PASS, "detail": ""}
                for c in cases]

    cli_env.setattr(rnt, "run_cases", _run_cases)
    assert rnt.main(["--repo", root, "--cxxflags", "-Wall -Wextra"]) == 0
    assert seen["flags"] == ["-Wall", "-Wextra"]


def test_module_level_sys_path_bootstrap():
    """模块级 ``if _HERE not in sys.path: insert`` 的 True 分支。"""
    here = rnt._HERE
    path = os.path.join(here, "run_negative_tests.py")
    saved = sys.path[:]
    sys.path[:] = [p for p in sys.path
                   if os.path.abspath(p or ".") != here]
    try:
        with open(path, encoding="utf-8") as fh:
            src = fh.read()
        namespace = {"__name__": "run_negative_tests_bootstrap",
                     "__file__": path}
        exec(compile(src, path, "exec"), namespace)
        assert here in sys.path
    finally:
        sys.path[:] = saved


def test_module_entrypoint_runs_under_dunder_main(monkeypatch, capsys):
    monkeypatch.setattr(sys, "argv", ["run_negative_tests.py", "--help"])
    with pytest.raises(SystemExit) as exc:
        runpy.run_module("run_negative_tests", run_name="__main__")
    assert exc.value.code == 0
    assert "--cxxflags" in capsys.readouterr().out
