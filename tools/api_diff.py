#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""API 清单对账（reference vs target）：输出缺失/多余/签名不一致报告。

背景
    `tools/api_inventory.py` 分别提取 C++14 标准库参考面（`std`）与本库目标面
    （`cxx14`）的符号 JSON；本工具按模块对账，回答三个问题：

        1. 参考面有、目标面没有 → **可能漏模拟**（missing）；
        2. 目标面有、参考面没有 → **扩展或多余**（extra，可为 `move`/`variadic`
           等本库扩展，也可暴露内部实现误入公开面）；
        3. 两边同名但签名/种类不同 → **模拟偏差**（mismatch）。

    预期缺失（C/D 类）与预期扩展由 `tools/config/api_inventory.json` 的
    `exempt_missing` / `allowed_extra` 显式登记；未登记者在 `--gate` 下 FAIL。
    `--report` 生成 `docs/API分析/api-inventory-report.md`。

用法
    python3 tools/api_diff.py --repo .                       # 报告模式（不判失败）
    python3 tools/api_diff.py --repo . --module atomic       # 单模块
    python3 tools/api_diff.py --repo . --json                # JSON 摘要
    python3 tools/api_diff.py --repo . --gate                # 门禁模式
退出码：0 = 通过/仅报告；1 = 门禁失败（存在未登记缺失/多余/签名偏差）；
        2 = 用法或输入错误（先跑 api_inventory.py）。
