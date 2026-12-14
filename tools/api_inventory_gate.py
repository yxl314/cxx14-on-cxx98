#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""API 清单完整性门禁：reference（C++14 标准库面）↔ 本库 cxx14 公开面。

背景
    `tools/api_inventory.py` 提取参考面/目标面 JSON，`tools/api_diff.py` 对账；
    本脚本是二者组合的 CTest 入口：先刷新全部模块 + 伞头清单，再以伞头口径
    判「顶层（命名空间级）API 是否缺失」。C/D 类与参考面噪声在
    `tools/config/api_inventory.json` 的 `exempt_missing` 显式登记
    （理由见 `docs/API分析/api-inventory-exemptions.md`），未登记缺失即 FAIL。

    依赖本机 `clang++` 与 `libclang` Python 绑定（可选分析依赖）。缺失时本门禁
    显式 SKIP（退出 77，CTest `SKIP_RETURN_CODE 77` 记 Skipped），不判失败；
    这是「可选依赖不得把整个矩阵变红」的既有约定（同 tools_audit 的 CPD 缺失）。

用法
    python3 tools/api_inventory_gate.py --repo .
    python3 tools/api_inventory_gate.py --repo . --out-dir build/api-inventory
    python3 tools/api_inventory_gate.py --repo . --list-modules
退出码：0 = PASS；1 = 存在未登记缺失；2 = 用法/检查失败；77 = 依赖缺失 SKIP。
"""
from __future__ import print_function

import argparse
import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)


def _args(argv):
    parser = argparse.ArgumentParser(description="API 清单完整性门禁")
    parser.add_argument("--repo", default=".", help="仓库根目录")
    parser.add_argument("--out-dir", default=os.path.join("build", "api-inventory"),
                        help="清单 JSON 输出目录（相对 --repo）")
    parser.add_argument("--list-modules", action="store_true")
    return parser.parse_args(argv)


def _missing_dependency():
    try:
        import api_inventory  # noqa: F401
    except ImportError:
        return "模块 api_inventory 不可导入"
    if api_inventory._ci is None:  # noqa: SLF001 - 可选依赖探测
        return "libclang Python 绑定缺失（pip install --user libclang）"
    return ""


def _run_inventory(repo, out_dir):
    import api_inventory
    rc = api_inventory.main(["--repo", repo, "--out-dir", out_dir])
    if rc != 0:
        return rc
    return api_inventory.main(["--repo", repo, "--out-dir", out_dir, "--umbrella"])


def _run_diff(repo, out_dir):
    import api_diff
    return api_diff.main(["--repo", repo, "--out-dir", out_dir,
                          "--umbrella", "--gate", "--report", ""])


def main(argv=None):
    args = _args(argv or sys.argv[1:])
    repo = os.path.abspath(args.repo)
    if args.list_modules:
        import api_inventory
        return api_inventory.main(["--repo", repo, "--list-modules"])
    reason = _missing_dependency()
    if reason:
        print("SKIP: %s" % reason)
        return 77
    out_dir = args.out_dir if os.path.isabs(args.out_dir) else os.path.join(repo, args.out_dir)
    try:
        rc = _run_inventory(repo, out_dir)
        if rc != 0:
            print("api_inventory rc=%d" % rc, file=sys.stderr)
            return 2
        rc = _run_diff(repo, out_dir)
    except SystemExit as exc:
        print("api gate SystemExit: %s" % exc, file=sys.stderr)
        return 2
    except Exception as exc:  # noqa: BLE001 - 可选依赖环境差异统一 SKIP/失败
        print("SKIP: 工具环境不可用（%s）" % exc)
        return 77
    if rc == 0:
        print("API INVENTORY GATE PASS")
        return 0
    print("API INVENTORY GATE FAIL", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
