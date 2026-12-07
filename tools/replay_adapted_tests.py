#!/usr/bin/env python3
"""在旧编译器（如 GCC 4.4.7 / CentOS 6）上重放 GCC 测试集的适配副本。

背景
    tools/run_gcc_tests.py 需要 Python 3.7+，并且默认使用本机编译器；
    而 CentOS 6 这类老机器自带 Python 3.4，无法直接运行它。
    本脚本读取运行器生成的适配副本（build/gcc-tests/<profile>/report.json
    与 tests/<id>/test.cc），在任意机器上用指定的 C++ 编译器编译/运行，
    用来回答"同一批测试换到旧编译器上是什么结果"。

    测试设施兼容
    GCC 6.4 testsuite 的 util/testsuite_allocator.h 依赖 <ext/alloc_traits.h>
    （__gnu_cxx::__alloc_traits，GCC 4.5+ 才有）。GCC 4.4 上该头不存在，
    会把 testsuite_allocator.cc 以及 shared_ptr/cons/alloc、
    shared_ptr/modifiers/reset_alloc 编译打断。因此编译测试与 util 目标文件时
    统一加入 testsuite/compat 到 -I：新编译器由 compat/ext/alloc_traits.h
    #include_next 真实头，GCC 4.4 则使用其中的 C++98 兼容实现。

用法
    python3 replay_adapted_tests.py --repo . --adapted build/gcc-tests \\
        --cxx g++ --out /tmp/replay-out [--jobs 4] [--only PASS,FAIL-LIB]

选项
    --repo     仓库根目录（需要 src/include、src/libs.cpp、
               third_party/gcc-6.4/testsuite/util）
    --adapted  运行器产物目录（包含 <profile>/report.json 与 <profile>/tests/）
    --profile  profile 名，默认 cxx98
    --cxx      编译器，默认 g++
    --cxxflags 额外编译参数（空格分隔），默认 "-D_GLIBCXX_ASSERT"
    --hooks    testsuite hooks 目标文件；默认自动用 g++ 编译 testsuite_hooks.cc
    --out      输出目录，默认 /tmp/replay-out
    --jobs     并行度，默认 4
    --only     只重放这些状态的测试（逗号分隔），默认 PASS,FAIL-LIB

退出码：0 = 全部 PASS；1 = 存在非 PASS。
"""

from __future__ import annotations

import argparse
import concurrent.futures
import json
import os
import subprocess
import sys
import tempfile


def _src_root(repo: str) -> str:
    """源码根（含 include/cxx14）：新布局 = 仓库根；旧布局 = <repo>/src。"""
    if os.path.isdir(os.path.join(repo, "include", "cxx14")):
        return repo
    return os.path.join(repo, "src")


def _third_party_root(repo: str) -> str:
    if os.path.isdir(os.path.join(repo, "third_party", "gcc-6.4")):
        return os.path.join(repo, "third_party")
    return os.path.join(repo, "src", "third_party")