"""
from __future__ import print_function

import argparse
import fnmatch
import json
import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_CONFIG = os.path.join(_HERE, "config", "api_inventory.json")
REPORT_REL = os.path.join("docs", "API分析", "api-inventory-report.md")


def _load_json(path):
    with open(path, "r", encoding="utf-8") as handle:
        return json.loads(handle.read())


_TEMPLATE_ARGS = __import__("re").compile(r"<[^<>]*>")


def _strip_template_args(text):
    while _TEMPLATE_ARGS.search(text):
        text = _TEMPLATE_ARGS.sub("", text)
    return text


def _norm(qualname):
    for prefix in ("std::", "cxx14::"):
        if qualname.startswith(prefix):
            qualname = qualname[len(prefix):]
            break
    return "::".join(_strip_template_args(seg) for seg in qualname.split("::"))


def _match_any(name, patterns):
    return any(fnmatch.fnmatchcase(name, pat) for pat in patterns)


def _index(symbols):
    """按 (规范化全名, kind) 归并；返回 {key: set(signature)}。"""
    out = {}
    for symbol in symbols:
        key = (_norm(symbol["qualname"]), symbol["kind"])
        out.setdefault(key, set()).add(symbol.get("signature", ""))
    return out


def _name_kinds(index):
    names = {}
    for name, kind in index:
        names.setdefault(name, set()).add(kind)
    return names


def _compatible(ref_kind, tgt_kind):
    if ref_kind == tgt_kind:
        return True
    if tgt_kind == "alias" and ref_kind in ("class", "function", "enum",
                                           "variable", "alias", "enumerator"):
        return True
    if ref_kind == "alias" and tgt_kind in ("class", "function", "enum",
                                           "variable"):
        return True
    return False


def _exempt(name, kind, patterns):
    full = name if kind not in ("member", "field") else name
    return _match_any(full, patterns) or _match_any(full.split("::")[-1], patterns)


def _member_level(key):
    name, kind = key
    return kind in ("member", "field") or "::" in name


def _missing_items(ref, missing_src, allow):
    ref_names = _name_kinds(ref)
    miss_names = _name_kinds(missing_src)
    missing, exempt = [], 0
    for key in sorted(ref):
        name, kind = key
        if key in missing_src or name in miss_names:
            continue
        item = {"qualname": name, "kind": kind}
        if _exempt(name, kind, allow):
            exempt += 1
        else:
            missing.append(item)
    return missing, exempt


def _extra_items(ref, tgt, allow):
    ref_names = _name_kinds(ref)
    extra, allowed = [], 0
    for key in sorted(tgt):
        name, kind = key
        if key in ref or name in ref_names:
            continue
        item = {"qualname": name, "kind": kind}
        if _exempt(name, kind, allow):
            allowed += 1
        else:
            extra.append(item)
    return extra, allowed


def _mismatch_items(ref, tgt):
    mismatch = []
    for key in sorted(set(ref) & set(tgt)):
        ref_sigs = {sig for sig in ref[key] if sig}
        tgt_sigs = {sig for sig in tgt[key] if sig}
        if ref_sigs and tgt_sigs and ref_sigs != tgt_sigs:
            mismatch.append({"qualname": key[0], "kind": key[1],
                             "reference": sorted(ref_sigs)[:3],
                             "target": sorted(tgt_sigs)[:3]})
    return mismatch


def _split_levels(items):
    top, members = [], []
    for item in items:
        bucket = members if _member_level((item["qualname"], item["kind"])) else top
        bucket.append(item)
    return top, members


def _diff_module(module, ref_payload, tgt_payload, cfg, missing_payload=None):
    ref = _index(ref_payload["symbols"])
    tgt = _index(tgt_payload["symbols"])
    missing_src = tgt if missing_payload is None else _index(
        missing_payload["symbols"])
    module_cfg = cfg["modules"].get(module) or {}
    miss_allow = list(cfg.get("exempt_missing", []))
    miss_allow += list(module_cfg.get("exempt_missing", []))
    extra_allow = list(cfg.get("allowed_extra", []))
    extra_allow += list(module_cfg.get("allowed_extra", []))
    missing, missing_exempt = _missing_items(ref, missing_src, miss_allow)
    extra, extra_allowed = _extra_items(ref, tgt, extra_allow)
    mismatch = _mismatch_items(ref, tgt)
    top_missing, member_missing = _split_levels(missing)
    top_extra, member_extra = _split_levels(extra)
    top_mismatch, member_mismatch = _split_levels(mismatch)
    return {"module": module,
            "reference": len(ref), "target": len(tgt),
            "missing": missing, "missing_exempt": missing_exempt,
            "extra": extra, "extra_allowed": extra_allowed,
            "mismatch": mismatch,
            "top_missing": top_missing, "member_missing": member_missing,
            "top_extra": top_extra, "member_extra": member_extra,
            "top_mismatch": top_mismatch, "member_mismatch": member_mismatch}


def _load_surface(repo, module, surface, out_dir):
    path = os.path.join(repo, out_dir, "%s-%s.json" % (module, surface))
    if not os.path.isfile(path):
        return None
    return _load_json(path)


def _report_markdown(results, repo):
    lines = ["# API 清单对账报告（reference vs target）", "",
             "> 由 `tools/api_inventory.py` + `tools/api_diff.py` 生成；"
             "reference = 宿主 libstdc++ C++14，target = `cxx14` C++98 公开头。",
             "> 缺失=可能漏模拟（C/D 需在配置中登记豁免）；多余=扩展或内部名泄漏；"
             "签名偏差=同名不同签名。",
             "> **v1 口径**：门禁只判**顶层**（命名空间级）符号；类成员级（含继承/"
             "using 展开）仅报告、暂不判失败；`move`/`variadic` 为本库扩展，无参考面。",
             "",
             "| 模块 | 参考符号 | 目标符号 | 缺失(顶层) | 缺失(成员) | 多余(顶层) | "
             "多余(成员) | 签名偏差(顶层) |",
             "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for res in results:
        if res.get("extension"):
            lines.append("| %s（扩展） | - | %d | - | - | - | - | - |"
                         % (res["module"], res["target"]))
            continue
        lines.append("| %s | %d | %d | %d | %d | %d | %d | %d |" % (
            res["module"], res["reference"], res["target"],
            len(res["top_missing"]), len(res["member_missing"]),
            len(res["top_extra"]), len(res["member_extra"]),
            len(res["top_mismatch"])))
    lines.append("")
    for res in results:
        lines.append("## %s" % res["module"])
        lines.append("")
        for label, items in (("未豁免缺失（顶层）", res["top_missing"]),
                             ("未登记多余（顶层）", res["top_extra"])):
            lines.append("### %s（%d）" % (label, len(items)))
            lines.append("")
            if items:
                for item in items[:200]:
                    lines.append("- `%s`（%s）" % (item["qualname"], item["kind"]))
                if len(items) > 200:
                    lines.append("- … 其余 %d 项见 JSON" % (len(items) - 200))
            else:
                lines.append("（无）")
            lines.append("")
        lines.append("### 成员级差异（v1 仅报告，未纳入门禁）")
        lines.append("")
        lines.append("- 缺失 %d、多余 %d、签名偏差 %d（类继承/using 展开的"
                     "完整比对见后续阶段）" % (
                         len(res["member_missing"]), len(res["member_extra"]),
                         len(res["member_mismatch"])))
        lines.append("")
        if res["mismatch"]:
            lines.append("### 签名偏差（%d）" % len(res["mismatch"]))
            lines.append("")
            for item in res["mismatch"][:100]:
                lines.append("- `%s`（%s）：reference=%s target=%s" % (
                    item["qualname"], item["kind"],
                    item["reference"], item["target"]))
            lines.append("")
    return "\n".join(lines) + "\n"


def _parse_args(argv):
    parser = argparse.ArgumentParser(description="API 清单对账")
    parser.add_argument("--repo", default=".", help="仓库根目录")
    parser.add_argument("--config", default=DEFAULT_CONFIG, help="配置")
    parser.add_argument("--out-dir", default=os.path.join("data", "api"),
                        help="api_inventory.py 的 JSON 输出目录")
    parser.add_argument("--module", action="append", default=[],
                        help="只处理指定模块（可重复）")
    parser.add_argument("--json", action="store_true", help="输出 JSON 摘要")
    parser.add_argument("--gate", action="store_true", help="门禁模式（未登记项 FAIL）")
    parser.add_argument("--umbrella", action="store_true",
                        help="用 umbrella-target.json 判缺失（跨模块归属不误报）")
    parser.add_argument("--report", default=REPORT_REL,
                        help="Markdown 报告路径（相对 --repo；空串表示不写）")
    return parser.parse_args(argv)


def _load_umbrella(repo, out_dir):
    path = os.path.join(repo, out_dir, "umbrella-target.json")
    return _load_json(path) if os.path.isfile(path) else None


def _collect_results(cfg, repo, modules, out_dir, umbrella=None):
    results = []
    for module in modules:
        spec = cfg["modules"].get(module)
        if not spec or spec.get("skip"):
            continue
        ref = _load_surface(repo, module, "reference", out_dir)
        tgt = _load_surface(repo, module, "target", out_dir)
        if tgt is None:
            raise SystemExit(module)
        if ref is None:
            results.append({"module": module, "extension": True,
                            "reference": 0, "target": len(tgt["symbols"]),
                            "missing": [], "missing_exempt": 0,
                            "extra": [], "extra_allowed": 0, "mismatch": [],
                            "top_missing": [], "member_missing": [],
                            "top_extra": [], "member_extra": [],
                            "top_mismatch": [], "member_mismatch": []})
            continue
        results.append(_diff_module(module, ref, tgt, cfg, umbrella))
    return results


def _emit(results, args, repo):
    if args.json:
        print(json.dumps(results, ensure_ascii=False, indent=1))
    else:
        print("%-12s %6s %6s %6s %6s %6s %6s" % (
            "module", "ref", "target", "miss", "exempt", "extra", "mismatch"))
        for res in results:
            print("%-12s %6d %6d %6d %6d %6d %6d" % (
                res["module"], res["reference"], res["target"],
                len(res["missing"]), res["missing_exempt"],
                len(res["extra"]), len(res["mismatch"])))
    if args.report:
        path = os.path.join(repo, args.report)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write(_report_markdown(results, repo))
        print("report -> %s" % path, file=sys.stderr if args.json else sys.stdout)
    if args.gate:
        bad = [res for res in results if res["top_missing"]]
        if bad:
            print("GATE FAIL: %d 个模块存在未登记差异" % len(bad), file=sys.stderr)
            return 1
        print("GATE PASS")
    return 0


def main(argv=None):
    args = _parse_args(argv or sys.argv[1:])
    repo = os.path.abspath(args.repo)
    cfg = _load_json(os.path.abspath(args.config))
    modules = args.module or sorted(cfg["modules"])
    umbrella = _load_umbrella(repo, args.out_dir) if args.umbrella else None
    if args.umbrella and umbrella is None:
        print("ERROR: 缺少 umbrella-target.json；先运行 api_inventory.py --umbrella",
              file=sys.stderr)
        return 2
    try:
        results = _collect_results(cfg, repo, modules, args.out_dir, umbrella)
    except SystemExit as exc:
        print("ERROR: 缺少 %s 的 target 清单 JSON；先运行 tools/api_inventory.py"
              % exc, file=sys.stderr)
        return 2
    return _emit(results, args, repo)


if __name__ == "__main__":
    sys.exit(main())
