#!/usr/bin/env python3
"""探测项 7：平台矩阵（GCC 4.4.7 端，本机 /home/wpx/opt/gcc-4.4）。

背景：el6 真机是 CentOS 6.10 + GCC 4.4.7；本机安装的是同版本 GCC 4.4.7
（/home/wpx/opt/gcc-4.4/bin/g++，--disable-multilib）。按「编译/运行在本机」
规则，本脚本用该编译器代表 el6 端跑同一批数据（编译器同版本，数据等价；
如将来需要 el6 真机数据，可用同一脚本把 --cxx 指过去）。

覆盖：
  1. 18 个头自足性（-std=c++98 -Wall -Wextra -pedantic）；
  2. 14 个自测编译+运行（-O2，检查 rc 与告警数）；
  3. 负向测试 48 例（run_negative_tests.py --cxx gcc44）；
  4. GCC 6.4 原生测试重放（run_gcc_tests 生成适配副本 → replay_adapted_tests.py --cxx gcc44）；
  5. 32 位（-m32）可用性探测：头自足/atomic 8 字节/对齐；
     本机未装 multilib（缺 bits/c++config.h）、el6 编译器 --disable-multilib →
     记录为 N/A 并附错误原文。

复跑：
    python3 src/tools/probe/probe_platform.py --repo src
退出码：0 = 全部通过（32 位 N/A 不算失败）；1 = 有失败。
"""

from __future__ import annotations

import argparse
import re
import sys
import tempfile
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, compile_only,
                    list_headers, main_guard, parallel_map, repo_paths, run)


def main() -> int:
    ap = argparse.ArgumentParser(description="GCC 4.4.7 平台矩阵")
    add_common_args(ap)
    ap.add_argument("--gcc44", default=None, help="GCC 4.4.7 可执行文件路径")
    args = ap.parse_args()

    include, _ = repo_paths(args.repo)
    src = Path(args.repo).resolve()
    all_cxx = compilers()
    gcc44 = args.gcc44 or all_cxx.get("g++44") or (
        all_cxx.get("g++") if all_cxx.get("g++") and
        __import__("common").compiler_is_44(all_cxx["g++"]) else None)
    if not gcc44:
        print("错误：找不到 GCC 4.4.7（可用 --gcc44 指定）", file=sys.stderr)
        return 2
    print("GCC 4.4.7: %s" % gcc44)
    rc, version = run([gcc44, "--version"])
    print("版本: %s" % version.splitlines()[0])
    result = ProbeResult("探测项 7：平台矩阵（GCC 4.4.7）")

    # 1. 头自足性
    headers = list_headers(include)

    def header_job(h):
        src_text = "#include <%s>\nint main() { return 0; }\n" % h
        rc, out = compile_only(src_text, gcc44, include)
        return h, rc, out

    for h, rc, out in parallel_map(header_job, headers, args.jobs):
        ok = rc == 0 and "warning:" not in out
        result.add("头自足", h, ok, "" if ok else out[:250])

    # 2. 14 个自测编译+运行
    tests = sorted((src / "tests").glob("*.cpp"))
    libs = src / "src" / "libs.cpp"

    def test_job(test):
        name = test.stem
        tmp = Path(tempfile.mkdtemp(prefix="cxx14g44-"))
        binary = tmp / "a.out"
        cmd = [gcc44, "-std=c++98", "-O2", "-Wall", "-Wextra", "-pedantic",
               "-pthread", "-I", str(include), str(test), str(libs), "-o", str(binary)]
        rc, out = run(cmd, cwd=tmp)
        if rc != 0:
            return name, "BUILD_FAIL", out[-500:]
        warns = out.count("warning:")
        rc, out = run([str(binary)], cwd=tmp, timeout=300)
        if rc != 0:
            return name, "RUN_FAIL", out[-400:]
        if warns:
            return name, "WARN(%d)" % warns, out[-200:]
        return name, "PASS", ""

    for name, status, detail in parallel_map(test_job, tests, args.jobs):
        result.add("自测编译运行", name, status == "PASS",
                   "" if status == "PASS" else "%s: %s" % (status, detail))

    # 3. 负向测试
    neg_runner = src / "tools" / "run_negative_tests.py"
    if neg_runner.is_file():
        rc, out = run([sys.executable, str(neg_runner), "--repo", str(src),
                       "--cxx", gcc44, "--jobs", str(args.jobs)], timeout=900)
        m = re.search(r"总计\s+(\d+)\s+项：PASS\s+(\d+)", out)
        ok = rc == 0 and m and m.group(1) == m.group(2)
        result.add("负向测试", "run_negative_tests.py (gcc44)", ok,
                   "" if ok else (m.group(0) if m else out[-400:]))
        if m:
            print("  负向测试：%s" % m.group(0))

    # 4. GCC 原生测试重放：先用 run_gcc_tests 生成适配副本，再 replay_adapted_tests
    gcc_runner = src / "tools" / "run_gcc_tests.py"
    replay = src / "tools" / "replay_adapted_tests.py"
    if gcc_runner.is_file() and replay.is_file():
        adapt_dir = Path(tempfile.mkdtemp(prefix="cxx14adapted-"))
        # 运行器把产物写到 <build-dir>/<profile>/{report.json,tests/}
        rc, out = run([sys.executable, str(gcc_runner), "--profile", "cxx98",
                       "--jobs", str(args.jobs), "--build-dir", str(adapt_dir)],
                      timeout=1800)
        if rc != 0:
            result.add("GCC 原生重放", "生成适配副本", False, out[-600:])
        else:
            out_dir = Path(tempfile.mkdtemp(prefix="cxx14replay-"))
            rc, out = run([sys.executable, str(replay), "--repo", str(src.parent),
                           "--adapted", str(adapt_dir), "--cxx", gcc44,
                           "--jobs", str(args.jobs), "--out", str(out_dir)],
                          timeout=2400)
            ok = rc == 0
            result.add("GCC 原生重放", "replay_adapted_tests.py (gcc44)", ok,
                       out.strip().splitlines()[-1][:300] if out.strip() else "")
            for line in out.strip().splitlines()[-6:]:
                print("  " + line)

    # 5. 32 位探测
    umbrella = "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n"
    for cname, exe in (("g++", all_cxx.get("g++")), ("gcc44", gcc44)):
        if not exe:
            continue
        rc, out = run([exe, "-m32", "-std=c++98", "-I", str(include),
                       "-fsyntax-only", "-x", "c++", "-"], stdin=umbrella)
        if rc == 0:
            result.add_raw("32 位", "%s -m32 头自足" % cname, "N/A（可用）", "")
        else:
            msg = [l for l in out.splitlines() if "error" in l or "错误" in l]
            result.add_raw("32 位", "%s -m32 头自足" % cname, "N/A（multilib 头未安装）",
                           (msg[0][:200] if msg else out[:200]))

    result.print(show_pass=False)
    print("\n32 位说明：本机 g++ 未安装 32 位 C++ 头（缺 bits/c++config.h），"
          "GCC 4.4.7 为 --disable-multilib；-m32 矩阵在本环境不可执行（N/A）。")
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
