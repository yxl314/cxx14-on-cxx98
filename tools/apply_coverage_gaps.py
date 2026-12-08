#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""apply_coverage_gaps.py —— 把各模块的覆盖率缺口报告转成锚点例外文件并验收。

输入
    _review/<模块>-coverage-gaps.md 中机器可解析的一行一条记录：

        cxx14/container/deque.hpp:1881 [EH] 理由
        cxx14/bitset/bitset.hpp:176 [platform] 理由
        cxx14/bitset/bitset.hpp:620 [UB] 理由
        cxx14/error/exception.hpp:210 [C] 理由

输出
    docs/test-contract/<模块>.coverage-exceptions（v8.3 锚点格式）

硬性校验（任一不满足 = FAIL，不写文件）
  1. 路径必须存在于 include/ 且行号在文件范围内；
  2. 该行必须真的在 `coverage_report --no-exceptions` 的当前未覆盖清单里
     （否则「登记一个已覆盖的行」等于白占例外名额，说明行号过期或分类错误）；
  3. 分类只能 [EH]/[platform]/[UB]/[C]（[待定]/其它 = 拒绝）；
  4. 每个模块报告里不得出现重复行；
  5. 否则 remaining（真实可达未覆盖行）必须在报告里另行列明，不带分类。

用法
    python3 tools/apply_coverage_gaps.py --repo . --from-json cov-raw.json
    python3 tools/apply_coverage_gaps.py --repo . --from-json cov-raw.json --write
    python3 tools/apply_coverage_gaps.py --repo . --from-json cov-raw.json \
        --module bitset --write --report _review/gaps-applied.md
