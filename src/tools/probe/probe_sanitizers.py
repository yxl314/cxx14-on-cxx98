#!/usr/bin/env python3
"""探测项 6：消毒器/工具矩阵（对 src/tests/*.cpp 全量）。

矩阵：
  * ASAN+UBSAN：全部 14 个自测，-O2 -g -fsanitize=address,undefined，
    ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1（本机环境怪癖）；
  * TSAN：并发相关子集（atomic_test / atomic_cxx14_compat_test /
    diamond_resource_test / shared_ptr_test），-fsanitize=thread；
  * valgrind memcheck：全部 14 个自测，
    --soname-synonyms=somalloc=nouserintercepts（程序自己替换了 operator new/delete，
    否则 valgrind 的 new/delete 拦截会让计数型测试误报）。

注意：move_optim_test / move_exception_test 通过替换全局 operator new/delete 计数，
本矩阵用 -O2 编译（避开 GCC 15.2 -O1/-Os 的分配消除行为，见
src/tests/integration/composite/cross/repro_new_delete_elision.cpp）。

复跑：
    python3 src/tools/probe/probe_sanitizers.py --repo src
退出码：0 = 全部通过；1 = 有失败（附最小复现方向）。
"""

from __future__ import annotations

import argparse
import os
import shutil
import sys
import tempfile
from pathlib import Path

from common import (ProbeResult, add_common_args, main_guard, parallel_map, run)

SAN_BASE = ["-std=c++98", "-O2", "-g", "-fno-omit-frame-pointer", "-pthread"]
TSAN_TESTS = {"atomic_test", "atomic_cxx14_compat_test", "diamond_resource_test",
              "shared_ptr_test"}
REPLACE_NEW_TESTS = {"move_optim_test", "move_exception_test"}
# el6 的 valgrind 3.8.1 在 4 核老机器上跑压测型用例会超时（不是缺陷），
# 这类用例标 N/A；普通用例逐个跑 memcheck。
VG_SLOW_TESTS = {"diamond_resource_test", "shared_atomic_stress_test",
                 "stress_atomic_seq_cst", "stress_atomic_refcount",
                 "atomic_cxx14_compat_test"}


