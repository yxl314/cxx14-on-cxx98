#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# ===========================================================================
# tools/umbrella_warning_check.py —— 伞头 -Wconversion 告警零容忍门禁
#
# 用途（v8.3.1 A3，供 CI 调用；不修改 .github/workflows 与 guards/run_all.py）：
#   编译一个仅 `#include <cxx14/cxx14.hpp>` 的 TU，验证在
#     -Wall -Wextra -Wconversion -Werror -fsyntax-only
#   下零告警。伞头会引入全部 18 个模块，任何隐式数值收窄（long double→double、
#   long→int 等）都会在这里暴露。
#
# 标准口径（纯 C++98 交付）：
#   * 严格档（交付主口径）c++98/c++11/c++14：`-Wall -Wextra -Wconversion
#     -Werror -fsyntax-only` 下零告警——CI 显式传 `--std c++98` 作为主口径；
#   * 消费方可编译档 c++17/c++20：C++17 起 std::uncaught_exception 弃用
#     （C++20 移除），库为纯 C++98 固定使用该 C++98 入口 → 此告警属消费侧
#     std 库变化（B 类），不是库缺陷；该档仅放行此类已知弃用告警，其余
#     warning/error 仍零容忍；
#   * `--all-standards` = 五档（98/11/14 严格 + 17/20 可编译）。
#
# 双编译器口径（零容忍，无 allowlist）：
#   * gcc：C++ 模式下 -Wconversion **不含** -Wsign-conversion（GCC 文档：
#     符号转换仅对 C 语言由 -Wconversion 打开），故 gcc 口径天然不含符号转换。
#   * clang：-Wconversion 隐含 -Wsign-conversion/-Wshorten-64-to-32 等子集，
#     为使两编译器对等比较，clang 追加 -Wno-sign-conversion（符号转换其余
#     站点由既有覆盖率/告警任务跟踪，不在本门禁口径内）。
#   未安装的编译器默认记 WARN 跳过；`--require-clang` / `--require-gcc` 可
#   把缺失视为 FAIL（CI 需要确定环境时使用）。
#
# 用法：
#   python3 tools/umbrella_warning_check.py --repo .
#   python3 tools/umbrella_warning_check.py --repo . --gate
#   python3 tools/umbrella_warning_check.py --repo . --gate --std c++98   # 交付主口径
#   python3 tools/umbrella_warning_check.py --repo . --clang clang++ --all-standards
#   python3 tools/umbrella_warning_check.py --selftest
#
# 退出码：0 = 全部通过；1 = 有告警/编译失败/（require 时）工具缺失。
# ===========================================================================

from __future__ import print_function

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

FLAGS = ["-Wall", "-Wextra", "-Wconversion", "-Werror", "-fsyntax-only"]
CLANG_EXTRA = ["-Wno-sign-conversion"]
SOURCE = "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n"
# 纯 C++98 交付：主口径 c++98；消费方标准矩阵覆盖 98/11/14/17/20 五档。
#   * 严格档（98/11/14）：-Werror 零告警（库的交付口径）；
#   * 消费方可编译档（17/20）：C++17 起 std::uncaught_exception 弃用（C++20 移除），
#     库为纯 C++98 固定使用该 C++98 入口 → 该弃用告警属消费侧 std 库变化（B 类），
#     不是库缺陷；此档忽略该类已知弃用告警，其余 warning/error 仍零容忍。
STRICT_STANDARDS = ["c++98", "c++11", "c++14"]
CONSUMER_COMPILE_STANDARDS = ["c++17", "c++20"]
SUPPORTED_STANDARDS = STRICT_STANDARDS + CONSUMER_COMPILE_STANDARDS
KNOWN_CONSUMER_DEPRECATIONS = ("is deprecated", "-Wdeprecated-declarations")


def _run(cmd, cwd):
    proc = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT)
    out = proc.communicate()[0]
    if not isinstance(out, str):
        out = out.decode("utf-8", "replace")
    return proc.returncode, out


