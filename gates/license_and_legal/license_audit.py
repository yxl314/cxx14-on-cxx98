#!/usr/bin/env python3
"""许可溯源审计：把公开头分为 A1/A2/A3/B 四类并输出 Markdown 审计报告。

判据（可复算）：
  · FSF 声明  = 文件内含 "Free Software Foundation"
  · 自述来源  = 前 45 行内出现「改造自/来源/移植/派生」并指向
    GCC/libstdc++/bits//third_party/gcc/gthr；
  · 代码重合  = 去注释后与候选参考文件的 difflib 最长连续相同行 ≥5，
    或 ≥5 行相同块 ≥2；候选由 token 倒排索引取 top-10。

用法：
  python3 gates/license_and_legal/license_audit.py --repo . [--out report.md]
      [--json out.json] [--selftest]
退出码：0 = 报告生成/自检通过；1 = 自检失败；2 = 用法/环境错误。
"""

import argparse
import collections
import datetime
import difflib
import json
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [_HERE, os.path.join(_HERE, "..", "common")]
from gate import profile
from gate.console import configure_stdio
from gate.layout import default_repo
from gate.selftest import SelfChecks
from gate.source import write_text

PROF = profile.load()
REPORT_REL = os.path.join("docs", "许可审计-1.1.0.md")
GCC_REL = os.path.join("third_party", "gcc-6.4")

STRICT = re.compile(
    r"(改造自|拷贝改造自|移植|派生|来源|源)[:：]?[^。\n]{0,120}"
    r"(GCC 6\.4|libstdc\+\+|bits/|stl_|third_party/gcc|gthr)")
FALSE = re.compile(r"(移植性|源码依赖|派生一次|不再按)")


def code_lines(path):
    with open(path, encoding="utf8", errors="replace") as fh:
        text = fh.read()
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    out = []
    for line in text.split("\n"):
        line = re.sub(r"\s+", " ", line).strip()
        if len(line) >= 8 and not line.startswith("#"):
            out.append(line)
    return out


def toks(lines):
    out = set()
    for line in lines:
        out.update(re.findall(r"[A-Za-z_][A-Za-z_0-9]{2,}", line))
    return out


def load_gcc_corpus(gcc_root):
    gcc = {}
    for root, _dirs, files in os.walk(gcc_root):
        rel_dir = os.path.relpath(root, gcc_root)
        if (rel_dir.startswith("testsuite") or rel_dir.startswith("src")
                or "/sun/" in "/" + rel_dir):
            continue
        for name in files:
            if not name.endswith((".h", ".tcc", ".hpp")):
                continue
            path = os.path.join(root, name)
            lines = code_lines(path)
            if len(lines) > 40:
                gcc[os.path.relpath(path, gcc_root)] = lines
    return gcc


def build_index(gcc):
    index = collections.defaultdict(list)
    for key, lines in gcc.items():
        for word in toks(lines):
            index[word].append(key)
    return index


def best_match(mine, gcc, index):
    score = collections.Counter()
    for word in toks(mine):
        for cand in index.get(word, ()):
            score[cand] += 1
    best = (0, 0, 0, None)
    for cand, _hits in score.most_common(10):
        sm = difflib.SequenceMatcher(None, mine, gcc[cand], autojunk=False)
        blocks = sm.get_matching_blocks()
        longest = max([b.size for b in blocks] + [0])
        big5 = sum(1 for b in blocks if b.size >= 5)
        cov = sum(b.size for b in blocks) / max(1, len(mine))
        if longest > best[0]:
            best = (longest, big5, round(cov, 3), cand)
    return best


def _classify_row(row):
    overlap = row["longest"] >= 5 or row["big5"] >= 2
    if row["fsf"]:
        return "A1"
    if row["decl"] and overlap:
        return "A2"
    if row["decl"]:
        return "A3"
    return "A2" if overlap else "B"


