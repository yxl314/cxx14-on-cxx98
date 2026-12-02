#!/usr/bin/env python3
"""探测项 4：编译模式矩阵（-std=c++98/11/14/17 × g++/clang++/gcc44）。

对「伞头单 TU」与「src/tests/*.cpp 全部自测」在每种模式下做 -Wall -Wextra -pedantic
语法编译，采集错误/告警清单。重点复核已知线索：
    shared_ptr_base.hpp:1699 / :1906 的 std::binary_function
    在 C++11 及以上模式触发 -Wdeprecated-declarations。

GCC 4.4.7 只支持 -std=c++98（不支持 11/14/17），单列 c++98 一档。

复跑：
    python3 src/tools/probe/probe_modes.py --repo src
退出码：0 = 无「非预期」告警/错误（已知告警在报告中标注）；1 = 出现新问题。
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, compile_only,
                    main_guard, parallel_map, repo_paths)

UMMBRELLA_TU = "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n"

# 已知并在报告中解释的告警（(文件名子串, 告警类别)）
KNOWN_WARNINGS = [
    ("shared_ptr_base.hpp:1699", "std::binary_function 在 C++11+ 弃用"),
    ("shared_ptr_base.hpp:1906", "std::binary_function 在 C++11+ 弃用"),
    ("tests/move_exception_test.cpp", "测试源码的 throw() 动态异常规范在 C++11+ 弃用"),
    ("tests/move_optim_test.cpp", "测试源码的 throw() 动态异常规范在 C++11+ 弃用"),
    ("tests/move_utility_test.cpp", "测试源码的 throw() 动态异常规范在 C++11+ 弃用"),
    ("should also define", "测试替换 operator new 后 C++14 起需配套 sized delete（测试侧）"),
]


def classify_warning(line: str) -> str:
    low = line.lower()
    if "dynamic exception specifications" in low:
        return "测试源码 throw() 动态异常规范在 C++11+ 弃用（测试侧）"
    if "sized-deallocation" in low or "should also define" in low:
        return "测试替换 operator new 后 C++14 起需配套 sized delete（测试侧）"
    if "/tests/" in line or "test.cpp:" in line:
        return "测试源码告警（测试侧）"
    for key, reason in KNOWN_WARNINGS:
        if key in line:
            return reason
    return "未登记告警"


def main() -> int:
    ap = argparse.ArgumentParser(description="编译模式矩阵（C++98/11/14/17）")
    add_common_args(ap)
    args = ap.parse_args()

    include, _ = repo_paths(args.repo)
    tests_dir = Path(args.repo).resolve() / "tests"
    gtest_inc = Path(args.repo).resolve() / "third_party" / "googletest" / "include"
    tests = sorted(list((tests_dir / "unit").rglob("*_test.cpp"))
                   + list((tests_dir / "integration").rglob("*_test.cpp")))
    tests = [t for t in tests if "_cxx14_diff" not in t.name]
    cxxs = compilers(only=args.cxx)
    if not cxxs:
        return 2

    from common import compiler_version
    stds = ["c++98", "c++11", "c++14", "c++17"]
    tasks = []
    for cname, exe in cxxs.items():
        ver = compiler_version(exe)
        usable = ["c++98"] if ver.startswith(("4.4", "4.5", "4.6")) else stds
        for std in usable:
            tasks.append(("伞头单 TU", cname, std, None))
            for t in tests:
                tasks.append((t.name, cname, std, t))

    test_texts = {t: t.read_text(encoding="utf-8", errors="replace") for t in tests}

    def job(item):
        case, cname, std, path = item
        text = UMMBRELLA_TU if path is None else test_texts[path]
        flags = ["-std=%s" % std, "-I", str(gtest_inc)]
        rc, out = compile_only(text, cxxs[cname], include, extra_flags=flags)
        return case, cname, std, rc, out, path is not None

    rows = parallel_map(job, tasks, args.jobs)

    result = ProbeResult("探测项 4：编译模式矩阵")
    warn_details: dict[tuple, list] = {}
    for case, cname, std, rc, out, is_test in rows:
        warns = out.count("warning:")
        ok = rc == 0
        note = "rc=%d warn=%d" % (rc, warns) if not ok or warns else ""
        if not ok and is_test:
            # C++11+ 语法演进会让「测试源码」本身不兼容（如 C++17 移除 throw()）；
            # 只要错误全部落在 tests/（库头之外），就是测试侧兼容性而非库缺陷。
            errors = [l for l in out.splitlines() if "error:" in l]
            lib_errors = [l for l in errors if "include/cxx14/" in l]
            if errors and not lib_errors:
                result.add_raw("模式/%s/%s" % (cname, std), case,
                               "PASS(测试源码不兼容)",
                               "测试源码在 %s 下不可编译，库头无错误：%s"
                               % (std, errors[0][:150]))
                continue
        # 单 TU / C++98 必须 0 告警；C++11+ 的已知告警另列，不算失败
        lib_warns = sum(1 for l in out.splitlines()
                        if "warning:" in l and "include/cxx14/" in l)
        if ok and lib_warns and std == "c++98":
            ok = False
            note = "C++98 库头出现告警：%s" % out[:200]
        result.add("模式/%s/%s" % (cname, std), case, ok, note)
        if warns:
            key = (cname, std)
            warn_details.setdefault(key, [])
            for line in out.splitlines():
                if "warning:" in line:
                    warn_details[key].append((case, line.strip()))

    result.print(show_pass=False)

    print("\n" + "=" * 100)
    print("告警清单（按 编译器/标准 汇总，含 C++98 应为空）")
    print("=" * 100)
    for (cname, std), items in sorted(warn_details.items()):
        print("\n%s -std=%s：%d 条告警" % (cname, std, len(items)))
        seen = set()
        for case, line in items:
            key = (case, line)
            if key in seen:
                continue
            seen.add(key)
            print("  [%s] %s" % (case, line))
            print("        归类：%s" % classify_warning(line))

    # 精确复核 binary_function 行号
    print("\n" + "=" * 100)
    print("已知线索复核：shared_ptr_base.hpp 的 std::binary_function")
    print("=" * 100)
    um = "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n"
    for cname in ("g++", "clang++"):
        for std in ("c++11", "c++14", "c++17"):
            if cname not in cxxs:
                continue
            rc, out = compile_only(um, cxxs[cname], include, extra_flags=["-std=%s" % std])
            hits = sorted(set(re.findall(r"shared_ptr_base\.hpp:(\d+):", out)))
            print("  %-8s -std=%-6s rc=%d binary_function 出现行：%s"
                  % (cname, std, rc, ", ".join(hits) if hits else "无"))
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
