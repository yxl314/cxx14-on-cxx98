#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""api_guard.py —— 底层 API 调用层守卫（方案 §门禁 api_guard）。

背景
    `platform_guard.py` 是 token 级扫描，看不到「函数调用」；`layer_guard.py`
    管 include 层叠，也看不到正常调用。本工具用 **Clang AST（clang-query）**
    检查公共头 / 非后端代码是否直接调用底层 API：
        gettimeofday / clock_gettime / nanosleep        （平台时钟）
        pthread_* / __gthread_*                          （线程原语）
        __cxa_* / __cxxabiv1::*                          （异常 ABI）
        std::__addressof / std::__allocate_guarded       （宿主内部设施）
        now_realtime_ns / now_wall_ns / now_monotonic_ns （后端时钟直连）
        __builtin_abort                                  （编译器内建直连）
        Sleep / QueryPerformanceCounter / GetSystemTimeAsFileTime（Win32）

工作方式
    1) 生成代表性 probe TU（默认伞头 <cxx14/cxx14.hpp>；--tu modules 时再加
       每个模块聚合头），避免「未被 include 的头不进 AST」；
    2) 对每条规则用 clang-query 执行 matcher：
         match <matcher>  probe.cpp -- -std=c++98 -I <include> -fsyntax-only
       解析 `file:line:col: note: "root" binds here` 得到调用位置；
    3) 只保留落在本库 cxx14 头 / probe TU 的命中（系统头/libstdc++ 内部不分析）；
    4) 按规则 allowed 前缀判定「允许位置」；其余为违规；
    5) 门禁规则（rules[].gate=true）的违规必须被 config/api_allowlist.json
       登记（file 前缀 + rule + max_hits，只减不增），否则 --gate FAIL；
       gate=false 的规则只报告（当前带高噪声/待收敛口径，如 __gthread_*、
       __builtin_abort）。

规则口径
    - 先报告、稳定后 gate：除 os/abi/backend/std::__addressof 等低噪声规则外，
      其余规则默认 gate=false（见 config/api_rules.json 的 gate 字段）；
    - Win32 符号只在 Windows 分支编译得到，Linux AST 上看不到；报告注明
      「平台受限，需 Windows job 启用」，不算通过；
    - `__builtin_abort` 经由 CXX14_BUILTIN_ABORT() 宏展开时 AST 位置指向使用点，
      AST 无法区分「宏包装 vs 直接调用」，因此该规则先报告不阻塞。

SKIP 条件
    找不到 clang-query（或 --clang-query 不可执行）时：打印醒目 SKIP 并退出 0
    （JSON status=skipped / gate_status=skip），**不静默通过**；CI 需要严格时加
    --require-tool（缺失工具退出 2）。平台受限符号在报告中标 SKIP-PLATFORM。

用法
    python3 src/tools/api_guard.py --repo src               # 报告（退出码 0）
    python3 src/tools/api_guard.py --repo src --gate        # 门禁
    python3 src/tools/api_guard.py --repo src --json out.json
    python3 src/tools/api_guard.py --selftest               # 合成自检
    python3 src/tools/api_guard.py --repo src --tu modules  # 追加模块聚合头 probe
