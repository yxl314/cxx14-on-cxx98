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
  * 宏展开归因：clang AST 的 `expanded from macro` 位置落在规则的 owner_paths
    时，该命中按 owner 命中计（合法平台收口宏，例如 CXX14_BUILTIN_ABORT()）；
    直接在非 owner 位置写 raw 调用/非 owner 宏展开仍违规。这是语义归因，不是
    文件白名单/豁免。
  * platform 限定的规则（如 Win32 符号）按 platforms 声明判定**平台适用性**：
    非适用平台记 N/A（不计未覆盖，不判 FAIL）；适用平台必须由对应平台 job
    实际执行并覆盖，无法证明覆盖时判 **未覆盖 = FAIL**，绝不 PASS。
  * 缺少 clang-query 判 **环境失败（退出 2）**，不静默通过。
  * `--selftest` 内置 win32_time_api 正向 fixture：公共模块直接 Sleep/
    QueryPerformanceCounter/GetSystemTimeAsFileTime 必须违规，detail/platform/
    os/win32/ owner 内必须 allowed；非适用平台记 N/A（不计未覆盖），适用平台
    无法证明覆盖/缺工具必须 FAIL。

平台契约（零 SKIP，平台适用性语义）：
  * `--platform auto|posix|windows`（默认 auto=宿主平台）。
  * 规则可用 `platforms` 声明**适用平台**（该底层 API 只在这些平台存在/可被
    AST 覆盖）。规则缺省 platforms = 全平台适用。
  * 判定分三类，互不混用：
      - 适用且本次运行已证明覆盖：正常执行，命中不在 owner_paths 即违规；
      - 非适用平台：记 **N/A（platform=...）**，不计入未覆盖、不判 FAIL；
        N/A 必须由规则声明的 platforms 事实可证明（不是“看不到就跳过”）；
      - 适用平台但本次运行**无法证明覆盖**（如 Windows 规则在非 Windows 目标
        上执行、缺工具、预检失败）：判 **未覆盖 = FAIL（退出 1/2）**，绝不 PASS。
  * `--platform windows` 必须在 Windows 目标上执行（`_WIN32` 预定义 +
    Windows clang-query）；预检失败 = 未验证 = FAIL（退出 2）。Linux 上
    Windows 专属规则是 N/A，不计未覆盖；但 Windows job 必须实际执行该规则，
    其在 Windows 上未覆盖仍然 FAIL。
  * `--compile-db <compile_commands.json>`：从 Windows TU 的编译命令提取
    `-D/-U/-I/-isystem/-target/--target/-fms-*` 等标志，作为 probe 编译参数；
    仍须通过 `_WIN32` 预检，否则未验证=FAIL。
  * Windows job 入口（clang-query.exe 在 PATH）：
        python tools/api_guard.py --repo . --platform windows --json out/api_guard_windows.json
  * 无 allowlist/baseline/skip/waiver 参数或放行分支。

用法：
    python3 tools/api_guard.py --repo . [--json out.json] [--verbose]
    python3 tools/api_guard.py --repo . --platform windows [--compile-db compile_commands.json]
    python3 tools/api_guard.py --repo . --selftest
