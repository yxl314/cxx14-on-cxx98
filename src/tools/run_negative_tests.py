#!/usr/bin/env python3
"""负向测试运行器：把「必须编译失败」当成规格来验证。

背景
    GCC 6.4 源码里有大量 = delete、explicit、语义约束（见 docs/负向测试.md）。
    C++98 的替代写法（private 声明 / 显式构造 / 类型表精确匹配 / 静态断言）
    如果写错方向，往往会「静默地能编过」——那比报错更危险。正向自测只能证明
    "该能用的能用"，负向测试补上另一半："该拒绝的必须拒绝，而且拒绝原因要对"。

用例格式（src/tests/negative/neg_*.cpp）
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

# 用例里声明的「期望诊断」行。一条用例只允许声明一条（取第一条）。
EXPECT_RE = re.compile(r"^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+?)[ \t]*$", re.MULTILINE)


def collect(repo):
    """返回 [(路径, 期望正则)]，按文件名排序；正则缺失时给出 None 留给运行期报错。"""
    neg_dir = os.path.join(repo, "tests", "negative")
    if not os.path.isdir(neg_dir):
        sys.exit("找不到负向测试目录：%s" % neg_dir)
    cases = []
    for name in sorted(os.listdir(neg_dir)):
        if not (name.startswith("neg_") and name.endswith(".cpp")):
            continue
        path = os.path.join(neg_dir, name)
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
        m = EXPECT_RE.search(text)
        cases.append((path, m.group(1) if m else None))
    return cases


def run_one(case, ctx):
    path, expect = case
    name = os.path.basename(path)
    if expect is None:
        return name, "MISCONFIG", "缺少 // NEG-EXPECT: <正则> 声明"

    obj = os.path.join(ctx["out"], name[:-4] + ".o")
    cmd = [ctx["cxx"], "-std=c++98", "-c", path, "-o", obj,
           "-I", ctx["inc"]] + ctx["flags"]
    # 固定英文诊断：GCC 4.4 在 zh_CN 环境下输出中文，跨编译器正则无法复用。
    env = dict(os.environ)
    env["LC_ALL"] = "C"
    env["LANG"] = "C"
    try:
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           universal_newlines=True, env=env, timeout=300)
    except subprocess.TimeoutExpired:
        return name, "TIMEOUT", "编译超时（>300s）"

    if p.returncode == 0:
        return name, "COMPILED", "用例编译通过（本应编译失败，约束失效）"

    diag = (p.stderr or "") + (p.stdout or "")
    if re.search(expect, diag, re.IGNORECASE):
        return name, "PASS", ""
    lines = [l for l in diag.splitlines() if "error" in l.lower()]
    head = lines[0][:200] if lines else diag.strip().splitlines()[:1]
    return name, "WRONG-REASON", "未命中 NEG-EXPECT=%r；首条错误：%s" % (expect, head)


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
    args = ap.parse_args()

    repo = os.path.abspath(args.repo)
    cases = collect(repo)
    if not cases:
        sys.exit("没有找到 neg_*.cpp 用例：%s" % os.path.join(repo, "tests", "negative"))
    if args.list:
        for path, expect in cases:
            print("%-46s %s" % (os.path.basename(path), expect or "<缺少 NEG-EXPECT>"))
        return 0

    out = args.out or tempfile.mkdtemp(prefix="neg-tests-")
    if not os.path.isdir(out):
        os.makedirs(out)
    ctx = {
        "cxx": args.cxx,
        "inc": os.path.join(repo, "include"),
        "flags": args.cxxflags.split(),
        "out": out,
    }

    version = subprocess.run([args.cxx, "--version"], stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, universal_newlines=True)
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
