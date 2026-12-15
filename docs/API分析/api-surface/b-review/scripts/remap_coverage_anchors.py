#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""覆盖率例外锚点重映射 + 去重 + 条数校正（1.0.8 B 收口 · task-36）。

用途：头文件行插入/删除后，`docs/test-contract/<module>.coverage-exceptions` 的
`<file>:<line> sha=<12hex>` 锚点会漂移，`tools/coverage_report.py --gate` 会以
“锚点失效”FAIL。本脚本以 git 基线（默认 HEAD）到工作区的新旧文件行级 difflib
映射重算锚点：

  * equal 块：旧行→新行直接映射，并复核 sha 不变（源码行内容未变）；
  * 旧行被删除/改写：不自动猜测，列入 UNRESOLVED 由人工复核（删除/重登记）；
  * `--drop <file>:<line>` 可显式删除登记（如被删除的旧函数行锚点）；
  * `--dedup` 删除完全重复的登记行（保留首条）；
  * 自动把文件头“本文件共 N 条”校正为实际条数。

只改 docs/test-contract/*.coverage-exceptions，不碰 include/ 源码。

用法：
  python3 docs/API分析/api-surface/b-review/scripts/remap_coverage_anchors.py \
      --repo . --exceptions docs/test-contract/concurrency.coverage-exceptions \
      --exceptions docs/test-contract/chrono.coverage-exceptions \
      --drop 'cxx14/concurrency/future.hpp:2428' --dedup --dry-run
"""
from __future__ import print_function

import argparse
import difflib
import hashlib
import os
import re
import subprocess
import sys

ENTRY_RE = re.compile(r"^(\S+?):(\d+)(\s+sha=([0-9a-f]{12}))(.*)$")
HEADER_RE = re.compile(r"^#\s*本文件共\s*\d+\s*条")


def line_anchor(text):
    norm = re.sub(r"\s+", " ", (text or "").strip())
    return hashlib.sha1(norm.encode("utf-8", "replace")).hexdigest()[:12]


def old_lines(repo, ref, rel):
    out = subprocess.check_output(
        ["git", "-C", repo, "show", "%s:include/%s" % (ref, rel)])
    return out.decode("utf-8", "replace").splitlines()


def new_lines(repo, rel):
    with open(os.path.join(repo, "include", rel), encoding="utf-8",
              errors="replace") as fh:
        return fh.read().splitlines()


def build_mapping(old, new):
    """旧 1-based 行号 → 新 1-based 行号（仅 equal 块）。"""
    sm = difflib.SequenceMatcher(None, old, new, autojunk=False)
    mapping = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            for off in range(i2 - i1):
                mapping[i1 + off + 1] = j1 + off + 1
    return mapping


def process(path, repo, ref, drops, dedup, dry_run):
    raw = open(path, encoding="utf-8").read().splitlines()
    maps, olds, news = {}, {}, {}
    out = []
    stats = dict(total=0, remapped=0, unchanged=0, dropped=0, deduped=0,
                 unresolved=0)
    seen = set()
    for line in raw:
        m = ENTRY_RE.match(line)
        if not m:
            out.append(line)
            continue
        rel, lineno, sha = m.group(1), int(m.group(2)), m.group(4)
        key = (rel, lineno)
        if "%s:%d" % (rel, lineno) in drops:
            stats["dropped"] += 1
            continue
        if rel not in maps:
            olds[rel] = old_lines(repo, ref, rel)
            news[rel] = new_lines(repo, rel)
            maps[rel] = build_mapping(olds[rel], news[rel])
        if lineno not in maps[rel]:
            stats["unresolved"] += 1
            print("  UNRESOLVED（旧行已删除/改写，须人工复核）：%s" % line)
            out.append(line)
            continue
        newno = maps[rel][lineno]
        new_sha = line_anchor(news[rel][newno - 1])
        if new_sha != sha:
            stats["unresolved"] += 1
            print("  CHANGED-SHA（源码行内容已变）：%s:%d -> :%d 期望 %s 实际 %s"
                  % (rel, lineno, newno, sha, new_sha))
            out.append(line)
            continue
        dup_key = (rel, newno, new_sha)
        if dedup and dup_key in seen:
            stats["deduped"] += 1
            continue
        seen.add(dup_key)
        stats["total"] += 1
        if newno != lineno:
            stats["remapped"] += 1
            out.append("%s:%d sha=%s%s" % (rel, newno, sha, m.group(5)))
        else:
            stats["unchanged"] += 1
            out.append(line)
    # 校正文件头条数。
    fixed = []
    for line in out:
        if HEADER_RE.match(line):
            line = HEADER_RE.sub("# 本文件共 %d 条" % stats["total"], line, count=1)
        fixed.append(line)
    text = "\n".join(fixed).rstrip("\n") + "\n"
    if not dry_run:
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(text)
    return stats, text == open(path, encoding="utf-8").read()


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--repo", default=".")
    ap.add_argument("--ref", default="HEAD")
    ap.add_argument("--exceptions", action="append", required=True)
    ap.add_argument("--drop", action="append", default=[],
                    help="显式删除的登记 <file>:<line>（旧行号）")
    ap.add_argument("--dedup", action="store_true", help="删除完全重复登记行")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args(argv)
    repo = os.path.abspath(args.repo)
    drops = set(args.drop)
    bad = False
    for exc in args.exceptions:
        path = exc if os.path.isabs(exc) else os.path.join(repo, exc)
        rel_exc = os.path.relpath(path, repo)
        print("== %s ==" % rel_exc)
        stats, same = process(path, repo, args.ref, drops, args.dedup,
                              args.dry_run)
        print("  条目 %(total)d（不变 %(unchanged)d / 重映射 %(remapped)d）"
              " 删除 %(dropped)d 去重 %(deduped)d UNRESOLVED %(unresolved)d"
              % stats)
        if args.dry_run:
            print("  （--dry-run：未写回）")
        elif same:
            print("  （内容无变化）")
        else:
            print("  已写回。")
        if stats["unresolved"]:
            bad = True
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
