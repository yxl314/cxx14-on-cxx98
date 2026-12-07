#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""cpd_guard.py —— 复制粘贴（CPD）审计守卫（零白名单，actionable 克隆直接失败）。

用 PMD CPD 量出重复组，并区分：
  * 排除类（C++98 标准容器包装族 / 同文件模板-arity 展开 / arity 族）：结构性重复，
    由代码内分类规则判定，不是可配置白名单；
  * actionable：跨文件、非容器/非 arity 的可复用重复——**存在即门禁 FAIL**。
没有任何白名单 / 基线文件 / 只减不增 / 豁免参数；新增 actionable 克隆无法登记放行。

用法：
    python3 tools/cpd_guard.py --repo . [--json out.json] [--verbose]
    python3 tools/cpd_guard.py --selftest
缺 pmd（或 java）判环境失败（退出 2），不静默通过。
退出码：0 = 无 actionable；1 = 有 actionable；2 = 环境/用法错误。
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
DEFAULT_DIRS = ["include/cxx14"]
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
# 规范前缀（布局无关）：扫描结果先归一化到 include/cxx14/... 再分类，
# 新旧布局（include/cxx14 与 include/cxx14）判定一致。
INCLUDE_CANON = "include/cxx14/"
CONTAINER_PREFIXES = (
    INCLUDE_CANON + "container/",
    INCLUDE_CANON + "detail/container/",
)


def _canon_path(path):
    """把扫描路径归一化到 include/cxx14/... 形式（兼容旧布局的 src/ 前缀）。"""
    path = path.replace(os.sep, "/")
    old = "src/" + INCLUDE_CANON
    if path.startswith(old):
        return path[len("src/"):]
    return path
