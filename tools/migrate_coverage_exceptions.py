#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""migrate_coverage_exceptions.py —— 覆盖率例外登记迁移到「源码行锚点」格式（v8.3）。

背景
    v8.2.0 及以前 `<module>.coverage-exceptions` 用「文件:行号」登记结构性不可达
    行。头文件上一旦插入/删除行，旧行号就指向别处：gate 要么误剔除真实未覆盖行
    （假绿），要么把已登记例外算进分母（假红）。实测 v8.2.0 的 17 份例外文件
    在最终 main 上全部与实际代码错位（例如 bitset 例外 :152 对应现 :176）。
    v8.3 起登记项带 `sha=<源码行锚点>`（规范化空白后的 sha1 前 12 位），
    coverage_report 逐条校验：源码行变化 = 锚点失效 = FAIL，迫使人工复核。

本脚本职责（一次性迁移 + 未来重基线）
    1. 用 `--no-exceptions` 采当前真实未覆盖清单；
    2. 把旧例外文件（行号格式）的「类别 + 理由」按**源码行文本匹配**迁移到
       当前行号并补 sha 锚点；
    3. 输出三类：matched（可自动迁移）/ new（当前未覆盖但旧登记里没有 →
       待人工分类）/ dropped（旧登记项在当前已覆盖或行已消失）；
    4. --write 写回例外文件（matched + new 的占位项），并输出迁移报告。

用法
    python3 tools/migrate_coverage_exceptions.py --repo . --build-dir _cov --dry-run
    python3 tools/migrate_coverage_exceptions.py --repo . --build-dir _cov --write
    python3 tools/migrate_coverage_exceptions.py --repo . --build-dir _cov \
        --module bitset --write --report _review/exceptions-migration.md
