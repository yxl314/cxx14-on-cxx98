#!/usr/bin/env python3
"""负向测试运行器（加固版）：把「必须编译失败」当成规格来验证。

相对原版的加固点（防假绿）：
  * 每条用例必须声明 // NEG-LINE（出错语句行）；诊断命中必须落在 NEG-LINE 或
    库头 include/ 内，杜绝“别处的级联错误刚好命中正则”；
  * 只拿 error/fatal error 行去匹配 NEG-EXPECT（不再匹配 warning/note/源码摘录行），
    杜绝 #warning/#pragma message 之类文本造成的假绿；
  * 编译前先预处理（-E）一次：include 路径坏掉 / 宏错误直接判 MISCONFIG，
    不进入“能否命中正则”的判定（GCC 4.4 会把缺头级联成 not declared 假绿）；
  * 非法正则、多条 NEG-EXPECT、NEG-LINE 缺失/重复 → MISCONFIG（不再 traceback）。

原版帮助文本见 docs/cxx14兼容说明.md。

背景
    GCC 6.4 源码里有大量 = delete、explicit、语义约束（见 docs/cxx14兼容说明.md）。
    C++98 的替代写法（private 声明 / 显式构造 / 类型表精确匹配 / 静态断言）
    如果写错方向，往往会「静默地能编过」——那比报错更危险。正向自测只能证明
    "该能用的能用"，负向测试补上另一半："该拒绝的必须拒绝，而且拒绝原因要对"。

用例格式（Phase 0 起：src/tests/negative/<模块>/<任意名>.cpp）
    目录布局（task-45 测试重写）：
        src/tests/negative/<模块>/*.cpp    每模块一组负向用例
        src/tests/negative/<模块>/*.txt    期望文件/说明（不参与编译）
    旧版平铺的 src/tests/negative/neg_*.cpp 已随旧测试删除。
    负向用例的 NEG-EXPECT 必须是**措辞无关的正则**（只描述语言/标准库语义，
    不得绑定编译器文案；禁止出现 gcc/clang/msvc/cc1plus/note:/warning: 等
    token，见 WORDING_BANNED）；test_purity.py 会做同一份检查。
    每个用例是一个独立的 TU，必须编译失败，并在文件里用一行注释声明期望的
    诊断正则：

        // NEG-EXPECT: is private|deleted

    * 用例编译通过     -> FAIL（本应失败，约束失效）
    * 编译失败但正则不中 -> FAIL（失败原因不对，可能是测试自身坏了）
    * 编译失败且正则命中 -> PASS

    编译时强制 LC_ALL=C，保证 GCC 4.4（中文环境）与新版 GCC/Clang 的诊断都
    是英文，同一份正则可跨编译器复用。

用法
    python3 src/tools/run_negative_tests.py [--repo src] [--cxx g++]
        [--cxxflags "-Wall -Wextra"] [--jobs 4] [--list]

退出码：0 = 全部 PASS；1 = 有 COMPILED / WRONG-REASON / MISCONFIG。
"""

from __future__ import print_function

import argparse
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.normpath(os.path.join(HERE, ".."))

# 用例里声明的「期望诊断」行。一条用例只允许声明一条（加固版：多条报 MISCONFIG）。
# 例外：某些编译器（如 g++ 5.4 访问控制）把主 error 报在**私有声明处**而非
# NEG-LINE 语句行，允许用例追加一行 // NEG-ALLOW-LINE: 12[,22]（≤4 行）声明
# 这些「声明处」行号也视为与 NEG-LINE 相关的同源诊断，避免按编译器行号脆断。
EXPECT_RE = re.compile(r"^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+?)[ \t]*$", re.MULTILINE)
# 出错语句行标记；加固版要求每条用例恰有一条。
NEGLINE_RE = re.compile(r"//[ \t]*NEG-LINE\b")
ALLOWLINE_RE = re.compile(
    r"^[ \t]*//[ \t]*NEG-ALLOW-LINE:[ \t]*([0-9][0-9, \t]*?)[ \t]*$",
    re.MULTILINE)
