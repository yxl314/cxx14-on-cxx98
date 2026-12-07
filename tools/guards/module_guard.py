#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""零容忍模块头唯一性 / owner 门禁。

规则（只读当前代码目录，不读取任何盘点/豁免文件，无放行参数）：
  * 18 个公共模块（17 模块 + 伞头 cxx14）各恰好一个聚合头：
    <cxx14/cxx14.hpp> 与 <cxx14/<module>/<module>.hpp>；
  * owner 按目录约定唯一确定：
      cxx14/<module>/**            -> <module>（public 头 / 模块私有 detail）
      cxx14/detail/<module>/**     -> <module>（own detail）
      cxx14/detail/platform/**     -> platform
      cxx14/detail/*.hpp           -> unowned（违规）
    其它无法归类的头 -> 违规；
  * 模块公共头（18 聚合头 + 39 公开细头）的 include 只允许：
      - 同模块 public 头 / 同模块 detail（含 detail/<module>/ 与 <module>/detail/）；
      - 其他模块只允许聚合头 <other>/<other>.hpp；
      - platform 只允许 facade <cxx14/detail/platform/platform.hpp>；
      - 系统/标准头（非 cxx14/ 且不落在本仓库 include 树内）；
    其他一律违规：跨模块 detail、跨模块公开细头、platform 子头、无主 detail、
    未归类 cxx14 头；
  * 模块聚合头之间的依赖必须无环（检测实际 include 形成的环）。

用法：
  python3 tools/guards/module_guard.py --repo . --gate
  python3 tools/guards/module_guard.py --selftest

退出码：0 = 无违规 / selftest 通过；1 = 有违规 / selftest 失败；2 = 用法/环境错误。
--gate 之外没有 allow/baseline/skip/waiver 参数，违规无法被放行。
"""

from __future__ import print_function

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

MODULES = (
    "cxx14", "type_traits", "move", "variadic", "atomic", "smart_ptr",
    "container", "error", "tuple", "utility", "memory", "algorithm",
    "chrono", "iterator", "bitset", "typeindex", "concurrency", "functional",
)
MODULE_SET = frozenset(MODULES[1:])
UMBRELLA = "cxx14.hpp"
VERSION_HEADER = "version.hpp"
PLATFORM_DIR = "detail/platform/"
PLATFORM_FACADE = "detail/platform/platform.hpp"

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]')
HEADER_SUFFIXES = (".hpp", ".h")

RULES = (
    "cross_module_detail", "platform_detail", "cross_module_public_fine",
    "unowned_detail", "unregistered_include", "unowned_detail_owner",
    "unregistered_header", "missing_module_aggregate", "module_cycle",
)


class GuardError(Exception):
    pass


class ModuleGuard(object):
    def __init__(self, repo):
        self.repo = os.path.abspath(repo)
        # 标准模块化布局：include/cxx14 在仓库根（无 src/ 前缀）；旧布局回退。
        if os.path.isdir(os.path.join(self.repo, "include", "cxx14")):
            self.inc = os.path.join(self.repo, "include", "cxx14")
        else:
            self.inc = os.path.join(self.repo, "src", "include", "cxx14")
        if not os.path.isdir(self.inc):
            raise GuardError("找不到 include 根目录：%s" % self.inc)
        self.violations = []
        self.notes = []
        self.include_count = 0
        self.header_count = 0
        self.facade_allowed = 0
        self.own_includes = 0
        self.other_main_includes = 0

    # -- 基础扫描 ----------------------------------------------------------
    def rel_headers(self):
        out = []
        for root, dirs, files in os.walk(self.inc):
            dirs.sort()
            for fn in sorted(files):
                if fn.endswith(HEADER_SUFFIXES):
                    rel = os.path.relpath(os.path.join(root, fn), self.inc)
                    out.append(rel.replace(os.sep, "/"))
        out.sort()
        self.header_count = len(out)
        return out

    @staticmethod
    def owner_of(rel):
        """目录约定 -> (owner, kind)。owner=None 表示未归类/无主。"""
        if rel == UMBRELLA:
            return "cxx14", "umbrella"
        if rel == VERSION_HEADER:
            return "cxx14", "umbrella_version"
        parts = rel.split("/")
        if parts[0] == "detail":
            if len(parts) >= 2 and parts[1] == "platform":
                return "platform", "platform"
            if len(parts) >= 3 and parts[1] in MODULE_SET:
                return parts[1], "module_detail"
            if len(parts) == 2 and parts[1].endswith(HEADER_SUFFIXES):
                return None, "unowned_detail"
            return None, "unregistered"
        if parts[0] in MODULE_SET:
            if len(parts) >= 3 and parts[1] == "detail":
                return parts[0], "module_private_detail"
            return parts[0], "module_public"
        return None, "unregistered"

    def includes_of(self, rel):
        path = os.path.join(self.inc, rel)
        out = []
        with open(path, "r", encoding="utf-8", errors="replace") as fp:
            for lineno, line in enumerate(fp, 1):
                m = INCLUDE_RE.match(line)
                if m:
                    out.append((lineno, m.group(1)))
        return out

    def resolve_include(self, includer_rel, raw):
        """返回 include 目标在 include 根下的相对路径；系统头返回 None。"""
        if raw.startswith("cxx14/"):
            return raw[len("cxx14/"):]
        # 相对 include：只在解析到本 include 树内真实头文件时纳入检查。
        base = os.path.dirname(includer_rel)
        cand = os.path.normpath(os.path.join(base, raw)).replace(os.sep, "/")
        if cand.startswith("../") or cand.startswith("/"):
            return None
        if os.path.isfile(os.path.join(self.inc, cand)):
            return cand
        return None

    def add(self, rule, owner, rel, line, include=None):
        if rule not in RULES:
            raise GuardError("未知规则：%s" % rule)
        self.violations.append({
            "rule": rule,
            "owner": owner if owner else "unowned",
            "file": "include/cxx14/" + rel,
            "line": line,
            "include": include if include else "-",
        })

    # -- owner / 模块头唯一性 ----------------------------------------------
    def check_ownership(self, headers):
        for rel in headers:
            owner, kind = self.owner_of(rel)
            if owner is None:
                if kind == "unowned_detail":
                    self.add("unowned_detail_owner", "unowned", rel, 1)
                else:
                    self.add("unregistered_header", "unowned", rel, 1)
        for mod in MODULES[1:]:
            main = "%s/%s.hpp" % (mod, mod)
            if not os.path.isfile(os.path.join(self.inc, main)):
                self.add("missing_module_aggregate", mod, main, 1)
        if not os.path.isfile(os.path.join(self.inc, UMBRELLA)):
            self.add("missing_module_aggregate", "cxx14", UMBRELLA, 1)
        if not os.path.isfile(os.path.join(self.inc, PLATFORM_FACADE)):
            self.add("unregistered_header", "platform", PLATFORM_FACADE, 1)
        # 未登记为模块的目录：出现聚合头即违规（防止悄悄新增 19 号模块）。
        for entry in sorted(os.listdir(self.inc)):
            path = os.path.join(self.inc, entry)
            if not os.path.isdir(path) or entry in MODULE_SET or entry == "detail":
                continue
            if os.path.isfile(os.path.join(path, entry + ".hpp")):
                self.add("unregistered_header", "unowned",
                         "%s/%s.hpp" % (entry, entry), 1)

    # -- include 矩阵 ------------------------------------------------------
    def include_scope(self, rel):
        owner, kind = self.owner_of(rel)
        return rel == UMBRELLA or kind == "module_public"

    def check_includes(self, headers):
        main_edges = {}
        edge_lines = []
        for rel in headers:
            if not self.include_scope(rel):
                continue
            owner, _kind = self.owner_of(rel)
            for lineno, raw in self.includes_of(rel):
                target = self.resolve_include(rel, raw)
                if target is None:
                    continue  # 系统/标准头
                self.include_count += 1
                parts = target.split("/")
                if target == PLATFORM_FACADE:
                    self.facade_allowed += 1
                    continue
                if target.startswith(PLATFORM_DIR):
                    self.add("platform_detail", owner, rel, lineno,
                             "cxx14/" + target)
                    continue
                if target.startswith("detail/"):
                    if len(parts) >= 3 and parts[1] in MODULE_SET:
                        if parts[1] == owner:
                            self.own_includes += 1
                        else:
                            self.add("cross_module_detail", owner, rel, lineno,
                                     "cxx14/" + target)
                    elif len(parts) == 2 and target.endswith(HEADER_SUFFIXES):
                        self.add("unowned_detail", owner, rel, lineno,
                                 "cxx14/" + target)
                    else:
                        self.add("unregistered_include", owner, rel, lineno,
                                 "cxx14/" + target)
                    continue
                if target == UMBRELLA:
                    if owner == "cxx14":
                        self.own_includes += 1
                    else:
                        # 伞头允许被模块聚合头使用（见规则矩阵），但会形成
                        # cxx14 -> 模块 -> cxx14 环时由环检测报错。
                        main_edges.setdefault(owner, set()).add("cxx14")
                        edge_lines.append((owner, "cxx14", rel, lineno,
                                           "cxx14/" + target))
                        self.other_main_includes += 1
                    continue
                if target == VERSION_HEADER:
                    if owner == "cxx14":
                        self.own_includes += 1
                    else:
                        self.add("cross_module_public_fine", owner, rel,
                                 lineno, "cxx14/" + target)
                    continue
                tm = parts[0]
                if tm not in MODULE_SET:
                    self.add("unregistered_include", owner, rel, lineno,
                             "cxx14/" + target)
                    continue
                if tm == owner:
                    self.own_includes += 1
                elif len(parts) == 2 and parts[1] == tm + ".hpp":
                    self.other_main_includes += 1
                    main_edges.setdefault(owner, set()).add(tm)
                    edge_lines.append((owner, tm, rel, lineno,
                                       "cxx14/" + target))
                else:
                    self.add("cross_module_public_fine", owner, rel, lineno,
                             "cxx14/" + target)
        # 环：实际主头依赖图（含允许的伞头边）中任一强连通/自环。
        cycle_nodes = self.find_cycle_nodes(main_edges)
        for owner, target, rel, lineno, inc in edge_lines:
            if owner in cycle_nodes and target in cycle_nodes:
                self.add("module_cycle", owner, rel, lineno, inc)

    @staticmethod
    def find_cycle_nodes(graph):
        color = {}
        stack = []
        on_cycle = set()

        def dfs(node):
            color[node] = 1
            stack.append(node)
            for nxt in sorted(graph.get(node, ())):
                c = color.get(nxt, 0)
                if c == 1:
                    idx = stack.index(nxt)
                    on_cycle.update(stack[idx:])
                elif c == 0:
                    dfs(nxt)
            stack.pop()
            color[node] = 2

        for node in sorted(graph):
            if color.get(node, 0) == 0:
                dfs(node)
        return on_cycle

    # -- 执行 --------------------------------------------------------------
    def run(self):
        headers = self.rel_headers()
        self.check_ownership(headers)
        self.check_includes(headers)
        self.violations.sort(key=lambda v: (v["file"], v["line"], v["rule"],
                                            v["include"]))
        return self.violations

    def summary(self):
        counts = {}
        for rule in RULES:
            counts[rule] = 0
        for v in self.violations:
            counts[v["rule"]] += 1
        counts["facade_allowed"] = self.facade_allowed
        counts["own_includes"] = self.own_includes
        counts["other_main_includes"] = self.other_main_includes
        counts["headers"] = self.header_count
        return counts


def print_report(guard):
    counts = guard.summary()
    print("MODULE-GUARD repo=%s headers=%d includes=%d" %
          (guard.repo, counts["headers"], guard.include_count))
    for v in guard.violations:
        print("VIOLATION rule=%s owner=%s file=%s:%d include=%s" %
              (v["rule"], v["owner"], v["file"], v["line"], v["include"]))
    print("SUMMARY violations=%d %s" %
          (len(guard.violations),
           " ".join("%s=%d" % (k, counts[k]) for k in RULES)))
    print("SUMMARY facade_allowed=%d own_includes=%d other_main_includes=%d" %
          (counts["facade_allowed"], counts["own_includes"],
           counts["other_main_includes"]))
    if guard.violations:
        print("GATE FAIL: %d violation(s)" % len(guard.violations))
        return 1
    print("GATE PASS: 0 violation(s)")
    return 0


# -- selftest：合成树正例/反例（证明规则生效、违规无法放行） ---------------
def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def _base_tree(root):
    inc = os.path.join(root, "src", "include", "cxx14")
    for mod in MODULES[1:]:
        _write(os.path.join(inc, mod, mod + ".hpp"),
               "#ifndef _%s_HPP\n#define _%s_HPP\n#endif\n" % (mod.upper(),
                                                              mod.upper()))
    mods = "".join("#include <cxx14/%s/%s.hpp>\n" % (m, m)
                   for m in MODULES[1:])
    _write(os.path.join(inc, "cxx14.hpp"),
           "#ifndef _CXX14_HPP\n#define _CXX14_HPP\n"
           "#include <cxx14/version.hpp>\n" + mods + "#endif\n")
    _write(os.path.join(inc, "version.hpp"),
           "#ifndef _CXX14_VERSION_HPP\n#define _CXX14_VERSION_HPP\n"
           "#define CXX14_VERSION 0\n#endif\n")
    # 合法 include 组合：own detail / 其他模块聚合头 / facade / 系统头。
    _write(os.path.join(inc, "atomic", "atomic.hpp"),
           "#ifndef _ATOMIC_HPP\n#define _ATOMIC_HPP\n"
           "#include <cstddef>\n"
           "#include <cxx14/detail/atomic/atomic_impl.hpp>\n"
           "#include <cxx14/move/move.hpp>\n"
           "#include <cxx14/detail/platform/platform.hpp>\n"
           "#endif\n")
    _write(os.path.join(inc, "detail", "atomic", "atomic_impl.hpp"),
           "#ifndef _ATOMIC_IMPL_HPP\n#define _ATOMIC_IMPL_HPP\n"
           "#include <cxx14/atomic/atomic.hpp>\n#endif\n")
    _write(os.path.join(inc, "detail", "platform", "platform.hpp"),
           "#ifndef _PLATFORM_HPP\n#define _PLATFORM_HPP\n#endif\n")
    _write(os.path.join(inc, "functional", "detail", "private.hpp"),
           "#ifndef _FUNCTIONAL_PRIVATE_HPP\n#define _FUNCTIONAL_PRIVATE_HPP\n"
           "#include <cxx14/functional/functional.hpp>\n#endif\n")
    _write(os.path.join(inc, "functional", "functional.hpp"),
           "#ifndef _FUNCTIONAL_HPP\n#define _FUNCTIONAL_HPP\n"
           "#include <cxx14/functional/detail/private.hpp>\n#endif\n")


def _run_guard(repo):
    env = dict(os.environ)
    env.pop("PYTHONPATH", None)
    return subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--repo", repo, "--gate"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)


def _run_case(name, mutate, expect_rule):
    tmp = tempfile.mkdtemp(prefix="module-guard-selftest-")
    try:
        _base_tree(tmp)
        mutate(os.path.join(tmp, "src", "include", "cxx14"))
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        err = res.stderr.decode("utf-8", "replace")
        if res.returncode != 1:
            print("SELFTEST FAIL [%s] 期望 exit=1，实际 %d\n%s%s" %
                  (name, res.returncode, out, err))
            return False
        if "rule=%s " % expect_rule not in out:
            print("SELFTEST FAIL [%s] 未报出规则 %s\n%s" %
                  (name, expect_rule, out))
            return False
        return True
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def selftest():
    checks = []

    # 1) 合法树：0 违规、exit 0。
    tmp = tempfile.mkdtemp(prefix="module-guard-positive-")
    try:
        _base_tree(tmp)
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        checks.append(("合法树 PASS", res.returncode == 0 and
                       "GATE PASS" in out, out))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    def add_include(rel, line):
        def mutate(inc):
            path = os.path.join(inc, rel)
            text = open(path, encoding="utf-8").read()
            _write(path, text.replace("#endif", line + "\n#endif", 1))
        return mutate

    # 2) 跨模块 detail。
    def cross_detail(inc):
        _write(os.path.join(inc, "detail", "move", "shared.hpp"), "#\n")
        add_include("atomic/atomic.hpp",
                    "#include <cxx14/detail/move/shared.hpp>")(inc)
    checks.append(("跨模块 detail", _run_case(
        "cross_module_detail", cross_detail, "cross_module_detail"),
        None))

    # 3) platform 子头。
    def platform_internal(inc):
        _write(os.path.join(inc, "detail", "platform", "compiler",
                            "compiler.hpp"), "#\n")
        add_include("atomic/atomic.hpp",
                    "#include <cxx14/detail/platform/compiler/compiler.hpp>")(inc)
    checks.append(("platform 子头", _run_case(
        "platform_detail", platform_internal, "platform_detail"), None))

    # 4) 无主 detail（include 与 owner 双重报出）。
    def unowned(inc):
        _write(os.path.join(inc, "detail", "legacy_util.hpp"), "#\n")
        add_include("atomic/atomic.hpp",
                    "#include <cxx14/detail/legacy_util.hpp>")(inc)
    checks.append(("无主 detail", _run_case(
        "unowned_detail", unowned, "unowned_detail"), None))

    # 5) 跨模块公开细头。
    def public_fine(inc):
        _write(os.path.join(inc, "move", "move_extra.hpp"), "#\n")
        add_include("atomic/atomic.hpp",
                    "#include <cxx14/move/move_extra.hpp>")(inc)
    checks.append(("跨模块公开细头", _run_case(
        "cross_module_public_fine", public_fine,
        "cross_module_public_fine"), None))

    # 6) 模块聚合头循环依赖。
    def cycle(inc):
        add_include("move/move.hpp",
                    "#include <cxx14/type_traits/type_traits.hpp>")(inc)
        add_include("type_traits/type_traits.hpp",
                    "#include <cxx14/move/move.hpp>")(inc)
    checks.append(("模块循环依赖", _run_case(
        "module_cycle", cycle, "module_cycle"), None))

    # 7) 缺失模块聚合头。
    def missing(inc):
        os.remove(os.path.join(inc, "type_traits", "type_traits.hpp"))
    checks.append(("缺失模块聚合头", _run_case(
        "missing_module_aggregate", missing,
        "missing_module_aggregate"), None))

    # 8) 未登记模块目录。
    def unknown(inc):
        _write(os.path.join(inc, "bogus", "bogus.hpp"), "#\n")
    checks.append(("未登记模块", _run_case(
        "unregistered_header", unknown, "unregistered_header"), None))

    # 9) 无放行分支：配置文件不能被用来放行违规。
    tmp = tempfile.mkdtemp(prefix="module-guard-nobypass-")
    try:
        _base_tree(tmp)
        _write(os.path.join(tmp, "config", "module_allowlist.json"),
               "{\"entries\": []}\n")
        _write(os.path.join(tmp, "config", "guard_override.json"),
               "{\"mode\": \"lenient\"}\n")
        add_include("atomic/atomic.hpp",
                    "#include <cxx14/detail/legacy_util.hpp>")(
            os.path.join(tmp, "src", "include", "cxx14"))
        _write(os.path.join(tmp, "src", "include", "cxx14", "detail",
                            "legacy_util.hpp"), "#\n")
        res = _run_guard(tmp)
        checks.append(("配置文件无法放行违规", res.returncode == 1,
                       res.stdout.decode("utf-8", "replace")))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    # 10) 无 allow/baseline/skip 参数：未知参数必须被拒绝。
    for bad in (["--allow", "x"], ["--baseline", "x"], ["--exempt", "x"]):
        res = subprocess.run(
            [sys.executable, os.path.abspath(__file__)] + bad,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        checks.append(("拒绝参数 %s" % bad[0], res.returncode == 2,
                       res.stderr.decode("utf-8", "replace")))
        # argparse 中文/英文错误均可，只要求 exit 2 且不执行检查。

    failed = [c for c in checks if not c[1]]
    for name, ok, detail in checks:
        if not ok:
            print("SELFTEST FAIL: %s\n%s" % (name, detail or ""))
    if failed:
        print("SELFTEST FAIL: %d/%d 失败" % (len(failed), len(checks)))
        return 1
    print("SELFTEST PASS: %d/%d 用例通过（正例 + 反例 + 无放行分支）" %
          (len(checks), len(checks)))
    return 0


def main(argv):
    ap = argparse.ArgumentParser(
        description="零容忍模块头唯一性/owner 门禁（无豁免参数）")
    ap.add_argument("--repo", default=os.path.normpath(os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..", "..")),
        help="仓库根目录（默认自动推导）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：有任一违规 exit 1（默认行为相同）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例 selftest")
    args = ap.parse_args(argv)
    if args.selftest:
        return selftest()
    try:
        guard = ModuleGuard(args.repo)
        guard.run()
    except GuardError as exc:
        print("MODULE-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2
    except OSError as exc:
        print("MODULE-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2
    return print_report(guard)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