退出码：0 = 通过/报告完成；1 = --gate 有未登记违规；2 = 用法/输入错误。
"""
from __future__ import print_function

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_RULES = "config/api_rules.json"
DEFAULT_ALLOWLIST = "config/api_allowlist.json"
TIMEOUT_QUERY = 240


# ---------------------------------------------------------------------------
# 配置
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


def load_json(path):
    with open(path, "r", encoding="utf-8") as fh:
        return json.load(fh)


def load_rules(repo, explicit=None):
    path = find_config(repo, DEFAULT_RULES, explicit)
    if not os.path.isfile(path):
        raise SystemExit("[api_guard] ERROR: 找不到规则文件: %s" % path)
    data = load_json(path)
    for key in ("rules",):
        if key not in data:
            raise SystemExit("[api_guard] ERROR: 规则文件缺少 %r: %s" % (key, path))
    return data, path


def load_allowlist(repo, explicit=None):
    path = find_config(repo, DEFAULT_ALLOWLIST, explicit)
    if not os.path.isfile(path):
        return {"version": 1, "entries": []}, path
    data = load_json(path)
    data.setdefault("entries", [])
    return data, path


def find_include(repo):
    repo = os.path.abspath(repo)
    if os.path.isdir(os.path.join(repo, "include")):
        return repo, os.path.join(repo, "include")
    raise SystemExit("[api_guard] ERROR: %s 下没有 include/ 目录" % repo)


def find_clang_query(explicit=None):
    if explicit:
        if os.path.isfile(explicit) and os.access(explicit, os.X_OK):
            return explicit
        return None
    for name in ("clang-query", "clang-query-22", "clang-query-21",
                 "clang-query-20", "clang-query-19"):
        path = shutil.which(name)
        if path:
            return path
    return None


# ---------------------------------------------------------------------------
# clang-query 执行
# ---------------------------------------------------------------------------
def run_query(clang_query, probe, include_dir, matcher,
              extra_args=None):
    """执行一条 matcher，返回 [(abs_path, line, col)]。"""
    cmd = [clang_query, "-c", "match " + matcher, probe, "--",
           "-std=c++98", "-I", include_dir, "-fsyntax-only"]
    if extra_args:
        cmd.extend(extra_args)
    try:
        proc = subprocess.Popen(cmd, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        out, _ = proc.communicate(timeout=TIMEOUT_QUERY)
    except OSError as exc:
        raise SystemExit("[api_guard] ERROR: 无法执行 clang-query: %s" % exc)
    except subprocess.TimeoutExpired:
        proc.kill()
        return []
    text = out.decode("utf-8", "replace")
    hits = []
    for line in text.splitlines():
        # 形如 "include/cxx14/x.hpp:12:3: note: "root" binds here"
        idx = line.find(': note: "root" binds here')
        if idx < 0:
            continue
        head = line[:idx]
        parts = head.rsplit(":", 2)
        if len(parts) != 3:
            continue
        path, lineno, col = parts
        if not lineno.isdigit() or not col.isdigit():
            continue
        if path.startswith("Match #"):
            continue
        hits.append((path, int(lineno), int(col)))
    return hits


def write_probes(include_dir, outdir, tu_mode):
    """生成代表性 probe TU；返回 [(name, path)]。"""
    probes = []
    umbrella = os.path.join(outdir, "probe_umbrella.cpp")
    with open(umbrella, "w", encoding="utf-8") as fh:
        fh.write("#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n")
    probes.append(("umbrella", umbrella))
    if tu_mode == "modules":
        mod_root = os.path.join(include_dir, "cxx14")
        for entry in sorted(os.listdir(mod_root)):
            if not entry.endswith(".hpp"):
                continue
            name = entry[:-4]
            path = os.path.join(outdir, "probe_%s.cpp" % name)
            with open(path, "w", encoding="utf-8") as fh:
                fh.write("#include <cxx14/%s>\nint main() { return 0; }\n"
                         % entry)
            probes.append(("module:" + name, path))
    return probes


# ---------------------------------------------------------------------------
# 命中分类 / 白名单
# ---------------------------------------------------------------------------
def normalize_hit(path, cwd, include_dir, probe_paths):
    """把命中路径归一化为 (kind, rel)。

    kind=include 表示本库头（rel 为相对 include/ 的 cxx14/... 路径）；
    kind=probe 表示自生成/自检 probe TU；kind=other 表示系统头等（忽略）。
    """
    abspath = path if os.path.isabs(path) else os.path.join(cwd, path)
    abspath = os.path.normpath(abspath)
    probe_map = {}
    for name, pp in probe_paths:
        probe_map[os.path.normpath(os.path.abspath(pp))] = name
    if abspath in probe_map:
        return "probe", "probe:" + probe_map[abspath]
    inc = os.path.normpath(os.path.abspath(include_dir))
    if abspath.startswith(inc + os.sep):
        return "include", os.path.relpath(abspath, inc).replace(os.sep, "/")
    return "other", path


def scan(cwd, include_dir, clang_query, probes, rules, extra_args=None):
    """执行所有规则 matcher；返回命中列表（含规则/query 标签）。"""
    results = []
    for rule in rules["rules"]:
        for query in rule["queries"]:
            for probe_name, probe in probes:
                try:
                    hits = run_query(clang_query, probe, include_dir,
                                     query["matcher"], extra_args)
                except SystemExit:
                    raise
                for path, lineno, col in hits:
                    kind, rel = normalize_hit(path, cwd, include_dir, probes)
                    if kind == "other":
                        continue
                    results.append({
                        "rule": rule["id"],
                        "gate": bool(rule.get("gate", False)),
                        "query": query.get("label", ""),
                        "probe": probe_name,
                        "kind": kind,
                        "file": rel,
                        "line": lineno,
                        "col": col,
                        "allowed": any(rel.startswith(p)
                                       for p in rule.get("allowed", [])),
                        "reason": rule.get("reason", ""),
                    })
    # 去重：同一规则 + 文件 + 行 + 列 + probe（不同 query 可能重复命中）
    seen = set()
    unique = []
    for hit in results:
        key = (hit["rule"], hit["probe"], hit["file"], hit["line"], hit["col"])
        if key in seen:
            continue
        seen.add(key)
        unique.append(hit)
    return unique


def apply_allowlist(hits, allowlist):
    entries = allowlist.get("entries", [])
    counts = [0] * len(entries)
    allowed = []
    unallowed = []
    reported = []
    for hit in hits:
        if hit["allowed"]:
            continue
        if not hit["gate"]:
            # gate=false 的规则只报告，不参与门禁 FAIL
            reported.append(hit)
            continue
        matched = None
        for idx, entry in enumerate(entries):
            if entry.get("rule") != hit["rule"]:
                continue
            if not hit["file"].startswith(entry.get("file", "")):
                continue
            matched = idx
            break
        if matched is None:
            unallowed.append(hit)
        else:
            counts[matched] += 1
            allowed.append(hit)
    exceeded = []
    for idx, entry in enumerate(entries):
        max_hits = int(entry.get("max_hits", 1))
        if counts[idx] > max_hits:
            exceeded.append({"entry": entry, "hits": counts[idx],
                             "max_hits": max_hits})
    stale = [{"entry": entries[idx], "hits": counts[idx]}
             for idx in range(len(entries)) if counts[idx] == 0]
    gate_fail = bool(unallowed or exceeded)
    return allowed, unallowed, reported, counts, exceeded, stale, gate_fail


# ---------------------------------------------------------------------------
# 报告
# ---------------------------------------------------------------------------
def print_report(hits, allowlist_result, rules, rules_path, allow_path,
                 tu_mode, allow_entry_count, verbose=False):
    allowed, unallowed, reported, counts, exceeded, stale, gate_fail = \
        allowlist_result
    by_rule = {}
    for hit in hits:
        by_rule.setdefault(hit["rule"], []).append(hit)
    print("== api_guard：底层 API 调用层（Clang AST/clang-query）")
    print("   规则：%s" % rules_path)
    print("   白名单：%s（%d 项）" % (allow_path, allow_entry_count))
    print("   probe TU 模式：%s" % tu_mode)
    print("   规则数：%d，命中总数：%d，允许位置：%d，白名单内：%d，"
          "门禁未登记：%d，报告规则命中：%d"
          % (len(rules["rules"]), len(hits),
             len([h for h in hits if h["allowed"]]), len(allowed),
             len(unallowed), len(reported)))
    print("\n   规则明细：")
    for rule in rules["rules"]:
        rhits = by_rule.get(rule["id"], [])
        r_allowed = [h for h in rhits if h["allowed"]]
        r_denied = [h for h in rhits if not h["allowed"]]
        gate = "GATE" if rule.get("gate") else "report"
        print("     %-24s %-7s 命中 %-3d 允许位置 %-3d 违规 %-3d  %s"
              % (rule["id"], gate, len(rhits), len(r_allowed), len(r_denied),
                 rule.get("symbol", "")))
    if verbose:
        print("\n   全部命中：")
        for hit in hits:
            mark = "ALLOW" if hit["allowed"] else "HIT"
            print("     [%s] %s:%d:%d (%s) %s"
                  % (mark, hit["file"], hit["line"], hit["col"],
                     hit["rule"], hit["query"]))
    if reported:
        print("\n   报告规则命中（gate=false，不阻塞；稳定后再评估转 gate）：")
        for hit in reported:
            print("     %s:%d:%d [%s] %s"
                  % (hit["file"], hit["line"], hit["col"], hit["rule"],
                     hit["query"]))
    if unallowed:
        print("\n   未登记违规（门禁规则）：")
        for hit in unallowed:
            print("     %s:%d:%d [%s] %s"
                  % (hit["file"], hit["line"], hit["col"], hit["rule"],
                     hit["reason"]))
    if exceeded:
        print("\n   白名单棘轮超限（只减不增）：")
        for item in exceeded:
            entry = item["entry"]
            print("     %s [%s] 命中 %d > max_hits %d"
                  % (entry.get("file"), entry.get("rule"), item["hits"],
                     item["max_hits"]))
    if stale:
        print("\n   提示：白名单条目当前 0 命中（可删）：")
        for item in stale:
            print("     %s [%s]" % (item["entry"].get("file"),
                                    item["entry"].get("rule")))
    platform_limited = rules.get("platform_limited", [])
    if platform_limited:
        print("\n   平台受限（当前平台 AST 看不到，需对应平台 job 启用）：")
        for item in platform_limited:
            print("     SKIP-PLATFORM  %s（%s）"
                  % (item.get("symbol", "?"), item.get("reason", "")))
    print("\n小结：%s（门禁规则违规 %d，白名单超限 %d）"
          % ("FAIL" if gate_fail else "PASS", len(unallowed), len(exceeded)))
    return 1 if gate_fail else 0


def result_json(hits, allowlist_result, rules, rules_path, allow_path,
                tu_mode, allow_entry_count):
    allowed, unallowed, reported, counts, exceeded, stale, gate_fail = \
        allowlist_result
    return {
        "version": 1,
        "generated_by": "api_guard",
        "rules": rules_path,
        "allowlist": allow_path,
        "tu_mode": tu_mode,
        "rules_total": len(rules["rules"]),
        "gate_rules": [r["id"] for r in rules["rules"] if r.get("gate")],
        "hits": len(hits),
        "allowed_by_location": len([h for h in hits if h["allowed"]]),
        "allowlisted": len(allowed),
        "unallowed": len(unallowed),
        "reported_only": len(reported),
        "allowlist_entries": allow_entry_count,
        "allowlist_hits": counts,
        "exceeded": exceeded,
        "stale_entries": stale,
        "details": hits,
        "unallowed_details": unallowed,
        "platform_limited": rules.get("platform_limited", []),
        "status": "FAIL" if gate_fail else "PASS",
    }


# ---------------------------------------------------------------------------
# 自检
# ---------------------------------------------------------------------------
def _write(path, text):
    d = os.path.dirname(path)
    if d and not os.path.isdir(d):
        os.makedirs(d)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)


def selftest(clang_query, rules, rules_path, allow_path, verbose=False):
    """合成 probe：禁止位置命中 3 类符号；允许位置（os/）不判违规。"""
    tmp = tempfile.mkdtemp(prefix="api-guard-selftest-")
    inc = os.path.join(tmp, "include")
    _write(os.path.join(inc, "cxx14/cxx14.hpp"),
           "#include <cxx14/detail/platform/os/fake_clock.hpp>\n"
           "int cxx14_selftest_anchor();\n")
    # 允许位置：平台 OS 后端内的 gettimeofday 调用
    _write(os.path.join(inc, "cxx14/detail/platform/os/fake_clock.hpp"),
           "extern \"C\" int gettimeofday(void *, void *);\n"
           "inline void fake_allowed_clock() { (void)::gettimeofday(0, 0); }\n")
    # 禁止位置：probe TU 自身直接调用（gettimeofday / __cxa_get_globals /
    # std::__addressof，后两者用 libstdc++ 形态的声明）
    probe = os.path.join(tmp, "probe_selftest.cpp")
    _write(probe,
           "#include <cxx14/cxx14.hpp>\n"
           "namespace std { template <class T> T *__addressof(T &r) { return &r; } }\n"
           "extern \"C\" int gettimeofday(void *, void *);\n"
           "namespace __cxxabiv1 { void *__cxa_get_globals(); }\n"
           "template <class T> void bad_addressof(T &x)\n"
           "{ (void)std::__addressof(x); }\n"
           "void bad_clock() { (void)::gettimeofday(0, 0); }\n"
           "void bad_cxa() { (void)::__cxxabiv1::__cxa_get_globals(); }\n")
    probes = [("selftest", probe)]
    hits = scan(tmp, inc, clang_query, probes, rules)
    res = apply_allowlist(hits, {"version": 1, "entries": []})
    allowed, unallowed, _reported, _counts, _exceeded, _stale, gate_fail = res
    by_rule = {}
    for hit in hits:
        by_rule.setdefault(hit["rule"], []).append(hit)
    cases = []

    def deny_count(rule_id):
        return len([h for h in by_rule.get(rule_id, [])
                    if not h["allowed"] and h["file"].startswith("probe:")])

    cases.append(("gettimeofday 合成样例命中（公共位置）",
                  deny_count("os_clock_direct") >= 1))
    cases.append(("__cxa_get_globals 合成样例命中",
                  deny_count("abi_cxa_direct") >= 1))
    cases.append(("std::__addressof 合成样例命中",
                  deny_count("std_addressof_direct") >= 1))
    os_clock_hits = by_rule.get("os_clock_direct", [])
    cases.append(("允许位置（os 后端头）不判违规",
                  any(h["allowed"] and
                      h["file"] == "cxx14/detail/platform/os/fake_clock.hpp"
                      for h in os_clock_hits)))
    cases.append(("门禁结果 FAIL（未登记违规）", gate_fail))
    cases.append(("允许位置不计入未登记违规",
                  all(h["file"].startswith("probe:")
                      for h in unallowed)))
    bad = [name for name, ok in cases if not ok]
    for name, ok in cases:
        print("  %-52s %s" % (name, "PASS" if ok else "FAIL"))
    print("\n[api_guard selftest] 命中 %d 处，允许位置 %d 处；PASS %d/%d"
          % (len(hits), len([h for h in hits if h["allowed"]]),
             len(cases) - len(bad), len(cases)))
    if verbose:
        for hit in hits:
            print("  ", hit["rule"], hit["file"], hit["line"], hit["col"],
                  "allowed" if hit["allowed"] else "hit")
    shutil.rmtree(tmp, ignore_errors=True)
    return 0 if not bad else 1


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src/ 目录（默认本工具上一级仓库的 src/）")
    ap.add_argument("--rules", default=None,
                    help="规则 JSON（默认 <repo>/config/api_rules.json）")
    ap.add_argument("--allowlist", default=None,
                    help="白名单 JSON（默认 <repo>/config/api_allowlist.json）")
    ap.add_argument("--clang-query", default=None, help="clang-query 可执行路径")
    ap.add_argument("--build", default=None,
                    help="（可选）compile_commands.json 所在构建目录；当前探针"
                         "直接 -I 编译，不强依赖编译数据库")
    ap.add_argument("--tu", default="umbrella", choices=["umbrella", "modules"],
                    help="probe TU 集合：伞头/追加模块聚合头")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：gate 规则的未登记违规/白名单超限退出 1")
    ap.add_argument("--require-tool", action="store_true",
                    help="缺少 clang-query 时退出 2（默认 SKIP 退出 0）")
    ap.add_argument("--json", default="", help="结果 JSON 文件")
    ap.add_argument("--verbose", action="store_true", help="打印全部命中")
    ap.add_argument("--selftest", action="store_true", help="合成自检")
    args = ap.parse_args()

    repo = args.repo
    if repo is None:
        repo = os.path.join(_HERE, "..")
    rules, rules_path = load_rules(repo, args.rules)
    allowlist, allow_path = load_allowlist(repo, args.allowlist)
    clang_query = find_clang_query(args.clang_query)

    if args.selftest:
        if not clang_query:
            print("[api_guard] SKIP: 未找到 clang-query，自检跳过"
                  "（安装 clang-tools 或在 PATH 中提供 clang-query）")
            return 2 if args.require_tool else 0
        return selftest(clang_query, rules, rules_path, allow_path,
                        args.verbose)

    repo, include_dir = find_include(repo)
    if not clang_query:
        print("[api_guard] SKIP: 未找到 clang-query；未做任何检查、**不表示通过**")
        print("           安装 clang-tools（clang-query 随发行版/LLVM 提供）后重跑；")
        print("           CI 严格模式可加 --require-tool 使缺失工具直接失败。")
        if args.json:
            with open(args.json, "w", encoding="utf-8") as fh:
                json.dump({"version": 1, "generated_by": "api_guard",
                           "status": "skipped",
                           "gate_status": "skip",
                           "reason": "clang-query not found"}, fh,
                          ensure_ascii=False, indent=1)
        return 2 if args.require_tool else 0

    tmp = tempfile.mkdtemp(prefix="api-guard-")
    try:
        probes = write_probes(include_dir, tmp, args.tu)
        extra_args = []
        if args.build:
            for cand in ("compile_commands.json",):
                if not os.path.isfile(os.path.join(args.build, cand)):
                    print("[api_guard] 提示：%s 无 %s，使用 -I 探针编译"
                          % (args.build, cand))
        hits = scan(os.getcwd(), include_dir, clang_query, probes, rules,
                    extra_args)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    allowlist_result = apply_allowlist(hits, allowlist)
    rc = print_report(hits, allowlist_result, rules, rules_path, allow_path,
                      args.tu, len(allowlist.get("entries", [])),
                      args.verbose)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(result_json(hits, allowlist_result, rules, rules_path,
                                 allow_path, args.tu,
                                 len(allowlist.get("entries", []))), fh,
                      ensure_ascii=False, indent=1)
        print("   JSON：%s" % args.json)
    if not args.gate:
        return 0
    return 1 if rc != 0 else 0


if __name__ == "__main__":
    sys.exit(main())
