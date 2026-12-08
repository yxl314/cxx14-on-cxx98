#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""追加覆盖率结构性例外（v8.3 源码行锚点格式）。

用法::

    python3 tools/add_coverage_exceptions.py --repo . --module atomic \
        --entry 'cxx14/atomic/atomic.hpp:347 [C] 自旋等待 backoff 仅在争用下执行' \
        --entry 'cxx14/atomic/atomic.hpp:348 [C] 同上'

行为：
  * 逐条校验 `<include 相对路径>:<行号>` 在仓库 include/ 下存在；
  * 计算规范化空白后的 sha1 前 12 位锚点（与 coverage_report.py 一致）；
  * 幂等：同一行已有登记则跳过（不改已有条目）；
  * 追加到 `docs/test-contract/<module>.coverage-exceptions`（按文件分组、
    行号升序，保持头部注释；文件不存在则新建标准头）。

注意：本工具只负责「写锚点」，不判断该行是否真的结构性不可达——分类/理由
必须人工给出并随验收报告审计。可达未覆盖行应当补测试，而不是登记例外。
"""

import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coverage_report import line_anchor  # noqa: E402

HEADER = """# {module} 模块覆盖率例外登记（v8.3 源码行锚点格式）
# 格式：<include 相对路径>:<行号> sha=<12hex 源码行锚点> [分类] 理由
# 锚点由 tools/coverage_report.py 逐条校验：源码行变化 → 门禁 FAIL，须人工复核后重新登记（禁止只改行号）。
# 由 tools/add_coverage_exceptions.py 追加（仅结构性不可达：可达行请补测试）。
# 共 {count} 条。
"""

ENTRY_RE = re.compile(
    r"^(\S+?):(\d+)\s+sha=([0-9a-f]{12})(?:\s+\[([^\]]*)\])?(?:\s+(.*))?$")


def load_existing(path, repo):
    """-> ({rel: {line: (sha, cat, reason)}}, list_of_other_lines)"""
    entries, other = {}, []
    if not os.path.isfile(path):
        return entries, other
    with open(path, encoding="utf-8", errors="replace") as fh:
        for raw in fh:
            line = raw.rstrip("\n")
            if not line.strip() or line.lstrip().startswith("#"):
                other.append(line)
                continue
            m = ENTRY_RE.match(line.strip())
            if not m:
                other.append(line)
                continue
            rel, lineno, sha, cat, reason = m.groups()
            entries.setdefault(rel, {})[int(lineno)] = (sha, cat or "", reason or "")
    return entries, other


def source_line(repo, rel, lineno):
    path = os.path.join(repo, "include", rel)
    if not os.path.isfile(path):
        return None
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    if lineno < 1 or lineno > len(lines):
        return None
    return lines[lineno - 1]


def main():
    ap = argparse.ArgumentParser(description="追加覆盖率结构性例外（锚点格式）")
    ap.add_argument("--repo", default=".")
    ap.add_argument("--module", required=True, help="公开模块名（例外文件名）")
    ap.add_argument("--entry", action="append", required=True,
                    help="<include 相对路径>:<行号> [分类] 理由（可重复）")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    repo = os.path.abspath(args.repo)
    exc_dir = os.path.join(repo, "docs", "test-contract")
    path = os.path.join(exc_dir, "%s.coverage-exceptions" % args.module)
    entries, other = load_existing(path, repo)

    added = 0
    for spec in args.entry:
        m = re.match(r"^(\S+?):(\d+)\s*(?:\[([^\]]*)\])?\s*(.*)$", spec.strip())
        if not m:
            print("ERROR 无法解析条目：%s" % spec, file=sys.stderr)
            return 2
        rel, lineno, cat, reason = m.group(1), int(m.group(2)), m.group(3), m.group(4)
        text = source_line(repo, rel, lineno)
        if text is None:
            print("ERROR 行不存在：%s:%d（应为 include/ 下相对路径）" % (rel, lineno),
                  file=sys.stderr)
            return 2
        if lineno in entries.get(rel, {}):
            print("SKIP  已登记：%s:%d" % (rel, lineno))
            continue
        entries.setdefault(rel, {})[lineno] = (line_anchor(text), cat or "", reason)
        added += 1
        print("ADD   %s:%d sha=%s [%s] %s" %
              (rel, lineno, line_anchor(text), cat or "", reason))

    total = sum(len(v) for v in entries.values())
    out = []
    out.append(HEADER.format(module=args.module, count=total).rstrip("\n"))
    for rel in sorted(entries):
        out.append("")
        out.append("## %s" % rel)
        for lineno in sorted(entries[rel]):
            sha, cat, reason = entries[rel][lineno]
            out.append("%s:%d sha=%s [%s] %s" % (rel, lineno, sha, cat, reason))

    text = "\n".join(out) + "\n"
    if args.dry_run:
        print("[dry-run] 将写 %s（%d 条，新增 %d）" % (path, total, added))
        return 0
    if not added:
        print("无新增条目（幂等）；文件未改动：%s" % path)
        return 0
    os.makedirs(exc_dir, exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    print("写入 %s（共 %d 条，新增 %d）" % (path, total, added))
    return 0


if __name__ == "__main__":
    sys.exit(main())
