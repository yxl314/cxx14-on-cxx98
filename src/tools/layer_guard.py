#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""layer_guard.py —— include 层叠方向守卫（零白名单，违规硬失败）。

规则（config/layer_rules.json）：
    L8 公共模块头不得 include 具体平台后端/ABI/select 实现；
    L9 平台 facade/select 不得反包含具体后端实现。
    没有任何转发层/接口白名单/豁免：所有命中即违规。

扫描：遍历 include/cxx14/**/*.hpp，去注释/字符串后解析 #include，按路径分层套用
deny 规则；未编译到的平台分支同样纳入检查（全分支一致）。悬空 include 也判 FAIL。

用法：
    python3 src/tools/layer_guard.py --repo src [--json out.json] [--verbose]
    python3 src/tools/layer_guard.py --selftest
退出码：0 = 无违规；1 = 有违规/悬空 include；2 = 用法/输入错误。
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
                violations.append({"rule": rule["id"], "file": rel,
                                   "line": lineno, "target": tgt,
                                   "from": from_layer, "to": to_layer,
                                   "reason": rule.get("reason", "")})
    return headers, edges, violations, missing


# ---------------------------------------------------------------------------
# 结果 / 报告
# ---------------------------------------------------------------------------
class ScanResult(object):
    def __init__(self, headers, edges, violations, missing, rule_path):
        self.headers = headers
        self.edges = edges
        self.violations = violations
        self.missing = missing
        self.rule_path = rule_path
        self.fail = bool(self.violations or self.missing)

    def as_json(self):
        return {
            "version": 1,
            "generated_by": "layer_guard",
            "rules": self.rule_path,
            "headers": len(self.headers),
            "edges": len(self.edges),
            "violations": len(self.violations),
            "missing_targets": [
                {"file": f, "line": l, "target": t} for f, l, t in self.missing],
            "details": self.violations,
            "status": "FAIL" if self.fail else "PASS",
        }


def print_report(res, verbose=False):
    print("== layer_guard：include 层叠方向（零白名单）")
    print("   规则：%s" % res.rule_path)
    print("   扫描头文件：%d，include 边：%d，违规命中：%d，悬空 include：%d"
          % (len(res.headers), len(res.edges), len(res.violations),
             len(res.missing)))
    if res.violations:
        from collections import OrderedDict
        by_rule = OrderedDict()
        for v in res.violations:
            by_rule.setdefault(v["rule"], []).append(v)
        print("   规则命中分布：")
        for rule, vs in by_rule.items():
            print("     %-32s 命中 %-3d" % (rule, len(vs)))
        print("\n   违规（必须改代码，禁止登记豁免）：")
        for v in res.violations:
            print("     %s:%d: %s -> %s [%s]"
                  % (v["file"], v["line"], v["from"], v["target"], v["rule"]))
    if res.missing:
        print("\n   悬空 include（目标文件不存在）：")
        for f, l, tgt in res.missing:
            print("     %s:%d: %s" % (f, l, tgt))
    if verbose:
        print("\n   全部 include 边：")
        for e in res.edges:
            print("     %s:%d %s -> %s (%s -> %s)"
                  % (e["file"], e["line"], e["from"], e["target"],
                     e["from"], e["to"]))
    print("\n小结：%s（头文件 %d，违规 %d，悬空 %d）"
          % ("FAIL" if res.fail else "PASS", len(res.headers),
             len(res.violations), len(res.missing)))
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
    """合成 include 树：违规必须检出并 FAIL；无白名单/转发层放行。"""
    import tempfile
    import shutil
    tmp = tempfile.mkdtemp(prefix="layer-guard-selftest-")
    inc = os.path.join(tmp, "include")
    _write(os.path.join(inc, "cxx14/cxx14.hpp"), "#include <cxx14/demo/demo.hpp>\n")
    _write(os.path.join(inc, "cxx14/demo/demo.hpp"),
           "#include <cxx14/detail/platform/platform.hpp>\n")
    _write(os.path.join(inc, "cxx14/detail/platform/platform.hpp"), "// facade\n")
    _write(os.path.join(inc, "cxx14/detail/platform/abi/msvc.hpp"), "// abi\n")
    _write(os.path.join(inc, "cxx14/detail/platform/select/backend.hpp"), "// sel\n")
    _write(os.path.join(inc, "cxx14/detail/platform/os/posix/clock.hpp"), "// be\n")
    _write(os.path.join(inc, "cxx14/detail/concurrency/gthread.hpp"),
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n")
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
            {"id": "L8_public_to_platform_internal", "from": "public_module",
             "deny": ["platform_backend", "platform_abi", "platform_select"],
             "reason": "公共模块只能消费平台薄入口/支撑层"},
            {"id": "L9_facade_to_backend", "from": "platform_facade",
             "deny": ["platform_backend", "platform_abi"],
             "reason": "facade/select 不得反包含具体后端实现"},
        ],
    }
    rules_path = os.path.join(tmp, "layer_rules.json")
    _write(rules_path, json.dumps(rules, indent=2))
    rules_loaded, rules_file = load_rules(tmp, rules_path)
    headers, edges, violations, missing = scan_repo(inc, rules_loaded)
    res = ScanResult(headers, edges, violations, missing, rules_file)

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
    cases.append(("公共模块 include facade 通过",
                  not any(v["file"] == "cxx14/demo/demo.hpp"
                          for v in violations)))
    cases.append(("无放行表机制（代码不读取转发层/白名单）",
                  ("forward" + "ers") not in open(__file__, encoding="utf-8").read()))
    cases.append(("违规总数 = 3", len(violations) == 3))
    cases.append(("违规必须 FAIL", res.fail))
    cases.append(("悬空 include 检测", len(missing) == 0))
    bad = [name for name, ok in cases if not ok]
    for name, ok in cases:
        print("  %-58s %s" % (name, "PASS" if ok else "FAIL"))
    print("\n[selftest] 合成违规 %d 处，期望 3 处；PASS %d/%d"
          % (len(violations), len(cases) - len(bad), len(cases)))
    if verbose:
        for item in got:
            print("  ", item)
    shutil.rmtree(tmp, ignore_errors=True)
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
                    help="仓库根或 src/ 目录（默认本工具的上一级仓库的 src/）")
    ap.add_argument("--rules", default=None,
                    help="规则 JSON（默认 <repo>/config/layer_rules.json）")
    ap.add_argument("--gate", action="store_true",
                    help="兼容参数；有违规/悬空 include 时始终退出 1")
    ap.add_argument("--json", default="", help="把结果写入 JSON 文件")
    ap.add_argument("--verbose", action="store_true", help="打印全部 include 边")
    ap.add_argument("--selftest", action="store_true",
                    help="合成 include 树验证规则引擎（不依赖真实代码）")
    args = ap.parse_args()

    if args.selftest:
        return selftest(args.verbose)

    repo = args.repo
    if repo is None:
        repo = os.path.join(_HERE, "..")
    rules, rule_path = load_rules(repo, args.rules)
    inc = include_root(repo)
    headers, edges, violations, missing = scan_repo(inc, rules)
    res = ScanResult(headers, edges, violations, missing, rule_path)
    print_report(res, args.verbose)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(res.as_json(), fh, ensure_ascii=False, indent=1)
        print("   JSON：%s" % args.json)
    return 0 if not res.fail else 1


if __name__ == "__main__":
    sys.exit(main())
