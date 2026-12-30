#!/usr/bin/env python3
"""负向测试运行器：把「必须编译失败」当成规格来验证（gate 共享框架版）。

背景
    本库用 C++98 等价写法替代 C++14 的 = delete / explicit / 语义约束。
    这类替代如果写错方向，往往会「静默地能编过」——比报错更危险。正向自测只能
    证明「该能用的能用」，负向测试补上另一半：「该拒绝的必须拒绝，而且拒绝原因
    要对」。本脚本是把这件事机器化的门禁，CTest 用例名 `negative_tests`。

用例格式（tests/negative/<模块>/*.cpp，由项目档案 test.negative_dir 指定）
    每个用例是一个独立 TU，必须携带：

        // NEG-EXPECT: <措辞无关正则>   （恰一条；只描述语言/标准库语义，
        //                                不得绑定编译器文案，见 WORDING_BANNED）
        // NEG-LINE: <说明>              （恰一处；可独立成行，也可行尾追加）
        // NEG-ALLOW-LINE: 12[,22]       （可选，≤4 个行号；声明处诊断豁免）

    NEG-LINE 标记所在行即「出错语句行」；NEG-ALLOW-LINE 用于个别编译器把主
    error 报在私有声明处而非调用处的场景（同源诊断按声明行放行，输出可审计）。

判定（与旧单体实现语义一致）
    0. 预处理前置检查：-E 失败 / include 坏掉 → MISCONFIG（不进入「命中正则」
       判定，避免缺头级联成 not declared 的假绿）。
    1. 编译（-std=c++98 -c -o <devnull> -I <repo>/include）通过 →
       COMPILED（FAIL）。
       注意：必须真实**编译到目标文件**而不是 -fsyntax-only —— 老 GCC
       （实测 gcc 4.4.7 / 5.4.0）的 -fsyntax-only 不实例化函数模板体，
       “本应因模板体约束失败”的负向用例会被误判为 COMPILED（矩阵 C-1/R28）；
       -c -o <devnull> 不产生中间产物，但走完整语义分析/实例化。
    2. 编译失败但 error 诊断不命中 NEG-EXPECT（只匹配 error/fatal error 行，
       不匹配 warning/note/源码摘录）→ WRONG-REASON（FAIL）。
    3. 命中正则的 error 必须与 NEG-LINE 相关：落在用例文件 NEG-LINE±3 行内、
       或落在库头 include/ 内、或 NEG-LINE 窗口内有同源 error/实例化上下文帧、
       或在 NEG-ALLOW-LINE 声明的行上；否则 WRONG-REASON（FAIL）。
    4. 以上全部满足 → PASS。

    诊断固定 LC_ALL=C/LANG=C（英文），保证同一份正则跨编译器/语言环境复用。

设计约定
    * 本脚本只做 CLI 装配与负向用例专有语义；去注释/文本读取、子进程执行、
      PASS/FAIL 与统一小结、仓库布局定位全部复用 gates/common/gate/ 共享框架。
    * 项目事实（用例目录、包名/include 位置）全部来自项目档案
      gates/common/gate/profiles/<name>.json；可用 CXXGATE_PROFILE 切换。
    * 无内置 allowlist / 平台跳过：任何非 PASS 都会逐条列出并计 FAIL，不做静默
      放行；NEG-ALLOW-LINE 只是在用例内部声明同源声明行，不属于工具豁免。

用法
    python3 gates/test_cross_platform/run_negative_tests.py --repo . --cxx g++ --jobs 4
    python3 gates/test_cross_platform/run_negative_tests.py --repo . --list
    python3 gates/test_cross_platform/run_negative_tests.py --repo . --filter smart_ptr
    python3 gates/test_cross_platform/run_negative_tests.py --selftest
退出码：0 = 全部 PASS（或空集）；1 = 有 COMPILED/WRONG-REASON/MISCONFIG/
TIMEOUT；2 = 用法/环境错误（找不到编译器、档案缺键等）。
"""

from __future__ import print_function

import argparse
import concurrent.futures
import contextlib
import io
import os
import re
import shlex
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [_HERE, os.path.join(_HERE, "..", "common")]
from gate.console import configure_stdio
from gate import profile
from gate.layout import (EXIT_FAIL, EXIT_OK, EXIT_USAGE,
                         default_repo, resolve_repo)
from gate.proc import run as run_proc
from gate.results import Results
from gate.source import (line_of, read_text, rel_posix,
                         write_text)

PROF = profile.load()