def _header_rows(include_root, gcc):
    index = build_index(gcc)
    rows = []
    for root, _dirs, files in os.walk(include_root):
        for name in sorted(files):
            if not name.endswith(".hpp"):
                continue
            path = os.path.join(root, name)
            rel = os.path.relpath(path, include_root).replace(os.sep, "/")
            with open(path, encoding="utf8", errors="replace") as fh:
                text = fh.read()
            head = "\n".join(text.split("\n")[:45])
            decl = [m.group(0).strip().replace("\n", " ")[:120]
                    for m in STRICT.finditer(head)
                    if not FALSE.search(m.group(0))]
            longest, big5, cov, gccf = best_match(
                code_lines(path), gcc, index)
            row = {
                "file": rel,
                "fsf": "Free Software Foundation" in text,
                "rle": "Runtime Library" in text,
                "decl": decl, "longest": longest, "big5": big5, "cov": cov,
                "gcc": (gccf or "").replace("include/c++/6/", "").replace(
                    "include/aarch64-linux-gnu/c++/6/", ""),
            }
            row["bucket"] = _classify_row(row)
            rows.append(row)
    order = {"A1": 0, "A2": 1, "A3": 2, "B": 3}
    rows.sort(key=lambda item: (order[item["bucket"]], item["file"]))
    return rows


def analyze(repo, gcc_root):
    include_root = os.path.join(repo, "include", PROF.package)
    if not os.path.isdir(include_root):
        raise FileNotFoundError("找不到公开头目录：%s" % include_root)
    if not os.path.isdir(gcc_root):
        raise FileNotFoundError("找不到参考树：%s" % gcc_root)
    return _header_rows(include_root, load_gcc_corpus(gcc_root))


def _boost_files(rows, include_root):
    boost = []
    for row in rows:
        path = os.path.join(include_root, row["file"])
        with open(path, encoding="utf8", errors="replace") as fh:
            text = fh.read()
        if re.search(r"Boost Software License|Peter Dimov", text):
            boost.append(row["file"])
    return boost


def _render_table(rows, bucket):
    lines = ["| 文件 | 最长相同块 | ≥5 行块 | 最相近 GCC 文件 | 文件头自述 |",
             "|---|---|---|---|---|"]
    for row in rows:
        if row["bucket"] != bucket:
            continue
        decl = row["decl"][0] if row["decl"] else "—"
        if len(decl) > 60:
            decl = decl[:60] + "…"
        lines.append("| `%s` | %d | %d | %s | %s |" % (
            row["file"], row["longest"], row["big5"],
            row["gcc"] or "—", decl))
    return lines


def _render_summary(rows, buckets, include_label):
    lines = ["# 许可溯源审计（1.1.0）", "",
             "- 审计日期：%s　对象：`%s/**.hpp`（%d 个）"
             % (datetime.date.today().isoformat(), include_label, len(rows)),
             "- 判据：FSF 声明 / 文件头自述来源 / 与参考树的代码级重合",
             "- 复算：`python3 gates/license_and_legal/license_audit.py`", "",
             "## 分类结果", "",
             "| 类 | 含义 | 数量 | 处置 |", "|---|---|---|---|",
             "| A1 | 派生，已带 FSF + GPLv3 + RLE 头 | %d | 保留，纳入派生表 |"
             % buckets["A1"],
             "| A2 | 派生（代码重合或自述来源），**缺** FSF 声明 | %d | "
             "补 FSF + GPLv3 + RLE 头 |" % buckets["A2"],
             "| A3 | 自述来源但无可比对代码（薄封装/深度重写） | %d | "
             "人工裁决，默认按 A1 补头 |" % buckets["A3"],
             "| B | 未检出 GCC 痕迹，自研 | %d | 署自研版权 + SPDX |"
             % buckets["B"], ""]
    if buckets["A2"] == 0 and buckets["A3"] == 0:
        lines.append("**当前状态**：A2/A3 为 0，全部头文件均已有许可声明。")
        lines.append("许可门禁：`python3 gates/license_and_legal/"
                     "check_license_headers.py`。")
        lines.append("")
    return lines


def render(rows, include_label, boost, over_wide):
    buckets = collections.Counter(row["bucket"] for row in rows)
    lines = _render_summary(rows, buckets, include_label)
    for bucket, title in (("A2", "A2 必须补头"), ("A3", "A3 需人工裁决"),
                          ("A1", "A1 派生（声明已在位，需并入派生表）"),
                          ("B", "B 自研")):
        lines.extend(["## %s（%d）" % (title, buckets[bucket]), ""])
        lines.extend(_render_table(rows, bucket))
        lines.append("")
    boost_list = ", ".join("`%s`" % name for name in boost)
    lines.extend([
        "## 需特别注意", "",
        "- 含第三方宽松声明（Boost/BSL，Peter Dimov 等）的文件：%s "
        "—— 上游声明必须原样保留。" % (boost_list or "无"),
        "- A1 中 %d 个文件与参考树零代码重合：保留 FSF 声明不减损合规性，"
        "但派生表应如实记录改写程度。" % len(over_wide),
    ])
    return "\n".join(lines) + "\n"