# 英文诊断行：GCC / Clang 都是 "file:line[:col]: error: msg"；
# 另外识别 "fatal error:"（缺头等前置错误通常不是 fatal，但也可能）。
DIAG_RE = re.compile(
    r"^(?P<file>(?:[A-Za-z]:)?[^:]+?):(?P<line>\d+):(?:(?P<col>\d+):)?\s*"
    r"(?P<kind>fatal error|error|warning|note)\s*:\s*(?P<msg>.*)$")
# 预处理阶段失败的特征（防伪前置错误）。
# ---------------------------------------------------------------------------
# py3.5 兼容：subprocess.run 的 encoding/errors/text/universal_newlines kwarg 是
# Python 3.6+ 才有的；ubuntu16 的 python3 是 3.5（Python 3.5.2）→ 直接
# `TypeError: __init__() got an unexpected keyword argument 'encoding'`，负向
# 门禁崩溃。这里统一用 bytes 收集 + 手动 UTF-8 decode（replace），行为与
# text=True, encoding="utf-8", errors="replace" 等价，3.5/3.6+ 都能跑。
# ---------------------------------------------------------------------------
def _decode_bytes(data):
    if isinstance(data, bytes):
        return data.decode("utf-8", "replace")
    return data


class _CompatCompleted(object):
    def __init__(self, proc):
        self.returncode = proc.returncode
        self.stdout = _decode_bytes(proc.stdout)
        self.stderr = _decode_bytes(proc.stderr)


def _run_compat(cmd, **kwargs):
    for _kw in ("encoding", "errors", "universal_newlines", "text"):
        kwargs.pop(_kw, None)
    return _CompatCompleted(subprocess.run(cmd, **kwargs))


# 诊断上下文帧（GCC/Clang 的实例化回溯行，不带 error:/note: 前缀）：
#   test.cpp:18:   instantiated from here
#   test.cpp:18:   required from here
# 用于把"命中 error 报在声明处、NEG-LINE 处只有实例化上下文"的老编译器诊断
# 与 NEG-LINE 关联起来（GCC 4.4 访问控制错误即此形态）。
CTX_RE = re.compile(
    r"^(?P<file>(?:[A-Za-z]:)?[^:]+?):(?P<line>\d+):\s+"
    r"(?P<msg>(?:instantiated|required)\s+from|In instantiation of|"
    r"within this context)")
# 预处理阶段失败的特征（防伪前置错误）。
PRECHECK_BAD = re.compile(
    r"No such file or directory|file not found|cannot open source file|"
    r"fatal error|#include.*(?:failed|missing)", re.IGNORECASE)

# 措辞无关守卫：NEG-EXPECT 不得绑定编译器/驱动文案（今天的教训：GCC 换个
# 措辞就让 216 条里 1 条假红）。允许描述语言语义的词（private/deleted/
# no matching function/ambiguous 等），禁止编译器标识与诊断排版 token。
WORDING_BANNED = re.compile(
    r"\b(?:gcc|g\+\+|clang\+\+|clang|msvc|cc1plus|mingw)\b|"
    r"\bnote\s*:|\bwarning\s*:|<source>|in expansion of",
    re.IGNORECASE)


def lint_expect(expect):
    """返回 NEG-EXPECT 措辞问题（None=合规）。"""
    if expect is None:
        return None
    banned = WORDING_BANNED.search(expect)
    if banned:
        return ("NEG-EXPECT 绑定编译器文案 %r（措辞无关正则禁止 gcc/clang/msvc/"
                "note:/warning: 等；只描述语言语义）" % banned.group(0))
    return None


