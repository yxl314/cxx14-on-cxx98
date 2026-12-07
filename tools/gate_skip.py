#!/usr/bin/env python3
"""显式 SKIP 占位用例（CTest `SKIP_RETURN_CODE 77`）。

用途（task-55）：某些门禁/用例在特定平台**不可运行**（例如 MSVC 上 GCC
testsuite 无运行环境、cl 诊断本地化使英文 NEG-EXPECT 不可移植、sync 内建
原子后端在 MSVC 不存在）。此时仍注册同名 CTest 用例并打印可审计原因，
退出码 77 + `SKIP_RETURN_CODE 77` → CTest 记 "Skipped"（既不是 Passed 也
不是 Failed，不会伪造全绿；`ctest -V` 或 LastTest.log 可见原因）。

这不是放行通道：真实门禁在适用平台上照常注册并真跑；本脚本只在
`if(MSVC)` 等显式平台条件下替代注册，原因由 CMake 传参固定、可审计。
"""
import argparse
import sys


def main() -> int:
    ap = argparse.ArgumentParser(description="CTest 显式 SKIP 占位用例")
    ap.add_argument("--gate", default="", help="被跳过的门禁/用例名（仅用于打印）")
    ap.add_argument("--reason", required=True, help="可审计的跳过原因")
    args = ap.parse_args()
    name = args.gate or "(未命名)"
    sys.stdout.write("SKIP %s: %s\n" % (name, args.reason))
    sys.stdout.flush()
    return 77


if __name__ == "__main__":
    sys.exit(main())
