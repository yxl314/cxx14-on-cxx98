#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""cpd_guard.py —— 复制粘贴（CPD）审计守卫：基线 / 排除表 / actionable 克隆 / 白名单。

背景
    底层穿透分析（《底层穿透与重复造轮子分析.md》）要求 CPD 审计**必做**：
    用 PMD CPD 量出当前重复基线，区分「C++98 标准库要求的必要重复」与
    「可复用却重复实现」，并把后者变成只减不增的 allowlist，防止回潮。
    本工具**不默认加入 ctest**（CPD 噪声大、需要 java/pmd），由 audit 任务
    显式执行；`--gate` 可选，用于 CI 的重复度趋势门禁。

工作方式
    1) 调用 PMD CPD 生成 CSV：
         pmd cpd --language cpp --minimum-tokens 100 \
             --ignore-identifiers --ignore-literals \
             --dir src/include/cxx14 --format csv --report-file <tmp>.csv
       CSV 列：lines,tokens,occurrences, <startLine>,<file>, <startLine>,<file>, ...
    2) 解析克隆组，分三类排除（排除表见 EXCLUSION_TABLE）：
         container_wrapper  C++98 标准容器包装族（map/multimap、set/multiset、
                            unordered_*、queue/stack 等）——标准要求的必要重复；
         same_file_arity   同一文件内的模板/arity 展开（function/bind/tuple/
                            future/mutex 等），不是跨文件重复；
         arity_family      arity 展开族文件之间的重复；
       其它为 **actionable**（跨文件、非容器/非 arity，理论上可复用）。
    3) 与 config/cpd_allowlist.json 对账：
         - allowlist 条目 = 文件集合（排序、去重）+ tokens + occurrences；
         - tokens 允许 ±max(10, 5%) 容差（局部改动导致的 token 漂移），
           occurrences 必须一致（新增第 3 份拷贝 = 回潮）；
         - 匹配不上的 actionable 克隆 = **新增 actionable 克隆**，--gate FAIL。
    4) 报告/JSON 输出：总克隆组、排除表计数、actionable 清单、白名单命中、
       新增 actionable 数；「新增 actionable 克隆数」基线口径 = 0。

CLI
    python3 src/tools/cpd_guard.py --repo src                 # 报告（退出码 0）
    python3 src/tools/cpd_guard.py --repo src --gate          # 审计门禁
    python3 src/tools/cpd_guard.py --repo src --json out.json
    python3 src/tools/cpd_guard.py --selftest                 # 离线自检
    python3 src/tools/cpd_guard.py --repo src --baseline-out /tmp/cpd_allowlist.json
        # 产出当前 actionable 基线 JSON（人工补 reason 后替换 config/cpd_allowlist.json）
    缺 pmd（或 java）时：打印醒目 SKIP 并退出 0（--require-tool 时退出 2）。