def run_audit(repo, gcc_root, out_path=None, json_path=None):
    rows = analyze(repo, gcc_root)
    include_root = os.path.join(repo, "include", PROF.package)
    include_label = "include/%s" % PROF.package
    buckets = collections.Counter(row["bucket"] for row in rows)
    boost = _boost_files(rows, include_root)
    over_wide = [row["file"] for row in rows if row["bucket"] == "A1"
                 and row["longest"] <= 2 and row["big5"] <= 1]
    if out_path:
        write_text(out_path, render(rows, include_label, boost, over_wide))
    if json_path:
        write_text(json_path, json.dumps(
            {"rows": rows, "buckets": dict(buckets),
             "boost": boost, "over_wide": over_wide},
            ensure_ascii=False, indent=1))
    return rows, buckets, boost, over_wide


def _fixture_repo(root):
    gcc = os.path.join(root, "third_party", "gcc-6.4", "bits")
    ref_lines = ["int reference_unique_symbol_%02d = %d;" % (i, i)
                 for i in range(45)]
    write_text(os.path.join(gcc, "ref.hpp"),
               "\n".join(ref_lines) + "\n")
    inc = os.path.join(root, "include", PROF.package, "demo")
    overlap = "\n".join(ref_lines[:6]) + "\n"
    write_text(os.path.join(inc, "a1.hpp"),
               "// Free Software Foundation\n" + overlap)
    write_text(os.path.join(inc, "a2.hpp"),
               "// 改造自 GCC 6.4 libstdc++ bits/ref.hpp\n" + overlap)
    write_text(os.path.join(inc, "a3.hpp"),
               "// 改造自 GCC 6.4 libstdc++ bits/ref.hpp\n"
               "int custom_only_line = 1;\n")
    write_text(os.path.join(inc, "b.hpp"), "int self_authored_line = 1;\n")
    return os.path.join(root, "third_party", "gcc-6.4")


def selftest():
    checks = SelfChecks()
    tmp = tempfile.mkdtemp(prefix="license-audit-selftest-")
    try:
        gcc_root = _fixture_repo(tmp)
        out_md = os.path.join(tmp, "report.md")
        out_json = os.path.join(tmp, "report.json")
        rows, buckets, _boost, _wide = run_audit(
            tmp, gcc_root, out_md, out_json)
        checks.expect("A1/A2/A3/B 四类各命中 1 个",
                      all(buckets[key] == 1
                          for key in ("A1", "A2", "A3", "B")),
                      "buckets=%s" % dict(buckets))
        checks.expect("报告写出 Markdown 与 JSON",
                      os.path.isfile(out_md)
                      and os.path.isfile(out_json)
                      and "许可溯源审计" in open(out_md, encoding="utf-8")
                      .read(),
                      "rows=%d" % len(rows))
        missing = os.path.join(tmp, "no-include")
        try:
            analyze(missing, gcc_root)
        except FileNotFoundError:
            checks.expect("缺少 include/<pkg> 时显式失败", True)
        else:
            checks.expect("缺少 include/<pkg> 时显式失败", False)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return checks.report("A1/A2/A3/B 分类 + 报告写出 + 缺输入失败")


def main(argv=None):
    configure_stdio()
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--repo", default=None,
                    help="仓库根（默认：本工具上一级仓库根）")
    ap.add_argument("--out", default="", help="Markdown 报告路径")
    ap.add_argument("--json", default="", help="结构化 JSON 路径")
    ap.add_argument("--gcc", default="", help="GCC 参考树目录")
    ap.add_argument("--selftest", action="store_true", help="合成树自检")
    args = ap.parse_args(argv)
    if args.selftest:
        return selftest()
    repo = os.path.abspath(args.repo or default_repo())
    gcc_root = os.path.abspath(args.gcc or os.path.join(repo, GCC_REL))
    out_path = os.path.abspath(args.out or os.path.join(repo, REPORT_REL))
    try:
        rows, buckets, _boost, _wide = run_audit(
            repo, gcc_root, out_path, args.json or None)
    except (OSError, FileNotFoundError) as exc:
        print("license_audit: ERROR: %s" % exc)
        return 2
    print("写入 %s（%d 个头：%s）" % (
        out_path, len(rows),
        " ".join("%s=%d" % (k, buckets[k])
                 for k in ("A1", "A2", "A3", "B"))))
    return 0


if __name__ == "__main__":
    sys.exit(main())