def collect(repo, module_filter=None):
    """返回 [(路径, 期望正则, NEG-LINE 行号, 配置问题或 None)]，按相对路径排序。

    Phase 0 布局：recursive 扫描 tests/negative/<模块>/**.cpp（排除 .txt）。
    """
    neg_dir = os.path.join(repo, "tests", "negative")
    if not os.path.isdir(neg_dir):
        return []
    cases = []
    for dirpath, dirnames, filenames in os.walk(neg_dir):
        dirnames.sort()
        rel_dir = os.path.relpath(dirpath, neg_dir).replace(os.sep, "/")
        if rel_dir == ".":
            # 根下直接放文件属于旧平铺布局，Phase 0 要求按模块目录归档
            for fn in sorted(filenames):
                if fn.endswith(".cpp"):
                    cases.append((os.path.join(dirpath, fn), None, None,
                                  "负向用例必须放在 tests/negative/<模块>/ 子目录下"))
            continue
        mod = rel_dir.split("/")[0]
        if module_filter and mod != module_filter:
            continue
        for fn in sorted(filenames):
            if not fn.endswith(".cpp"):
                continue
            path = os.path.join(dirpath, fn)
            with open(path, "r", encoding="utf-8", errors="replace") as f:
                text = f.read()
            matches = EXPECT_RE.findall(text)
            expect = matches[0] if matches else None
            markers = NEGLINE_RE.findall(text)
            marker = NEGLINE_RE.search(text)
            negline = text[:marker.start()].count("\n") + 1 if marker else None
            problem = None
            allow = []
            if not matches:
                problem = "缺少 // NEG-EXPECT: <正则> 声明"
            elif len(matches) > 1:
                problem = "声明了多条 // NEG-EXPECT（%d 条，只允许一条）" % len(matches)
            elif not marker:
                problem = "缺少 // NEG-LINE 标记（加固版要求指出出错语句行）"
            elif len(markers) > 1:
                problem = ("声明了 %d 处 // NEG-LINE 标记（只允许一处）" % len(markers))
            else:
                total = text.count("\n") + 1
                if negline < 1 or negline > total:
                    problem = "NEG-LINE 行号 %d 越界（文件共 %d 行）" % (negline, total)
            wording = lint_expect(expect)
            if wording:
                problem = wording if problem is None else problem + "；" + wording
            if expect is not None:
                try:
                    re.compile(expect)
                except re.error as e:
                    problem = "NEG-EXPECT 不是合法正则：%s" % e
            allow_matches = ALLOWLINE_RE.findall(text)
            if len(allow_matches) > 1:
                problem = problem or "声明了多条 // NEG-ALLOW-LINE（只允许一条）"
            elif allow_matches:
                try:
                    allow = [int(x.strip()) for x in allow_matches[0].split(",")
                             if x.strip()]
                except ValueError:
                    problem = problem or "NEG-ALLOW-LINE 不是合法行号列表"
                total_lines = text.count("\n") + 1
                if allow and (len(allow) > 4 or
                              any(a < 1 or a > total_lines for a in allow)):
                    problem = problem or (
                        "NEG-ALLOW-LINE 行号越界或超过 4 条（%r）" % allow)
            cases.append((path, expect, negline, allow, problem))
    cases.sort(key=lambda c: c[0])
    return cases