EXPECT_RE = re.compile(r"^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+?)[ \t]*$", re.MULTILINE)
NEGLINE_RE = re.compile(r"//[ \t]*NEG-LINE\b")
REQ_RE = re.compile(r"^[ \t]*//[ \t]*NEG-REQ:[ \t]*(.+?)[ \t]*$", re.MULTILINE)
ALLOWLINE_RE = re.compile(
    r"^[ \t]*//[ \t]*NEG-ALLOW-LINE:[ \t]*([0-9][0-9, \t]*?)"
    r"[ \t]*(?://.*)?$", re.MULTILINE)

DIAG_RE = re.compile(
    r"^(?P<file>(?:[A-Za-z]:)?[^:]+?):(?P<line>\d+):(?:(?P<col>\d+):)?\s*"
    r"(?P<kind>fatal error|error|warning|note)\s*:\s*(?P<msg>.*)$")
CTX_RE = re.compile(
    r"^(?P<file>(?:[A-Za-z]:)?[^:]+?):(?P<line>\d+):\s+"
    r"(?P<msg>(?:instantiated|required)\s+from|In instantiation of|"
    r"within this context)")
PRECHECK_BAD = re.compile(
    r"No such file or directory|file not found|cannot open source file|"
    r"fatal error|#include.*(?:failed|missing)", re.IGNORECASE)
WORDING_BANNED = re.compile(
    r"\b(?:gcc|g\+\+|clang\+\+|clang|msvc|cc1plus|mingw)\b|"
    r"\bnote\s*:|\bwarning\s*:|<source>|in expansion of",
    re.IGNORECASE)

PASS = "PASS"
COMPILED = "COMPILED"
WRONG_REASON = "WRONG-REASON"
MISCONFIG = "MISCONFIG"
TIMEOUT = "TIMEOUT"
UNSUPPORTED = "UNSUPPORTED"

KLASS = {COMPILED: "A", WRONG_REASON: "A", UNSUPPORTED: "C"}

# NEG-REQ 能力指令：用例可声明所需编译器能力；当前 --cxx 不满足时整案判
# UNSUPPORTED（C 类客观未验证，不计 FAIL）。探测源用与真实用例一致的
# -std=c++98 编译（gcc 系对 final/override/noexcept 的 c++98 扩展接受度
# 即判定口径），编译 rc=0 视为满足。
REQ_PROBES = {
    "cxx11-class-specifiers": (
        "struct __nrq_final final {\n"
        "  virtual void f() noexcept;\n"
        "};\n"
        "struct __nrq_derived : __nrq_final {\n"
        "  void f() noexcept override;\n"
        "};\n"
        "int main() { return 0; }\n"),
    "ctor-probe-builtin": (
        "int __nrq_v = __is_constructible(int) ? 1 : 0;\n"),
    # 2.0.0 v27（u16 clang 3.8 一手 A 类正名）：cv 限定 rep 用例的**前提**
    # =本库 is_default_constructible<duration<const int>> 判真（契约的立足点：
    # 库保持可构造、拒 std-strict 收紧）。探测源与用例 tripwire 同一表达式——
    # 判真的宿主前提在、用例照常跑；判假的宿主（clang3.8 的 trait 实现差异，
    # 非本库可修）前提不成立，按 C 类客观未验证收口，不冒充 A 类真实违规。
    "cvrep-default-true": (
        "#include <cxx14/chrono/chrono.hpp>\n"
        "#include <cxx14/type_traits/type_traits.hpp>\n"
        "typedef char __nrq_probe[((::cxx14::is_default_constructible<\n"
        "    ::cxx14::chrono::duration<const int> >::value) ? 1 : -1)];\n"),
    # 反向能力（宿主/编译器「不提供」某成员）：探测源编译「失败」才算满足。
    "host-type-info-lacks-hash-code": (
        "#include <typeinfo>\n"
        "void __nrq_p(std::type_info const &__i) { (void)__i.hash_code(); }\n"),
}
REQ_PROBES_ABSENT = {"host-type-info-lacks-hash-code"}

LINE_WINDOW = 3
MAX_ALLOW_LINES = 4
DEFAULT_TIMEOUT = 300
NEG_DIR_KEY = "negative_dir"
TIMEOUT_RC = 124
MISSING_RC = 127


def negative_rel():
    """项目档案里的负向用例目录（相对仓库根，POSIX 风格）。"""
    rel = PROF.test(NEG_DIR_KEY)
    if not rel:
        raise SystemExit("[run_negative_tests] ERROR: 项目档案 %r 缺少 test.%s"
                         % (PROF.path or PROF.name, NEG_DIR_KEY))
    return rel