ARITY_FAMILY_PREFIXES = (
    INCLUDE_CANON + "functional/function.hpp",
    INCLUDE_CANON + "detail/function_base.hpp",
    INCLUDE_CANON + "detail/tuple.hpp",
    INCLUDE_CANON + "variadic/",
    INCLUDE_CANON + "detail/variadic_pp.hpp",
    INCLUDE_CANON + "concurrency/future.hpp",
    INCLUDE_CANON + "concurrency/thread.hpp",
    INCLUDE_CANON + "concurrency/mutex.hpp",
    INCLUDE_CANON + "concurrency/condition_variable.hpp",
    INCLUDE_CANON + "concurrency/shared_mutex.hpp",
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
    files = sorted(set(_canon_path(f) for f in group["files"]))
    if not files:
        return "actionable", None
    if all(f.startswith(CONTAINER_PREFIXES) for f in files):
        return "container_wrapper", "container_wrapper"
    if len(files) == 1:
        return "same_file_arity", "same_file_arity"
    if all(any(f.startswith(p) for p in ARITY_FAMILY_PREFIXES) for f in files):
        return "arity_family", "arity_family"
    return "actionable", None


def partition(groups):
    """分类：排除结构性重复，actionable 全部视为必须修复的重复（无放行）。"""
    stats = {item["id"]: 0 for item in EXCLUSION_TABLE}
    actionable = []
    for group in groups:
        kind, _ = classify(group)
        if kind == "actionable":
            actionable.append(group)
        else:
            stats[kind] += 1
    return {
        "excluded": stats,
        "excluded_total": sum(stats.values()),
        "actionable": actionable,
        "new": actionable,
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


def fmt_files(group, limit=3):
    files = sorted(set(group["files"]))
    shown = files[:limit]
    text = " <-> ".join(os.path.basename(f) for f in shown)
    if len(files) > limit:
        text += " ..."
    return text


def print_report(groups, part, min_tokens, ignore_identifiers,
                 ignore_literals, verbose=False):
    print("== cpd_guard：CPD 重复实现审计（零白名单）")
    print("   CPD 口径：min-tokens=%d ignore_identifiers=%s ignore_literals=%s"
          % (min_tokens, ignore_identifiers, ignore_literals))
    print("   克隆组总数：%d" % len(groups))
    print("\n   结构性排除（代码内分类，不是可配置白名单）：")
    for item in EXCLUSION_TABLE:
        print("     %-18s %-4d  %s"
              % (item["id"], part["excluded"][item["id"]], item["desc"]))
    print("     小计：排除 %d 组，actionable %d 组"
          % (part["excluded_total"], len(part["actionable"])))
    print("\n   actionable 克隆（跨文件、非容器/非 arity；存在即 FAIL）：")
    if not part["actionable"]:
        print("     （无）")
    for group in part["actionable"]:
        print("     [FAIL] %-4d tokens / %-3d lines / %d 处  %s"
              % (group["tokens"], group["lines"], group["occurrences"],
                 fmt_files(group)))
        if verbose:
            for f, s in zip(group["files"], group["starts"]):
                print("             %s:%d" % (f, s))
    fail = bool(part["actionable"])
    print("\n小结：%s（克隆组 %d，actionable %d）"
          % ("FAIL" if fail else "PASS", len(groups),
             len(part["actionable"])))
    return 1 if fail else 0


def result_json(groups, part, min_tokens, ignore_identifiers,
                ignore_literals):
    return {
        "version": 1,
        "generated_by": "cpd_guard",
        "params": {"min_tokens": min_tokens,
                   "ignore_identifiers": ignore_identifiers,
                   "ignore_literals": ignore_literals},
        "groups_total": len(groups),
        "exclusion_table": EXCLUSION_TABLE,
        "excluded": part["excluded"],
        "excluded_total": part["excluded_total"],
        "actionable_total": len(part["actionable"]),
        "actionable_groups": [
            {"files": sorted(set(g["files"])), "tokens": g["tokens"],
             "lines": g["lines"], "occurrences": g["occurrences"],
             "starts": g["starts"]} for g in part["actionable"]],
        "status": "FAIL" if part["actionable"] else "PASS",
    }


# ---------------------------------------------------------------------------
# 自检（离线，不依赖 pmd/java）
# ---------------------------------------------------------------------------
def selftest():
    """离线合成克隆组：验证分类/actionable 直接 FAIL（无白名单可放行）。"""
    groups = [
        {"lines": 418, "tokens": 2003, "occurrences": 2,
         "files": ["include/cxx14/container/map.hpp",
                   "include/cxx14/container/multimap.hpp"],
         "starts": [550, 410]},
        {"lines": 300, "tokens": 1200, "occurrences": 4,
         "files": ["include/cxx14/concurrency/future.hpp"] * 4,
         "starts": [100, 200, 300, 400]},
        {"lines": 50, "tokens": 130, "occurrences": 2,
         "files": ["include/cxx14/detail/function_base.hpp",
                   "include/cxx14/functional/function.hpp"],
         "starts": [10, 20]},
        {"lines": 115, "tokens": 851, "occurrences": 2,
         "files": ["include/cxx14/detail/container/allocator.hpp",
                   "include/cxx14/detail/memory/allocator_traits.hpp"],
         "starts": [434, 267]},
        {"lines": 40, "tokens": 200, "occurrences": 2,
         "files": ["include/cxx14/a.hpp", "include/cxx14/b.hpp"],
         "starts": [1, 2]},
    ]
    part = partition(groups)
    cases = [
        ("容器包装族排除", part["excluded"]["container_wrapper"] == 1),
        ("同文件 arity 排除", part["excluded"]["same_file_arity"] == 1),
        ("arity 族排除", part["excluded"]["arity_family"] == 1),
        ("actionable = 2 组", len(part["actionable"]) == 2),
        ("actionable 直接判 FAIL（无白名单）", len(part["new"]) == 2),
        ("无白名单/基线放行参数",
         ("allow" + "list") not in open(__file__, encoding="utf-8").read()
         and ("base" + "line") not in open(__file__, encoding="utf-8").read()),
    ]
    bad = [name for name, ok in cases if not ok]
    for name, ok in cases:
        print("  %-46s %s" % (name, "PASS" if ok else "FAIL"))
    print("\n[cpd_guard selftest] 克隆组 %d，排除 %d，actionable %d；PASS %d/%d"
          % (len(groups), part["excluded_total"], len(part["actionable"]),
             len(cases) - len(bad), len(cases)))
    return 0 if not bad else 1


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main():
    import argparse
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根（默认本工具上一级仓库）")
    ap.add_argument("--dirs", default=None,
                    help="参与扫描的目录（相对 repo，逗号分隔；默认 include/cxx14）")
    ap.add_argument("--min-tokens", type=int, default=DEFAULT_MIN_TOKENS)
    ap.add_argument("--keep-identifiers", action="store_true",
                    help="不忽略标识符（默认忽略）")
    ap.add_argument("--keep-literals", action="store_true",
                    help="不忽略字面量（默认忽略）")
    ap.add_argument("--pmd", default=None, help="pmd 可执行路径（默认 PATH 查找）")
    ap.add_argument("--gate", action="store_true",
                    help="兼容参数；有 actionable 克隆时始终退出 1")
    ap.add_argument("--json", default="", help="结果 JSON 文件")
    ap.add_argument("--verbose", action="store_true", help="打印克隆位置")
    ap.add_argument("--selftest", action="store_true", help="离线合成自检")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    repo = os.path.abspath(args.repo or os.path.join(_HERE, ".."))
    if (os.path.isdir(os.path.join(repo, "include", "cxx14"))
            and os.path.basename(repo) == "src"):
        repo = os.path.dirname(repo)
    if args.dirs:
        dirs = [d.strip() for d in args.dirs.split(",") if d.strip()]
    elif os.path.isdir(os.path.join(repo, "include", "cxx14")):
        # 标准模块化布局：公开头在仓库根 include/cxx14（无 src/ 前缀）。
        dirs = ["include/cxx14"]
    else:
        dirs = list(DEFAULT_DIRS)
    missing_dirs = [d for d in dirs if not os.path.isdir(os.path.join(repo, d))]
    if missing_dirs:
        print("[cpd_guard] ERROR: 扫描目录不存在（repo=%s）：%s"
              % (repo, ", ".join(missing_dirs)))
        return 2
    pmd = find_pmd(args.pmd)
    if not pmd:
        print("[cpd_guard] ERROR: 未找到 pmd（PMD CPD）；无法完成重复度门禁"
              "（环境失败，不是通过）")
        return 2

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
    part = partition(groups)
    rc = print_report(groups, part, args.min_tokens, ignore_identifiers,
                      ignore_literals, args.verbose)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(result_json(groups, part, args.min_tokens,
                                  ignore_identifiers, ignore_literals), fh,
                      ensure_ascii=False, indent=1)
        print("   JSON：%s" % args.json)
    return 1 if rc != 0 else 0


if __name__ == "__main__":
    sys.exit(main())
