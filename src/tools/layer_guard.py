#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""layer_guard.py —— include 层叠方向守卫（方案 §门禁 layer_guard）。

背景
    `platform_guard.py` 是 token 级扫描（原始宏/系统头/裸属性/能力分支），
    `check_layout.py` 管「公开面布局」（伞头/聚合头/细头/detail 的可见性），
    两者都覆盖不到**库内部 include 的层叠方向**：公共模块头是否直接 include
    了更底层的平台内部实现（os/abi/select 后端）。本工具把这条纪律变成机器
    校验（纯 Python、无外部依赖、不依赖编译数据库）。

层次（按路径分类，先匹配者优先；规则见 config/layer_rules.json）
    platform_backend    cxx14/detail/platform/os/{posix,win32,single}/** 具体 OS 后端
    platform_abi        cxx14/detail/platform/abi/**                     ABI 后端
    platform_select     cxx14/detail/platform/select/**                 按 platform_id 的选择表
    platform_facade     detail/platform/{platform,detect}.hpp、
                        detail/platform/os/{backend,clock,thread_ops}.hpp  薄入口
    platform_support    detail/platform/ 下其余（compiler/、arch/ 等支撑层）
    detail              cxx14/detail/ 其余内部实现
    public_module       cxx14/ 其余（伞头/模块聚合头/公共细头）

规则（L8/L9；L10 消费者与测试 include 面由 check_layout.py 的 L4/L5/L6 负责，
L11 系统头由 platform_guard.py 的 R2 负责，避免重复维护）
    L8 public_module → platform_backend/platform_abi/platform_select  FAIL
       （公共模块只能消费 platform_facade/platform_support；select 的「接口头」
        如需放行，登记在 config/layer_rules.json 的 select_interface_allow，
        当前为空：业务头应经 detail/platform/platform.hpp 消费）
    L9 platform_facade → platform_backend/platform_abi                  FAIL
       （facade/选择表不得反包含具体后端实现）
    薄转发层例外（登记在 rules.forwarders，允许 include os 后端）：
        detail/concurrency/gthread.hpp      线程后端 include 选择
        detail/platform/os/backend.hpp      时钟/等待地址等后端聚合选择表
        detail/platform/os/thread_ops.hpp   线程/时间后端聚合选择表

扫描方式
    1) 遍历 include/cxx14/**/*.hpp；
    2) 复用 probe_std_deps.strip_code 去掉注释与字符串字面量（注释里的示例
       include 不算；这是与 `grep include` 的本质区别）；
    3) 只解析 `#include <...>` / `#include "..."` 行并解析到真实文件；
       非 cxx14/ 头（系统头/第三方）不属于本工具职责，跳过；
    4) 按层分类 includer 与 target，套用规则；不受 `#if` 分支影响（未编译到
       的 Windows 分支同样纳入检查，层叠方向应全分支一致）。

白名单（config/layer_allowlist.json，只减不增）
    存量违规逐条登记：file 前缀 + target 前缀 + rule + max_hits + reason +
    phase。新增违规不得直接加白名单，必须先修或走架构评审；--gate 下
    未登记违规 / 超过 max_hits 的新增命中都判 FAIL。

用法
    python3 src/tools/layer_guard.py --repo src                  # 报告（退出码 0）
    python3 src/tools/layer_guard.py --repo src --gate           # 门禁
    python3 src/tools/layer_guard.py --repo src --json out.json  # JSON 结果
    python3 src/tools/layer_guard.py --selftest --gate           # 合成自检
    python3 src/tools/layer_guard.py --repo src --list-allow