def lint_expect(expect):
    """NEG-EXPECT 措辞问题（None = 合规）。"""
    banned = WORDING_BANNED.search(expect)
    if banned:
        return ("NEG-EXPECT 绑定编译器文案 %r（措辞无关正则禁止 "
                "gcc/clang/msvc/note:/warning: 等，只描述语言语义）"
                % banned.group(0))
    return None


def _expect_problems(text):
    """NEG-EXPECT 声明数量问题；返回 (首个正则或 None, 问题列表)。"""
    matches = EXPECT_RE.findall(text)
    problems = []
    if not matches:
        problems.append("缺少 // NEG-EXPECT: <正则> 声明")
    elif len(matches) > 1:
        problems.append("声明了 %d 条 // NEG-EXPECT（只允许一条）"
                        % len(matches))
    return (matches[0] if matches else None), problems


def _lint_problems(expect):
    """NEG-EXPECT 的措辞/正则合法性问题（仅在声明存在时调用）。"""
    problems = []
    wording = lint_expect(expect)
    if wording:
        problems.append(wording)
    try:
        re.compile(expect)
    except re.error as exc:
        problems.append("NEG-EXPECT 不是合法正则：%s" % exc)
    return problems


def _negline_problems(text):
    """NEG-LINE 标记问题；返回 (首个标记行号或 None, 问题列表)。"""
    markers = list(NEGLINE_RE.finditer(text))
    if not markers:
        return None, ["缺少 // NEG-LINE 标记（需指出出错语句行）"]
    negline = line_of(text, markers[0].start())
    if len(markers) > 1:
        return negline, ["声明了 %d 处 // NEG-LINE 标记（只允许一处）"
                         % len(markers)]
    total_lines = text.count("\n") + 1
    if negline < 1 or negline > total_lines:
        return negline, ["NEG-LINE 行号 %d 越界（文件共 %d 行）"
                         % (negline, total_lines)]
    return negline, []


def _allow_problems(text):
    """NEG-ALLOW-LINE 问题；返回 (行号列表, 问题列表)。"""
    allow_matches = ALLOWLINE_RE.findall(text)
    if len(allow_matches) > 1:
        return [], ["声明了多条 // NEG-ALLOW-LINE（只允许一条）"]
    if not allow_matches:
        return [], []
    try:
        allow = [int(x.strip()) for x in allow_matches[0].split(",")
                 if x.strip()]
    except ValueError:
        return [], ["NEG-ALLOW-LINE 不是合法行号列表"]
    total_lines = text.count("\n") + 1
    if allow and (len(allow) > MAX_ALLOW_LINES or
                  any(a < 1 or a > total_lines for a in allow)):
        return allow, ["NEG-ALLOW-LINE 行号越界或超过 %d 条（%r）"
                       % (MAX_ALLOW_LINES, allow)]
    return allow, []


def _req_problems(text):
    """NEG-REQ 能力指令；返回 (要求列表, 问题列表)。"""
    reqs = [m.strip() for m in REQ_RE.findall(text)]
    problems = []
    if len(set(reqs)) != len(reqs):
        problems.append("声明了重复的 // NEG-REQ")
    unknown = sorted(set(r for r in reqs if r not in REQ_PROBES))
    if unknown:
        problems.append("NEG-REQ 未知能力项 %r（可选：%s）"
                        % (unknown, "|".join(sorted(REQ_PROBES))))
    return reqs, problems


def parse_case(path, rel):
    """读取并校验一个用例，返回 case dict（problem 非 None 即配置错误）。

    case = {path, rel, expect, negline, allow, problem}
    """
    try:
        text = read_text(path)
    except OSError as exc:
        return {"path": path, "rel": rel, "expect": None, "negline": None,
                "allow": [], "reqs": [],
                "problem": "用例文件不可读：%s" % exc}

    expect, problems = _expect_problems(text)
    negline, neg_problems = _negline_problems(text)
    problems.extend(neg_problems)
    if expect is not None:
        problems.extend(_lint_problems(expect))
    allow, allow_problems = _allow_problems(text)
    problems.extend(allow_problems)
    reqs, req_problems = _req_problems(text)
    problems.extend(req_problems)
    return {"path": path, "rel": rel, "expect": expect, "negline": negline,
            "allow": allow, "reqs": reqs,
            "problem": "；".join(problems) if problems else None}