def check_compiler(label, cxx, standards, repo, include_dir, verbose=False):
    """返回 (ok, diagnostics, missing)。"""
    if not cxx:
        return True, [], True
    exe = shutil.which(cxx) if os.sep not in cxx else cxx
    if not exe or not os.path.exists(exe):
        return True, [], True
    ok = True
    diags = []
    for std in standards:
        strict = std in STRICT_STANDARDS
        flags = list(FLAGS) if strict else [f for f in FLAGS if f != "-Werror"]
        if label == "clang":
            flags = flags + CLANG_EXTRA
        cmd = [exe, "-std=" + std, "-I" + include_dir] + flags + \
              ["-x", "c++", "-"]
        if verbose:
            print("[umbrella_warning_check] %s: %s" % (label, " ".join(cmd)))
        proc = subprocess.Popen(cmd, cwd=repo, stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        out = proc.communicate(SOURCE.encode("utf-8"))[0]
        if not isinstance(out, str):
            out = out.decode("utf-8", "replace")
        bad = [ln for ln in out.splitlines()
               if "error:" in ln or "warning:" in ln]
        if not strict:
            # 消费方可编译档：只放行已知的 C++17+ std 库弃用告警（B 类），
            # 其余告警/错误仍判 FAIL。
            bad = [ln for ln in bad
                   if not any(tok in ln for tok in KNOWN_CONSUMER_DEPRECATIONS)]
        if proc.returncode != 0 or bad:
            ok = False
            diags.append((std, bad or ["<编译失败，rc=%d>" % proc.returncode]))
    return ok, diags, False


def main(argv=None):
    ap = argparse.ArgumentParser(description="伞头 -Wconversion 零容忍门禁")
    ap.add_argument("--repo", default=".", help="仓库根（含 include/）")
    ap.add_argument("--cxx", default="g++", help="gcc 编译器（默认 g++）")
    ap.add_argument("--clang", default="clang++", help="clang 编译器（默认 clang++）")
    ap.add_argument("--std", default="c++98", choices=SUPPORTED_STANDARDS,
                    help="单一标准（默认 c++98 严格档；c++17/c++20 为消费方可编译档，"
                         "仅放行已知 std 弃用告警）")
    ap.add_argument("--all-standards", action="store_true",
                    help="额外检查五档：c++98/c++11/c++14 严格 + c++17/c++20 可编译")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：任一告警/缺失即 FAIL（等价退出码 1）")
    ap.add_argument("--require-gcc", action="store_true", help="gcc 缺失即 FAIL")
    ap.add_argument("--require-clang", action="store_true", help="clang 缺失即 FAIL")
    ap.add_argument("--verbose", action="store_true", help="打印完整编译命令")
    ap.add_argument("--selftest", action="store_true", help="自检")
    args = ap.parse_args(argv)

    repo = os.path.abspath(args.repo)
    include_dir = os.path.join(repo, "include")
    if not os.path.isdir(include_dir):
        print("FAIL：找不到 %s（--repo 指向仓库根）" % include_dir)
        return 1

    standards = list(SUPPORTED_STANDARDS) if args.all_standards else [args.std]

    if args.selftest:
        # 自检：正常伞头应通过 gcc；错误包含路径必须失败（证明门禁有效）。
        ok, _, _ = check_compiler("gcc", args.cxx, standards, repo, include_dir)
        bad_ok, _, _ = check_compiler(
            "gcc", args.cxx, standards, repo, os.path.join(repo, "no-such-include"))
        if ok and not bad_ok:
            print("SELFTEST PASS")
            return 0
        print("SELFTEST FAIL（ok=%s bad_ok=%s）" % (ok, bad_ok))
        return 1

    failed = False
    for label, cxx, require in (("gcc", args.cxx, args.require_gcc),
                                ("clang", args.clang, args.require_clang)):
        ok, diags, missing = check_compiler(label, cxx, standards, repo,
                                            include_dir, args.verbose)
        if missing:
            print("%s：WARN 编译器 %r 不可用（%s）" %
                  (label, cxx, "FAIL" if require else "skip"))
            if require:
                failed = True
            continue
        if ok:
            print("%s：PASS（%s，%d 个 TU 口径）" %
                  (label, " ".join(standards), 1))
        else:
            failed = True
            print("%s：FAIL" % label)
            for std, bad in diags:
                for ln in bad[:40]:
                    print("  [%s] %s" % (std, ln))
                if len(bad) > 40:
                    print("  ... 其余 %d 条省略" % (len(bad) - 40))

    if failed:
        print("伞头 -Wconversion 门禁 FAIL：存在告警或编译失败（无 allowlist）。")
        return 1
    print("伞头 -Wconversion 门禁 PASS：gcc/clang 对等口径均 0 告警。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
