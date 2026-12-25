#!/usr/bin/env python3
"""API 清单对账（reference vs target）：输出缺失/多余/签名不一致报告。

背景
    `gates/header_invocation/api_inventory.py` 分别提取 C++14 标准库参考面（`std`）与本库目标面
    （`cxx14`）的符号 JSON；本工具按模块对账，回答三个问题：

        1. 参考面有、目标面没有 → **可能漏模拟**（missing）；
        2. 目标面有、参考面没有 → **扩展或多余**（extra，可为 `move`/`variadic`
           等本库扩展，也可暴露内部实现误入公开面）；
        3. 两边同名但签名/种类不同 → **模拟偏差**（mismatch）。

    预期缺失（C/D 类）与预期扩展由 `gates/header_invocation/config/api_inventory.json` 的
    `exempt_missing` / `allowed_extra` 显式登记。`--gate` 默认只判顶层 missing；
    `--strict-extra` / `--strict-mismatch` 可把顶层 extra / mismatch 也纳入 FAIL。
    类成员级差异只报告、不参与门禁（v1 口径）。
    `--report` 生成 `docs/API分析/api-inventory-report.md`。

用法
    python3 gates/header_invocation/api_diff.py --repo .                       # 报告模式（不判失败）
    python3 gates/header_invocation/api_diff.py --repo . --module atomic       # 单模块
    python3 gates/header_invocation/api_diff.py --repo . --json                # JSON 摘要
    python3 gates/header_invocation/api_diff.py --repo . --gate                # 门禁模式（顶层 missing）
    python3 gates/header_invocation/api_diff.py --repo . --gate --strict-extra --strict-mismatch
    python3 gates/header_invocation/api_diff.py --repo . --check-report        # 校验报告不陈旧
退出码：0 = 通过/仅报告；1 = 门禁失败（按启用的 strict 口径）；
        2 = 用法/输入/清单数据错误（先跑 api_inventory.py）。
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


class _DataError(Exception):
    """清单数据缺失/为空：按 FAIL 处理，不能被当成 extension/无差异。"""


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


def _kind_compatible(ref_kind, tgt_kind):
    """同名符号的 kind 兼容性；class/function 同名不算“已提供”。

    enum↔class 是 C++98 模拟 scoped enum 的已知形态（例如 future_errc /
    future_status / launch 用 struct + _enum 包装），属于同一 API 的表示差异。
    """
    if ref_kind == tgt_kind:
        return True
    if {ref_kind, tgt_kind} == {"enum", "class"}:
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
    miss_names = _name_kinds(missing_src)
    missing, exempt = [], 0
    for key in sorted(ref):
        name, kind = key
        if key in missing_src:
            continue
        kinds = miss_names.get(name, ())
        if any(_kind_compatible(kind, tgt_kind) for tgt_kind in kinds):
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
        if key in ref:
            continue
        kinds = ref_names.get(name, ())
        if any(_kind_compatible(ref_kind, kind) for ref_kind in kinds):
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
    if not ref_payload.get("symbols"):
        raise _DataError("%s 的 reference 清单为空" % module)
    if not tgt_payload.get("symbols"):
        raise _DataError("%s 的 target 清单为空" % module)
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
    try:
        return _load_json(path)
    except (OSError, ValueError) as exc:
        raise _DataError("无法读取 %s: %s" % (path, exc))


def _report_markdown(results, repo):
    lines = ["# API 清单对账报告（reference vs target）", "",
             "> 由 `gates/header_invocation/api_inventory.py` + "
             "`gates/header_invocation/api_diff.py` 生成；"
             "reference = 仓库内 vendored GCC 6.4 C++14 头，"
             "target = `cxx14` C++98 公开头。",
             "> 缺失=可能漏模拟（C/D 需在配置中登记豁免）；多余=扩展或内部名泄漏；"
             "签名偏差=同名不同签名。",
             "> **v1 口径**：默认门禁只判**顶层 missing**；`--strict-extra` / "
             "`--strict-mismatch` 可把顶层 extra / mismatch 也纳入 FAIL；"
             "类成员级（含继承/using 展开）仅报告、暂不判失败；"
             "`move`/`variadic` 为本库扩展，无参考面。",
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
    parser.add_argument("--gate", action="store_true",
                        help="门禁模式（默认只判顶层 missing）")
    parser.add_argument("--strict-extra", action="store_true",
                        help="门禁模式额外把顶层未登记 extra 判 FAIL")
    parser.add_argument("--strict-mismatch", action="store_true",
                        help="门禁模式额外把顶层签名 mismatch 判 FAIL")
    parser.add_argument("--umbrella", action="store_true",
                        help="用 umbrella-target.json 判缺失（跨模块归属不误报）")
    parser.add_argument("--report", default=REPORT_REL,
                        help="Markdown 报告路径（相对 --repo；空串表示不写）")
    parser.add_argument("--check-report", action="store_true",
                        help="不写报告，校验 --report 文件与当前清单生成内容一致")
    return parser.parse_args(argv)


def _load_umbrella(repo, out_dir):
    path = os.path.join(repo, out_dir, "umbrella-target.json")
    if not os.path.isfile(path):
        return None
    try:
        return _load_json(path)
    except (OSError, ValueError) as exc:
        raise _DataError("无法读取 %s: %s" % (path, exc))


def _collect_results(cfg, repo, modules, out_dir, umbrella=None):
    results = []
    for module in modules:
        spec = cfg["modules"].get(module)
        if not spec or spec.get("skip"):
            continue
        ref = _load_surface(repo, module, "reference", out_dir)
        tgt = _load_surface(repo, module, "target", out_dir)
        if tgt is None:
            raise _DataError("缺少 %s 的 target 清单 JSON；"
                             "先运行 gates/header_invocation/api_inventory.py" % module)
        if not tgt.get("symbols"):
            raise _DataError("%s 的 target 清单为空" % module)
        if ref is None:
            if spec.get("std"):
                raise _DataError("缺少 %s 的 reference 清单 JSON；"
                                 "先运行 gates/header_invocation/api_inventory.py" % module)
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


def _gate_reasons(res, args):
    reasons = []
    if res["top_missing"]:
        reasons.append("顶层 missing=%d" % len(res["top_missing"]))
    if getattr(args, "strict_extra", False) and res["top_extra"]:
        reasons.append("顶层 extra=%d" % len(res["top_extra"]))
    if getattr(args, "strict_mismatch", False) and res["top_mismatch"]:
        reasons.append("顶层 mismatch=%d" % len(res["top_mismatch"]))
    return reasons


def _emit_report(results, args, repo):
    if getattr(args, "check_report", False):
        if not args.report:
            print("ERROR: --check-report 需要非空 --report", file=sys.stderr)
            return 2
        path = os.path.join(repo, args.report)
        if not os.path.isfile(path):
            print("REPORT CHECK FAIL: 缺少报告 %s" % path, file=sys.stderr)
            return 1
        content = _report_markdown(results, repo)
        try:
            with open(path, "r", encoding="utf-8") as handle:
                existing = handle.read()
        except OSError as exc:
            print("REPORT CHECK FAIL: 无法读取 %s（%s）" % (path, exc),
                  file=sys.stderr)
            return 2
        if content != existing:
            print("REPORT CHECK FAIL: %s 与当前清单不一致；"
                  "重新运行 api_diff.py --report 刷新" % path, file=sys.stderr)
            return 1
        print("report check PASS: %s" % path)
    elif args.report:
        path = os.path.join(repo, args.report)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write(_report_markdown(results, repo))
        print("report -> %s" % path, file=sys.stderr if args.json else sys.stdout)
    return 0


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
    report_rc = _emit_report(results, args, repo)
    if report_rc:
        return report_rc
    if args.gate:
        bad = []
        for res in results:
            reasons = _gate_reasons(res, args)
            if reasons:
                bad.append((res["module"], reasons))
        if bad:
            print("GATE FAIL: %d 个模块存在未登记差异" % len(bad),
                  file=sys.stderr)
            for module, reasons in bad:
                print("  %-12s %s" % (module, "；".join(reasons)),
                      file=sys.stderr)
            return 1
        print("GATE PASS")
    return 0


def main(argv=None):
    args = _parse_args(argv or sys.argv[1:])
    repo = os.path.abspath(args.repo)
    try:
        cfg = _load_json(os.path.abspath(args.config))
        modules = args.module or sorted(cfg["modules"])
        umbrella = _load_umbrella(repo, args.out_dir) if args.umbrella else None
        if args.umbrella and umbrella is None:
            raise _DataError("缺少 umbrella-target.json；"
                             "先运行 api_inventory.py --umbrella")
        results = _collect_results(cfg, repo, modules, args.out_dir, umbrella)
    except _DataError as exc:
        print("ERROR: %s" % exc, file=sys.stderr)
        return 2
    except (OSError, ValueError) as exc:
        print("ERROR: 无法读取清单/配置（%s）" % exc, file=sys.stderr)
        return 2
    return _emit(results, args, repo)


if __name__ == "__main__":
    sys.exit(main())