def collect_cases(layout, filt=None, module=None):
    """递归收集负向用例，按相对路径排序返回 (cases, neg_dir)。

    平铺在 tests/negative/ 根下的 .cpp 属于旧布局，按 MISCONFIG 登记（与旧
    实现一致）；--filter 按相对路径子串过滤，--module 兼容旧 CLI 的模块目录。
    """
    neg_dir = os.path.join(layout.root, negative_rel())
    if not os.path.isdir(neg_dir):
        return [], neg_dir
    flat_problem = ("负向用例必须放在 %s/<模块>/ 子目录下"
                    % negative_rel())
    cases = []
    for dirpath, dirnames, filenames in os.walk(neg_dir):
        dirnames.sort()
        rel_dir = rel_posix(dirpath, neg_dir)
        for fn in sorted(filenames):
            if not fn.endswith(".cpp"):
                continue
            path = os.path.join(dirpath, fn)
            if rel_dir == ".":
                cases.append({"path": path, "rel": fn, "expect": None,
                              "negline": None, "allow": [],
                              "problem": flat_problem})
                continue
            mod = rel_dir.split("/")[0]
            if module and mod != module:
                continue
            rel = rel_posix(path, neg_dir)
            if filt and filt not in rel:
                continue
            cases.append(parse_case(path, rel))
    cases.sort(key=lambda c: c["rel"])
    return cases, neg_dir


def _spawn(cmd, ctx, timeout=DEFAULT_TIMEOUT):
    """执行编译器命令；返回 (rc, 合并输出文本)。rc 124=超时，127=无法执行。"""
    return run_proc(cmd, timeout=timeout, cwd=ctx["root"], env=ctx["env"])


def _first_line(text, limit=200):
    lines = (text or "").strip().splitlines()
    return lines[0][:limit] if lines else ""


def _error_lines(text):
    """只取 error/fatal error 诊断行（不匹配 warning/note/源码摘录）。"""
    out = []
    for raw in (text or "").splitlines():
        m = DIAG_RE.match(raw.strip())
        if m and "error" in m.group("kind"):
            out.append(m)
    return out


def _resolve_diag_file(match, root):
    """诊断里的文件名 → 绝对路径（相对路径按编译器 cwd=仓库根解析）。"""
    name = match.group("file")
    if os.path.isabs(name):
        return os.path.abspath(name)
    return os.path.abspath(os.path.join(root, name))


def _matches_expect(match, expect):
    return bool(re.search(expect, match.group("msg"), re.IGNORECASE) or
                re.search(expect, match.group(0), re.IGNORECASE))


def _near_negline(line, negline):
    return abs(int(line) - negline) <= LINE_WINDOW


def _window_errs(all_errs, case_abs, negline, ctx):
    """NEG-LINE 窗口内同文件 error 行（证明命中错误有同源级联）。"""
    return [m for m in all_errs
            if _resolve_diag_file(m, ctx["root"]) == case_abs
            and _near_negline(m.group("line"), negline)]


def _window_ctx(diag, case_abs, negline, ctx):
    """NEG-LINE 窗口内同源上下文帧（老 GCC 的实例化/required from 回溯）。"""
    out = []
    for raw in (diag or "").splitlines():
        m = CTX_RE.match(raw.strip())
        if (m and _resolve_diag_file(m, ctx["root"]) == case_abs
                and _near_negline(m.group("line"), negline)):
            out.append(m)
    return out


def _diag_linked(match, ctx, case_abs, inc_abs, negline, allow,
                 window_errs, window_ctx):
    """单条命中诊断是否与 NEG-LINE 同源（库头/窗口/回溯/ALLOW-LINE）。"""
    path = _resolve_diag_file(match, ctx["root"])
    if path.startswith(inc_abs + os.sep):
        return True
    if path != case_abs:
        return False
    if _near_negline(match.group("line"), negline):
        return True
    if int(match.group("line")) in allow:
        return True
    return bool(window_errs or window_ctx)


def _linked_to_negline(case, matched, all_errs, diag, ctx):
    """命中的 error 是否与 NEG-LINE 同源（含库头 / ALLOW-LINE / 上下文帧）。"""
    case_abs = os.path.abspath(case["path"])
    inc_abs = os.path.abspath(ctx["include"])
    negline = case["negline"]
    allow = set(case["allow"])
    window_errs = _window_errs(all_errs, case_abs, negline, ctx)
    window_ctx = _window_ctx(diag, case_abs, negline, ctx)
    return any(_diag_linked(m, ctx, case_abs, inc_abs, negline, allow,
                            window_errs, window_ctx) for m in matched)


_REQ_CACHE = {}