退出码：0 = 无违规且平台覆盖完整；1 = 有违规/未覆盖平台；2 = 环境或用法错误。
"""
from __future__ import print_function

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from gate.console import configure_stdio  # noqa: E402
from gate.configio import load_rules as _load_rules  # noqa: E402

DEFAULT_RULES = "tools/config/api_rules.json"
TIMEOUT_QUERY = 240


# ---------------------------------------------------------------------------
# 配置
# ---------------------------------------------------------------------------
def load_rules(repo, explicit=None):
    return _load_rules("api_guard", repo, DEFAULT_RULES, explicit,
                       keys=("rules",))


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
# 平台 / compile_commands
# ---------------------------------------------------------------------------
PLATFORM_CHOICES = ("auto", "posix", "windows")
# 从 compile_commands.json 透传给 probe 的编译标志（Windows 目标头/宏/ABI）。
_COMPILE_DB_PREFIXES = ("-D", "-U", "-I", "-isystem", "-iquote", "-idirafter",
                        "-std=", "-target=", "--target=", "-fms-", "-m",
                        "-fno-", "-f")
_COMPILE_DB_SEPARATE = ("-I", "-isystem", "-iquote", "-idirafter",
                        "-target", "--target")
# clang-cl 的 /D /I /std: /fms-* 需归一化为 clang driver 标志。
_SLASH_MAP = (("/D", "-D"), ("/U", "-U"), ("/I", "-I"),
              ("/std:", "-std:"), ("/fms-", "-fms-"), ("/Fms-", "-fms-"))


def host_platform():
    import platform as _platform
    return "windows" if _platform.system().lower() == "windows" else "posix"


def resolve_platform(explicit):
    if explicit and explicit != "auto":
        return explicit
    return host_platform()


def _load_compile_entries(path):
    """读取 compile_commands.json 条目；不存在/不可解析/为空即退出 2（未验证=FAIL）。"""
    if not os.path.isfile(path):
        raise SystemExit("[api_guard] ERROR: compile_commands.json 不存在: %s"
                         "（未验证=FAIL）" % path)
    try:
        with open(path, "r", encoding="utf-8") as fh:
            entries = json.load(fh)
    except (OSError, ValueError) as exc:
        raise SystemExit("[api_guard] ERROR: 无法解析 compile_commands.json: %s"
                         "（未验证=FAIL）" % exc)
    if not isinstance(entries, list) or not entries:
        raise SystemExit("[api_guard] ERROR: compile_commands.json 为空"
                         "（未验证=FAIL）")
    return entries


def _split_command(command):
    """把 compile_commands 的 command 字符串拆成 argv（clang-cl 风格保留引号）。"""
    import shlex
    try:
        return shlex.split(command, posix=False)
    except ValueError:
        return command.split()


def _normalize_slash_flag(arg):
    """把单个 clang-cl 斜杠标志归一化为 clang driver 标志。"""
    for slash, dash in _SLASH_MAP:
        if arg.startswith(slash):
            return dash + arg[len(slash):]
    return arg


def _extract_compile_flags(args):
    """从 argv 中提取 probe 编译标志（保留原顺序与独立参数形式）。"""
    flags = []
    i = 0
    while i < len(args):
        arg = args[i]
        if arg in _COMPILE_DB_SEPARATE and i + 1 < len(args):
            flags.extend([arg, args[i + 1]])
            i += 2
            continue
        if arg in ("/I", "/D", "/U") and i + 1 < len(args):
            flags.extend(["-" + arg[1:], args[i + 1]])
            i += 2
            continue
        norm = _normalize_slash_flag(arg)
        if norm.startswith(_COMPILE_DB_PREFIXES):
            flags.append(norm)
        i += 1
    return flags


def parse_compile_db(path):
    """从 compile_commands.json 提取 probe 编译标志；失败退出 2（未验证=FAIL）。"""
    if not path:
        return [], ""
    entry = _load_compile_entries(path)[0]
    args = entry.get("arguments")
    if args is None:
        args = _split_command(entry.get("command") or "")
    flags = _extract_compile_flags(args)
    if not flags:
        raise SystemExit("[api_guard] ERROR: compile_commands.json 首条命令未提供"
                         "可用编译标志（未验证=FAIL）")
    return flags, entry.get("file", "")


def find_clang(clang_query):
    """Windows 预检用的 clang 驱动（优先与 clang-query 同目录）。"""
    names = ("clang.exe", "clang", "clang++.exe", "clang++", "clang-cl.exe",
             "clang-cl")
    qdir = os.path.dirname(os.path.abspath(clang_query))
    for name in names:
        cand = os.path.join(qdir, name)
        if os.path.isfile(cand) and os.access(cand, os.X_OK):
            return cand
    for name in names:
        path = shutil.which(name)
        if path:
            return path
    return None


def windows_preflight(clang_query, extra_args):
    """确认 probe 真的按 Windows 目标解析（_WIN32 预定义）；否则未验证=FAIL。"""
    clang = find_clang(clang_query)
    if not clang:
        print("[api_guard] ERROR: Windows 模式找不到 clang/clang-cl 驱动；"
              "未验证=FAIL（不是通过）")
        return False
    tmp = tempfile.mkdtemp(prefix="api-guard-winpre-")
    try:
        tu = os.path.join(tmp, "win_preflight.cpp")
        with open(tu, "w", encoding="utf-8") as fh:
            fh.write("#ifndef _WIN32\n#error API_GUARD_NOT_WINDOWS\n#endif\n"
                     "int main() { return 0; }\n")
        cmd = [clang, "-std=c++98", "-fsyntax-only"] + list(extra_args or []) + [tu]
        try:
            proc = subprocess.Popen(cmd, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT)
            out, _ = proc.communicate(timeout=TIMEOUT_QUERY)
            rc = proc.returncode
        except (OSError, subprocess.TimeoutExpired) as exc:
            print("[api_guard] ERROR: Windows 预检无法执行: %s；未验证=FAIL" % exc)
            return False
        if rc != 0:
            text = out.decode("utf-8", "replace")
            print("[api_guard] ERROR: Windows 模式 _WIN32 预检失败（rc=%d）；"
                  "未验证=FAIL（不是通过）" % rc)
            for line in text.splitlines()[:5]:
                print("           " + line)
            return False
        return True
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------------------------------------------------------------------
# clang-query 执行
# ---------------------------------------------------------------------------
_DIAG_ERROR_RE = re.compile(r":\d+:\d+:\s+(?:fatal\s+)?error:", re.IGNORECASE)
_ERROR_PREFIXES = ("error:", "fatal error:", "error parsing matcher")


def _query_error(text, returncode):
    """返回 clang-query 执行/解析错误；空串表示本次查询成功。

    注意：clang-query 在源文件有编译错误时仍可能返回 rc=0（AST 不完整），
    因此不能只看 returncode，必须同时识别诊断行；matcher 语法错误通常 rc!=0。
    """
    if returncode != 0:
        for line in text.splitlines():
            if line.strip():
                return "clang-query rc=%d: %s" % (returncode, line.strip())
        return "clang-query rc=%d（无输出）" % returncode
    for line in text.splitlines():
        low = line.strip().lower()
        if _DIAG_ERROR_RE.search(line):
            return line.strip()
        if low.startswith(_ERROR_PREFIXES):
            return line.strip()
        if "error parsing matcher" in low:
            return line.strip()
    return ""


def _parse_root_binding(line):
    """解析 `path:12:3: note: "root" binds here`；不匹配返回 None。"""
    idx = line.find(': note: "root" binds here')
    if idx < 0:
        return None
    parts = line[:idx].rsplit(":", 2)
    if len(parts) != 3:
        return None
    path, lineno, col = parts
    if not lineno.isdigit() or not col.isdigit():
        return None
    return path, int(lineno), int(col)


def _parse_expansion(line):
    """解析 `path:12:3: note: expanded from macro 'X'`；不匹配返回 None。"""
    idx = line.find(": note: expanded from macro '")
    if idx < 0:
        return None
    parts = line[:idx].rsplit(":", 2)
    if len(parts) != 3:
        return None
    epath, eline, ecol = parts
    if not eline.isdigit() or not ecol.isdigit():
        return None
    macro = ""
    q1 = line.find("'", idx)
    q2 = line.find("'", q1 + 1) if q1 >= 0 else -1
    if q1 >= 0 and q2 > q1:
        macro = line[q1 + 1:q2]
    return epath, int(eline), int(ecol), macro


def _parse_query_output(text):
    """把 clang-query 输出解析为 [(path, line, col, expansions), ...]。"""
    hits = []
    cur = None
    for line in text.splitlines():
        if line.startswith("Match #"):
            if cur is not None:
                hits.append(tuple(cur))
            cur = None
            continue
        root = _parse_root_binding(line)
        if root is not None:
            if cur is not None:
                hits.append(tuple(cur))
            cur = [root[0], root[1], root[2], []]
            continue
        expansion = _parse_expansion(line)
        if expansion is not None and cur is not None:
            cur[3].append(expansion)
    if cur is not None:
        hits.append(tuple(cur))
    return hits


def _timeout_error(proc):
    """超时清理：杀掉进程并返回门禁失败错误文本。"""
    proc.kill()
    try:
        out, _ = proc.communicate()
    except Exception:  # noqa: BLE001 - 超时清理失败不覆盖原始超时
        out = b""
    text = out.decode("utf-8", "replace")
    return "clang-query 超时（%ss）：%s" % (TIMEOUT_QUERY,
                                          text.strip()[:200])


def run_query(clang_query, probe, include_dir, matcher,
              extra_args=None, std=None):
    """执行一条 matcher，返回 (hits, error)。

    hits = [(abs_path, line, col, expansions)]；
    expansions = [(abs_path, line, col, macro_name), ...]，来自 clang-query 的
    `note: expanded from macro '...'` 行；用于判断合法平台收口宏的展开归属。
    error 非空表示 clang-query 执行失败、超时或 probe 解析失败；必须判门禁失败，
    不能当成“0 命中”静默 PASS。
    """
    cmd = [clang_query, "-c", "match " + matcher, probe, "--",
           "-std=" + (std or "c++98"), "-I", include_dir, "-fsyntax-only"]
    if extra_args:
        cmd.extend(extra_args)
    try:
        proc = subprocess.Popen(cmd, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        out, _ = proc.communicate(timeout=TIMEOUT_QUERY)
    except OSError as exc:
        raise SystemExit("[api_guard] ERROR: 无法执行 clang-query: %s" % exc)
    except subprocess.TimeoutExpired:
        return [], _timeout_error(proc)
    text = out.decode("utf-8", "replace")
    return _parse_query_output(text), _query_error(text, proc.returncode)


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


def _scan_compile_config(rules, extra_args):
    """返回 (std, query_extra)：规则 compile 段 + CLI 追加的编译标志。"""
    compile_cfg = rules.get("compile") or {}
    std = compile_cfg.get("std") or "c++98"
    query_extra = list(compile_cfg.get("extra_args") or [])
    if extra_args:
        query_extra.extend(extra_args)
    return std, query_extra


def _is_owned(rel, owners):
    """命中路径是否落在规则声明的 owner_paths 子树内。"""
    return any(rel.startswith(prefix) for prefix in owners)


def _record_query_error(errors, seen_errors, rule, query, probe_name, error):
    """按 (probe, error) 去重登记查询错误（同一错误只报一次）。"""
    key = (probe_name, error)
    if key in seen_errors:
        return
    seen_errors.add(key)
    errors.append({"rule": rule["id"],
                   "query": query.get("label", ""),
                   "probe": probe_name,
                   "error": error})


def _expand_macros(expansions, cwd, include_dir, probes, owners):
    """把宏展开位置归一化为 JSON 结构（只保留 include/probe 命中）。"""
    exps = []
    for epath, eline, ecol, macro in expansions:
        ekind, erel = normalize_hit(epath, cwd, include_dir, probes)
        if ekind in ("include", "probe"):
            exps.append({"file": erel, "line": eline, "col": ecol,
                         "macro": macro, "owned": _is_owned(erel, owners)})
    return exps


def _build_hit(rule, query, probe_name, hit, cwd, include_dir, probes):
    """把一条 clang-query 命中归一化为结果字典；系统头命中返回 None。"""
    path, lineno, col, expansions = hit
    kind, rel = normalize_hit(path, cwd, include_dir, probes)
    if kind == "other":
        return None
    owners = rule.get("owner_paths", [])
    exps = _expand_macros(expansions, cwd, include_dir, probes, owners)
    # 归属：root 在 owner_paths，或其合法平台收口宏定义也在 owner_paths
    # （AST 证明 raw 调用来自平台宏展开）。
    owned = _is_owned(rel, owners) or any(e["owned"] for e in exps)
    return {
        "rule": rule["id"],
        "query": query.get("label", ""),
        "probe": probe_name,
        "kind": kind,
        "file": rel,
        "line": lineno,
        "col": col,
        "owned": owned,
        "expansions": exps,
        "reason": rule.get("reason", ""),
    }


def _scan_rule(rule, probes, clang_query, include_dir, cwd, query_extra, std,
               errors, seen_errors):
    """执行一条规则的全部 query × probe，返回命中列表（错误另行登记）。"""
    results = []
    for query in rule["queries"]:
        for probe_name, probe in probes:
            try:
                hits, error = run_query(clang_query, probe, include_dir,
                                        query["matcher"],
                                        extra_args=query_extra, std=std)
            except SystemExit:
                raise
            if error:
                _record_query_error(errors, seen_errors, rule, query,
                                    probe_name, error)
                continue
            for hit in hits:
                item = _build_hit(rule, query, probe_name, hit, cwd,
                                   include_dir, probes)
                if item is not None:
                    results.append(item)
    return results


def _dedup_hits(results):
    """去重：同一规则 + 文件 + 行 + 列 + probe（不同 query 可能重复命中）。"""
    seen = set()
    unique = []
    for hit in results:
        key = (hit["rule"], hit["probe"], hit["file"], hit["line"], hit["col"])
        if key in seen:
            continue
        seen.add(key)
        unique.append(hit)
    return unique


def scan(cwd, include_dir, clang_query, probes, rules, extra_args=None):
    """执行所有规则 matcher；返回 (命中列表, 查询错误列表)。

    查询错误（clang-query 执行失败、超时、matcher 语法错误、probe 解析失败）
    必须由调用方判 FAIL；本函数不会把错误吞成“0 命中”。
    """
    errors = []
    seen_errors = set()
    std, query_extra = _scan_compile_config(rules, extra_args)
    results = []
    for rule in rules["rules"]:
        results.extend(_scan_rule(rule, probes, clang_query, include_dir, cwd,
                                  query_extra, std, errors, seen_errors))
    return _dedup_hits(results), errors


def classify_hits(hits):
    """返回 (owned, violations)；owned = 命中位于规则声明的 owner_paths。"""
    owned = [h for h in hits if h["owned"]]
    violations = [h for h in hits if not h["owned"]]
    return owned, violations


def is_applicable(rule, platform):
    """规则是否适用于 platform：platforms 缺省 = 全平台适用。

    platforms 是**适用性事实声明**（该底层 API 只在所列平台存在/可被 AST
    覆盖），不是覆盖结果、也不是放行开关：适用性只由规则数据决定，可证明。
    """
    plats = [p.lower() for p in rule.get("platforms") or []]
    return not plats or platform.lower() in plats


def partition_rules(rules, platform):
    """把规则分为 (适用规则, N/A 规则)；N/A = 当前平台非适用平台。"""
    applicable, na = [], []
    for rule in rules["rules"]:
        (applicable if is_applicable(rule, platform) else na).append(rule)
    return applicable, na


def uncovered_rules(rules, platform, covered_platforms=None):
    """适用平台规则若本次运行未证明覆盖当前平台，返回未覆盖规则（必须 FAIL）。

    covered_platforms = 本次运行实际验证过的平台集合：
      * 宿主平台 == 门禁平台（AST 用宿主头/目标语义真实解析）；
      * `--platform windows` 通过 `_WIN32` 预检后（目标语义已被证明）。
    适用规则在其平台上必须被执行；无法证明覆盖时绝不 PASS。
    """
    covered = {p.lower() for p in (covered_platforms or [])}
    out = []
    for rule in rules["rules"]:
        if not is_applicable(rule, platform):
            continue
        if platform.lower() not in covered:
            out.append(rule)
    return out


def _hits_by_rule(hits):
    """按规则 id 分组命中。"""
    by_rule = {}
    for hit in hits:
        by_rule.setdefault(hit["rule"], []).append(hit)
    return by_rule


def _print_report_header(hits, owned, violations, uncovered, na_rules, rules,
                         rules_path, tu_mode, platform, query_errors):
    """打印报告抬头与汇总行。"""
    print("== api_guard：底层 API 调用层（Clang AST/clang-query，零白名单）")
    print("   规则：%s" % rules_path)
    print("   门禁平台：%s（规则 platforms 声明适用性；非适用平台 N/A，"
          "适用平台未覆盖即 FAIL）" % platform)
    print("   probe TU 模式：%s" % tu_mode)
    print("   规则数：%d，命中总数：%d，路径所有权内：%d，违规：%d，"
          "未覆盖平台规则：%d，N/A 平台规则：%d，查询错误：%d"
          % (len(rules["rules"]), len(hits), len(owned), len(violations),
             len(uncovered), len(na_rules), len(query_errors)))


def _print_rule_details(rules, by_rule, platform):
    """打印每条规则的命中/违规/owner 明细。"""
    print("\n   规则明细：")
    for rule in rules["rules"]:
        rhits = by_rule.get(rule["id"], [])
        bad = [h for h in rhits if not h["owned"]]
        owner = ",".join(rule.get("owner_paths", [])) or "-"
        na_mark = " N/A" if not is_applicable(rule, platform) else ""
        print("     %-24s 命中 %-3d 违规 %-3d owner=%s%s  %s"
              % (rule["id"], len(rhits), len(bad), owner, na_mark,
                 rule.get("symbol", "")))


def _print_verbose_hits(hits):
    """verbose：打印全部命中（含归属标记）。"""
    print("\n   全部命中：")
    for hit in hits:
        mark = "OWN" if hit["owned"] else "HIT"
        print("     [%s] %s:%d:%d (%s) %s"
              % (mark, hit["file"], hit["line"], hit["col"],
                 hit["rule"], hit["query"]))


def _print_violations(violations):
    """打印违规明细（零白名单，必须改代码）。"""
    if not violations:
        return
    print("\n   违规（不存在任何登记/豁免通道，必须改代码）：")
    for hit in violations:
        print("     %s:%d:%d [%s] %s"
              % (hit["file"], hit["line"], hit["col"], hit["rule"],
                 hit["reason"]))


def _print_na_rules(na_rules, platform):
    """打印非适用平台规则（N/A 不是跳过）。"""
    if not na_rules:
        return
    print("\n   非适用平台规则（N/A；不计未覆盖，但必须由对应平台 job 覆盖，"
          "不是跳过）：")
    for rule in na_rules:
        print("     N/A %s（platforms=%s；本平台 %s）"
              % (rule["id"], rule.get("platforms"), platform))


def _print_uncovered(uncovered, platform):
    """打印适用平台但未证明覆盖的规则（必须 FAIL）。"""
    if not uncovered:
        return
    print("\n   未覆盖平台规则（适用平台但本次运行无法证明覆盖，"
          "必须判 FAIL）：")
    for rule in uncovered:
        print("     %s（platforms=%s；本次覆盖平台=%s）"
              % (rule["id"], rule.get("platforms"), platform))


def _print_query_errors(query_errors):
    """打印查询/解析错误（不得当成 0 命中）。"""
    if not query_errors:
        return
    print("\n   查询/解析错误（clang-query 失败或 probe 无法解析，"
          "必须判 FAIL；不能当成 0 命中）：")
    for item in query_errors:
        print("     [%s/%s/%s] %s"
              % (item["rule"], item["query"], item["probe"], item["error"]))


def print_report(hits, owned, violations, uncovered, na_rules, rules, rules_path,
                 tu_mode, verbose=False, platform=None, query_errors=None):
    query_errors = list(query_errors or [])
    platform = platform or host_platform()
    by_rule = _hits_by_rule(hits)
    _print_report_header(hits, owned, violations, uncovered, na_rules, rules,
                         rules_path, tu_mode, platform, query_errors)
    _print_rule_details(rules, by_rule, platform)
    if verbose:
        _print_verbose_hits(hits)
    _print_violations(violations)
    _print_na_rules(na_rules, platform)
    _print_uncovered(uncovered, platform)
    _print_query_errors(query_errors)
    fail = bool(violations or uncovered or query_errors)
    print("\n小结：%s（违规 %d，未覆盖平台规则 %d，查询错误 %d）"
          % ("FAIL" if fail else "PASS", len(violations), len(uncovered),
             len(query_errors)))
    return 1 if fail else 0


def result_json(hits, owned, violations, uncovered, na_rules, rules, rules_path,
                tu_mode, platform=None, compile_db="", query_errors=None):
    query_errors = list(query_errors or [])
    return {
        "version": 1,
        "generated_by": "api_guard",
        "rules": rules_path,
        "platform": platform or host_platform(),
        "compile_db": compile_db or "",
        "tu_mode": tu_mode,
        "rules_total": len(rules["rules"]),
        "rules_applicable": [r["id"] for r in rules["rules"]
                             if is_applicable(r, platform or host_platform())],
        "rules_na_platform": [r["id"] for r in na_rules],
        "hits": len(hits),
        "owned": len(owned),
        "violations": len(violations),
        "uncovered_platform_rules": [r["id"] for r in uncovered],
        "query_errors": query_errors,
        "query_error_count": len(query_errors),
        "details": hits,
        "violation_details": violations,
        "status": "FAIL" if (violations or uncovered or query_errors) else "PASS",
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


def _call_matcher(symbol):
    """selftest 用的 `callExpr(callee(functionDecl(hasName(...))))` matcher。"""
    return "callExpr(callee(functionDecl(hasName(\"%s\"))))" % symbol


def _selftest_posix_fixture(tmp):
    """POSIX 合成树：直接 raw 调用 + 平台收口宏；返回 (inc, probe, rules)。"""
    inc = os.path.join(tmp, "include")
    _write(os.path.join(inc, "cxx14/cxx14.hpp"),
           "#include <cxx14/detail/platform/os/fake_clock.hpp>\n"
           "int cxx14_selftest_anchor();\n")
    _write(os.path.join(inc, "cxx14/detail/platform/os/fake_clock.hpp"),
           "extern \"C\" int gettimeofday(void *, void *);\n"
           "#define CXX14_FAKE_PLATFORM_CLOCK() (void)::gettimeofday(0, 0)\n"
           "inline void fake_allowed_clock() { CXX14_FAKE_PLATFORM_CLOCK(); }\n")
    probe = os.path.join(tmp, "probe_selftest.cpp")
    _write(probe,
           "#include <cxx14/cxx14.hpp>\n"
           "extern \"C\" int gettimeofday(void *, void *);\n"
           "void bad_clock() { (void)::gettimeofday(0, 0); }\n"
           "void macro_clock() { CXX14_FAKE_PLATFORM_CLOCK(); }\n")
    rules = {
        "version": 1,
        "rules": [
            {"id": "os_clock_direct", "symbol": "gettimeofday",
             "reason": "selftest",
             "owner_paths": ["cxx14/detail/platform/os/"],
             "queries": [{"label": "gettimeofday",
                          "matcher": _call_matcher("gettimeofday")}]},
            {"id": "win32_only_rule", "symbol": "Sleep",
             "reason": "selftest", "platforms": ["windows"],
             "owner_paths": ["cxx14/detail/platform/os/win32/"],
             "queries": [{"label": "Sleep",
                          "matcher": _call_matcher("Sleep")}]},
        ],
        "compile": {"std": "c++98", "extra_args": []},
    }
    return inc, probe, rules


def _selftest_compile_db(tmp, probe):
    """compile_commands 输入契约（Windows 目标标志）观察值。"""
    cdb = os.path.join(tmp, "compile_commands.json")
    _write(cdb, json.dumps([{
        "directory": tmp,
        "file": probe,
        "command": ("clang-cl /std:c++98 /D_WIN32 /D_WIN64 /I inc "
                    "/Fms-compatibility"),
    }]))
    return parse_compile_db(cdb)


def _run_selftest_cli(tmp, extra):
    """以当前解释器跑本工具 CLI（自检子进程）；返回 (rc, 解码文本)。"""
    proc = subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--repo", tmp]
        + list(extra),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return proc.returncode, proc.stdout.decode("utf-8", "replace")


def _selftest_posix_run(tmp, inc, probe, rules, clang_query):
    """正常 POSIX 运行 + 覆盖/compile_commands/Windows 模式子进程观察值。"""
    hits, query_errors = scan(tmp, inc, clang_query, [("selftest", probe)],
                              rules)
    owned, violations = classify_hits(hits)
    # 正常 POSIX 运行：本次运行证明覆盖 posix；win32 规则 N/A（不计未覆盖）。
    uncovered = uncovered_rules(rules, "posix", {"posix"})
    na_posix = partition_rules(rules, "posix")[1]
    # 适用平台但无法证明覆盖（例如缺目标预检/跨目标执行）必须 FAIL。
    uncovered_missing = uncovered_rules(rules, "posix", set())
    cdb_flags, cdb_file = _selftest_compile_db(tmp, probe)
    win_uncovered = uncovered_rules(rules, "windows", {"windows"})
    # Windows 模式在非 Windows 宿主必须“未验证=FAIL（退出 2）”，不能 PASS。
    win_rc, win_text = _run_selftest_cli(tmp, ["--platform", "windows"])
    return {"hits": hits, "query_errors": query_errors, "owned": owned,
            "violations": violations, "uncovered": uncovered,
            "na_posix": na_posix, "uncovered_missing": uncovered_missing,
            "cdb_flags": cdb_flags, "cdb_file": cdb_file, "probe": probe,
            "win_uncovered": win_uncovered, "win_rc": win_rc,
            "win_text": win_text}


def _selftest_win32_fixture(tmp):
    """Win32 正向 fixture 合成树；返回 (win_inc, win_probe, win_rules)。

    公共模块直接调 Sleep/QPC/GetSystemTimeAsFileTime -> 必须违规；
    detail/platform/os/win32/ owner 内调用 -> 必须 owned、不误报。
    合成 fixture 不依赖 Windows 主机/headers；可复用 Windows target AST。
    """
    win_inc = os.path.join(tmp, "win_include")
    win_owner_dir = os.path.join(
        win_inc, "cxx14/detail/platform/os/win32")
    win_public_dir = os.path.join(win_inc, "cxx14/concurrency")
    win_decl = (
        "extern \"C\" void Sleep(unsigned long);\n"
        "extern \"C\" int QueryPerformanceCounter(long long *);\n"
        "extern \"C\" void GetSystemTimeAsFileTime(void *);\n")
    _write(os.path.join(win_inc, "cxx14/cxx14.hpp"),
           "#include <cxx14/detail/platform/os/win32/fake_win32.hpp>\n"
           "#include <cxx14/concurrency/bad_win32.hpp>\n"
           "int cxx14_selftest_win32_anchor();\n")
    _write(os.path.join(win_owner_dir, "fake_win32.hpp"),
           "#ifndef CXX14_SELFTEST_FAKE_WIN32_HPP\n"
           "#define CXX14_SELFTEST_FAKE_WIN32_HPP 1\n" + win_decl +
           "inline void owner_win32_ok()\n"
           "{\n"
           "  ::Sleep(0);\n"
           "  long long __q = 0; (void)::QueryPerformanceCounter(&__q);\n"
           "  int __ft = 0; (void)::GetSystemTimeAsFileTime(&__ft);\n"
           "}\n"
           "#endif\n")
    _write(os.path.join(win_public_dir, "bad_win32.hpp"),
           "#ifndef CXX14_SELFTEST_BAD_WIN32_HPP\n"
           "#define CXX14_SELFTEST_BAD_WIN32_HPP 1\n" + win_decl +
           "inline void public_bad_sleep() { ::Sleep(0); }\n"
           "inline void public_bad_qpc()\n"
           "{ long long __q = 0; (void)::QueryPerformanceCounter(&__q); }\n"
           "inline void public_bad_ft()\n"
           "{ int __ft = 0; (void)::GetSystemTimeAsFileTime(&__ft); }\n"
           "#endif\n")
    win_probe = os.path.join(tmp, "probe_win32_positive.cpp")
    _write(win_probe,
           "#include <cxx14/cxx14.hpp>\n"
           "int main() { return 0; }\n")
    win_rules = {
        "version": 1,
        "rules": [
            {"id": "win32_time_api", "symbol": "Sleep/QPC/GetSystemTimeAsFileTime",
             "reason": "selftest-win32-positive", "platforms": ["windows"],
             "owner_paths": ["cxx14/detail/platform/os/win32/"],
             "queries": [
                 {"label": "Sleep", "matcher": _call_matcher("Sleep")},
                 {"label": "QueryPerformanceCounter",
                  "matcher": _call_matcher("QueryPerformanceCounter")},
                 {"label": "GetSystemTimeAsFileTime",
                  "matcher": _call_matcher("GetSystemTimeAsFileTime")},
             ]},
        ],
        "compile": {"std": "c++98", "extra_args": []},
    }
    return win_inc, win_probe, win_rules


def _selftest_win32_run(tmp, win_inc, win_probe, win_rules, clang_query):
    """Win32 正向 fixture 扫描 + 缺工具子进程观察值。"""
    win_hits, win_query_errors = scan(tmp, win_inc, clang_query,
                                      [("win32-positive", win_probe)],
                                      win_rules)
    win_owned, win_violations = classify_hits(win_hits)
    win_ok = [h for h in win_owned
              if h["file"].endswith("detail/platform/os/win32/fake_win32.hpp")]
    win_bad = [h for h in win_violations
               if h["file"].endswith("concurrency/bad_win32.hpp")]
    # 缺 clang-query：环境失败 rc=2，不是 PASS。
    missing_rc, missing_text = _run_selftest_cli(
        tmp, ["--platform", "windows",
              "--clang-query", os.path.join(tmp, "no-such-clang-query")])
    return {"win_hits": win_hits, "win_query_errors": win_query_errors,
            "win_ok": win_ok, "win_bad": win_bad,
            "win_uncovered_posix": uncovered_rules(win_rules, "posix",
                                                   {"posix"}),
            "win_na_posix": partition_rules(win_rules, "posix")[1],
            "win_uncovered_windows": uncovered_rules(win_rules, "windows",
                                                     {"windows"}),
            "win_uncovered_missing": uncovered_rules(win_rules, "windows",
                                                     set()),
            "missing_rc": missing_rc, "missing_text": missing_text}


def _selftest_bad_probe(tmp, inc, rules, clang_query):
    """probe 解析失败必须产生查询错误（不能因为 rc=0 就当成 0 命中）。"""
    bad_probe = os.path.join(tmp, "probe_bad.cpp")
    _write(bad_probe, "#error api_guard_selftest_bad_probe\n")
    _bad_hits, bad_errors = scan(tmp, inc, clang_query,
                                 [("bad-probe", bad_probe)], rules)
    return bad_errors


def _case_platform_macro(probe_macro):
    """平台收口宏展开必须归 owner_paths 且全部展开 owned。"""
    return (len(probe_macro) == 1 and probe_macro[0]["owned"]
            and all(e["owned"] for e in probe_macro[0]["expansions"]))


def _case_na_posix(obs):
    return ([r["id"] for r in obs["na_posix"]] == ["win32_only_rule"]
            and obs["uncovered"] == [])


def _case_uncovered_missing(obs):
    return (len(obs["uncovered_missing"]) == 1
            and obs["uncovered_missing"][0]["id"] == "os_clock_direct")


def _case_compile_db(obs):
    return ("-D_WIN32" in obs["cdb_flags"] and "-I" in obs["cdb_flags"]
            and obs["cdb_file"] == obs["probe"])


def _case_win_rc(obs):
    return obs["win_rc"] == 2 and "未验证=FAIL" in obs["win_text"]


def _case_bad_errors(obs):
    return (len(obs["bad_errors"]) >= 1
            and "error" in obs["bad_errors"][0]["error"].lower())


def _case_win_na_posix(obs):
    return (len(obs["win_na_posix"]) == 1
            and obs["win_na_posix"][0]["id"] == "win32_time_api"
            and obs["win_uncovered_posix"] == [])


def _case_win_missing(obs):
    return (len(obs["win_uncovered_missing"]) == 1
            and obs["win_uncovered_missing"][0]["id"] == "win32_time_api")


def _case_missing_tool(obs):
    return (obs["missing_rc"] == 2
            and "未找到 clang-query" in obs["missing_text"])


def _selftest_cases(obs):
    """自检用例（(name, ok) 列表）；顺序与历史输出保持一致。"""
    hits = obs["hits"]
    violations = obs["violations"]
    probe_macro = [h for h in hits
                   if h["kind"] == "probe" and h.get("expansions")]
    direct_bad = [h for h in violations
                  if h["kind"] == "probe" and not h.get("expansions")]
    return [
        ("合成违规命中（直接 gettimeofday 调用）", len(violations) == 1),
        ("直接 raw 调用仍在非 owner 处违规", len(direct_bad) == 1),
        ("平台收口宏展开归 owner_paths（合法宏）",
         _case_platform_macro(probe_macro)),
        ("owner_paths 内直接命中不算违规", len(obs["owned"]) >= 2),
        ("违规必须 FAIL（门禁）", bool(violations)),
        ("Linux 非适用 win32 规则记 N/A（不计未覆盖）", _case_na_posix(obs)),
        ("适用平台未证明覆盖必须 FAIL（未覆盖）",
         _case_uncovered_missing(obs)),
        ("Windows 模式覆盖全部适用规则（含 win32）",
         obs["win_uncovered"] == []),
        ("compile_commands 提取 Windows 标志", _case_compile_db(obs)),
        ("Windows 模式非 Windows 宿主：未验证=FAIL rc2", _case_win_rc(obs)),
        ("不存在白名单参数（传入即报错）", _rejects_unknown_allowlist()),
        ("Win32 正向 fixture：公共模块 3 个 raw 调用全部违规",
         len(obs["win_bad"]) == 3),
        ("Win32 正向 fixture：platform/win32 owner 3 个调用不误报",
         len(obs["win_ok"]) == 3),
        ("Win32 规则：Linux 记 N/A（不计未覆盖）", _case_win_na_posix(obs)),
        ("Win32 规则：Windows 平台覆盖完整",
         obs["win_uncovered_windows"] == []),
        ("Win32 规则：Windows 适用但未证明覆盖必须 FAIL",
         _case_win_missing(obs)),
        ("缺 clang-query：环境失败 rc2（不是 PASS）", _case_missing_tool(obs)),
        ("正常 probe 查询无错误", obs["query_errors"] == []),
        ("Win32 正向 fixture 查询无错误", obs["win_query_errors"] == []),
        ("probe 解析失败必须报查询错误（不能静默 0 命中）",
         _case_bad_errors(obs)),
    ]


def selftest(clang_query, verbose=False):
    """合成违规自检：违规必须 FAIL；不存在白名单参数；平台未覆盖必须 FAIL。"""
    tmp = tempfile.mkdtemp(prefix="api-guard-selftest-")
    try:
        inc, probe, rules = _selftest_posix_fixture(tmp)
        obs = _selftest_posix_run(tmp, inc, probe, rules, clang_query)
        obs["bad_errors"] = _selftest_bad_probe(tmp, inc, rules, clang_query)
        win_inc, win_probe, win_rules = _selftest_win32_fixture(tmp)
        obs.update(_selftest_win32_run(tmp, win_inc, win_probe, win_rules,
                                       clang_query))
        cases = _selftest_cases(obs)
        # 违规 → FAIL
        _ = print_report(obs["hits"], obs["owned"], obs["violations"],
                         obs["uncovered"], obs["na_posix"], rules,
                         "<selftest>", "selftest", verbose=False,
                         query_errors=obs["query_errors"])
        bad = [name for name, ok in cases if not ok]
        for name, ok in cases:
            print("  %-52s %s" % (name, "PASS" if ok else "FAIL"))
        print("\n[api_guard selftest] 命中 %d 处，违规 %d，"
              "Linux N/A %d/未覆盖 %d，Windows 未覆盖 %d；"
              "Win32 fixture owner/违规 %d/%d；PASS %d/%d"
              % (len(obs["hits"]), len(obs["violations"]),
                 len(obs["na_posix"]), len(obs["uncovered"]),
                 len(obs["win_uncovered"]), len(obs["win_ok"]),
                 len(obs["win_bad"]), len(cases) - len(bad), len(cases)))
        return 0 if not bad else 1
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _build_parser():
    import argparse
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src/ 目录（默认本工具上一级仓库的 src/）")
    ap.add_argument("--rules", default=None,
                    help="规则 JSON（默认 <repo>/tools/config/api_rules.json）")
    ap.add_argument("--clang-query", default=None, help="clang-query 可执行路径")
    ap.add_argument("--build", default=None,
                    help="（可选）compile_commands.json 所在构建目录")
    ap.add_argument("--platform", default="auto", choices=PLATFORM_CHOICES,
                    help="门禁平台：auto(宿主)/posix/windows；规则 platforms "
                         "未覆盖即 FAIL")
    ap.add_argument("--compile-db", default=None,
                    help="Windows 目标 compile_commands.json（提取 -D/-I/-target "
                         "等标志；预检失败=未验证 FAIL）")
    ap.add_argument("--tu", default="umbrella", choices=["umbrella", "modules"],
                    help="probe TU 集合：伞头/追加模块聚合头")
    ap.add_argument("--gate", action="store_true",
                    help="兼容参数；有违规/未覆盖平台时始终退出 1")
    ap.add_argument("--json", default="", help="结果 JSON 文件")
    ap.add_argument("--verbose", action="store_true", help="打印全部命中")
    ap.add_argument("--selftest", action="store_true", help="合成自检")
    return ap


def _default_repo(repo):
    """--repo 缺省为本工具上一级仓库根。"""
    if repo is None:
        return os.path.join(_HERE, "..")
    return repo


def _prepare_extra_args(args, platform, clang_query):
    """Windows 目标预检；返回透传编译标志，环境未验证/用法错误返回 None。

    Windows 模式：没有 Windows 目标/工具即“未验证=FAIL”，绝不 PASS。
    必须在读取规则前预检，避免把环境未验证误报成配置错误。
    """
    if platform == "windows":
        try:
            extra_args, _cdb_file = parse_compile_db(args.compile_db)
        except SystemExit as exc:
            print(exc)
            return None
        if not windows_preflight(clang_query, extra_args):
            return None
        return extra_args
    if args.compile_db:
        print("[api_guard] ERROR: --compile-db 仅用于 --platform windows"
              "（未验证=FAIL）")
        return None
    return []


def _run_scan(repo, include_dir, clang_query, args, extra_args):
    """生成 probe 并在临时目录内扫描；返回 (hits, query_errors, rules, path)。"""
    rules, rules_path = load_rules(repo, args.rules)
    tmp = tempfile.mkdtemp(prefix="api-guard-")
    try:
        probes = write_probes(include_dir, tmp, args.tu)
        hits, query_errors = scan(os.getcwd(), include_dir, clang_query,
                                  probes, rules, extra_args=extra_args)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return hits, query_errors, rules, rules_path


def _covered_platforms(platform):
    """本次运行的覆盖平台：宿主平台（AST 以宿主头/目标语义真实解析）；
    --platform windows 已在 _WIN32 预检通过后才走到这里，目标语义已被证明。
    """
    covered = set()
    if platform == host_platform():
        covered.add(platform)
    if platform == "windows":
        covered.add("windows")
    return covered


def _write_json(path, hits, owned, violations, uncovered, na_rules, rules,
                rules_path, tu_mode, platform, compile_db, query_errors):
    """写结果 JSON 文件（--json）。"""
    payload = result_json(hits, owned, violations, uncovered, na_rules, rules,
                          rules_path, tu_mode, platform=platform,
                          compile_db=compile_db, query_errors=query_errors)
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(payload, fh, ensure_ascii=False, indent=1)
    print("   JSON：%s" % path)


def main():
    configure_stdio()
    args = _build_parser().parse_args()
    clang_query = find_clang_query(args.clang_query)

    if args.selftest:
        if not clang_query:
            print("[api_guard] ERROR: 未找到 clang-query，无法执行自检")
            return 2
        return selftest(clang_query, args.verbose)

    platform = resolve_platform(args.platform)
    repo, include_dir = find_include(_default_repo(args.repo))
    if not clang_query:
        print("[api_guard] ERROR: 未找到 clang-query；无法完成 AST 门禁"
              "（环境失败，不是通过）")
        return 2

    extra_args = _prepare_extra_args(args, platform, clang_query)
    if extra_args is None:
        return 2
    hits, query_errors, rules, rules_path = _run_scan(repo, include_dir,
                                                      clang_query, args,
                                                      extra_args)
    owned, violations = classify_hits(hits)
    uncovered = uncovered_rules(rules, platform, _covered_platforms(platform))
    na_rules = partition_rules(rules, platform)[1]
    print_report(hits, owned, violations, uncovered, na_rules, rules, rules_path,
                 args.tu, args.verbose, platform=platform,
                 query_errors=query_errors)
    if args.json:
        _write_json(args.json, hits, owned, violations, uncovered, na_rules,
                    rules, rules_path, args.tu, platform,
                    args.compile_db or "", query_errors)
    return 1 if (violations or uncovered or query_errors) else 0


if __name__ == "__main__":
    sys.exit(main())
