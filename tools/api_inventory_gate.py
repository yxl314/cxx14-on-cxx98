#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""API 清单完整性门禁：reference（C++14 标准库面）↔ 本库 cxx14 公开面。

背景
    `tools/api_inventory.py` 提取参考面/目标面 JSON，`tools/api_diff.py` 对账；
    本脚本是二者组合的 CTest 入口：先刷新全部模块 + 伞头清单，再以伞头口径
    判「顶层（命名空间级）API 是否缺失」。C/D 类与参考面噪声在
    `tools/config/api_inventory.json` 的 `exempt_missing` 显式登记
    （理由见 `docs/API分析/api-inventory-exemptions.md`），未登记缺失即 FAIL。

    依赖本机 `clang++` 与 `libclang` Python 绑定（可选分析依赖）。依赖缺失时本
    门禁显式 SKIP（退出 77，CTest `SKIP_RETURN_CODE 77` 记 Skipped）；但依赖
    存在后，工具内部错误、JSON 损坏、参考面/目标面为空等按 FAIL（退出 2）处理，
    不再把所有异常都吞成 SKIP。门禁还会校验：每个非 skip 模块的 target 清单
    必须非空；有标准参考面的模块 reference 清单必须非空；伞头 target 非空。
    这是为了避免“空参考面 ⇒ 没有缺失 ⇒ PASS”的假绿。门禁还会用
    `api_diff --check-report` 校验 `docs/API分析/api-inventory-report.md` 与当前
    清单一致；报告过期同样 FAIL。

用法
    python3 tools/api_inventory_gate.py --repo .
    python3 tools/api_inventory_gate.py --repo . --out-dir build/api-inventory
    python3 tools/api_inventory_gate.py --repo . --list-modules
退出码：0 = PASS；1 = 存在未登记缺失；2 = 用法/检查/清单数据错误；77 = 依赖缺失 SKIP。
"""
from __future__ import print_function

import argparse
import json
import os
import shlex
import shutil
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


def _cxx_driver():
    """返回 CXX 指定的 clang++ 驱动路径（取第一个词，兼容 ccache 包装）。"""
    raw = os.environ.get("CXX", "clang++").strip() or "clang++"
    try:
        parts = shlex.split(raw)
    except ValueError:
        parts = [raw]
    return parts[0] if parts else "clang++"


def _missing_dependency():
    try:
        import api_inventory
    except ImportError:
        return "模块 api_inventory 不可导入"
    if api_inventory._ci is None:  # noqa: SLF001 - 可选依赖探测
        return "libclang Python 绑定缺失（pip install --user libclang）"
    cxx = _cxx_driver()
    if not shutil.which(cxx):
        return "clang++ 不可执行：%s（设置 CXX 或安装 clang）" % cxx
    return ""


def _load_surface(out_dir, name):
    path = os.path.join(out_dir, name + ".json")
    if not os.path.isfile(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return json.load(handle)
    except (OSError, ValueError):
        return None


def _surface_count(payload):
    if not isinstance(payload, dict):
        return 0
    if isinstance(payload.get("count"), int):
        return payload["count"]
    symbols = payload.get("symbols")
    return len(symbols) if isinstance(symbols, list) else 0


def _check_module_surfaces(module, spec, out_dir):
    errors = []
    target = _load_surface(out_dir, module + "-target")
    if target is None:
        errors.append("%s: 缺少 target 清单" % module)
    elif _surface_count(target) <= 0:
        errors.append("%s: target 清单为空" % module)
    if spec.get("std"):
        reference = _load_surface(out_dir, module + "-reference")
        if reference is None:
            errors.append("%s: 缺少 reference 清单" % module)
        elif _surface_count(reference) <= 0:
            errors.append("%s: reference 清单为空" % module)
    return errors


def _check_inventory(out_dir):
    """校验本次清单不是“空面”假绿；返回错误列表（空 = 正常）。"""
    import api_inventory

    try:
        with open(api_inventory.DEFAULT_CONFIG, "r", encoding="utf-8") as handle:
            cfg = json.load(handle)
    except (OSError, ValueError) as exc:
        return ["无法读取清单配置 %s: %s" % (api_inventory.DEFAULT_CONFIG, exc)]
    errors = []
    modules = cfg.get("modules") or {}
    for module in sorted(modules):
        spec = modules[module]
        if spec is None or spec.get("skip"):
            continue
        errors.extend(_check_module_surfaces(module, spec, out_dir))
    umbrella = _load_surface(out_dir, "umbrella-target")
    if umbrella is None:
        errors.append("缺少 umbrella-target 清单")
    elif _surface_count(umbrella) <= 0:
        errors.append("umbrella-target 清单为空")
    return errors


def _run_inventory(repo, out_dir):
    import api_inventory
    rc = api_inventory.main(["--repo", repo, "--out-dir", out_dir])
    if rc != 0:
        return rc
    return api_inventory.main(["--repo", repo, "--out-dir", out_dir, "--umbrella"])


def _run_diff(repo, out_dir):
    import api_diff
    return api_diff.main(["--repo", repo, "--out-dir", out_dir,
                          "--umbrella", "--gate",
                          "--report", api_diff.REPORT_REL,
                          "--check-report"])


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
    if os.path.isabs(args.out_dir):
        out_dir = args.out_dir
    else:
        out_dir = os.path.join(repo, args.out_dir)
    try:
        rc = _run_inventory(repo, out_dir)
        if rc != 0:
            print("api_inventory rc=%d" % rc, file=sys.stderr)
            return 2
        inventory_errors = _check_inventory(out_dir)
        if inventory_errors:
            print("ERROR: API 清单数据异常（空面/缺文件，按 FAIL 处理）：",
                  file=sys.stderr)
            for item in inventory_errors:
                print("  - %s" % item, file=sys.stderr)
            return 2
        rc = _run_diff(repo, out_dir)
    except SystemExit as exc:
        print("api gate SystemExit: %s" % exc, file=sys.stderr)
        return 2
    except (ImportError, OSError) as exc:
        # 仅可选依赖/驱动缺失属于 SKIP；工具内部错误不能伪装成跳过。
        print("SKIP: 工具环境不可用（%s）" % exc)
        return 77
    except Exception as exc:  # noqa: BLE001 - 工具内部错误按 FAIL
        print("ERROR: API 清单门禁内部错误（%s）；按失败处理，不 SKIP" % exc,
              file=sys.stderr)
        return 2
    if rc == 0:
        print("API INVENTORY GATE PASS")
        return 0
    print("API INVENTORY GATE FAIL", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