def run_one(case, ctx):
    path, expect, negline, allow, problem = case
    name = os.path.relpath(path, ctx["neg_dir"]).replace(os.sep, "/")
    if problem is not None:
        return name, "MISCONFIG", problem

    # 0) 预处理前置检查：include/宏层面的错误不进入“命中正则”判定。
    env = dict(os.environ)
    env["LC_ALL"] = "C"
    env["LANG"] = "C"
    pcmd = [ctx["cxx"], "-std=c++98", "-E", path, "-o", os.devnull,
            "-I", ctx["inc"]] + ctx["flags"]
    try:
        pp = _run_compat(pcmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                         env=env, timeout=300)
    except subprocess.TimeoutExpired:
        return name, "MISCONFIG", "预处理超时（>300s）"
    if pp.returncode != 0 or PRECHECK_BAD.search(pp.stderr or ""):
        line = ((pp.stderr or "").strip().splitlines() or [""])[0][:200]
        return name, "MISCONFIG", "前置错误：预处理/include 失败：%s" % line

    obj = os.path.join(ctx["out"], name[:-4] + ".o")
    # 嵌套模块目录（tests/negative/<模块>/x.cpp）时对象路径带子目录：clang
    # driver 会先 open(-o) 再编译，父目录不存在会直接失败并输出 "unable to
    # make temporary file" 一类诊断 → 负向用例全部误判 WRONG-REASON。
    # g++ 会自己建父目录所以不明显；这里统一预建。
    obj_dir = os.path.dirname(obj)
    if obj_dir:
        # --jobs > 1 时多个线程会同时给同一模块目录建父目录：先 isdir 再 makedirs
        # 存在 TOCTOU 竞态（实测 centos6/el6 上偶发 FileExistsError，整个门禁崩）。
        # exist_ok=True 之外再兜底校验目录确实存在（并发 mkdir 失败但目录已由
        # 另一线程建好时视为成功；其它 OSError 仍上抛）。
        try:
            os.makedirs(obj_dir, exist_ok=True)
        except OSError:
            if not os.path.isdir(obj_dir):
                raise
    cmd = [ctx["cxx"], "-std=c++98", "-c", path, "-o", obj,
           "-I", ctx["inc"]] + ctx["flags"]
    # 固定英文诊断：GCC 4.4 在 zh_CN 环境下输出中文，跨编译器正则无法复用。
    env = dict(os.environ)
    env["LC_ALL"] = "C"
    env["LANG"] = "C"
    try:
        p = _run_compat(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                        env=env, timeout=300)
    except subprocess.TimeoutExpired:
        return name, "TIMEOUT", "编译超时（>300s）"

    if p.returncode == 0:
        return name, "COMPILED", "用例编译通过（本应编译失败，约束失效）"

    diag = (p.stderr or "") + (p.stdout or "")
    # 只匹配真正的 error 诊断行（不匹配 warning/note/源码摘录/驱动输出）。
    err_lines = []
    for ln in diag.splitlines():
        m = DIAG_RE.match(ln.strip())
        if m and "error" in m.group("kind"):
            err_lines.append(m)
    matched = [m for m in err_lines
               if re.search(expect, m.group("msg"), re.IGNORECASE)
               or re.search(expect, m.group(0), re.IGNORECASE)]
    if not matched:
        head = (err_lines[0].group(0)[:200] if err_lines
                else ((diag.strip().splitlines() or [""])[0][:200]))
        return name, "WRONG-REASON", "未命中 NEG-EXPECT=%r；首条错误：%s" % (expect, head)

    # 命中必须与出错语句行（NEG-LINE）相关，或落在库头 include/ 内：
    # 防止“别处的级联错误”假绿。GCC 4.4 的访问控制错误会把主错误报在
    # 声明处（如 "is private"），NEG-LINE 处则报 "within this context"，
    # 因此允许：命中行在 NEG-LINE ±3 内 / 在库头内 / 用例文件内且 NEG-LINE
    # 窗口内确有 error（说明命中行是同一处失败的上下文）。
    case_abs = os.path.abspath(path)
    inc_abs = os.path.abspath(ctx["inc"])
    window_errs = []
    window_ctx = []
    case_errs = []
    for m in err_lines:
        f = os.path.abspath(os.path.join(os.path.dirname(case_abs), m.group("file")))
        if f == case_abs:
            case_errs.append(m)
            if abs(int(m.group("line")) - negline) <= 3:
                window_errs.append(m)
    # 实例化回溯帧（note 级：如 GCC 4.4 在 NEG-LINE 处输出
    # "instantiated from here"），作为命中 error 与 NEG-LINE 的关联证据。
    for ln in diag.splitlines():
        m = CTX_RE.match(ln.strip())
        if not m:
            continue
        f = os.path.abspath(os.path.join(os.path.dirname(case_abs), m.group("file")))
        if f == case_abs and abs(int(m.group("line")) - negline) <= 3:
            window_ctx.append(m)
    good = []
    for m in matched:
        f = os.path.abspath(os.path.join(os.path.dirname(case_abs), m.group("file")))
        if f.startswith(inc_abs + os.sep):
            good.append(m)
        elif f == case_abs and abs(int(m.group("line")) - negline) <= 3:
            good.append(m)
        elif f == case_abs and (window_errs or window_ctx):
            # 同用例文件内的命中错误：NEG-LINE 窗口内有 error，或有把该错误
            # 实例化到 NEG-LINE 的上下文帧（老 GCC 访问控制诊断形态）。
            good.append(m)
        elif f == case_abs and allow and int(m.group("line")) in allow:
            # NEG-ALLOW-LINE：声明处诊断（如同源私有构造函数声明行）。
            good.append(m)
    if not good:
        first = matched[0]
        return name, "WRONG-REASON", (
            "命中 NEG-EXPECT 的 error 不在 NEG-LINE=%s 或库头内（疑似级联/伪错误）："
            "%s:%s" % (negline, first.group("file"), first.group("line")))
    return name, "PASS", ""