退出码：0 = 报告完成/无新增；1 = --gate 有新增 actionable 克隆；2 = 用法错误。
"""
from __future__ import print_function

import argparse
import csv
import json
import os
import shutil
import subprocess
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_ALLOWLIST = "config/cpd_allowlist.json"
DEFAULT_DIRS = ["src/include/cxx14"]
DEFAULT_MIN_TOKENS = 100
TIMEOUT_CPD = 600

EXCLUSION_TABLE = [
    {
        "id": "container_wrapper",
        "desc": "C++98 标准容器包装族（map/multimap、set/multiset、unordered_*、"
                "queue/stack 等）：标准库要求的必要重复，不合并公共类型",
    },
    {
        "id": "same_file_arity",
        "desc": "同一文件内的模板/arity 展开（function/bind/tuple/future/mutex 等）："
                "非跨文件重复，合并会破坏 arity 展开的可读性",
    },
    {
        "id": "arity_family",
        "desc": "arity 展开族文件之间的重复（function/tuple/future/mutex/thread/"
                "variadic 等），属于同一套展开框架",
    },
]
CONTAINER_PREFIXES = (
    "src/include/cxx14/container/",
    "src/include/cxx14/detail/container/",
)
ARITY_FAMILY_PREFIXES = (
    "src/include/cxx14/functional/function.hpp",
    "src/include/cxx14/detail/function_base.hpp",
    "src/include/cxx14/detail/tuple.hpp",
    "src/include/cxx14/variadic/",
    "src/include/cxx14/detail/variadic_pp.hpp",
    "src/include/cxx14/concurrency/future.hpp",
    "src/include/cxx14/concurrency/thread.hpp",
    "src/include/cxx14/concurrency/mutex.hpp",
    "src/include/cxx14/concurrency/condition_variable.hpp",
    "src/include/cxx14/concurrency/shared_mutex.hpp",
)


# ---------------------------------------------------------------------------
# 配置/工具
# ---------------------------------------------------------------------------
def find_config(repo, name, explicit=None):
    if explicit:
        return explicit
    base = os.path.abspath(repo)
    for path in (os.path.join(base, name),
                 os.path.join(os.path.dirname(base), name)):
        if os.path.isfile(path):
            return path
    return os.path.join(os.path.dirname(base), name)


def load_allowlist(repo, explicit=None):
    path = find_config(repo, DEFAULT_ALLOWLIST, explicit)
    if not os.path.isfile(path):
        return {"version": 1, "baseline": {}, "entries": []}, path
    with open(path, "r", encoding="utf-8") as fh:
        data = json.load(fh)
    data.setdefault("entries", [])
    data.setdefault("baseline", {})
    return data, path


def find_pmd(explicit=None):
    if explicit:
        if os.path.isfile(explicit) and os.access(explicit, os.X_OK):
            return explicit
        return None
    return shutil.which("pmd")


# ---------------------------------------------------------------------------
# PMD CPD 调用 / CSV 解析
# ---------------------------------------------------------------------------
def run_cpd(pmd, repo, dirs, min_tokens, ignore_identifiers, ignore_literals):
    fd, csv_path = tempfile.mkstemp(prefix="cpd_guard_", suffix=".csv")
    os.close(fd)
    cmd = [pmd, "cpd", "--language", "cpp",
           "--minimum-tokens", str(min_tokens)]
    if ignore_identifiers:
        cmd.append("--ignore-identifiers")
    if ignore_literals:
        cmd.append("--ignore-literals")
    for d in dirs:
        cmd.extend(["--dir", d])
    cmd.extend(["--format", "csv", "--report-file", csv_path,
                "--no-fail-on-violation"])
    try:
        proc = subprocess.Popen(cmd, cwd=repo, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        out, _ = proc.communicate(timeout=TIMEOUT_CPD)
        text = out.decode("utf-8", "replace")
    except OSError as exc:
        raise SystemExit("[cpd_guard] ERROR: 无法执行 pmd: %s" % exc)
    except subprocess.TimeoutExpired:
        proc.kill()
        os.unlink(csv_path)
        raise SystemExit("[cpd_guard] ERROR: pmd cpd 超时（>%ss）" % TIMEOUT_CPD)
    if not os.path.isfile(csv_path) or os.path.getsize(csv_path) == 0:
        os.unlink(csv_path)
        raise SystemExit("[cpd_guard] ERROR: pmd cpd 未产出 CSV\n%s"
                         % text[-2000:])
    return csv_path, text


def parse_cpd_csv(csv_path, repo):
    """解析 CPD CSV → [{"lines","tokens","occurrences","files","starts"}]。"""
    groups = []
    with open(csv_path, "r", encoding="utf-8", errors="replace") as fh:
        reader = csv.reader(fh)
        header = next(reader, None)
        if not header or "tokens" not in header:
            raise SystemExit("[cpd_guard] ERROR: 未识别的 CPD CSV 表头: %r"
                             % (header,))
        for row in reader:
            if len(row) < 3:
                continue
            lines, tokens, occ = int(row[0]), int(row[1]), int(row[2])
            rest = row[3:]
            files, starts = [], []
            for idx in range(0, len(rest) - 1, 2):
                starts.append(int(rest[idx]))
                files.append(normalize_path(rest[idx + 1], repo))
            groups.append({"lines": lines, "tokens": tokens,
                           "occurrences": occ, "files": files,
                           "starts": starts})
    groups.sort(key=lambda g: (-g["tokens"], sorted(set(g["files"]))))
    return groups


def normalize_path(path, repo):
    path = path.replace("\\", "/")
    if os.path.isabs(path):
        try:
            path = os.path.relpath(path, os.path.abspath(repo))
        except ValueError:
            pass
    return path.replace(os.sep, "/")


# ---------------------------------------------------------------------------
# 分类 / 白名单
# ---------------------------------------------------------------------------
def classify(group):
    """返回 (kind, reason_id)；kind ∈ {container_wrapper, same_file_arity,
    arity_family, actionable}。"""
    files = sorted(set(group["files"]))
    if not files:
        return "actionable", None
    if all(f.startswith(CONTAINER_PREFIXES) for f in files):
        return "container_wrapper", "container_wrapper"
    if len(files) == 1:
        return "same_file_arity", "same_file_arity"
    if all(any(f.startswith(p) for p in ARITY_FAMILY_PREFIXES) for f in files):
        return "arity_family", "arity_family"
    return "actionable", None


def token_tolerance(tokens):
    return max(10, int(round(tokens * 0.05)))


def match_entry(group, entry):
    """签名匹配：文件集合 + occurrences 一致 + tokens 在容差内。"""
    if sorted(set(group["files"])) != sorted(set(entry.get("files", []))):
        return False
    if int(entry.get("occurrences", group["occurrences"])) != \
            group["occurrences"]:
        return False
    base = int(entry.get("tokens", group["tokens"]))
    return abs(group["tokens"] - base) <= token_tolerance(base)


def partition(groups, allowlist):
    entries = allowlist.get("entries", [])
    stats = {item["id"]: 0 for item in EXCLUSION_TABLE}
    actionable = []
    for group in groups:
        kind, _ = classify(group)
        if kind == "actionable":
            actionable.append(group)
        else:
            stats[kind] += 1
    used = [0] * len(entries)
    allowlisted = []
    new_groups = []
    for group in actionable:
        matched = None
        for idx, entry in enumerate(entries):
            limit = int(entry.get("count", 1))
            if used[idx] >= limit:
                continue
            if match_entry(group, entry):
                matched = idx
                break
        if matched is None:
            new_groups.append(group)
        else:
            used[matched] += 1
            allowlisted.append({"group": group, "entry": entries[matched]})
    stale = [entries[idx] for idx in range(len(entries)) if used[idx] == 0]
    return {
        "excluded": stats,
        "excluded_total": sum(stats.values()),
        "actionable": actionable,
        "allowlisted": allowlisted,
        "new": new_groups,
        "used": used,
        "stale": stale,
    }


# ---------------------------------------------------------------------------
# 报告
# ---------------------------------------------------------------------------
def fmt_files(group, limit=3):
    files = sorted(set(group["files"]))
    shown = files[:limit]
    text = " <-> ".join(os.path.basename(f) for f in shown)
    if len(files) > limit:
        text += " ..."
    return text


def print_report(groups, part, allowlist, allow_path, min_tokens,
                 ignore_identifiers, ignore_literals, verbose=False):
    print("== cpd_guard：CPD 重复实现审计")
    print("   白名单：%s（%d 项）" % (allow_path, len(allowlist["entries"])))
    print("   CPD 口径：min-tokens=%d ignore_identifiers=%s ignore_literals=%s"
          % (min_tokens, ignore_identifiers, ignore_literals))
    print("   克隆组总数：%d" % len(groups))
    print("\n   排除表（标准库必要重复 / 非跨文件重复）：")
    for item in EXCLUSION_TABLE:
        print("     %-18s %-4d  %s"
              % (item["id"], part["excluded"][item["id"]], item["desc"]))
    print("     小计：排除 %d 组，actionable %d 组"
          % (part["excluded_total"], len(part["actionable"])))
    print("\n   actionable 克隆（跨文件、非容器/非 arity）：")
    if not part["actionable"]:
        print("     （无）")
    for group in part["actionable"]:
        mark = "ALLOW" if any(item["group"] is group
                              for item in part["allowlisted"]) else "NEW  "
        print("     [%s] %-4d tokens / %-3d lines / %d 处  %s"
              % (mark, group["tokens"], group["lines"],
                 group["occurrences"], fmt_files(group)))
        if verbose:
            for f, s in zip(group["files"], group["starts"]):
                print("             %s:%d" % (f, s))
    count = sum(int(e.get("count", 1)) for e in allowlist["entries"])
    print("\n   白名单命中：%d / %d 组（%d 条 entry）；新增 actionable 克隆：%d"
          % (len(part["allowlisted"]), count, len(allowlist["entries"]),
             len(part["new"])))
    if part["new"]:
        print("\n   新增 actionable 克隆（回潮，--gate 判 FAIL）：")
        for group in part["new"]:
            print("     %d tokens / %d 处  %s"
                  % (group["tokens"], group["occurrences"],
                     " <-> ".join(sorted(set(group["files"])))))
    if part["stale"]:
        print("\n   提示：白名单条目当前 0 命中（代码已清零，可删条目）：")
        for entry in part["stale"]:
            print("     %s" % " <-> ".join(sorted(set(entry.get("files", [])))))
    baseline = allowlist.get("baseline", {})
    if baseline:
        print("\n   基线口径：actionable=%s，新增 actionable 基线 = %s"
              % (baseline.get("actionable_groups", "?"),
                 baseline.get("new_actionable_baseline", 0)))
    ok = not part["new"]
    print("\n小结：%s（克隆组 %d，actionable %d，新增 %d）"
          % ("PASS" if ok else "FAIL", len(groups),
             len(part["actionable"]), len(part["new"])))
    return 0 if ok else 1


def result_json(groups, part, allowlist, allow_path, min_tokens,
                ignore_identifiers, ignore_literals):
    return {
        "version": 1,
        "generated_by": "cpd_guard",
        "allowlist": allow_path,
        "params": {"min_tokens": min_tokens,
                   "ignore_identifiers": ignore_identifiers,
                   "ignore_literals": ignore_literals},
        "groups_total": len(groups),
        "exclusion_table": EXCLUSION_TABLE,
        "excluded": part["excluded"],
        "excluded_total": part["excluded_total"],
        "actionable_total": len(part["actionable"]),
        "allowlisted": len(part["allowlisted"]),
        "new_actionable": len(part["new"]),
        "new_actionable_baseline": 0,
        "new_groups": [
            {"files": sorted(set(g["files"])), "tokens": g["tokens"],
             "lines": g["lines"], "occurrences": g["occurrences"],
             "starts": g["starts"]} for g in part["new"]],
        "actionable_groups": [
            {"files": sorted(set(g["files"])), "tokens": g["tokens"],
             "lines": g["lines"], "occurrences": g["occurrences"],
             "starts": g["starts"]} for g in part["actionable"]],
        "stale_entries": part["stale"],
        "status": "FAIL" if part["new"] else "PASS",
    }


def build_baseline(groups, part):
    entries = []
    by_key = {}
    for group in part["actionable"]:
        files = sorted(set(group["files"]))
        key = (tuple(files), group["tokens"], group["occurrences"])
        if key in by_key:
            by_key[key]["count"] += 1
            continue
        entry = {
            "files": files,
            "tokens": group["tokens"],
            "lines": group["lines"],
            "occurrences": group["occurrences"],
            "count": 1,
            "reason": "（待人工补充：为什么可复用却重复实现）",
            "phase": "底层穿透收敛",
        }
        by_key[key] = entry
        entries.append(entry)
    return {
        "version": 1,
        "generated_by": "cpd_guard",
        "baseline": {
            "dirs": DEFAULT_DIRS,
            "min_tokens": DEFAULT_MIN_TOKENS,
            "ignore_identifiers": True,
            "ignore_literals": True,
            "groups_total": len(groups),
            "excluded_groups": part["excluded_total"],
            "actionable_groups": len(part["actionable"]),
            "new_actionable_baseline": 0,
        },
        "entries": entries,
    }


# ---------------------------------------------------------------------------
# 自检（离线，不依赖 pmd/java）
# ---------------------------------------------------------------------------
def selftest():
    """用合成 CSV 行验证解析/分类/白名单/门禁逻辑。"""
    repo = "/tmp/cpd_guard_selftest_repo"
    groups = [
        # 容器包装：排除
        {"lines": 418, "tokens": 2003, "occurrences": 2,
         "files": ["src/include/cxx14/container/map.hpp",
                   "src/include/cxx14/container/multimap.hpp"],
         "starts": [550, 410]},
        # 同文件 arity：排除
        {"lines": 300, "tokens": 1200, "occurrences": 4,
         "files": ["src/include/cxx14/concurrency/future.hpp"] * 4,
         "starts": [100, 200, 300, 400]},
        # arity 族：排除
        {"lines": 50, "tokens": 130, "occurrences": 2,
         "files": ["src/include/cxx14/detail/function_base.hpp",
                   "src/include/cxx14/functional/function.hpp"],
         "starts": [10, 20]},
        # actionable 已登记（token 漂移 3，容差内）
        {"lines": 115, "tokens": 851, "occurrences": 2,
         "files": ["src/include/cxx14/detail/container/allocator.hpp",
                   "src/include/cxx14/detail/memory/allocator_traits.hpp"],
         "starts": [434, 267]},
        # actionable 未登记：新增 → 门禁 FAIL
        {"lines": 40, "tokens": 200, "occurrences": 2,
         "files": ["src/include/cxx14/a.hpp", "src/include/cxx14/b.hpp"],
         "starts": [1, 2]},
    ]
    allowlist = {
        "version": 1,
        "baseline": {"actionable_groups": 1, "new_actionable_baseline": 0},
        "entries": [{
            "files": ["src/include/cxx14/detail/container/allocator.hpp",
                      "src/include/cxx14/detail/memory/allocator_traits.hpp"],
            "tokens": 848,
            "occurrences": 2,
            "reason": "selftest",
            "phase": "selftest",
        }],
    }
    part = partition(groups, allowlist)
    cases = [
        ("容器包装族排除（2 组）", part["excluded"]["container_wrapper"] == 1),
        ("同文件 arity 排除（4 处合并为 1 组）",
         part["excluded"]["same_file_arity"] == 1),
        ("arity 族排除", part["excluded"]["arity_family"] == 1),
        ("actionable = 2 组", len(part["actionable"]) == 2),
        ("白名单命中（token 漂移容差内）", len(part["allowlisted"]) == 1),
        ("新增 actionable 克隆 = 1", len(part["new"]) == 1),
        ("无悬空白名单", not part["stale"]),
    ]
    # token 漂移超容差 → 视为新克隆
    drifted = dict(groups[3])
    drifted["tokens"] = 848 + token_tolerance(848) + 1
    part2 = partition([drifted], allowlist)
    cases.append(("token 漂移超容差 → 新克隆", len(part2["new"]) == 1))
    # occurrences 增加 → 回潮
    occ3 = dict(groups[3])
    occ3 = {"lines": occ3["lines"], "tokens": occ3["tokens"],
            "occurrences": 3, "files": occ3["files"] + occ3["files"][:1],
            "starts": occ3["starts"] + [1]}
    part3 = partition([occ3], allowlist)
    cases.append(("occurrences 增加 → 新克隆", len(part3["new"]) == 1))
    bad = [name for name, ok in cases if not ok]
    for name, ok in cases:
        print("  %-46s %s" % (name, "PASS" if ok else "FAIL"))
    print("\n[cpd_guard selftest] 克隆组 %d，排除 %d，actionable %d；PASS %d/%d"
          % (len(groups), part["excluded_total"],
             len(part["actionable"]), len(cases) - len(bad), len(cases)))
    return 0 if not bad else 1


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根（默认本工具上一级仓库）")
    ap.add_argument("--dirs", default=None,
                    help="参与扫描的目录（相对 repo，逗号分隔；默认 src/include/cxx14）")
    ap.add_argument("--min-tokens", type=int, default=DEFAULT_MIN_TOKENS)
    ap.add_argument("--keep-identifiers", action="store_true",
                    help="不忽略标识符（默认忽略，口径见分析文档）")
    ap.add_argument("--keep-literals", action="store_true",
                    help="不忽略字面量（默认忽略）")
    ap.add_argument("--pmd", default=None, help="pmd 可执行路径（默认 PATH 查找）")
    ap.add_argument("--allowlist", default=None,
                    help="白名单 JSON（默认 <repo>/config/cpd_allowlist.json）")
    ap.add_argument("--gate", action="store_true",
                    help="审计门禁：新增 actionable 克隆退出 1")
    ap.add_argument("--require-tool", action="store_true",
                    help="缺少 pmd 时退出 2（默认 SKIP 退出 0）")
    ap.add_argument("--json", default="", help="结果 JSON 文件")
    ap.add_argument("--baseline-out", default="",
                    help="把当前 actionable 克隆写成基线 JSON（人工补 reason）")
    ap.add_argument("--verbose", action="store_true", help="打印克隆位置")
    ap.add_argument("--selftest", action="store_true", help="离线合成自检")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    repo = os.path.abspath(args.repo or os.path.join(_HERE, ".."))
    # 允许 --repo 指向 src/（与其它 guard 一致）：自动上提到项目根，
    # 这样默认目录 src/include/cxx14 仍按项目根解析。
    if (os.path.isdir(os.path.join(repo, "include", "cxx14"))
            and os.path.basename(repo) == "src"):
        repo = os.path.dirname(repo)
    dirs = ([d.strip() for d in args.dirs.split(",") if d.strip()]
            if args.dirs else list(DEFAULT_DIRS))
    missing_dirs = [d for d in dirs if not os.path.isdir(os.path.join(repo, d))]
    if missing_dirs:
        print("[cpd_guard] ERROR: 扫描目录不存在（repo=%s）：%s"
              % (repo, ", ".join(missing_dirs)))
        return 2
    allowlist, allow_path = load_allowlist(repo, args.allowlist)
    if args.baseline_out:
        # 基线模式不需要白名单
        pass
    pmd = find_pmd(args.pmd)
    if not pmd:
        print("[cpd_guard] SKIP: 未找到 pmd（PMD CPD）；未做重复度审计、"
              "**不表示通过**")
        print("           安装 pmd（含 java）后重跑；CI 严格模式可加 "
              "--require-tool 使缺失工具直接失败。")
        if args.json:
            with open(args.json, "w", encoding="utf-8") as fh:
                json.dump({"version": 1, "generated_by": "cpd_guard",
                           "status": "skipped", "gate_status": "skip",
                           "reason": "pmd not found"}, fh,
                          ensure_ascii=False, indent=1)
        return 2 if args.require_tool else 0

    ignore_identifiers = not args.keep_identifiers
    ignore_literals = not args.keep_literals
    csv_path, raw = run_cpd(pmd, repo, dirs, args.min_tokens,
                            ignore_identifiers, ignore_literals)
    try:
        groups = parse_cpd_csv(csv_path, repo)
    finally:
        try:
            os.unlink(csv_path)
        except OSError:
            pass
    if not groups:
        print("[cpd_guard] ERROR: CPD 结果为 0 组克隆（扫描目录为空或 pmd 失败）："
              "%s" % ", ".join(dirs))
        return 2
    part = partition(groups, allowlist)

    if args.baseline_out:
        baseline = build_baseline(groups, part)
        with open(args.baseline_out, "w", encoding="utf-8") as fh:
            json.dump(baseline, fh, ensure_ascii=False, indent=2)
        print("[cpd_guard] 已写出基线：%s（actionable %d 组；请人工补 reason）"
              % (args.baseline_out, len(part["actionable"])))
        return 0

    rc = print_report(groups, part, allowlist, allow_path, args.min_tokens,
                      ignore_identifiers, ignore_literals, args.verbose)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(result_json(groups, part, allowlist, allow_path,
                                  args.min_tokens, ignore_identifiers,
                                  ignore_literals), fh,
                      ensure_ascii=False, indent=1)
        print("   JSON：%s" % args.json)
    return (1 if rc != 0 else 0) if args.gate else 0


if __name__ == "__main__":
    sys.exit(main())
