#!/usr/bin/env python3
"""显式 SKIP 占位用例。

在特定平台条件下不运行某个门禁/用例时，仍注册同名用例并打印可审计原因：
退出码 77，配合 CTest 的 ``SKIP_RETURN_CODE 77`` 记为 Skipped，既不伪造全绿，
也不记为 Failed（``ctest -V`` / LastTest.log 可见原因）。

这不是放行通道：真实门禁在适用平台上照常注册并运行；本脚本只在显式的平台
条件下替代注册，跳过原因由调用方通过参数固定。
"""
import argparse
import sys

from gate.selftest import SelfChecks


def _emit(text: str) -> None:
    """locale 免疫输出：直接写 UTF-8 字节（非 UTF-8 locale 下也不抛
    UnicodeEncodeError；无法解码的字符用 backslashreplace 转义）。"""
    data = (text + "\n").encode("utf-8", "backslashreplace")
    buf = getattr(sys.stdout, "buffer", None)
    if buf is not None:
        buf.write(data)
    else:
        sys.stdout.write(data.decode("ascii", "backslashreplace"))
    sys.stdout.flush()


def _build_parser():
    ap = argparse.ArgumentParser(description="显式 SKIP 占位用例（退出码 77）")
    ap.add_argument("--name", default="", help="被跳过的门禁/用例名（仅用于打印）")
    ap.add_argument("--reason", default="", help="可审计的跳过原因")
    ap.add_argument("--selftest", action="store_true",
                    help="参数解析自检（不输出 SKIP）")
    return ap


def _reason_ok(reason):
    return bool((reason or "").strip())


def selftest():
    """自检：name/reason 解析与 reason 必填约束。"""
    checks = SelfChecks()
    parser = _build_parser()
    args = parser.parse_args(["--name", "demo", "--reason", "缺工具"])
    checks.expect("解析 name/reason",
                  args.name == "demo" and args.reason == "缺工具")
    checks.expect("空/空白 reason 必须被拒绝",
                  not _reason_ok("") and not _reason_ok("  ")
                  and _reason_ok("r"))
    return checks.report("name/reason 解析 + 空 reason 检出")


def main() -> int:
    parser = _build_parser()
    args = parser.parse_args()
    if args.selftest:
        return selftest()
    if not _reason_ok(args.reason):
        parser.error("the following arguments are required: --reason")
    name = args.name or "(未命名)"
    _emit("SKIP %s: %s" % (name, args.reason))
    return 77


if __name__ == "__main__":
    sys.exit(main())
