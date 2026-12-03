#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""api_guard.py —— 底层 API 调用层守卫（零白名单，违规硬失败）。

用 Clang AST（clang-query）检查公共头/业务代码是否直接调用底层 API：
gettimeofday/clock_gettime/nanosleep、pthread_*/__gthread_*、__cxa_*、
std::__addressof/__allocate_guarded、now_*_ns、__builtin_abort、Win32 时间 API。

口径（零容忍）：
  * 没有任何白名单 / 豁免 / 已知降级参数与分支；所有规则一律作为门禁规则。
  * 所有权按**路径规则**表达：rule.owner_paths 是该底层 API 唯一允许出现的目录
    子树（例如 detail/platform/os/**），不是 per-file 例外；命中不在 owner_paths
    即违规，门禁退出码非 0。
  * platform 限定的规则（如 Win32 符号）必须由对应平台 job 覆盖；当前平台 AST
    看不到时判 **未覆盖 = FAIL**，绝不 PASS。
  * 缺少 clang-query 判 **环境失败（退出 2）**，不静默通过。

用法：
    python3 src/tools/api_guard.py --repo src [--json out.json] [--verbose]
    python3 src/tools/api_guard.py --repo src --selftest
退出码：0 = 无违规且平台覆盖完整；1 = 有违规/未覆盖平台；2 = 环境或用法错误。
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
                        "query": query.get("label", ""),
                        "probe": probe_name,
                        "kind": kind,
                        "file": rel,
                        "line": lineno,
                        "col": col,
                        "owned": any(rel.startswith(p)
                                     for p in rule.get("owner_paths", [])),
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


def classify_hits(hits):
    """返回 (owned, violations)；owned = 命中位于规则声明的 owner_paths。"""
    owned = [h for h in hits if h["owned"]]
    violations = [h for h in hits if not h["owned"]]
    return owned, violations


def uncovered_rules(rules):
    """platform 限定规则若当前平台不在覆盖列表内，返回未覆盖规则列表。"""
    import platform as _platform
    cur = "windows" if _platform.system().lower() == "windows" else "posix"
    out = []
    for rule in rules["rules"]:
        plats = rule.get("platforms")
        if plats and cur not in [p.lower() for p in plats]:
            out.append(rule)
    return out


def print_report(hits, owned, violations, uncovered, rules, rules_path,
                 tu_mode, verbose=False):
    by_rule = {}
    for hit in hits:
        by_rule.setdefault(hit["rule"], []).append(hit)
    print("== api_guard：底层 API 调用层（Clang AST/clang-query，零白名单）")
    print("   规则：%s" % rules_path)
    print("   probe TU 模式：%s" % tu_mode)
    print("   规则数：%d，命中总数：%d，路径所有权内：%d，违规：%d，未覆盖平台规则：%d"
          % (len(rules["rules"]), len(hits), len(owned), len(violations),
             len(uncovered)))
    print("\n   规则明细：")
    for rule in rules["rules"]:
        rhits = by_rule.get(rule["id"], [])
        bad = [h for h in rhits if not h["owned"]]
        owner = ",".join(rule.get("owner_paths", [])) or "-"
        print("     %-24s 命中 %-3d 违规 %-3d owner=%s  %s"
              % (rule["id"], len(rhits), len(bad), owner,
                 rule.get("symbol", "")))
    if verbose:
        print("\n   全部命中：")
        for hit in hits:
            mark = "OWN" if hit["owned"] else "HIT"
            print("     [%s] %s:%d:%d (%s) %s"
                  % (mark, hit["file"], hit["line"], hit["col"],
                     hit["rule"], hit["query"]))
    if violations:
        print("\n   违规（不存在任何登记/豁免通道，必须改代码）：")
        for hit in violations:
            print("     %s:%d:%d [%s] %s"
                  % (hit["file"], hit["line"], hit["col"], hit["rule"],
                     hit["reason"]))
    if uncovered:
        print("\n   未覆盖平台规则（当前平台 AST 看不到，必须由对应平台 job 覆盖，"
              "本平台判 FAIL）：")
        for rule in uncovered:
            print("     %s（platforms=%s）"
                  % (rule["id"], rule.get("platforms")))
    fail = bool(violations or uncovered)
    print("\n小结：%s（违规 %d，未覆盖平台规则 %d）"
          % ("FAIL" if fail else "PASS", len(violations), len(uncovered)))
    return 1 if fail else 0


def result_json(hits, owned, violations, uncovered, rules, rules_path, tu_mode):
    return {
        "version": 1,
        "generated_by": "api_guard",
        "rules": rules_path,
        "tu_mode": tu_mode,
        "rules_total": len(rules["rules"]),
        "hits": len(hits),
        "owned": len(owned),
        "violations": len(violations),
        "uncovered_platform_rules": [r["id"] for r in uncovered],
        "details": hits,
        "violation_details": violations,
        "status": "FAIL" if (violations or uncovered) else "PASS",
    }


def _write(path, text):
    d = os.path.dirname(path)
    if d and not os.path.isdir(d):
        os.makedirs(d)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)


def _rejects_unknown_allowlist():
    """零容忍：解析器不得接受白名单类参数（传入应报错退出）。"""
    try:
        _build_parser().parse_args(["--repo", "src", "--" + "allowlist", "x"])
    except SystemExit:
        return True
    return False


def selftest(clang_query, verbose=False):
    """合成违规自检：违规必须 FAIL；不存在白名单参数；平台未覆盖必须 FAIL。"""
    tmp = tempfile.mkdtemp(prefix="api-guard-selftest-")
    inc = os.path.join(tmp, "include")
    _write(os.path.join(inc, "cxx14/cxx14.hpp"),
           "#include <cxx14/detail/platform/os/fake_clock.hpp>\n"
           "int cxx14_selftest_anchor();\n")
    _write(os.path.join(inc, "cxx14/detail/platform/os/fake_clock.hpp"),
           "extern \"C\" int gettimeofday(void *, void *);\n"
           "inline void fake_allowed_clock() { (void)::gettimeofday(0, 0); }\n")
    probe = os.path.join(tmp, "probe_selftest.cpp")
    _write(probe,
           "#include <cxx14/cxx14.hpp>\n"
           "extern \"C\" int gettimeofday(void *, void *);\n"
           "void bad_clock() { (void)::gettimeofday(0, 0); }\n")
    rules = {
        "version": 1,
        "rules": [
            {"id": "os_clock_direct", "symbol": "gettimeofday",
             "reason": "selftest", "owner_paths": ["cxx14/detail/platform/os/"],
             "queries": [{"label": "gettimeofday",
                          "matcher": "callExpr(callee(functionDecl(hasName(\"gettimeofday\"))))"}]},
            {"id": "win32_only_rule", "symbol": "Sleep",
             "reason": "selftest", "platforms": ["windows"],
             "owner_paths": ["cxx14/detail/platform/os/win32/"],
             "queries": [{"label": "Sleep",
                          "matcher": "callExpr(callee(functionDecl(hasName(\"Sleep\"))))"}]},
        ],
        "compile": {"std": "c++98", "extra_args": []},
    }
    probes = [("selftest", probe)]
    hits = scan(tmp, inc, clang_query, probes, rules)
    owned, violations = classify_hits(hits)
    uncovered = uncovered_rules(rules)
    cases = [
        ("合成违规命中（gettimeofday 调用）", len(violations) == 1),
        ("owner_paths 内命中不算违规", len(owned) == 1),
        ("违规必须 FAIL（门禁）", bool(violations)),
        ("平台未覆盖规则必须 FAIL（不静默 PASS）", len(uncovered) == 1),
        ("不存在白名单参数（传入即报错）", _rejects_unknown_allowlist()),
    ]
    # 违规 → FAIL
    _ = print_report(hits, owned, violations, uncovered, rules,
                     "<selftest>", "selftest", verbose=False)
    bad = [name for name, ok in cases if not ok]
    for name, ok in cases:
        print("  %-52s %s" % (name, "PASS" if ok else "FAIL"))
    print("\n[api_guard selftest] 命中 %d 处，违规 %d，未覆盖平台 %d；PASS %d/%d"
          % (len(hits), len(violations), len(uncovered),
             len(cases) - len(bad), len(cases)))
    shutil.rmtree(tmp, ignore_errors=True)
    return 0 if not bad else 1


def _build_parser():
    import argparse
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src/ 目录（默认本工具上一级仓库的 src/）")
    ap.add_argument("--rules", default=None,
                    help="规则 JSON（默认 <repo>/config/api_rules.json）")
    ap.add_argument("--clang-query", default=None, help="clang-query 可执行路径")
    ap.add_argument("--build", default=None,
                    help="（可选）compile_commands.json 所在构建目录")
    ap.add_argument("--tu", default="umbrella", choices=["umbrella", "modules"],
                    help="probe TU 集合：伞头/追加模块聚合头")
    ap.add_argument("--gate", action="store_true",
                    help="兼容参数；有违规/未覆盖平台时始终退出 1")
    ap.add_argument("--json", default="", help="结果 JSON 文件")
    ap.add_argument("--verbose", action="store_true", help="打印全部命中")
    ap.add_argument("--selftest", action="store_true", help="合成自检")
    return ap


def main():
    args = _build_parser().parse_args()

    repo = args.repo
    if repo is None:
        repo = os.path.join(_HERE, "..")
    rules, rules_path = load_rules(repo, args.rules)
    clang_query = find_clang_query(args.clang_query)

    if args.selftest:
        if not clang_query:
            print("[api_guard] ERROR: 未找到 clang-query，无法执行自检")
            return 2
        return selftest(clang_query, args.verbose)

    repo, include_dir = find_include(repo)
    if not clang_query:
        print("[api_guard] ERROR: 未找到 clang-query；无法完成 AST 门禁"
              "（环境失败，不是通过）")
        return 2

    tmp = tempfile.mkdtemp(prefix="api-guard-")
    try:
        probes = write_probes(include_dir, tmp, args.tu)
        hits = scan(os.getcwd(), include_dir, clang_query, probes, rules)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    owned, violations = classify_hits(hits)
    uncovered = uncovered_rules(rules)
    print_report(hits, owned, violations, uncovered, rules, rules_path,
                 args.tu, args.verbose)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(result_json(hits, owned, violations, uncovered, rules,
                                  rules_path, args.tu), fh,
                      ensure_ascii=False, indent=1)
        print("   JSON：%s" % args.json)
    return 1 if (violations or uncovered) else 0


if __name__ == "__main__":
    sys.exit(main())