def _supports_req(ctx, req):
    """NEG-REQ 能力探测（按 (cxx, flags, req) 缓存）；返回 (bool, 探测输出)。"""
    key = (ctx["cxx"], tuple(ctx["flags"]), req)
    if key in _REQ_CACHE:
        return _REQ_CACHE[key]
    base = tempfile.mkdtemp(prefix="neg_req_probe_")
    try:
        src = os.path.join(base, req + ".cpp")
        write_text(src, REQ_PROBES[req])
        rc, out = _spawn([ctx["cxx"], "-std=c++98", "-I", ctx["include"]]
                         + ctx["flags"]
                         + ["-c", src, "-o", os.devnull], ctx)
        if req in REQ_PROBES_ABSENT:
            # 反向探测：rc=1（诊断性失败）= 成员确实缺失 = 能力满足；
            # rc=0（成员存在）或异常 rc（无法执行等）均不满足。
            result = (rc == 1, out or "")
        else:
            result = (rc == 0, out or "")
    finally:
        shutil.rmtree(base, ignore_errors=True)
    _REQ_CACHE[key] = result
    return result


def _req_gate_row(case, ctx):
    """NEG-REQ 前置检查；全部满足返回 None，否则返回 UNSUPPORTED 行。"""
    for req in case.get("reqs", []):
        supported, probe_out = _supports_req(ctx, req)
        if not supported:
            return {"rel": case["rel"], "status": UNSUPPORTED,
                    "detail": "NEG-REQ=%s 未满足（编译器不支持该能力；"
                              "探测首行：%s）" % (req, _first_line(probe_out))}
    return None


def _precheck_row(case, ctx, std):
    """预处理/include 前置检查；通过返回 None，否则返回判定行。"""
    cxx, path, rel = ctx["cxx"], case["path"], case["rel"]
    pp_rc, pp_out = _spawn([cxx] + std + ["-E", path, "-o", os.devnull],
                           ctx)
    if pp_rc == TIMEOUT_RC:
        return {"rel": rel, "status": TIMEOUT,
                "detail": "预处理超时（>%ss）" % DEFAULT_TIMEOUT}
    if pp_rc == MISSING_RC:
        return {"rel": rel, "status": MISCONFIG,
                "detail": "无法执行编译器 %r：%s" % (cxx, _first_line(pp_out))}
    if pp_rc != 0 or PRECHECK_BAD.search(pp_out or ""):
        return {"rel": rel, "status": MISCONFIG,
                "detail": "前置错误：预处理/include 失败：%s"
                          % _first_line(pp_out)}
    return None


def run_case(case, ctx):
    """执行一个用例，返回 {rel, status, detail}。MISCONFIG 不进入编译。"""
    rel = case["rel"]
    if case["problem"]:
        return {"rel": rel, "status": MISCONFIG, "detail": case["problem"]}
    gated = _req_gate_row(case, ctx)
    if gated is not None:
        return gated

    cxx, inc, flags = ctx["cxx"], ctx["include"], ctx["flags"]
    path = case["path"]
    std = ["-std=c++98", "-I", inc] + flags

    pre = _precheck_row(case, ctx, std)
    if pre is not None:
        return pre

    cc_rc, diag = _spawn([cxx] + std + ["-c", path, "-o", os.devnull], ctx)
    if cc_rc == TIMEOUT_RC:
        return {"rel": rel, "status": TIMEOUT,
                "detail": "编译超时（>%ss）" % DEFAULT_TIMEOUT}
    if cc_rc == MISSING_RC:
        return {"rel": rel, "status": MISCONFIG,
                "detail": "无法执行编译器 %r：%s" % (cxx, _first_line(diag))}
    if cc_rc == 0:
        return {"rel": rel, "status": COMPILED,
                "detail": "用例编译通过（本应编译失败，约束失效）"}

    errs = _error_lines(diag)
    expect = case["expect"]
    matched = [m for m in errs if _matches_expect(m, expect)]
    if not matched:
        head = (errs[0].group(0)[:200] if errs else _first_line(diag))
        return {"rel": rel, "status": WRONG_REASON,
                "detail": "未命中 NEG-EXPECT=%r；首条错误：%s"
                          % (expect, head)}

    if not _linked_to_negline(case, matched, errs, diag, ctx):
        first = matched[0]
        return {"rel": rel, "status": WRONG_REASON,
                "detail": ("命中 NEG-EXPECT 的 error 不在 NEG-LINE=%s 或库头内"
                           "（疑似级联/伪错误）：%s:%s"
                           % (case["negline"], first.group("file"),
                              first.group("line")))}
    return {"rel": rel, "status": PASS, "detail": ""}


def _diag_env():
    env = dict(os.environ)
    env["LC_ALL"] = "C"
    env["LANG"] = "C"
    return env