退出码：0 = 迁移完成（仍有 new 待复核也返回 0，但会在报告里列出）；2 = 环境错误。
"""

from __future__ import print_function

import argparse
import glob
import json
import os
import re
import subprocess
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _HERE)
from coverage_report import line_anchor  # noqa: E402

OLD_RE = re.compile(r"^(\S+?):(\d+)(?:\s+(.*))?$")
DIRECTIVE_RE = re.compile(r"^module-zero-executable-lines\s*:\s*(.*)$")


def run_git(repo, args):
    p = subprocess.run(["git", "-C", repo] + args, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, universal_newlines=True,
                       encoding="utf-8", errors="replace")
    if p.returncode != 0:
        return None
    return p.stdout


def old_entries(repo, module):
    """解析旧格式例外文件 -> [(rel, old_line, cls, reason, old_text)]。"""
    path = os.path.join(repo, "docs", "test-contract",
                        "%s.coverage-exceptions" % module)
    if not os.path.isfile(path):
        return [], None, []
    entries, directives = [], []
    raw_lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    for raw in raw_lines:
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        dm = DIRECTIVE_RE.match(line)
        if dm:
            directives.append(line)
            continue
        m = OLD_RE.match(line)
        if not m:
            continue
        rel = m.group(1).replace("\\", "/")
        if rel.startswith("include/"):
            rel = rel[len("include/"):]
        lineno = int(m.group(2))
        rest = m.group(3) or ""
        cm = re.match(r"\[([^\]]*)\]\s*(.*)$", rest)
        cls, reason = (cm.group(1), cm.group(2)) if cm else ("", rest)
        entries.append([rel, lineno, cls, reason, ""])
    # 旧行号对应的源码文本：用该例外文件最后一次修改的 commit 还原头文件
    commit = (run_git(repo, ["log", "-1", "--format=%H", "--",
                             os.path.relpath(path, repo)]) or "").strip()
    if not commit:
        return entries, None, directives
    for e in entries:
        text = run_git(repo, ["show", "%s:include/%s" % (commit, e[0])])
        if text is None:
            # 旧布局 src/include/...
            text = run_git(repo, ["show", "%s:src/include/%s" % (commit, e[0])])
        if text is None:
            continue
        lines = text.splitlines()
        if 1 <= e[1] <= len(lines):
            e[4] = lines[e[1] - 1]
    return entries, commit, directives


def current_source(repo, rel):
    path = os.path.join(repo, "include", rel)
    if not os.path.isfile(path):
        return None
    return open(path, encoding="utf-8", errors="replace").read().splitlines()


def norm(text):
    return re.sub(r"\s+", " ", (text or "").strip())


_PAYLOAD_CACHE = {}


def collect_uncovered(repo, build_dir, module, from_json=""):
    if from_json:
        if not _PAYLOAD_CACHE:
            _PAYLOAD_CACHE["data"] = json.loads(
                open(from_json, encoding="utf-8").read())
        payload = _PAYLOAD_CACHE["data"]
        return payload["modules"][module]["uncovered"]
    cmd = [sys.executable, os.path.join(_HERE, "coverage_report.py"),
           "--repo", repo, "--build-dir", build_dir, "--format", "json",
           "--no-exceptions", "--module", module]
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       universal_newlines=True, encoding="utf-8",
                       errors="replace")
    if p.returncode != 0 or not p.stdout.strip():
        raise RuntimeError("coverage_report 失败（%s）：%s"
                           % (module, (p.stderr or "")[-800:]))
    payload = json.loads(p.stdout)
    return payload["modules"][module]["uncovered"]


def migrate_module(repo, build_dir, module, from_json=""):
    entries, commit, directives = old_entries(repo, module)
    uncovered = collect_uncovered(repo, build_dir, module, from_json)
    # (rel, line) 去重（同一行可能既有 line 又有 branch 未覆盖）
    items = []
    seen = set()
    for it in uncovered:
        if it["kind"] == "nodata":
            items.append({"rel": it["file"], "line": 0, "snippet": "",
                          "kind": "nodata"})
            continue
        key = (it["file"], it["line"])
        if key in seen:
            continue
        seen.add(key)
        items.append({"rel": it["file"], "line": it["line"],
                      "snippet": it["snippet"], "kind": it["kind"]})
    # 旧条目按 (rel, 规范化文本) 分桶
    buckets = {}
    for e in entries:
        buckets.setdefault((e[0], norm(e[4])), []).append(e)
    matched, new_items, used = [], [], set()
    for it in items:
        if it["line"] == 0:
            new_items.append(it)
            continue
        lines = current_source(repo, it["rel"])
        text = lines[it["line"] - 1] if lines else ""
        cand = buckets.get((it["rel"], norm(text)), [])
        best = None
        for e in cand:
            if id(e) in used:
                continue
            if best is None or abs(e[1] - it["line"]) < abs(best[1] - it["line"]):
                best = e
        if best is not None:
            used.add(id(best))
            matched.append({"rel": it["rel"], "line": it["line"],
                            "anchor": line_anchor(text),
                            "cls": best[2], "reason": best[3],
                            "text": text.strip()})
        else:
            it["text"] = text.strip()
            new_items.append(it)
    dropped = [e for e in entries if id(e) not in used]
    return {"matched": matched, "new": new_items, "dropped": dropped,
            "directives": directives, "commit": commit}


def render_exceptions(module, result, commit):
    out = ["# %s 模块覆盖率例外登记（v8.3 源码行锚点格式）" % module,
           "# 格式：<include 相对路径>:<行号> sha=<12hex 源码行锚点> [分类] 理由",
           "# 锚点由 tools/coverage_report.py 逐条校验：源码行变化 → 门禁 FAIL，"
           "须人工复核后重新登记（禁止只改行号）。",
           "# 迁移基线：commit %s（旧行号 → 旧源码文本匹配到当前行）"
           % ((commit or "HEAD")[:12]),
           "# 共 %d 条（严格来说：仅登记旧理由可匹配的结构性行；当前未覆盖但"
           "无法匹配旧理由的行在迁移报告中列为「待人工分类」，不写入本文件）。"
           % len(result["matched"]),
           ""]
    for d in result["directives"]:
        out.append(d)
    if result["directives"]:
        out.append("")
    by_file = {}
    for m in result["matched"]:
        by_file.setdefault(m["rel"], []).append(m)
    for rel in sorted(by_file):
        out.append("## %s" % rel)
        for m in sorted(by_file[rel], key=lambda x: x["line"]):
            cls = m["cls"] or "结构性不可达"
            out.append("%s:%d sha=%s [%s] %s"
                       % (rel, m["line"], m["anchor"], cls, m["reason"]))
        out.append("")
    # 注意：当前未覆盖但旧登记匹配不到理由的行 **不写进例外文件**（否则等于把
    # 「还没写测试的可达行」提前从分母剔除，正是本机制要杜绝的假绿）。它们只
    # 出现在迁移报告的「待人工分类」里，必须补测试或经人工判定后手工登记。
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description="覆盖率例外登记锚点迁移")
    ap.add_argument("--repo", default=".")
    ap.add_argument("--build-dir", required=True)
    ap.add_argument("--from-json", default="",
                    help="复用 coverage_report --format json --no-exceptions "
                         "的全模块输出（避免逐模块重复采集）")
    ap.add_argument("--module", default="",
                    help="只迁移某模块（默认 17 个公开模块）")
    ap.add_argument("--write", action="store_true", help="写回例外文件")
    ap.add_argument("--dry-run", action="store_true", help="只报告不写")
    ap.add_argument("--report", default="", help="迁移报告 markdown 输出路径")
    args = ap.parse_args()
    repo = os.path.abspath(args.repo)
    modules = ([args.module] if args.module else
               ["algorithm", "atomic", "bitset", "chrono", "concurrency",
                "container", "error", "functional", "iterator", "memory",
                "move", "smart_ptr", "tuple", "typeindex", "type_traits",
                "utility", "variadic"])
    report = ["# 覆盖率例外登记迁移报告（v8.3 锚点）", ""]
    rows = []
    for mod in modules:
        try:
            result = migrate_module(repo, os.path.abspath(args.build_dir), mod,
                                    args.from_json)
        except Exception as exc:  # noqa: BLE001
            print("SKIP %s：%s" % (mod, exc))
            report.append("- SKIP %s：%s" % (mod, exc))
            continue
        n_m = len(result["matched"])
        n_new = len([x for x in result["new"] if x.get("line", 0)])
        n_drop = len(result["dropped"])
        rows.append((mod, n_m, n_new, n_drop))
        text = render_exceptions(mod, result, result["commit"])
        if args.write:
            path = os.path.join(repo, "docs", "test-contract",
                                "%s.coverage-exceptions" % mod)
            open(path, "w", encoding="utf-8").write(text)
        report.append("## %s：迁移 %d / 待分类 %d / 已覆盖移除 %d"
                      % (mod, n_m, n_new, n_drop))
        for n in result["new"]:
            if n.get("line", 0):
                report.append("  - 待分类 %s:%d %s"
                              % (n["rel"], n["line"], n.get("text", "")[:120]))
        if n_new:
            print("%-12s 迁移=%-3d 待分类=%-3d 移除=%-3d" % (mod, n_m, n_new, n_drop))
        else:
            print("%-12s 迁移=%-3d 待分类=0   移除=%-3d" % (mod, n_m, n_drop))
    if args.report:
        open(args.report, "w", encoding="utf-8").write("\n".join(report) + "\n")
    print("合计：%d 条自动迁移；%d 条待人工分类；%d 条旧登记已覆盖/消失"
          % (sum(r[1] for r in rows), sum(r[2] for r in rows),
             sum(r[3] for r in rows)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