def build_util_obj(repo: str, cxx: str, flags: list[str], out_dir: str,
                   name: str, required: bool) -> str:
    third = _third_party_root(repo)
    util = os.path.join(third, "gcc-6.4", "testsuite", "util")
    compat = os.path.join(third, "gcc-6.4", "testsuite", "compat")
    src = os.path.join(util, name + ".cc")
    obj = os.path.join(out_dir, name + ".o")
    cmd = [cxx] + flags + ["-I", util, "-I", compat, "-c", src, "-o", obj]
    p = subprocess.run(cmd, capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    if p.returncode != 0:
        if required:
            sys.exit("%s.cc 编译失败：\n%s" % (name, p.stderr[:2000]))
        print("提示：%s.cc 无法在当前编译器下编译（%s），依赖它的测试将"
              "以 LINK-FAIL 呈现（属测试设施限制）"
              % (name, cxx))
        return ""
    return obj


def run_one(entry: dict, ctx: dict) -> tuple[str, str, str, str]:
    tid = entry["id"]
    mode = entry["mode"]
    src = os.path.join(ctx["tests_dir"], tid.replace("/", "__"), "test.cc")
    if not os.path.exists(src):
        return tid, mode, "NO-ADAPTED-COPY", "运行器未生成适配副本（可能被 SKIP）"

    obj = os.path.join(ctx["out"], tid.replace("/", "__") + ".o")
    base = ([ctx["cxx"]] + ctx["flags"]
            + ["-I", ctx["inc"], "-I", ctx["util"], "-I", ctx["compat"]])
    p = subprocess.run(base + ["-c", src, "-o", obj], capture_output=True,
                       text=True, encoding="utf-8", errors="replace")
    if p.returncode != 0:
        last = (p.stderr.strip().splitlines() or [""])[-1]
        return tid, mode, "COMPILE-FAIL", last[:200]

    if mode == "compile":
        return tid, mode, "PASS", ""

    exe = os.path.join(ctx["out"], tid.replace("/", "__"))
    extra = [ctx["hooks"]] + ([ctx["alloc"]] if ctx["alloc"] else [])
    p = subprocess.run(base + [obj, ctx["libs"]] + extra + ["-o", exe],
                       capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    if p.returncode != 0:
        lines = [l for l in p.stderr.splitlines()
                 if "undefined reference" in l or "error" in l or "错误" in l]
        return tid, mode, "LINK-FAIL", (lines or [""])[0][:200]

    try:
        p = subprocess.run([exe], capture_output=True, text=True,
                           encoding="utf-8", errors="replace", timeout=300)
    except subprocess.TimeoutExpired:
        return tid, mode, "RUN-FAIL", "timeout"
    if p.returncode == 0:
        return tid, mode, "PASS", ""
    tail = (p.stdout + p.stderr).strip().splitlines()
    return tid, mode, "RUN-FAIL", tail[-1][:200] if tail else "rc=%d" % p.returncode


def main() -> int:
    ap = argparse.ArgumentParser(description="重放 GCC 测试集适配副本")
    ap.add_argument("--repo", default=".")
    ap.add_argument("--adapted", default=os.path.join("build", "gcc-tests"))
    ap.add_argument("--profile", default="cxx98")
    ap.add_argument("--cxx", default="g++")
    ap.add_argument("--cxxflags", default="-D_GLIBCXX_ASSERT")
    ap.add_argument("--hooks", default="")
    ap.add_argument("--out", default="/tmp/replay-out")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--only", default="PASS,FAIL-LIB")
    args = ap.parse_args()

    profile_dir = os.path.join(args.adapted, args.profile)
    report_path = os.path.join(profile_dir, "report.json")
    if not os.path.exists(report_path):
        sys.exit("找不到 %s（先运行 tools/run_gcc_tests.py 生成适配副本）"
                 % report_path)
    report = json.load(open(report_path))
    results = report.get("results") or report.get("tests") or []
    only = set(args.only.split(","))
    selected = [t for t in results if t["status"] in only]

    repo = os.path.abspath(args.repo)
    os.makedirs(args.out, exist_ok=True)
    flags = args.cxxflags.split() + ["-std=c++98", "-O0", "-g0", "-pthread"]
    util_flags = ["-std=c++98", "-D_GLIBCXX_ASSERT", "-O0", "-g0"]
    hooks = args.hooks or build_util_obj(repo, args.cxx, util_flags,
                                         args.out, "testsuite_hooks", True)
    alloc = build_util_obj(repo, args.cxx, util_flags, args.out,
                           "testsuite_allocator", False)

    ctx = {
        "cxx": args.cxx,
        "flags": flags,
        "inc": os.path.join(_src_root(repo), "include"),
        "util": os.path.join(_third_party_root(repo), "gcc-6.4",
                             "testsuite", "util"),
        "compat": os.path.join(_third_party_root(repo), "gcc-6.4",
                               "testsuite", "compat"),
        "libs": os.path.join(_src_root(repo), "src", "libs.cpp"),
        "hooks": hooks,
        "alloc": alloc,
        "tests_dir": os.path.join(profile_dir, "tests"),
        "out": args.out,
    }
    print("编译器: " + subprocess.run(
        [args.cxx, "--version"], capture_output=True, text=True,
        encoding="utf-8", errors="replace").stdout.splitlines()[0])
    print("重放 %d 项（状态: %s）" % (len(selected), args.only))

    rows = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
        for row in ex.map(lambda t: run_one(t, ctx), selected):
            rows.append(row)

    from collections import Counter
    counts = Counter(r[2] for r in rows)
    print("\n总计 %d 项：" % len(rows), dict(counts))
    bad = [r for r in rows if r[2] != "PASS"]
    if bad:
        print("\n非 PASS 明细：")
        for tid, mode, st, detail in bad:
            print("  %-44s [%s] %-14s %s" % (tid, mode, st, detail))
    per = Counter()
    for tid, _, st, _ in rows:
        per[(tid.split("/")[0], st)] += 1
    print("\n按目录：")
    for (d, st), n in sorted(per.items()):
        print("  %-26s %-14s %d" % (d, st, n))
    return 0 if not bad else 1


if __name__ == "__main__":
    raise SystemExit(main())