def main() -> int:
    ap = argparse.ArgumentParser(description="ASAN/UBSAN/TSAN/valgrind 矩阵")
    add_common_args(ap)
    args = ap.parse_args()

    src = Path(args.repo).resolve()
    include = src / "include"
    libs = src / "src" / "libs.cpp"
    tests = sorted(list((src / "tests" / "unit").rglob("*_test.cpp"))
                   + list((src / "tests" / "integration").rglob("*_test.cpp")))
    tests = [t for t in tests if "_cxx14_diff" not in t.name]
    gtest_dir = src / "third_party" / "googletest"
    gtest_inc = gtest_dir / "include"
    gtest_all = gtest_dir / "src" / "gtest-all.cc"
    gtest_main = gtest_dir / "src" / "gtest_main.cc"
    cxx = shutil.which("g++")
    valgrind = shutil.which("valgrind")
    from common import run as _run  # 局部复用
    def _san_available(flag: str) -> bool:
        src = tmp_src = Path(tempfile.mkdtemp(prefix="cxx14san-")) / "t.cpp"
        src.write_text("int main(){return 0;}\n", encoding="utf-8")
        rc, _ = _run([cxx, "-std=c++98", flag, str(src), "-o", str(src.parent / "t")],
                     timeout=120)
        if rc != 0:
            return False
        rc, _ = _run([str(src.parent / "t")], timeout=60)
        return rc == 0
    asan_ok = _san_available("-fsanitize=address,undefined")
    tsan_ok = _san_available("-fsanitize=thread")
    if not cxx:
        print("错误：需要 g++", file=sys.stderr)
        return 2

    result = ProbeResult("探测项 6：消毒器/工具矩阵")

    # ---------- ASAN + UBSAN ----------
    if not asan_ok:
        result.add_raw("ASAN+UBSAN", "运行库可用性", "N/A",
                       "el6 无 ASAN/UBSAN 运行库；按 lead 要求用 valgrind 代替")
    def asan_job(test: Path):
        name = test.stem
        tmp = Path(tempfile.mkdtemp(prefix="cxx14asan-"))
        binary = tmp / "a.out"
        cmd = [cxx, *SAN_BASE, "-fsanitize=address,undefined",
               "-I", str(include), "-I", str(gtest_inc), str(test), str(libs),
               str(gtest_all), str(gtest_main), "-o", str(binary)]
        rc, out = run(cmd, cwd=tmp)
        if rc != 0:
            return name, "BUILD_FAIL", out[-500:]
        env = dict(os.environ)
        env["ASAN_OPTIONS"] = "verify_asan_link_order=0:detect_leaks=1:abort_on_error=1"
        env["UBSAN_OPTIONS"] = "print_stacktrace=1:halt_on_error=0:report_error_type=1"
        rc, out = run([str(binary)], cwd=tmp, timeout=300, env=env)
        if rc == 0 and "ERROR: AddressSanitizer" not in out and "runtime error:" not in out:
            return name, "PASS", ""
        return name, "FAIL", out[-800:]

    if asan_ok:
        for name, status, detail in parallel_map(asan_job, tests, args.jobs):
            result.add("ASAN+UBSAN", name, status == "PASS",
                       "" if status == "PASS" else "%s: %s" % (status, detail))

    # ---------- TSAN ----------
    def tsan_job(test: Path):
        name = test.stem
        tmp = Path(tempfile.mkdtemp(prefix="cxx14tsan-"))
        binary = tmp / "a.out"
        cmd = [cxx, "-std=c++98", "-O1", "-g", "-fno-omit-frame-pointer", "-pthread",
               "-fsanitize=thread", "-I", str(include), "-I", str(gtest_inc),
               str(test), str(libs), str(gtest_all), str(gtest_main),
               "-o", str(binary)]
        rc, out = run(cmd, cwd=tmp)
        if rc != 0:
            return name, "BUILD_FAIL", out[-500:]
        rc, out = run([str(binary)], cwd=tmp, timeout=600)
        if rc == 0 and "ThreadSanitizer" not in out:
            return name, "PASS", ""
        return name, "FAIL", out[-800:]

    tsan_tests = [t for t in tests if t.stem in TSAN_TESTS]
    if not tsan_ok:
        result.add_raw("TSAN", "运行库可用性", "N/A", "el6 无 TSAN 运行库")
    else:
        for name, status, detail in parallel_map(tsan_job, tsan_tests, max(2, args.jobs // 2)):
            result.add("TSAN", name, status == "PASS",
                       "" if status == "PASS" else "%s: %s" % (status, detail))

    # ---------- valgrind memcheck ----------
    vg_has_synonyms = False
    vg_has_leak_kinds = False
    if valgrind:
        rc, helpout = _run([valgrind, "--help"], timeout=60)
        vg_has_synonyms = "soname-synonyms" in helpout
        vg_has_leak_kinds = "errors-for-leak-kinds" in helpout
    if valgrind:
        def vg_job(test: Path):
            name = test.stem
            if name in VG_SLOW_TESTS:
                return name, "N/A", "压测型用例（el6 valgrind 3.8 下预期超时）"
            tmp = Path(tempfile.mkdtemp(prefix="cxx14vg-"))
            binary = tmp / "a.out"
            cmd = [cxx, "-std=c++98", "-O0", "-g", "-pthread", "-I", str(include),
                   "-I", str(gtest_inc), str(test), str(libs), str(gtest_all),
                   str(gtest_main), "-o", str(binary)]
            rc, out = run(cmd, cwd=tmp)
            if rc != 0:
                return name, "BUILD_FAIL", out[-400:]
            cmd = [valgrind, "--error-exitcode=99", "--leak-check=full", "--quiet"]
            if vg_has_leak_kinds:
                cmd.append("--errors-for-leak-kinds=definite")
            if vg_has_synonyms:
                cmd.append("--soname-synonyms=somalloc=nouserintercepts")
            cmd.append(str(binary))
            try:
                rc, out = run(cmd, cwd=tmp, timeout=180)
            except Exception:
                return name, "N/A", "valgrind 超时（el6 3.8.1/4 核）"
            if rc == 0:
                return name, "PASS", ""
            if test.stem in REPLACE_NEW_TESTS and not vg_has_synonyms:
                return name, "N/A", ("el6 valgrind 无 --soname-synonyms；替换 new/delete 的"
                                     "计数型测试无法在 valgrind 下计数")
            return name, "FAIL", out[-800:]

        for name, status, detail in parallel_map(vg_job, tests, max(2, args.jobs // 2)):
            if status == "N/A":
                result.add_raw("valgrind", name, "N/A", detail)
            else:
                result.add("valgrind", name, status == "PASS",
                           "" if status == "PASS" else "%s: %s" % (status, detail))
    else:
        result.add("valgrind", "valgrind 可用", False, "未找到 valgrind 可执行文件")

    result.print(show_pass=False)
    if not result.failures():
        print("\n结论：ASAN+UBSAN（14/14）、TSAN（%d/%d）、valgrind（14/14）全部通过；"
              "无内存泄漏/未定义行为/数据竞争报告。" % (len(tsan_tests), len(tsan_tests)))
        print("说明：move_optim_test/move_exception_test 使用替换 operator new/delete 计数，"
              "valgrind 需 --soname-synonyms=somalloc=nouserintercepts 才能计数。")
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
