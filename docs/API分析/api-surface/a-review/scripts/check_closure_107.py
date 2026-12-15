#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""1.0.7 A 类复审闭合校验（task-13）。

输入（只读）：
  classification/{core,runtime,meta-extensions,bitset}.csv  1.0.3 冻结分类
  b-actions/{core,runtime,meta-extensions}.csv              1.0.5 处置（upgrade-A）
  a-review/{core,runtime,meta-extensions}.csv               1.0.7 逐 A 行复审

校验：
  1) A 行全集闭合：a-review 行数 = 冻结 A + 1.0.5 upgrade-A = 1482；
     逐行映射（core 按 multiset、runtime 按 row_id、meta 按 source_file+source_row），
     无重复、无遗漏、无未映射行。
  2) 每行 review_result/action/evidence 非空，review_result ∈ {pass, fixed, downgrade-b}；
     final A/B 与 review_result 自洽（fixed/pass → A；downgrade-b → B 且 prior_class=A）。
  3) 统计 1482 = pass + fixed + downgraded，并给出 1.0.7 A/B/C/D 口径。

输出：统计 JSON（--json）与人类可读报告；退出码 0=PASS，1=FAIL。
"""
import argparse
import csv
import json
import os
import re
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
REVIEW_DIR = os.path.dirname(HERE)
SURFACE_DIR = os.path.dirname(REVIEW_DIR)
REPO = os.path.abspath(os.path.join(SURFACE_DIR, "..", "..", ".."))

FROZEN = {
    "core": os.path.join(SURFACE_DIR, "classification", "core.csv"),
    "runtime": os.path.join(SURFACE_DIR, "classification", "runtime.csv"),
    "meta-extensions": os.path.join(SURFACE_DIR, "classification", "meta-extensions.csv"),
    "bitset": os.path.join(SURFACE_DIR, "classification", "bitset.csv"),
}
ACTIONS = {k: os.path.join(SURFACE_DIR, "b-actions", k + ".csv") for k in FROZEN}
REVIEW = {k: os.path.join(REVIEW_DIR, k + ".csv") for k in FROZEN}
RESULT_ENUM = {"pass": "A", "fixed": "A", "downgrade-b": "B"}


def read_csv(path):
    with open(path, encoding="utf-8", newline="") as fh:
        return list(csv.DictReader(fh))


def ensure(cond, msg, failures):
    if not cond:
        failures.append(msg)


def frozen_rows(group):
    """返回 [(seq, row)]，seq 为该冻结 CSV 的稳定定位号。

    core：文件行号（header=1，与 b-actions/core.csv 的 core_csv_row 一致）；
    runtime/meta-extensions/bitset：1 起数据行号（与 b-actions row_id / row_id 的
    bitset-N 前缀 N 一致）。
    """
    path = FROZEN[group]
    rows = read_csv(path)
    if group == "core":
        return [(i + 2, r) for i, r in enumerate(rows)]
    return [(i + 1, r) for i, r in enumerate(rows)]


def upgrade_a_rows():
    """1.0.5 upgrade-A 定位；返回 {group: set(seq)}。"""
    out = {"core": set(), "runtime": set(), "meta-extensions": set()}
    for r in read_csv(ACTIONS["core"]):
        if r["disposition"] == "upgrade-A":
            out["core"].add(int(r["core_csv_row"]))
    for r in read_csv(ACTIONS["runtime"]):
        if "升级" in r["disposition"]:
            out["runtime"].add(int(r["row_id"]))
    for r in read_csv(ACTIONS["meta-extensions"]):
        if r["disposition"].startswith("升级"):
            prefix, num = r["row_id"].split("-")
            out["meta-extensions" if prefix == "bitset" else prefix].add(int(num))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", help="把统计结果写入该 JSON 文件")
    args = ap.parse_args()
    failures = []

    frozen = {g: frozen_rows(g) for g in FROZEN}
    upgrades = upgrade_a_rows()
    frozen_class = {g: {seq: r["class"] for seq, r in rows} for g, rows in frozen.items()}
    frozen_lookup = {g: dict(rows) for g, rows in frozen.items()}

    # ---- 1) 冻结 A + upgrade-A = 1482 期望定位集合 -----------------------
    expected = {}
    for g in ["core", "runtime"]:
        expected[g] = [seq for seq, r in frozen[g] if r["class"] == "A"] + sorted(upgrades[g])
    expected["meta-extensions"] = (
        [seq for seq, r in frozen["meta-extensions"] if r["class"] == "A"]
        + [seq for seq, r in frozen["bitset"] if r["class"] == "A"]
        + sorted(upgrades["meta-extensions"])
    )
    meta_seq_kind = {}
    for seq, r in frozen["meta-extensions"]:
        meta_seq_kind[("classification/meta-extensions.csv", seq)] = r
    for seq, r in frozen["bitset"]:
        meta_seq_kind[("classification/bitset.csv", seq)] = r

    # ---- 2) a-review 行：完整性与映射 ------------------------------------
    review = {g: read_csv(REVIEW[g]) for g in ["core", "runtime", "meta-extensions"]}
    totals = Counter()
    per_group = {}
    final_class = Counter()
    downgraded = []
    mapped_meta = set()
    mapped_runtime = set()

    for group in ["core", "runtime", "meta-extensions"]:
        rows = review[group]
        stats = Counter()
        for idx, r in enumerate(rows, 2):
            totals["rows"] += 1
            loc = "a-review/%s.csv:%d" % (group, idx)
            rr = (r.get("review_result") or "").strip().lower()
            stats[rr] += 1
            totals[rr] += 1
            ensure(rr in RESULT_ENUM, "%s 非法 review_result=%r" % (loc, r.get("review_result")), failures)
            for col in ("action", "evidence"):
                ensure((r.get(col) or "").strip(), "%s 空 %s" % (loc, col), failures)
            cls = (r.get("class") or "").strip().upper()
            ensure(cls == RESULT_ENUM.get(rr, "?"), "%s class=%r 与 review_result=%r 不自洽" % (loc, cls, rr), failures)
            final_class[cls] += 1
            if rr == "downgrade-b":
                downgraded.append((group, r, loc))

        # 映射校验
        if group == "core":
            got = Counter((r.get("module", "").strip(), r.get("qualname", "").strip()) for r in rows)
            exp = Counter()
            for seq in expected["core"]:
                fr = frozen_lookup["core"][seq]
                exp[(fr["module"].strip(), fr["qualname"].strip())] += 1
            diff = got - exp
            extra = exp - got
            ensure(not diff, "core 未映射行 %d（示例 %r）" % (len(diff), list(diff)[:2]), failures)
            ensure(not extra, "core 遗漏行 %d（示例 %r）" % (len(extra), list(extra)[:2]), failures)
        elif group == "runtime":
            for r in rows:
                rid = int(r["row_id"])
                ensure(rid not in mapped_runtime, "runtime row_id=%d 重复映射" % rid, failures)
                mapped_runtime.add(rid)
                if rid in frozen_lookup["runtime"]:
                    fr = frozen_lookup["runtime"][rid]
                elif rid in upgrades["runtime"]:
                    fr = frozen_lookup["runtime"][rid]
                else:
                    failures.append("runtime row_id=%d 不在冻结表/upgrade-A 集合" % rid)
                    continue
                ensure(fr["module"] == r["module"] and fr["qualname"] == r["qualname"],
                       "runtime row_id=%d 字段不一致：%r vs %r" % (
                           rid, (fr["module"], fr["qualname"]), (r["module"], r["qualname"])), failures)
                prior = (r.get("prior_class") or "").strip()
                ensure(prior == fr["class"] or (rid in upgrades["runtime"] and prior.startswith(fr["class"])),
                       "runtime row_id=%d prior_class=%r 与冻结 class=%r 不一致" % (
                           rid, prior, fr["class"]), failures)
            missing = set(expected["runtime"]) - mapped_runtime
            extra = mapped_runtime - set(expected["runtime"])
            ensure(not missing, "runtime 遗漏 A 行 %d（示例 %r）" % (len(missing), sorted(missing)[:5]), failures)
            ensure(not extra, "runtime 越界行 %d（示例 %r）" % (len(extra), sorted(extra)[:5]), failures)
        else:
            for r in rows:
                src = (r.get("source_file") or "").strip()
                seq = int(r["source_row"])
                key = (src, seq)
                ensure(key not in mapped_meta, "meta 映射重复 %r" % (key,), failures)
                mapped_meta.add(key)
                fr = meta_seq_kind.get(key)
                if fr is None:
                    failures.append("meta 映射源不存在 %r" % (key,))
                    continue
                ensure(fr["module"] == r["module"] and fr["qualname"] == r["qualname"],
                       "meta 映射字段不一致 %r" % (key,), failures)
                if seq in upgrades["meta-extensions"] and src == "classification/bitset.csv":
                    ensure(r.get("class", "").upper() == "A", "meta upgrade 行 %r 未标 A" % (key,), failures)
            exp_keys = set()
            for seq in [s for s, r in frozen["meta-extensions"] if r["class"] == "A"]:
                exp_keys.add(("classification/meta-extensions.csv", seq))
            for seq in [s for s, r in frozen["bitset"] if r["class"] == "A"]:
                exp_keys.add(("classification/bitset.csv", seq))
            for seq in upgrades["meta-extensions"]:
                exp_keys.add(("classification/bitset.csv", seq))
            missing = exp_keys - mapped_meta
            extra = mapped_meta - exp_keys
            ensure(not missing, "meta 遗漏 A 行 %d（示例 %r）" % (len(missing), sorted(missing)[:5]), failures)
            ensure(not extra, "meta 越界行 %d（示例 %r）" % (len(extra), sorted(extra)[:5]), failures)

        per_group[group] = {
            "rows": len(rows), "pass": stats.get("pass", 0),
            "fixed": stats.get("fixed", 0), "downgraded": stats.get("downgrade-b", 0),
            "expected_rows": len(expected[group]),
        }
        ensure(len(rows) == len(expected[group]),
               "%s 行数 %d != 期望 %d" % (group, len(rows), len(expected[group])), failures)

    # ---- 3) 汇总口径 ------------------------------------------------------
    totals["downgraded"] = totals["downgrade-b"]
    ensure(totals["rows"] == 1482, "A 行全集 %d != 1482" % totals["rows"], failures)
    ensure(totals["pass"] + totals["fixed"] + totals["downgraded"] == totals["rows"],
           "pass+fixed+downgraded 不闭合", failures)
    a_107 = final_class["A"]
    b_107 = final_class["B"]
    ensure(a_107 == 1468 and b_107 == 14, "final A/B=%d/%d != 1468/14" % (a_107, b_107), failures)

    # 降 B 行：冻结 class 必须为 A，且 runtime.md §4 已登记其 row_id
    md_path = os.path.join(REVIEW_DIR, "runtime.md")
    try:
        md_text = open(md_path, encoding="utf-8").read()
    except OSError:  # pragma: no cover - 报告缺失时映射校验已足够
        md_text = ""
    if "## 4." in md_text and "## 5." in md_text:
        md_section = md_text.split("## 4.", 1)[1].split("## 5.", 1)[0]
    else:
        md_section = ""
    for group, r, loc in downgraded:
        rid = int(r["row_id"]) if "row_id" in r else None
        ensure((r.get("prior_class") or "").strip() == "A" and group == "runtime",
               "降 B 行 %s 非法组/prior_class" % loc, failures)
        if rid is not None:
            ensure(re.search(r"(?<!\d)%d(?!\d)" % rid, md_section) is not None,
                   "runtime.md §4 未登记降 B row_id=%d" % rid, failures)

    known_b = 1570
    out = {
        "result": "PASS" if not failures else "FAIL",
        "failures": failures,
        "frozen": {g: dict(Counter(r["class"] for _, r in rows)) for g, rows in frozen.items()},
        "upgrade_a": {g: sorted(v) for g, v in upgrades.items()},
        "per_group": per_group,
        "totals": {
            "a_rows": totals["rows"],
            "pass": totals["pass"],
            "fixed": totals["fixed"],
            "downgraded": totals["downgraded"],
            "a_after": a_107,
            "b_after_delta": b_107,
            "a_107": a_107,
            "b_107": known_b + b_107,
            "c_107": 297,
            "d_107": 652,
            "total": a_107 + known_b + b_107 + 297 + 652,
        },
        "downgraded_rows": [
            {"group": g, "row_id": int(r["row_id"]), "module": r["module"], "qualname": r["qualname"]}
            for g, r, _ in downgraded
        ],
        "per_group_modules": {
            g: dict(Counter(r["module"] for r in review[g])) for g in review
        },
    }
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(out, fh, ensure_ascii=False, indent=2)
            fh.write("\n")

    print("1.0.7 A 类复审闭合校验（frozen classification + b-actions upgrade-A → a-review）")
    print("  A 行全集: %(a_rows)d = pass %(pass)d + fixed %(fixed)d + downgraded %(downgraded)d"
          % out["totals"])
    for g, s in per_group.items():
        print("    %-15s %4d 行（期望 %4d） pass %3d fixed %2d downgraded %2d"
              % (g, s["rows"], s["expected_rows"], s["pass"], s["fixed"], s["downgraded"]))
    t = out["totals"]
    print("  1.0.7 口径: A %(a_107)d / B %(b_107)d / C %(c_107)d / D %(d_107)d = %(total)d" % t)
    print("  A 实现/复审: pass %d、fixed %d、downgraded %d（全部有 action/evidence）"
          % (t["pass"], t["fixed"], t["downgraded"]))
    if failures:
        print("  FAIL（%d 项）：" % len(failures))
        for f in failures[:30]:
            print("    -", f)
        return 1
    print("  RESULT: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