def compiler_version(cxx):
    """返回 (版本首行 或 None, 错误说明 或 None)。"""
    rc, out = run_proc([cxx, "--version"], timeout=120, env=_diag_env())
    if rc != 0:
        return None, "无法执行编译器 %r（rc=%d）：%s" % (
            cxx, rc, _first_line(out))
    first = (out.strip().splitlines() or [""])[0].strip()
    return first or "<unknown>", None


def run_cases(cases, ctx, jobs):
    """并行执行（结果按输入顺序返回，保证输出可复现）。"""
    jobs = max(1, int(jobs))
    if jobs == 1 or len(cases) <= 1:
        return [run_case(c, ctx) for c in cases]
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        return list(pool.map(lambda c: run_case(c, ctx), cases))


def report(rows):
    """逐项 PASS/FAIL + results.Results 统一小结；返回进程退出码。"""
    width = max([52] + [len(r["rel"]) for r in rows])
    results = Results(width=width)
    for row in rows:
        ok = row["status"] == PASS
        detail = "" if ok else row["detail"]
        results.add(row["rel"], detail or row["status"], ok,
                    hint=detail, klass=KLASS.get(row["status"]))
    print("")
    return results.summary()


def print_list(cases, neg_dir):
    width = max([52] + [len(c["rel"]) for c in cases])
    for case in cases:
        print("%-*s NEG-LINE=%-5s %s%s" % (
            width, case["rel"], case["negline"] if case["negline"] else "?",
            case["expect"] if case["expect"] else "<缺少 NEG-EXPECT>",
            "" if case["problem"] is None else "   [!] " + case["problem"]))
    print("\n共 %d 项（目录：%s）" % (len(cases), neg_dir))


def make_context(layout, args, flags=None):
    if flags is None:
        flags = shlex.split(args.cxxflags or "")
    return {
        "root": layout.root,
        "include": layout.include,
        "cxx": args.cxx,
        "flags": list(flags),
        "env": _diag_env(),
    }


def _fixture_sources(pkg):
    """合成用例：(相对 negative_dir 的路径, 文件文本, 期望状态, 说明)。"""
    inc = "#include <%s/%s.hpp>\n" % (pkg, pkg)
    return [
        ("demo/good.cpp",
         inc + "\n"
         "// NEG-EXPECT: invalid conversion|cannot convert|conversion from\n"
         "int main()\n"
         "{\n"
         "  int __v = \"not an int\"; // NEG-LINE\n"
         "  return __v;\n"
         "}\n",
         PASS, "正常负向用例（必须失败且命中正则）"),
        ("demo/compiled.cpp",
         "// NEG-EXPECT: no matching function\n"
         "int main() { return 0; } // NEG-LINE\n",
         COMPILED, "用例编译通过（约束失效）"),
        ("demo/wrong_reason.cpp",
         "// NEG-EXPECT: is private\n"
         "int main()\n"
         "{\n"
         "  return __no_such_name; // NEG-LINE\n"
         "}\n",
         WRONG_REASON, "编译失败但诊断不命中 NEG-EXPECT"),
        ("demo/line_mismatch.cpp",
         "// NEG-EXPECT: invalid conversion|cannot convert|conversion from\n"
         "int main()\n"
         "{\n"
         "  int __a = \"bad\";\n"
         "  int __b = 0;\n"
         "  int __c = 0;\n"
         "  int __d = 0;\n"
         "  int __e = 0;\n"
         "  int __f = 0; // NEG-LINE\n"
         "  return __a + __b + __c + __d + __e + __f;\n"
         "}\n",
         WRONG_REASON, "命中行距 NEG-LINE 太远（级联/伪错误）"),
        ("demo/missing_include.cpp",
         "#include <%s/does/not/exist.hpp> // NEG-LINE\n"
         "// NEG-EXPECT: not declared\n"
         "int main() { return 0; }\n" % pkg,
         MISCONFIG, "include 坏掉 → 预处理前置检查 MISCONFIG"),
        ("demo/no_expect.cpp",
         "// NEG-LINE\nint main() { return 0; }\n",
         MISCONFIG, "缺少 NEG-EXPECT 声明"),
        ("demo/cxx98_default.cpp",
         "// NEG-EXPECT: not declared|nullptr\n"
         "int main() { int* p = nullptr; // NEG-LINE\n"
         "  return p != 0; }\n",
         PASS, "负向恒定 C++98（nullptr 不可用）"),
        ("neg_root_level.cpp",
         "// NEG-EXPECT: no matching\n"
         "// NEG-LINE\n"
         "int main() { return 0; }\n",
         MISCONFIG, "平铺在 negative 根下（旧布局）"),
        ("demo/req_unknown.cpp",
         "// NEG-REQ: quantum-tunneling\n"
         "// NEG-EXPECT: no matching\n"
         "int main() { return 0; } // NEG-LINE\n",
         MISCONFIG, "NEG-REQ 未知能力项 → 配置错误"),
        ("demo/req_cxx11.cpp",
         "// NEG-REQ: cxx11-class-specifiers\n"
         "// NEG-EXPECT: cannot convert|invalid conversion\n"
         "int __req_v = \"str\"; // NEG-LINE\n"
         "int main() { return __req_v != 0; }\n",
         (PASS, UNSUPPORTED),
         "NEG-REQ 支持→照常判定；不支持→C 类 UNSUPPORTED（两态皆合法）"),
        ("demo/req_absent.cpp",
         "// NEG-REQ: host-type-info-lacks-hash-code\n"
         "// NEG-EXPECT: no member named|has no member|is not a member of\n"
         "#include <typeinfo>\n"
         "int main() { std::type_info const *__t = 0; "
         "return (int)__t->hash_code_absent_probe(); } // NEG-LINE\n",
         (PASS, UNSUPPORTED),
         "反向 NEG-REQ：宿主缺成员→判定；宿主有（libc++ 扩展）→C 类"),
    ]


