#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""layer_guard.py —— include 层叠方向守卫（零白名单，违规硬失败）。

规则（tools/config/layer_rules.json）：
    L8 公共模块头不得 include 具体平台后端/ABI/select 实现；
    L9 平台 facade/select 不得反包含具体后端实现；但 owner 路径规则下，
       facade 位于目标后端的 owner_root 内时（如 platform/os/ 内部 facade
       → os/{win32,posix,single}/ 自身后端子目录）属于平台层内部委派，允许。
    owner 路径是规则本身（按路径 owner 判定），不是 per-file 白名单/转发层；
    跨 owner、公共模块/facade 外部直连具体后端一律违规。

扫描：遍历 include/<pkg>/**/*.hpp（包名来自项目档案），去注释/字符串后解析 #include，按路径分层套用
deny 规则；未编译到的平台分支同样纳入检查（全分支一致）。悬空 include 也判 FAIL。

用法：
    python3 tools/layer_guard.py --repo . [--json out.json] [--verbose]
    python3 tools/layer_guard.py --selftest
退出码：0 = 无违规；1 = 有违规/悬空 include；2 = 用法/输入错误。
"""
from __future__ import print_function

import argparse
import json
import os
import posixpath
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from gate.console import configure_stdio  # noqa: E402
from gate import profile                        # noqa: E402
from gate.configio import load_rules as _load_rules  # noqa: E402
from gate.source import (iter_headers as source_iter_headers,  # noqa: E402
                         write_text as _write)
from gate.source import parse_includes as _source_parse_includes  # noqa: E402
from gate.source import strip_comments          # noqa: E402

DEFAULT_RULES = "tools/config/layer_rules.json"
PROF = profile.load()


# ---------------------------------------------------------------------------
# 配置
# ---------------------------------------------------------------------------
def load_rules(repo, explicit=None):
    return _load_rules("layer_guard", repo, DEFAULT_RULES, explicit,
                       keys=("layers", "rules"))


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
    return source_iter_headers(inc_root, PROF.package)


def parse_includes(text):
    """返回 [(lineno, target)]；注释已抹掉，字符串/引号 include 保留。

    HUNT-R3：经 gate.source.parse_includes 解析（合并反斜杠续行），
    防止 `#include \\` + 头名绕过层叠方向检查。
    """
    code = strip_comments(text)
    return [(ln, target.strip())
            for ln, target, _quote in _source_parse_includes(code)]


def resolve_target(includer_rel, target):
    """把 include 目标解析为 include_root 下的相对路径；非本库头返回 None。"""
    if target.startswith(PROF.package + "/"):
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


def layer_owner_root(layers, layer_name):
    """返回某层的 owner_root（路径前缀）；未声明返回 None。"""
    for layer in layers:
        if layer["name"] == layer_name:
            return layer.get("owner_root")
    return None


def in_owner_scope(includer_rel, target_layer_name, layers):
    """L9 owner 路径规则：includer 位于目标后端 owner_root 内时，
    “facade → 自身后端子目录”的委派属于平台层内部实现，规则允许。"""
    owner = layer_owner_root(layers, target_layer_name)
    return bool(owner) and includer_rel.startswith(owner)


def scan_repo(inc_root, rules):
    layers = rules["layers"]
    headers = iter_headers(inc_root)
    known = dict(headers)
    edges = []
    violations = []
    owner_allowed = []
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
                if rule.get("owner_scope") and in_owner_scope(
                        rel, to_layer, layers):
                    # owner 路径规则允许：facade 在其后端 owner_root 内委派
                    # 自身后端子目录（如 platform/os/ 内部 facade → os/*/）。
                    owner_allowed.append({"rule": rule["id"], "file": rel,
                                          "line": lineno, "target": tgt,
                                          "from": from_layer, "to": to_layer,
                                          "owner_root": layer_owner_root(
                                              layers, to_layer)})
                    continue
                violations.append({"rule": rule["id"], "file": rel,
                                   "line": lineno, "target": tgt,
                                   "from": from_layer, "to": to_layer,
                                   "reason": rule.get("reason", "")})
    return headers, edges, violations, missing, owner_allowed


# ---------------------------------------------------------------------------
# 结果 / 报告
# ---------------------------------------------------------------------------
class ScanResult(object):
    def __init__(self, headers, edges, violations, missing, rule_path,
                 owner_allowed=None):
        self.headers = headers
        self.edges = edges
        self.violations = violations
        self.missing = missing
        self.rule_path = rule_path
        self.owner_allowed = owner_allowed or []
        self.fail = bool(self.violations or self.missing)

    def as_json(self):
        return {
            "version": 1,
            "generated_by": "layer_guard",
            "rules": self.rule_path,
            "headers": len(self.headers),
            "edges": len(self.edges),
            "violations": len(self.violations),
            "owner_scoped_allowed": len(self.owner_allowed),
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
    if res.owner_allowed:
        print("   owner 路径内部委派（规则允许，非白名单）：%d"
              % len(res.owner_allowed))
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

def _selftest_rules():
    """自检用合成规则：路径分层与 owner_root 形态与真实规则一致。"""
    return {
        "version": 1,
        "layers": [
            {"name": "platform_backend",
             "match": ["cxx14/detail/platform/os/posix/",
                       "cxx14/detail/platform/os/win32/",
                       "cxx14/detail/platform/os/single/"],
             "owner_root": "cxx14/detail/platform/os/"},
            {"name": "platform_abi", "match": ["cxx14/detail/platform/abi/"],
             "owner_root": "cxx14/detail/platform/abi/"},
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
             "reason": "facade 只能委派自身 owner_root 内的后端子目录",
             "owner_scope": True},
        ],
    }


def _build_selftest_tree(tmp):
    """在 tmp/include 下生成合成 include 树（正例 + 各类反例）；返回 include 根。"""
    inc = os.path.join(tmp, "include")
    _write(os.path.join(inc, "cxx14/cxx14.hpp"),
           "#include <cxx14/demo/demo.hpp>\n")
    _write(os.path.join(inc, "cxx14/demo/demo.hpp"),
           "#include <cxx14/detail/platform/platform.hpp>\n")
    # 通用 facade 跨 owner 直连具体 OS/ABI 后端：必须 L9 FAIL。
    _write(os.path.join(inc, "cxx14/detail/platform/platform.hpp"),
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n"
           "#include <cxx14/detail/platform/abi/msvc.hpp>\n")
    _write(os.path.join(inc, "cxx14/detail/platform/abi/msvc.hpp"), "// abi\n")
    _write(os.path.join(inc, "cxx14/detail/platform/select/backend.hpp"), "// sel\n")
    _write(os.path.join(inc, "cxx14/detail/platform/os/posix/clock.hpp"), "// be\n")
    _write(os.path.join(inc, "cxx14/detail/platform/os/win32/clock.hpp"), "// be\n")
    # platform owner 内部 facade → 自身后端子目录：owner 路径规则允许。
    _write(os.path.join(inc, "cxx14/detail/platform/os/backend.hpp"),
           "#include <cxx14/detail/platform/os/win32/clock.hpp>\n"
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n")
    _write(os.path.join(inc, "cxx14/detail/platform/os/thread_ops.hpp"),
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n")
    # 公共模块直连平台后端：必须 L8 FAIL（注释/字符串里的 include 不误报）。
    _write(os.path.join(inc, "cxx14/bad/bad.hpp"),
           "#include <cxx14/detail/platform/abi/msvc.hpp>\n"
           "#include <cxx14/detail/platform/os/win32/clock.hpp>\n"
           "// #include <cxx14/detail/platform/select/backend.hpp>\n"
           'static const char *kText = "#include <cxx14/detail/platform/select/backend.hpp>";\n')
    _write(os.path.join(inc, "cxx14/bad/bad_select.hpp"),
           "#include <cxx14/detail/platform/select/backend.hpp>\n")
    # HUNT-R3 回归：续行 include 不得绕过层叠方向检查。
    _write(os.path.join(inc, "cxx14/bad/bad_cont.hpp"),
           "#include \\\n<cxx14/detail/platform/os/posix/clock.hpp>\n")
    return inc


def _selftest_cases(violations, missing, owner_allowed, res, source_text):
    """程序化断言清单 [(label, ok)]：正例放行 + 各类反例必须检出。"""
    got = sorted({(v["file"], v["line"], v["rule"]) for v in violations})
    expected = [
        # 公共模块直连 ABI / OS 后端 / select：L8 必须 FAIL。
        ("cxx14/bad/bad.hpp", 1, "L8_public_to_platform_internal"),
        ("cxx14/bad/bad.hpp", 2, "L8_public_to_platform_internal"),
        ("cxx14/bad/bad_select.hpp", 1, "L8_public_to_platform_internal"),
        # HUNT-R3 回归：续行写法同样违约。
        ("cxx14/bad/bad_cont.hpp", 1, "L8_public_to_platform_internal"),
        # 通用 facade 跨 owner 直连具体后端：L9 必须 FAIL。
        ("cxx14/detail/platform/platform.hpp", 1, "L9_facade_to_backend"),
        ("cxx14/detail/platform/platform.hpp", 2, "L9_facade_to_backend"),
    ]
    cases = [("违规检出 %s:%d %s" % item, item in got) for item in expected]
    cases.append(("公共模块 include 平台 backend/ABI/select 仍 FAIL",
                  len([v for v in violations
                       if v["file"].startswith("cxx14/bad/")]) == 4))
    cases.append(("注释/字符串 include 不误报",
                  not any(v["file"] == "cxx14/bad/bad.hpp"
                          and v["line"] not in (1, 2) for v in violations)))
    cases.append(("公共模块 include facade 通过",
                  not any(v["file"] == "cxx14/demo/demo.hpp"
                          for v in violations)))
    cases.append(("platform 内部 facade→自身后端子目录 PASS（owner 路径规则）",
                  not any(v["file"] in (
                      "cxx14/detail/platform/os/backend.hpp",
                      "cxx14/detail/platform/os/thread_ops.hpp")
                      for v in violations)))
    cases.append(("owner 路径内部委派计数 = 3", len(owner_allowed) == 3))
    # 规则引擎不得存在任何放行表/转发层读取路径（owner 规则按路径判定）。
    cases.append(("owner 规则不是放行表（代码不读取白名单/转发层）",
                  ("allow" + "list") not in source_text
                  and ("forward" + "ers") not in source_text))
    cases.append(("违规总数 = 6", len(violations) == 6))
    cases.append(("违规必须 FAIL", res.fail))
    cases.append(("悬空 include 检测", len(missing) == 0))
    return cases, got


def selftest(verbose=False):
    """合成 include 树：违规必须检出并 FAIL；owner 路径内部委派必须放行。

    覆盖正反例（零白名单，规则由路径 owner 决定）：
      - 公共模块 include 平台 backend/ABI/select → L8 FAIL；
      - platform facade 跨 owner include 具体后端 → L9 FAIL；
      - platform owner 内部 facade → 自身后端子目录 → owner 路径规则允许；
      - 注释/字符串中的 include 不误报。
    """
    import tempfile
    import shutil
    tmp = tempfile.mkdtemp(prefix="layer-guard-selftest-")
    try:
        inc = _build_selftest_tree(tmp)
        rules_path = os.path.join(tmp, "layer_rules.json")
        _write(rules_path, json.dumps(_selftest_rules(), indent=2))
        rules_loaded, rules_file = load_rules(tmp, rules_path)
        headers, edges, violations, missing, owner_allowed = scan_repo(
            inc, rules_loaded)
        res = ScanResult(headers, edges, violations, missing, rules_file,
                         owner_allowed)
        source_text = open(__file__, encoding="utf-8").read()
        cases, got = _selftest_cases(violations, missing, owner_allowed, res,
                                     source_text)
        bad = [name for name, ok in cases if not ok]
        for name, ok in cases:
            print("  %-58s %s" % (name, "PASS" if ok else "FAIL"))
        print("\n[selftest] 合成违规 %d 处，期望 6 处；owner 内部委派 %d 处"
              "（规则允许）；PASS %d/%d"
              % (len(violations), len(owner_allowed), len(cases) - len(bad),
                 len(cases)))
        if verbose:
            for item in got:
                print("  ", item)
            for e in owner_allowed:
                print("   owner:", e)
        return 0 if not bad else 1
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main():
    configure_stdio()
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src/ 目录（默认本工具的上一级仓库的 src/）")
    ap.add_argument("--rules", default=None,
                    help="规则 JSON（默认 <repo>/tools/config/layer_rules.json）")
    ap.add_argument("--profile", default=None,
                    help="项目档案名或 JSON 路径（默认 gate/profiles/cxx14.json）")
    ap.add_argument("--gate", action="store_true",
                    help="兼容参数；有违规/悬空 include 时始终退出 1")
    ap.add_argument("--json", default="", help="把结果写入 JSON 文件")
    ap.add_argument("--verbose", action="store_true", help="打印全部 include 边")
    ap.add_argument("--selftest", action="store_true",
                    help="合成 include 树验证规则引擎（不依赖真实代码）")
    args = ap.parse_args()

    global PROF
    if args.profile:
        PROF = profile.load(args.profile)

    if args.selftest:
        return selftest(args.verbose)

    repo = args.repo
    if repo is None:
        repo = os.path.join(_HERE, "..")
    rules, rule_path = load_rules(repo, args.rules)
    inc = include_root(repo)
    headers, edges, violations, missing, owner_allowed = scan_repo(inc, rules)
    res = ScanResult(headers, edges, violations, missing, rule_path,
                     owner_allowed)
    print_report(res, args.verbose)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as fh:
            json.dump(res.as_json(), fh, ensure_ascii=False, indent=1)
        print("   JSON：%s" % args.json)
    return 0 if not res.fail else 1


if __name__ == "__main__":
    sys.exit(main())