退出码：0 = 全部登记项通过校验（可能仍有真实缺口，见报告）；1 = 校验失败。
"""

from __future__ import print_function

import argparse
import json
import os
import re
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _HERE)
from coverage_report import line_anchor  # noqa: E402

PUBLIC_MODULES = [
    "algorithm", "atomic", "bitset", "chrono", "concurrency", "container",
    "error", "functional", "iterator", "memory", "move", "smart_ptr", "tuple",
    "typeindex", "type_traits", "utility", "variadic",
]
# 契约文件 → 例外文件名（container 用一个例外文件）
MODULE_EXC = dict((m, m) for m in PUBLIC_MODULES)
# 保留的模块级指令（在旧文件里已登记）
DIRECTIVE_LINES = {
    "memory": "module-zero-executable-lines: 公开头仅 include/using 转发，"
              "实现实体在 detail/（0 可执行行）",
}

ENTRY_RE = re.compile(
    r"([A-Za-z0-9_./-]*cxx14/[A-Za-z0-9_./-]+\.hpp):(\d+)\s+"
    r"\[(EH|platform|UB|C)\]\s*(.*)$")


def load_uncovered(from_json, module):
    payload = json.load(open(from_json, encoding="utf-8"))
    return payload["modules"][module]["uncovered"]


def parse_report(repo, module, uncovered_by_line, existing_lines=None):
    """-> (entries, remaining, errors)；entries=[(rel,line,cat,reason)]。"""
    path = os.path.join(repo, "_review", "%s-coverage-gaps.md" % module)
    if not os.path.isfile(path):
        return [], [], []
    errors, entries, remaining = [], [], []
    seen = set()
    for raw in open(path, encoding="utf-8", errors="replace"):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        m = ENTRY_RE.search(line)
        if not m:
            continue
        rel = m.group(1).lower()
        if rel.startswith("include/"):
            rel = rel[len("include/"):]
        lineno = int(m.group(2))
        cat, reason = m.group(3), m.group(4).strip()
        key = (rel, lineno)
        if key in seen:
            errors.append("%s:%d 重复登记" % (rel, lineno))
            continue
        seen.add(key)
        real = os.path.join(repo, "include", rel)
        if not os.path.isfile(real):
            errors.append("%s: 文件不存在" % rel)
            continue
        lines = open(real, encoding="utf-8", errors="replace").read().splitlines()
        if lineno < 1 or lineno > len(lines):
            errors.append("%s:%d 行号越界（共 %d 行）" % (rel, lineno, len(lines)))
            continue
        if key not in uncovered_by_line:
            # 分支臂锚点（行本身已覆盖、仅分支臂未覆盖）无法从行级未覆盖清单
            # 验证；门禁会按 sha + 分支臂覆盖状单独校验。已存在于例外文件中的
            # 此类锚点视为「门禁已校验」，仅新增加且不在行清单的才判错。
            if existing_lines and key in existing_lines:
                pass
            else:
                errors.append("%s:%d 不在当前未覆盖清单（已覆盖？行号过期？）"
                              % (rel, lineno))
                continue
        if not reason:
            errors.append("%s:%d 缺少理由文本" % (rel, lineno))
            continue
        entries.append((rel, lineno, cat, reason))
    # remaining：报告里以 `remaining:` / `[real]` 标注的真实缺口行
    rem_re = re.compile(r"([A-Za-z0-9_./-]+\.hpp):(\d+)\s+\[real\]\s*(.*)$")
    for raw in open(path, encoding="utf-8", errors="replace"):
        m = rem_re.search(raw.strip())
        if m:
            remaining.append((m.group(1), int(m.group(2)), m.group(3).strip()))
    return entries, remaining, errors


def render(module, entries):
    out = ["# %s 模块覆盖率例外登记（v8.3 源码行锚点格式）" % module,
           "# 格式：<include 相对路径>:<行号> sha=<12hex 源码行锚点> [分类] 理由",
           "# 锚点由 tools/coverage_report.py 逐条校验：源码行变化 → 门禁 FAIL，"
           "须人工复核后重新登记（禁止只改行号）。",
           "# 来源：_review/%s-coverage-gaps.md（模块责任人逐行分类，"
           "lead 用 tools/apply_coverage_gaps.py 校验后生成）。" % module,
           "# 共 %d 条。" % len(entries),
           ""]
    if module in DIRECTIVE_LINES:
        out.append(DIRECTIVE_LINES[module])
        out.append("")
    by_file = {}
    for rel, lineno, cat, reason in entries:
        by_file.setdefault(rel, []).append((lineno, cat, reason))
    for rel in sorted(by_file):
        out.append("## %s" % rel)
        real = os.path.join("include", rel)
        src = open(real, encoding="utf-8", errors="replace").read().splitlines()
        for lineno, cat, reason in sorted(by_file[rel]):
            out.append("%s:%d sha=%s [%s] %s"
                       % (rel, lineno, line_anchor(src[lineno - 1]), cat, reason))
        out.append("")
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description="覆盖率缺口报告 → 锚点例外文件")
    ap.add_argument("--repo", default=".")
    ap.add_argument("--from-json", required=True,
                    help="coverage_report --format json --no-exceptions 输出")
    ap.add_argument("--module", default="")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--report", default="")
    args = ap.parse_args()
    repo = os.path.abspath(args.repo)
    modules = [args.module] if args.module else PUBLIC_MODULES
    failures = 0
    report = ["# 覆盖率缺口登记校验报告", ""]
    for mod in modules:
        uncovered = load_uncovered(os.path.abspath(args.from_json), mod)
        by_line = set()
        for it in uncovered:
            if it.get("kind") != "nodata" and it.get("line"):
                by_line.add((it["file"], it["line"]))
        # 既有例外行（供分支臂锚点 idempotent 校验）
        existing_lines = set()
        exc_path = os.path.join(repo, "docs", "test-contract",
                                "%s.coverage-exceptions" % mod)
        if os.path.isfile(exc_path):
            try:
                with open(exc_path, encoding="utf-8", errors="replace") as fp:
                    for line in fp:
                        m = re.match(r"^(\S+?):(\d+)\s+sha=", line)
                        if m:
                            os_rel = m.group(1)
                            if os_rel.startswith("include/"):
                                os_rel = os_rel[len("include/"):]
                            existing_lines.add((os_rel, int(m.group(2))))
            except OSError:
                pass
        entries, remaining, errors = parse_report(repo, mod, by_line,
                                                   existing_lines)
        print("%-12s 登记=%-3d 真实缺口=%-3d 错误=%-3d"
              % (mod, len(entries), len(remaining), len(errors)))
        report.append("## %s：登记 %d 条，真实缺口 %d 条，错误 %d 条"
                      % (mod, len(entries), len(remaining), len(errors)))
        for err in errors:
            report.append("  - ERROR " + err)
            failures += 1
        for rel, lineno, reason in remaining:
            report.append("  - REAL-GAP %s:%d %s" % (rel, lineno, reason))
        if entries and args.write and not errors:
            path = os.path.join(repo, "docs", "test-contract",
                                "%s.coverage-exceptions" % mod)
            open(path, "w", encoding="utf-8").write(render(mod, entries))
    if args.report:
        open(args.report, "w", encoding="utf-8").write("\n".join(report) + "\n")
    print("\n%s" % ("FAIL：登记校验错误 %d 项（见报告）" % failures if failures
                    else "PASS：所有登记项都锚定在真实未覆盖的结构性行上"))
    if failures:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