def main():
    ap = argparse.ArgumentParser(description="负向（编译必须失败）测试运行器")
    ap.add_argument("--repo", default=DEFAULT_REPO,
                    help="含 include/ 与 tests/negative/ 的目录（默认 src/）")
    ap.add_argument("--cxx", default="g++", help="C++ 编译器（默认 g++）")
    ap.add_argument("--cxxflags", default="",
                    help="额外编译参数（空格分隔，默认空；可传 -Wall -Wextra）")
    ap.add_argument("--jobs", type=int, default=4, help="并行度（默认 4）")
    ap.add_argument("--out", default="", help="中间产物目录（默认临时目录）")
    ap.add_argument("--list", action="store_true", help="只列出用例，不编译")
    ap.add_argument("--module", default="",
                    help="只跑某个模块目录（tests/negative/<模块>/）")
    args = ap.parse_args()

    repo = os.path.abspath(args.repo)
    cases = collect(repo, args.module or None)
    if not cases:
        # Phase 0 空集：负向用例由 18 个模块任务陆续交付；空集必须 PASS，
        # 不能恐慌性红（CMake 门禁在空集下同样要绿）。
        print("负向用例: 0 项（tests/negative/ 当前为空；Phase 0 骨架通过）")
        return 0
    if args.list:
        for path, expect, negline, allow, problem in cases:
            print("%-46s NEG-LINE=%-5s %s%s" % (
                os.path.basename(path), negline or "?",
                expect or "<缺少 NEG-EXPECT>",
                "" if problem is None else "   [!] " + problem))
        return 0

    out = args.out or tempfile.mkdtemp(prefix="neg-tests-")
    if not os.path.isdir(out):
        os.makedirs(out)
    ctx = {
        "cxx": args.cxx,
        "inc": os.path.join(repo, "include"),
        "flags": args.cxxflags.split(),
        "out": out,
        "neg_dir": os.path.join(repo, "tests", "negative"),
    }

    version = _run_compat([args.cxx, "--version"], stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE)
    print("编译器: %s" % (version.stdout.splitlines() or ["<unknown>"])[0])
    print("负向用例: %d 项（每项都必须编译失败且命中 NEG-EXPECT）" % len(cases))
    print("")

    rows = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
        for row in ex.map(lambda c: run_one(c, ctx), cases):
            rows.append(row)

    width = max(len(r[0]) for r in rows)
    for name, status, detail in rows:
        print("  %-*s  %-14s %s" % (width, name, status, detail))

    counts = {}
    for _, status, _ in rows:
        counts[status] = counts.get(status, 0) + 1
    print("")
    print("总计 %d 项：%s" % (len(rows), ", ".join(
        "%s %d" % (k, v) for k, v in sorted(counts.items()))))

    bad = [r for r in rows if r[1] != "PASS"]
    if bad:
        print("\n失败项（负向测试失效，需修用例或约束）：")
        for name, status, detail in bad:
            print("  %-*s [%s] %s" % (width, name, status, detail))
        return 1
    print("\n负向测试全部符合预期：该拒绝的都被拒绝，且拒绝原因正确。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