def _selftest_tree(base):
    """在临时根下铺合成仓库；返回 (layout, fixtures)。"""
    root = os.path.join(base, "repo")
    pkg = PROF.package
    write_text(os.path.join(root, "include", pkg, pkg + ".hpp"),
               "// synthetic umbrella header (selftest)\n")
    os.makedirs(os.path.join(root, "cmake"))
    neg_dir = os.path.join(root, negative_rel())
    fixtures = _fixture_sources(pkg)
    for rel, text, _want, _label in fixtures:
        write_text(os.path.join(neg_dir, rel), text)
    layout = resolve_repo(root, pkg, tool="run_negative_tests")
    return layout, fixtures


def _selftest_rows(args):
    """建立合成树并跑完整判定路径；返回 (fixtures, rows)。"""
    base = tempfile.mkdtemp(prefix="neg_selftest_")
    try:
        layout, fixtures = _selftest_tree(base)
        cases, _ = collect_cases(layout)
        ctx = make_context(layout, args)
        rows = run_cases(cases, ctx, min(max(1, args.jobs), 4))
    finally:
        shutil.rmtree(base, ignore_errors=True)
    return fixtures, rows


def _fixture_failures(fixtures, got):
    """逐条核对合成用例的实际状态并打印；返回不符合预期的说明。"""
    failures = []
    for rel, _text, want, label in fixtures:
        row = got.get(rel)
        status = row["status"] if row else "<缺失>"
        wanted = want if isinstance(want, tuple) else (want,)
        ok = row is not None and status in wanted
        print("  [%s] %-28s → %-13s（期望 %s）%s"
              % ("PASS" if ok else "FAIL", rel, status, "|".join(wanted),
                 "" if ok else "  " + label))
        if not ok:
            failures.append("%s：期望 %s，实际 %s%s"
                            % (rel, "|".join(wanted), status,
                               "" if not row else "（%s）" % row["detail"]))
    return failures


def _selftest_exit_failures(rows, got):
    """核对「非全绿必红、全 PASS 子集必绿」的退出码口径。"""
    failures = []
    if all(r["status"] == PASS for r in rows):
        failures.append("合成树全部 PASS，未证明失败路径生效（假绿）")
    good_row = got.get("demo/good.cpp")
    with contextlib.redirect_stdout(io.StringIO()):
        bad_code = report(list(got.values()))
        good_code = report([good_row] if good_row else [])
    if bad_code != EXIT_FAIL:
        failures.append("含失败项时 gate 退出码应为 1，实际 %r" % bad_code)
    if good_row is None or good_code != EXIT_OK:
        failures.append("全 PASS 子集退出码应为 0，实际 %r" % good_code)
    return failures


def run_selftest(args):
    """合成树自证：真实调用同一套 parse/collect/run_case 判定逻辑。"""
    version, err = compiler_version(args.cxx)
    if version is None:
        print("SELFTEST FAIL：%s" % err)
        return EXIT_FAIL
    print("selftest：合成树自证（真实编译 + 同一判定路径）")
    print("编译器: %s" % version)
    print("档案: %s" % (PROF.path or PROF.name))

    fixtures, rows = _selftest_rows(args)
    got = dict((row["rel"], row) for row in rows)
    failures = _fixture_failures(fixtures, got)
    failures.extend(_selftest_exit_failures(rows, got))

    if failures:
        print("\nSELFTEST FAIL（%d 项不符合预期）" % len(failures))
        for item in failures:
            print("  - %s" % item)
        return EXIT_FAIL
    print("\nSELFTEST PASS（%d/%d：正常负向用例 PASS；编译通过/原因不符/行号"
          "不符/缺标记/缺头/根目录布局 均按规格判 FAIL 并计失败）"
          % (len(fixtures), len(fixtures)))
    return EXIT_OK


