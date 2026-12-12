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


def _emit(text: str) -> None:
    """locale 免疫输出：直接写 UTF-8 字节（非 UTF-8 locale 下也不抛
    UnicodeEncodeError；无法解码的字符用 backslashreplace 转义）。"""
    data = (text + "\n").encode("utf-8", "backslashreplace")
    buf = getattr(sys.stdout, "buffer", None)
    if buf is not None:
        buf.write(data)
    else:  # 极端情况：无 binary buffer 时转义为 ASCII
        sys.stdout.write(data.decode("ascii", "backslashreplace"))
    sys.stdout.flush()


def main() -> int:
    ap = argparse.ArgumentParser(description="CTest 显式 SKIP 占位用例")
    ap.add_argument("--gate", default="", help="被跳过的门禁/用例名（仅用于打印）")
    ap.add_argument("--reason", required=True, help="可审计的跳过原因")
    ap.add_argument("--pass", dest="pass_rc", action="store_true",
                    help="旧 CTest（<3.9）无 SKIP_RETURN_CODE 时退出 0（显式打印"
                         " SKIP 原因；项目既有 tools_audit --cpd-missing-ok 先例）")
    args = ap.parse_args()
    name = args.gate or "(未命名)"
    _emit("SKIP %s: %s" % (name, args.reason))
    if args.pass_rc:
        _emit("SKIP %s: 旧 CTest 无 SKIP_RETURN_CODE，按项目约定退出 0"
              "（显式原因可审计）" % name)
    return 0 if args.pass_rc else 77


if __name__ == "__main__":
    sys.exit(main())