退出码：0 = 通过；1 = 有未登记违规（--gate）；2 = 用法/输入错误。
"""
from __future__ import print_function

import argparse
import json
import os
import posixpath
import re
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from probe_std_deps import strip_code  # noqa: E402

INCLUDE_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^">]+)[">]', re.M)
DEFAULT_RULES = "config/layer_rules.json"
DEFAULT_ALLOWLIST = "config/layer_allowlist.json"


# ---------------------------------------------------------------------------
# 配置
# ---------------------------------------------------------------------------
def find_config(repo, name, explicit=None):
    """在 repo 或 repo 的上一级目录（repo 为 src/ 时）找配置。"""
    if explicit:
        return explicit
    base = os.path.abspath(repo)
    candidates = [os.path.join(base, name)]
    candidates.append(os.path.join(os.path.dirname(base), name))
    for path in candidates:
        if os.path.isfile(path):
            return path
    return candidates[-1]


def load_json(path):
    with open(path, "r", encoding="utf-8") as fh:
        return json.load(fh)


def load_rules(repo, explicit=None):
    path = find_config(repo, DEFAULT_RULES, explicit)
    if not os.path.isfile(path):
        raise SystemExit("[layer_guard] ERROR: 找不到规则文件: %s" % path)
    rules = load_json(path)
    for key in ("layers", "rules"):
        if key not in rules:
            raise SystemExit("[layer_guard] ERROR: 规则文件缺少字段 %r: %s"
                             % (key, path))
    return rules, path


def load_allowlist(repo, explicit=None):
    path = find_config(repo, DEFAULT_ALLOWLIST, explicit)
    if not os.path.isfile(path):
        return {"version": 1, "entries": []}, path
    data = load_json(path)
    data.setdefault("entries", [])
    return data, path


# ---------------------------------------------------------------------------
# 扫描
# ---------------------------------------------------------------------------
def include_root(repo):
    repo = os.path.abspath(repo)
    cand = os.path.join(repo, "include")
    if os.path.isdir(cand):
        return cand
    raise SystemExit("[layer_guard] ERROR: %s 下没有 include/ 目录" % repo)


def iter_headers(inc_root):
    root = os.path.join(inc_root, "cxx14")
    out = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for fn in filenames:
            if not fn.endswith(".hpp"):
                continue
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, inc_root).replace(os.sep, "/")
            out.append((rel, path))
    out.sort(key=lambda x: x[0])
    return out


def parse_includes(text):
    """返回 [(lineno, target)]；注释/字符串已由 strip_code 抹掉。"""
    code = strip_code(text)
    out = []
    for m in INCLUDE_RE.finditer(code):
        lineno = code.count("\n", 0, m.start()) + 1
        out.append((lineno, m.group(1).strip()))
    return out


def resolve_target(includer_rel, target):
    """把 include 目标解析为 include_root 下的相对路径；非 cxx14 头返回 None。"""
    if target.startswith("cxx14/"):
        return target
    if target.startswith("./") or target.startswith("../"):
        base = posixpath.dirname(includer_rel)
        return posixpath.normpath(posixpath.join(base, target))
    return None


def classify(rel, layers):
    for layer in layers:
        for pattern in layer["match"]:
            if rel.startswith(pattern):
                return layer["name"]
    return None


def scan_repo(inc_root, rules):
    layers = rules["layers"]
    forwarders = rules.get("forwarders", {})
    select_allow = set(rules.get("select_interface_allow", []))
    headers = iter_headers(inc_root)
    known = dict(headers)
    edges = []
    violations = []
    missing = []
    for rel, path in headers:
        with open(path, "r", encoding="utf-8", errors="replace") as fh:
            text = fh.read()
        from_layer = classify(rel, layers)
        for lineno, target in parse_includes(text):
            tgt = resolve_target(rel, target)
            if tgt is None:
                continue
            if tgt not in known:
                missing.append((rel, lineno, target))
                continue
            to_layer = classify(tgt, layers)
            edges.append({"file": rel, "line": lineno, "target": tgt,
                          "from": from_layer, "to": to_layer})
            for rule in rules["rules"]:
                if from_layer != rule["from"]:
                    continue
                if to_layer not in rule["deny"]:
                    continue
                if to_layer in forwarders.get(rel, []):
                    continue
                if tgt in select_allow:
                    continue
                violations.append({"rule": rule["id"], "file": rel,
                                   "line": lineno, "target": tgt,
                                   "from": from_layer, "to": to_layer,
                                   "reason": rule.get("reason", "")})
    return headers, edges, violations, missing


# ---------------------------------------------------------------------------
# 白名单/棘轮
# ---------------------------------------------------------------------------
def partition(violations, allowlist):
    """按 allowlist 分配违规命中；返回 (allowed_hits, unallowed, entry_counts)。"""
    entries = allowlist.get("entries", [])
    counts = [0] * len(entries)
    allowed = []
    unallowed = []
    for v in violations:
        matched = None
        for idx, entry in enumerate(entries):
            if entry.get("rule") != v["rule"]:
                continue
            if not v["file"].startswith(entry.get("file", "")):
                continue
            if not v["target"].startswith(entry.get("target", "")):
                continue
            matched = idx
            break
        if matched is None:
            unallowed.append(v)
        else:
            counts[matched] += 1
            allowed.append(v)
    exceeded = []
    for idx, entry in enumerate(entries):
        max_hits = int(entry.get("max_hits", 1))
        if counts[idx] > max_hits:
            exceeded.append({"entry": entry, "hits": counts[idx],
                             "max_hits": max_hits})
    stale = [{"entry": entries[idx], "hits": counts[idx]}
             for idx in range(len(entries)) if counts[idx] == 0]
    return allowed, unallowed, counts, exceeded, stale


# ---------------------------------------------------------------------------
# 报告
# ---------------------------------------------------------------------------
class ScanResult(object):
    def __init__(self, headers, edges, violations, missing, allowlist, rule_path,
                 allow_path):
        self.headers = headers
        self.edges = edges
        self.violations = violations
        self.missing = missing
        (self.allowed, self.unallowed, self.entry_counts,
         self.exceeded, self.stale) = partition(violations, allowlist)
        self.allowlist = allowlist
        self.rule_path = rule_path
        self.allow_path = allow_path
        self.fail = bool(self.unallowed or self.exceeded or self.missing)

    def as_json(self):
        return {
            "version": 1,
            "generated_by": "layer_guard",
            "rules": self.rule_path,
            "allowlist": self.allow_path,
            "headers": len(self.headers),
            "edges": len(self.edges),
            "violations": len(self.violations),
            "allowed": len(self.allowed),
            "unallowed": len(self.unallowed),
            "allowlist_entries": len(self.allowlist.get("entries", [])),
            "allowlist_hits": self.entry_counts,
            "exceeded": self.exceeded,
            "stale_entries": self.stale,
            "missing_targets": [
                {"file": f, "line": l, "target": t} for f, l, t in self.missing],
            "details": self.unallowed,
            "allowed_details": self.allowed,
            "status": "FAIL" if self.fail else "PASS",
        }


def print_report(res, verbose=False):
    print("== layer_guard：include 层叠方向")
    print("   规则：%s" % res.rule_path)
    print("   白名单：%s（%d 项）"
          % (res.allow_path, len(res.allowlist.get("entries", []))))
    print("   扫描头文件：%d，include 边：%d，规则命中：%d"
          % (len(res.headers), len(res.edges), len(res.violations)))
    print("   白名单内：%d，未登记：%d，超限：%d，悬空 include：%d"
          % (len(res.allowed), len(res.unallowed), len(res.exceeded),
             len(res.missing)))
    if res.violations:
        from collections import OrderedDict
        by_rule = OrderedDict()
        for v in res.violations:
            by_rule.setdefault(v["rule"], []).append(v)
        print("   规则命中分布：")
        for rule, vs in by_rule.items():
            allowed_n = len([v for v in vs if v in res.allowed])
            print("     %-32s 命中 %-3d（白名单 %d）" % (rule, len(vs), allowed_n))
    if res.unallowed:
        print("\n   未登记违规（必须修复或按流程登记白名单）：")
        for v in res.unallowed:
            print("     %s:%d: %s -> %s [%s]"
                  % (v["file"], v["line"], v["from"], v["target"], v["rule"]))
    if res.exceeded:
        print("\n   白名单棘轮超限（只减不增）：")
        for e in res.exceeded:
            entry = e["entry"]
            print("     %s -> %s [%s] 命中 %d > max_hits %d"
                  % (entry.get("file"), entry.get("target"), entry.get("rule"),
                     e["hits"], e["max_hits"]))
    if res.missing:
        print("\n   悬空 include（目标文件不存在）：")
        for f, l, t in res.missing:
            print("     %s:%d: %s" % (f, l, t))
    if res.stale:
        print("\n   提示：白名单条目当前 0 命中（代码已清零，可删条目）：")
        for s in res.stale:
            print("     %s -> %s [%s]"
                  % (s["entry"].get("file"), s["entry"].get("target"),
                     s["entry"].get("rule")))
    if verbose:
        print("\n   全部规则命中：")
        for v in res.violations:
            mark = "ALLOW" if v in res.allowed else "FAIL"
            print("     [%s] %s:%d %s -> %s (%s)"
                  % (mark, v["file"], v["line"], v["from"], v["target"],
                     v["rule"]))
    print("\n小结：%s（头文件 %d，违规 %d，未登记 %d）"
          % ("FAIL" if res.fail else "PASS", len(res.headers),
             len(res.violations), len(res.unallowed)))
    return 0 if not res.fail else 1


# ---------------------------------------------------------------------------
# 自检
# ---------------------------------------------------------------------------
def _write(path, text):
    d = os.path.dirname(path)
    if d and not os.path.isdir(d):
        os.makedirs(d)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)


def selftest(verbose=False):
    """合成 include 树验证规则引擎（不依赖真实仓库代码）。"""
    import tempfile
    tmp = tempfile.mkdtemp(prefix="layer-guard-selftest-")
    inc = os.path.join(tmp, "include")
    _write(os.path.join(inc, "cxx14/cxx14.hpp"), "#include <cxx14/demo/demo.hpp>\n")
    _write(os.path.join(inc, "cxx14/demo/demo.hpp"),
           "#include <cxx14/detail/platform/platform.hpp>\n")
    _write(os.path.join(inc, "cxx14/detail/platform/platform.hpp"), "// facade\n")
    _write(os.path.join(inc, "cxx14/detail/platform/abi/msvc.hpp"), "// abi\n")
    _write(os.path.join(inc, "cxx14/detail/platform/select/backend.hpp"), "// sel\n")
    _write(os.path.join(inc, "cxx14/detail/platform/os/posix/clock.hpp"), "// be\n")
    _write(os.path.join(inc, "cxx14/detail/platform/compiler/types.hpp"), "// sup\n")
    _write(os.path.join(inc, "cxx14/detail/concurrency/gthread.hpp"),
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n")
    # 违规样例：公共模块 → abi；公共模块 → select；facade → 后端；注释/字符串不算
    _write(os.path.join(inc, "cxx14/bad/bad.hpp"),
           "#include <cxx14/detail/platform/abi/msvc.hpp>\n"
           "// #include <cxx14/detail/platform/select/backend.hpp>\n"
           'static const char *kText = "#include <cxx14/detail/platform/select/backend.hpp>";\n')
    _write(os.path.join(inc, "cxx14/bad/bad_select.hpp"),
           "#include <cxx14/detail/platform/select/backend.hpp>\n")
    _write(os.path.join(inc, "cxx14/detail/platform/platform.hpp"),
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n")
    rules = {
        "version": 1,
        "layers": [
            {"name": "platform_backend",
             "match": ["cxx14/detail/platform/os/posix/",
                       "cxx14/detail/platform/os/win32/",
                       "cxx14/detail/platform/os/single/"]},
            {"name": "platform_abi", "match": ["cxx14/detail/platform/abi/"]},
            {"name": "platform_select", "match": ["cxx14/detail/platform/select/"]},
            {"name": "platform_facade",
             "match": ["cxx14/detail/platform/platform.hpp",
                       "cxx14/detail/platform/detect.hpp",
                       "cxx14/detail/platform/os/backend.hpp",
                       "cxx14/detail/platform/os/clock.hpp",
                       "cxx14/detail/platform/os/thread_ops.hpp"]},
            {"name": "platform_support", "match": ["cxx14/detail/platform/"]},
            {"name": "detail", "match": ["cxx14/detail/"]},
            {"name": "public_module", "match": ["cxx14/"]},
        ],
        "rules": [
            {"id": "L8_public_to_platform_internal",
             "from": "public_module",
             "deny": ["platform_backend", "platform_abi", "platform_select"],
             "reason": "公共模块只能消费平台薄入口/支撑层"},
            {"id": "L9_facade_to_backend",
             "from": "platform_facade",
             "deny": ["platform_backend", "platform_abi"],
             "reason": "facade/select 不得反包含具体后端实现"},
        ],
        "select_interface_allow": [],
        "forwarders": {"cxx14/detail/concurrency/gthread.hpp":
                       ["platform_backend"]},
    }
    rules_path = os.path.join(tmp, "layer_rules.json")
    allow_path = os.path.join(tmp, "layer_allowlist.json")
    _write(rules_path, json.dumps(rules, indent=2))
    _write(allow_path, json.dumps({"version": 1, "entries": []}, indent=2))
    rules_loaded, rules_file = load_rules(tmp, rules_path)
    allow_loaded, allow_file = load_allowlist(tmp, allow_path)
    headers, edges, violations, missing = scan_repo(inc, rules_loaded)
    res = ScanResult(headers, edges, violations, missing, allow_loaded,
                     rules_file, allow_file)

    got = sorted({(v["file"], v["line"], v["rule"]) for v in violations})
    cases = []
    expected = [
        ("cxx14/bad/bad.hpp", 1, "L8_public_to_platform_internal"),
        ("cxx14/bad/bad_select.hpp", 1, "L8_public_to_platform_internal"),
        ("cxx14/detail/platform/platform.hpp", 1, "L9_facade_to_backend"),
    ]
    for item in expected:
        cases.append(("violation " + item[0], item in got))
    cases.append(("comment/string include 不误报",
                  not any(v["file"] == "cxx14/bad/bad.hpp" and v["line"] != 1
                          for v in violations)))
    cases.append(("公共模块 include facade 通过（demo.hpp 只 include platform.hpp）",
                  not any(v["file"] == "cxx14/demo/demo.hpp"
                          for v in violations)))
    cases.append(("薄转发层 gthread.hpp 允许 include 后端",
                  not any(v["file"] == "cxx14/detail/concurrency/gthread.hpp"
                          for v in violations)))
    cases.append(("违规总数 = 3", len(violations) == 3))
    cases.append(("悬空 include 检测", len(missing) == 0))
    bad = [name for name, ok in cases if not ok]
    for name, ok in cases:
        print("  %-58s %s" % (name, "PASS" if ok else "FAIL"))
    print("\n[selftest] 合成违规 %d 处，期望 3 处；PASS %d/%d"
          % (len(violations), len(cases) - len(bad), len(cases)))
    if verbose:
        for item in got:
            print("  ", item)
    import shutil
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
                    help="仓库根或 src/ 目录（默认本工具的上一级仓库的 src/）")
    ap.add_argument("--rules", default=None,
                    help="规则 JSON（默认 <repo>/config/layer_rules.json）")
    ap.add_argument("--allowlist", default=None,
                    help="白名单 JSON（默认 <repo>/config/layer_allowlist.json）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：存在未登记违规/超限/悬空 include 时退出 1")
    ap.add_argument("--json", default="", help="把结果写入 JSON 文件")
    ap.add_argument("--list-allow", action="store_true", help="打印白名单条目")
    ap.add_argument("--verbose", action="store_true", help="打印全部规则命中")
    ap.add_argument("--selftest", action="store_true",
                    help="合成 include 树验证规则引擎（不依赖真实代码）")
    args = ap.parse_args()

    if args.selftest:
        return selftest(args.verbose)

    repo = args.repo
    if repo is None:
        repo = os.path.join(_HERE, "..")
    rules, rule_path = load_rules(repo, args.rules)
    allowlist, allow_path = load_allowlist(repo, args.allowlist)
    if args.list_allow:
        for entry in allowlist.get("entries", []):
            print("%s -> %s [%s] max_hits=%s phase=%s"
                  % (entry.get("file"), entry.get("target"),
                     entry.get("rule"), entry.get("max_hits", 1),
                     entry.get("phase", "?")))
            if entry.get("reason"):
                print("   原因：%s" % entry["reason"])
        return 0
    inc = include_root(repo)
    headers, edges, violations, missing = scan_repo(inc, rules)
    res = ScanResult(headers, edges, violations, missing, allowlist,
                     rule_path, allow_path)
    print_report(res, args.verbose)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(res.as_json(), fh, ensure_ascii=False, indent=1)
        print("   JSON：%s" % args.json)
    return 0 if not (args.gate and res.fail) else 1


if __name__ == "__main__":
    sys.exit(main())