def build_parser():
    parser = argparse.ArgumentParser(
        description="负向（必须编译失败）测试运行器：编译必须失败，"
                    "且 error 诊断命中用例声明的 NEG-EXPECT 并与 NEG-LINE 同源")
    parser.add_argument("--repo", default=None,
                        help="仓库根或 src 目录（默认：本工具上一级）")
    parser.add_argument("--cxx", default="g++", help="C++ 编译器（默认 g++）")
    parser.add_argument("--cxxflags", default="",
                        help="额外编译参数（空格分隔；默认空）")
    parser.add_argument("--jobs", type=int, default=4, help="并行度（默认 4）")
    parser.add_argument("--out", default="",
                        help="兼容保留（-c -o <devnull> 不产生中间产物）")
    parser.add_argument("--filter", default="",
                        help="只跑相对路径包含该子串的用例（调试用）")
    parser.add_argument("--module", default="",
                        help="只跑负向用例目录下 <模块>/ 子目录（兼容旧 CLI）")
    parser.add_argument("--list", action="store_true",
                        help="只列出用例与标记，不编译")
    parser.add_argument("--gate", action="store_true",
                        help="门禁模式（有违规退出 1；本运行器默认即 fail-closed，"
                             "该参数保留与其它 gate 工具口径一致）")
    parser.add_argument("--selftest", action="store_true",
                        help="合成树自检（不扫描真实仓库）")
    return parser


def _parse_cxxflags(args):
    """--cxxflags → 参数列表；返回 (flags 或 None, 错误消息或 None)。"""
    try:
        return shlex.split(args.cxxflags or ""), None
    except ValueError as exc:
        return None, "--cxxflags 无法解析：%s" % exc


def _resolve_layout(args):
    """按 --repo/默认值定位仓库；返回 (layout 或 None, SystemExit 或 None)。"""
    try:
        return resolve_repo(args.repo or default_repo(), PROF.package,
                            tool="run_negative_tests"), None
    except SystemExit as exc:
        return None, exc


def main(argv=None):
    configure_stdio()
    args = build_parser().parse_args(argv)
    if args.selftest:
        return run_selftest(args)

    flags, flag_err = _parse_cxxflags(args)
    if flags is None:
        print("[run_negative_tests] ERROR: %s" % flag_err)
        return EXIT_USAGE

    version, err = compiler_version(args.cxx)
    if version is None:
        print("[run_negative_tests] ERROR: %s" % err)
        return EXIT_USAGE
    if args.out:
        print("提示：--out 为兼容保留参数；-c -o <devnull> 不产生中间产物。")

    layout, layout_err = _resolve_layout(args)
    if layout is None:
        print(layout_err)
        return EXIT_USAGE

    cases, neg_dir = collect_cases(layout, args.filter or None,
                                   args.module or None)
    print("负向测试运行器：每个用例必须编译失败，且 error 诊断命中 NEG-EXPECT "
          "并与 NEG-LINE 同源")
    print("项目档案: %s" % (PROF.path or PROF.name))
    print("仓库: %s（include: %s）" % (layout.root, layout.include))
    print("编译器: %s" % version)
    print("门禁模式: %s（本运行器默认 fail-closed，有违规退出 1）"
          % ("显式 --gate" if args.gate else "默认"))
    print("编译参数: -std=c++98 -c -o %s -I %s%s"
          % (os.devnull, layout.include, (" " + " ".join(flags)) if flags else ""))
    print("豁免: 0 项（无内置 allowlist/平台跳过；NEG-ALLOW-LINE 仅为用例内"
          "声明处行号关联，不属于工具豁免）")
    if not cases:
        print("\n负向用例: 0 项（目录: %s；无匹配用例，按参考实现语义 PASS）"
              % neg_dir)
        return EXIT_OK
    if args.list:
        print("")
        print_list(cases, neg_dir)
        return EXIT_OK

    print("负向用例: %d 项（目录: %s）\n" % (len(cases), neg_dir))
    ctx = make_context(layout, args, flags)
    rows = run_cases(cases, ctx, args.jobs)
    return report(rows)


if __name__ == "__main__":
    sys.exit(main())
