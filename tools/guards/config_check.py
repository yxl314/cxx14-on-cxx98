#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""防底层穿透配置校验器（task-67 基线，不实现完整门禁）。

只校验三件事（不构建、不跑库测试）：
  1. `config/module_graph.json`：公共模块/模块头/owner 映射/platform facade/
     允许依赖表完整、路径真实存在、owner 覆盖每个头文件、依赖图无环自洽；
  2. `config/violations_inventory.json`：违规清单按路径/类型逐条存在，计数与
     对 `include/cxx14` 的静态 include 审计一致（头文件总数/模块数/
     owner/违规计数全部从文件系统与 module_graph 动态推导，不硬编码；
     raw 穿透逐条与 raw_guard 当前扫描一致）；
  3. 零容忍约束：清单只作为缺陷盘点（门禁不得读取它放行），无 allowlist/豁免
     文件、无通配符路径、无 waiver/skip/expiry 字段。

本脚本是整改期的一次性配置校验，不是最终门禁；最终门禁（module_include_guard
等）由后续批次实现，只读规则与当前代码、禁止读 `violations_inventory.json`。

用法：
  python3 tools/guards/config_check.py [--repo REPO] [--gate] [--print-audit]
  python3 tools/guards/config_check.py --selftest

退出码：0 = 全部通过；1 = 有不一致；2 = 环境/用法错误。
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

HERE = os.path.dirname(os.path.abspath(__file__))
# 布局适配（允许的路径修复，不改变判定语义）：
#   标准模块化布局 —— <repo>/tools/guards/config_check.py，仓库根在上两级；
#   旧布局         —— <repo>/tools/guards/config_check.py，仓库根在上三级。
# 旧口径固定上溯三级，迁移到新布局后会把父目录（main-project）误当仓库根。
_UP2 = os.path.normpath(os.path.join(HERE, "..", ".."))
_UP3 = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
DEFAULT_REPO = _UP2 if os.path.isdir(os.path.join(_UP2, "include", "cxx14")) \
    else _UP3
sys.path.insert(0, HERE)
try:
    import raw_guard
except Exception as _raw_guard_exc:  # pragma: no cover - 环境异常在检查中显式暴露
    raw_guard = None
    _RAW_GUARD_IMPORT_ERROR = str(_raw_guard_exc)
DETAIL = "detail"
UMBRELLA = "cxx14.hpp"
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"](cxx14/[^>"]+)[>"]', re.M)
WILDCARD_RE = re.compile(r"[*?\[\]{}]")
FORBIDDEN_KEYS = {"allowlist", "waiver", "waive", "exempt", "exemption",
                  "skip", "ignore", "ignorelist", "expiry", "expires",
                  "baseline_allow", "suppress"}
VALID_STATUS = {"open"}


class Checker(object):
    def __init__(self, repo):
        self.repo = repo
        # 源码根 = 直接包含 include/cxx14 的目录：
        #   新布局 --repo 仓库根（include/ 在根下）；旧布局 --repo 仓库根时在 src/ 下。
        if os.path.isdir(os.path.join(repo, "include", "cxx14")):
            self.src = repo
        else:
            self.src = os.path.join(repo, "src")
        self.inc = os.path.join(self.src, "include", "cxx14")
        self.errors = []
        self.checks = 0

    # -- helpers -----------------------------------------------------------
    def check(self, cond, msg):
        self.checks += 1
        if not cond:
            self.errors.append(msg)
        return bool(cond)

    def rel_headers(self):
        out = []
        for root, dirs, files in os.walk(self.inc):
            for fn in files:
                if fn.endswith((".hpp", ".h")):
                    rel = os.path.relpath(os.path.join(root, fn), self.inc)
                    out.append(rel.replace(os.sep, "/"))
        return sorted(out)

    def load(self, rel):
        path = os.path.join(self.repo, rel)
        if not os.path.isfile(path):
            self.errors.append("缺少配置文件：%s" % rel)
            return None
        try:
            with open(path, "r", encoding="utf-8") as fp:
                return json.load(fp)
        except (ValueError, OSError) as exc:
            self.errors.append("JSON 解析失败 %s：%s" % (rel, exc))
            return None

    def module_of(self, rel, modules):
        if rel == UMBRELLA:
            return "cxx14"
        seg = rel.split("/")[0]
        return seg if seg in modules else None

    def target_module(self, rel, modules):
        if not rel.startswith(DETAIL + "/"):
            return None
        parts = rel.split("/")
        if len(parts) >= 2 and parts[1] in modules:
            return parts[1]
        return None

    def classify(self, includer, target, modules):
        """返回 violation 类型或 None（own detail 单独统计）。"""
        if not target.startswith(DETAIL + "/"):
            return None
        m = self.module_of(includer, modules)
        tm = self.target_module(target, modules)
        if tm is not None:
            return "own_detail" if m == tm else "cross_module_detail"
        if target.startswith(DETAIL + "/platform/"):
            return "platform_detail"
        return "unowned_detail"

    def includes_of(self, rel):
        path = os.path.join(self.inc, rel)
        with open(path, "r", encoding="utf-8", errors="replace") as fp:
            return INCLUDE_RE.findall(fp.read())

    # -- module graph ------------------------------------------------------
    def check_module_graph(self, graph):
        if not self.check(graph is not None, "module_graph.json 可解析"):
            return None
        self.check(graph.get("schema") == "cxx14-module-graph/1",
                   "module_graph.schema = cxx14-module-graph/1")
        doc = graph.get("doc")
        self.check(doc and os.path.isfile(os.path.join(self.repo, doc)),
                   "module_graph.doc 指向的规则文档存在：%s" % doc)
        mods = graph.get("modules") or []
        names = [m.get("name") for m in mods]
        self.check(bool(names) and len(set(names)) == len(names),
                   "module_graph 模块名唯一（实际 %d/%d）" %
                   (len(names), len(set(names))))
        self.check(graph.get("module_count") == len(names),
                   "module_graph.module_count = 模块数 %d（动态）" % len(names))
        if names:
            self.check(names[0] == "cxx14", "伞头模块 cxx14 排在模块表首位")
        # 模块名/聚合头必须与真实目录一致
        disk_modules = set()
        for entry in os.listdir(self.inc):
            d = os.path.join(self.inc, entry)
            if os.path.isdir(d) and os.path.isfile(os.path.join(d, entry + ".hpp")):
                disk_modules.add(entry)
        self.check(disk_modules == set(names) - {"cxx14"},
                   "模块表与 include/cxx14 目录聚合头一致（磁盘 %d 个）" % len(disk_modules))
        self.check(os.path.isfile(os.path.join(self.inc, UMBRELLA)),
                   "伞头 cxx14/cxx14.hpp 存在")
        for m in mods:
            name = m.get("name")
            main = m.get("main_header")
            want = UMBRELLA if name == "cxx14" else name + "/" + name + ".hpp"
            self.check(main == want, "模块 %s 的 main_header 正确" % name)
            self.check(os.path.isfile(os.path.join(self.inc, main)),
                       "模块 %s 主头存在：%s" % (name, main))
            for h in m.get("public_headers") or []:
                self.check(os.path.isfile(os.path.join(self.inc, h)),
                           "模块 %s 公开头存在：%s" % (name, h))
        valid = set(names)
        deps = {}
        for m in mods:
            name = m.get("name")
            deps[name] = set(m.get("allowed_dependencies") or [])
            for d in deps[name]:
                self.check(d in valid, "模块 %s 依赖的模块存在：%s" % (name, d))
                self.check(d != name, "模块 %s 不依赖自身" % name)
        # DAG 无环
        color = {}

        def dfs(node):
            color[node] = 1
            for nxt in sorted(deps.get(node, ())):
                c = color.get(nxt, 0)
                if c == 1:
                    return False
                if c == 0 and not dfs(nxt):
                    return False
            color[node] = 2
            return True

        self.check(all(color.get(n, 0) != 1 and dfs(n) for n in sorted(valid)
                       if color.get(n) == 0), "模块允许依赖图无环（DAG）")
        # 允许依赖表必须与真实聚合 include 一致（不得虚构/漏登）
        headers0 = self.rel_headers()
        for m in mods:
            name = m.get("name")
            if name == "cxx14":
                actual = set(n for n in valid if n != "cxx14")
            else:
                actual = set()
                for h in headers0:
                    if self.module_of(h, valid) != name:
                        continue
                    for t in self.includes_of(h):
                        rel = t[len("cxx14/"):]
                        parts = rel.split("/")
                        if (len(parts) == 2 and parts[1] == parts[0] + ".hpp"
                                and parts[0] in valid and parts[0] != name):
                            actual.add(parts[0])
            self.check(actual == deps.get(name, set()),
                       "模块 %s 允许依赖表 = 真实聚合依赖（声明 %s / 实际 %s）" %
                       (name, sorted(deps.get(name, set())), sorted(actual)))
        # 模块 public_headers 清单与磁盘模块头一致（不含模块私有 detail/）
        for m in mods:
            name = m.get("name")
            disk = set(h for h in headers0
                       if self.module_of(h, valid) == name and "/detail/" not in h)
            declared = set(m.get("public_headers") or [])
            self.check(disk == declared,
                       "模块 %s public_headers 与磁盘一致（磁盘 %d / 声明 %d）" %
                       (name, len(disk), len(declared)))
        # owner_map 覆盖 + 唯一
        owners = set(names) | {"platform", "unowned"}
        owner_map = graph.get("owner_map") or []
        self.check(len(owner_map) >= len(names) + 1,
                   "owner_map 条目数覆盖模块+平台/无主分类（实际 %d）" %
                   len(owner_map))
        def owner_of(rel):
            hits = []
            for e in owner_map:
                if e.get("path") == "cxx14/" + rel:
                    hits.append((len(e["path"]), e.get("owner"), e.get("kind")))
                p = e.get("prefix")
                if p and ("cxx14/" + rel).startswith(p):
                    hits.append((len(p), e.get("owner"), e.get("kind")))
            if not hits:
                return None
            hits.sort(reverse=True)
            best = hits[0]
            for h in hits[1:]:
                if h[0] == best[0] and h[1] != best[1]:
                    self.errors.append("owner_map 归属冲突：%s (%s vs %s)" %
                                       (rel, best[1], h[1]))
                    return None
            return best[1]
        headers = self.rel_headers()
        # 唯一事实源：磁盘头文件树。计数在 check_inventory 中与清单动态核对，
        # 不在此硬编码，避免新增/迁移头文件时假 FAIL。
        self.check(bool(headers), "头文件树非空（实际 %d）" % len(headers))
        disk_owner = {}
        for h in headers:
            o = owner_of(h)
            if o is None:
                self.errors.append("owner_map 未覆盖头文件：%s" % h)
                continue
            self.check(o in owners, "owner 合法：%s -> %s" % (h, o))
            disk_owner[h] = o
        # 模块头 owner 必须是模块本身；platform / 无主 detail 分界
        for m in mods:
            for h in m.get("public_headers") or []:
                self.check(disk_owner.get(h) == m.get("name"),
                           "模块公开头 owner 正确：%s -> %s" % (h, m.get("name")))
        self.check(disk_owner.get("detail/platform/platform.hpp") == "platform",
                   "platform facade owner = platform")
        # platform 字段
        plat = graph.get("platform") or {}
        facade = plat.get("facade")
        self.check(facade == "cxx14/detail/platform/platform.hpp",
                   "platform.facade = detail/platform/platform.hpp")
        self.check(os.path.isfile(os.path.join(self.inc, "detail/platform/platform.hpp")),
                   "platform facade 文件存在")
        for h in plat.get("facade_includes") or []:
            self.check(os.path.isfile(os.path.join(self.src, "include", h)),
                       "facade include 存在：%s" % h)
        for d in plat.get("backend_dirs") or []:
            self.check(os.path.isdir(os.path.join(self.src, "include", d)),
                       "platform 后端目录存在：%s" % d)
        # 无主 detail 清单与磁盘一致
        unowned = sorted(h for h in headers
                         if h.startswith(DETAIL + "/")
                         and not h.startswith(DETAIL + "/platform/")
                         and self.target_module(h, valid) is None)
        declared = sorted(e["path"][len("cxx14/"):]
                          for e in (graph.get("unowned_detail") or [])
                          if e.get("path", "").startswith("cxx14/"))
        self.check(declared == unowned,
                   "unowned_detail 清单与磁盘一致（%d）" % len(unowned))
        return {"modules": valid, "deps": deps, "headers": headers,
                "disk_owner": disk_owner, "unowned": unowned}

    # -- static include audit ---------------------------------------------
    def audit(self, valid, headers):
        cross, plat, unown, own = [], [], [], []
        own_by_module = {}
        for h in headers:
            m = self.module_of(h, valid)
            if m is None:
                continue
            for t in self.includes_of(h):
                rel = t[len("cxx14/"):]
                k = self.classify(h, rel, valid)
                if k == "cross_module_detail":
                    cross.append((h, "cxx14/" + rel))
                elif k == "platform_detail":
                    plat.append((h, "cxx14/" + rel))
                elif k == "unowned_detail":
                    unown.append((h, "cxx14/" + rel))
                elif k == "own_detail":
                    own.append((h, "cxx14/" + rel))
                    own_by_module[m] = own_by_module.get(m, 0) + 1
        return {"cross_module_detail": cross, "platform_detail": plat,
                "unowned_detail": unown, "own_detail": own,
                "own_by_module": own_by_module}

    # -- violations inventory ---------------------------------------------
    def check_inventory(self, inv, graph, info):
        if not self.check(inv is not None, "violations_inventory.json 可解析"):
            return
        valid = info["modules"]
        headers = info["headers"]
        self.check(inv.get("schema") == "cxx14-penetration-violations/1",
                   "inventory.schema = cxx14-penetration-violations/1")
        # 禁止任何豁免机制/文件
        for bad in ("config/penetration_allowlist.json",):
            self.check(not os.path.exists(os.path.join(self.repo, bad)),
                       "不存在豁免文件：%s" % bad)
        for root, dirs, files in os.walk(os.path.join(self.src, "tools")):
            dirs[:] = [d for d in dirs if d != "__pycache__"]
            for fn in files:
                if fn in ("config_check.py",) or fn.endswith(".pyc"):
                    continue
                path = os.path.join(root, fn)
                try:
                    text = open(path, "r", encoding="utf-8", errors="replace").read()
                except OSError:
                    continue
                low = text.lower()
                self.check("violations_inventory" not in low and
                           "penetration_allowlist" not in low,
                           "门禁脚本不得读取违规清单/豁免文件：%s" %
                           os.path.relpath(path, self.repo))
        counts = inv.get("counts") or {}
        blocking = counts.get("blocking") or {}
        own_info = counts.get("informational") or {}
        # 递归检查字段名
        def walk(node, path=""):
            if isinstance(node, dict):
                for k, v in node.items():
                    self.check(k.lower() not in FORBIDDEN_KEYS,
                               "inventory 无豁免字段：%s%s" % (path, k))
                    walk(v, path + k + ".")
            elif isinstance(node, list):
                for i, v in enumerate(node):
                    walk(v, path + "%d." % i)
        walk(inv)
        # 静态审计
        aud = self.audit(valid, headers)
        for key in ("cross_module_detail", "platform_detail", "unowned_detail"):
            got = sorted((v.get("file"), v.get("include")) for v in inv.get("violations") or []
                         if v.get("type") == key)
            want = sorted(aud[key])
            self.check(got == want, "%s 逐条与静态审计一致（清单 %d / 审计 %d）" %
                       (key, len(got), len(want)))
            self.check(blocking.get(key) == len(want),
                       "%s 计数与审计一致：%d" % (key, len(want)))
        self.check(blocking.get("platform_basic_detail_total") ==
                   blocking.get("platform_detail", 0) + blocking.get("unowned_detail", 0),
                   "platform/基础 detail 总数 = platform + 无主 detail")
        self.check(blocking.get("cross_module_detail") == 0,
                   "跨模块 detail = 0")
        self.check(blocking.get("platform_basic_detail_total") ==
                   len(aud["platform_detail"]) + len(aud["unowned_detail"]),
                   "platform/基础 detail = %d（动态）" %
                   (len(aud["platform_detail"]) + len(aud["unowned_detail"])))
        self.check((counts.get("theory") or {}).get("headers_total") == len(headers),
                   "清单头文件总数与磁盘一致：%d" % len(headers))
        facade_n = sum(1 for _f, inc in aud["platform_detail"]
                       if inc == "cxx14/detail/platform/platform.hpp")
        internal_n = len(aud["platform_detail"]) - facade_n
        self.check(blocking.get("platform_detail_facade") == facade_n,
                   "platform detail facade 计数动态一致：%d" % facade_n)
        self.check(blocking.get("platform_detail_internal") == internal_n,
                   "platform detail internal 计数动态一致：%d" % internal_n)
        self.check(blocking.get("platform_detail_internal", 0) +
                   blocking.get("platform_detail_facade", 0) ==
                   blocking.get("platform_detail", 0),
                   "platform detail = internal + facade")
        self.check(own_info.get("own_detail_includes") == len(aud["own_detail"]),
                   "own detail 统计一致：%d" % len(aud["own_detail"]))
        self.check(own_info.get("by_module") == aud["own_by_module"],
                   "own detail 按模块统计一致")
        # 违规条目字段/路径/状态
        for v in inv.get("violations") or []:
            self.check(v.get("status") in VALID_STATUS,
                       "违规条目 status=open：%s" % v.get("id"))
            f = v.get("file", "")
            inc = v.get("include", "")
            self.check(not WILDCARD_RE.search(f) and not WILDCARD_RE.search(inc),
                       "违规条目无通配符：%s" % v.get("id"))
            self.check(os.path.isfile(os.path.join(self.inc, f)),
                       "违规 file 存在：%s" % f)
            self.check(inc.startswith("cxx14/") and
                       os.path.isfile(os.path.join(self.src, "include", inc)),
                       "违规 include 目标存在：%s" % inc)
            line = v.get("line")
            self.check(isinstance(line, int) and line > 0,
                       "违规条目有行号：%s" % v.get("id"))
            if isinstance(line, int) and line > 0:
                src = open(os.path.join(self.inc, f), "r", encoding="utf-8",
                           errors="replace").read().splitlines()
                self.check(line <= len(src),
                           "违规行号在文件范围内：%s:%d" % (f, line))
                if line <= len(src):
                    self.check(re.search(r"#[ \t]*include", src[line - 1]) and
                               inc.split("cxx14/")[-1] in src[line - 1],
                               "违规行内容与 include 目标一致：%s:%d" % (f, line))
        total = len(inv.get("violations") or [])
        self.check(blocking.get("total_blocking_entries", 0) >= total,
                   "总阻断条目包含全部 include 违规")
        self.check((counts.get("totals") or {}).get("include_violations") == total,
                   "totals.include_violations 一致：%d" % total)
        # raw 穿透：逐条与 raw_guard 对当前树的扫描结果一致
        raws = inv.get("raw_penetration") or []
        self.check(len(raws) == blocking.get("raw_penetration_entries"),
                   "raw 条目计数与清单一致（实际 %d）" % len(raws))
        self.check(raw_guard is not None,
                   "raw_guard 可导入用于 raw 清单核对：%s" %
                   ("" if raw_guard is not None else _RAW_GUARD_IMPORT_ERROR))
        expected = []
        if raw_guard is not None:
            gate = raw_guard.RawGuard(self.repo)
            gate.scan()
            for v in gate.violations:
                rel = v["file"]
                for _prefix in ("include/cxx14/", "include/cxx14/"):
                    if rel.startswith(_prefix):
                        rel = rel[len(_prefix):]
                        break
                expected.append((rel, v["line"], v["rule"], v["token"],
                                 v["owner"]))
        pattern_by_rule = dict(raw_guard.PATTERNS) if raw_guard is not None else {}
        claimed = []
        for r in raws:
            eid = r.get("id")
            self.check(r.get("type") == "raw_penetration",
                       "raw 条目 type=raw_penetration：%s" % eid)
            self.check(r.get("status") in VALID_STATUS,
                       "raw 条目 status=open：%s" % eid)
            self.check(r.get("must_fix") is True,
                       "raw 条目 must_fix=true：%s" % eid)
            f = r.get("file", "")
            rule = r.get("rule")
            token = r.get("token", "")
            ln = r.get("line")
            self.check(not WILDCARD_RE.search(f) and
                       not WILDCARD_RE.search(token),
                       "raw 条目无通配符：%s" % eid)
            self.check(rule in pattern_by_rule if raw_guard is not None else False,
                       "raw 规则合法：%s / %s" % (eid, rule))
            self.check(os.path.isfile(os.path.join(self.inc, f)),
                       "raw 文件存在：%s" % f)
            src = []
            path = os.path.join(self.inc, f)
            if os.path.isfile(path):
                src = open(path, "r", encoding="utf-8",
                           errors="replace").read().splitlines()
            self.check(isinstance(ln, int) and 1 <= ln <= len(src),
                       "raw 行号有效：%s:%s" % (eid, ln))
            if isinstance(ln, int) and 1 <= ln <= len(src):
                line_text = src[ln - 1]
                self.check(bool(token) and token in line_text,
                           "raw 行含 token：%s:%d %s" % (eid, ln, token))
                rx = pattern_by_rule.get(rule)
                if rx is not None:
                    self.check(any(m.group(0) == token
                                   for m in rx.finditer(line_text)),
                               "raw token 匹配规则：%s / %s / %s" %
                               (eid, rule, token))
            claimed.append((f, ln, rule, token, r.get("owner")))
        self.check(claimed == expected,
                   "raw 条目逐条与 raw_guard 当前扫描一致（清单 %d / 门禁 %d）" %
                   (len(claimed), len(expected)))
        self.check(len(raws) == blocking.get("raw_penetration_occurrences"),
                   "raw 出现总次数一致：%d" % len(raws))
        self.check((counts.get("totals") or {}).get("raw_entries") == len(raws),
                   "totals.raw_entries 一致：%d" % len(raws))
        self.check(blocking.get("total_blocking_entries") ==
                   total + len(raws),
                   "总阻断条目 = include + raw")
        info["audit"] = aud
        info["raw_total"] = len(raws)

    # -- 存量债务盘点（只允许测试/兼容层必修债务；放行机制不得回潮） -------
    def check_debt(self, inv, info):
        """校验 debt_inventory 只含测试/兼容层必修债务，且放行机制已全部拆除。

        零容忍：任何 allowlist/baseline/waiver/gate=false/platform_limited/
        design-boundary 条目都属于回潮，直接 FAIL；债务条目自身也不作为通过依据。
        """
        debt = inv.get("debt_inventory") or []
        counts = inv.get("counts") or {}
        dc = counts.get("debt") or {}
        repo = self.repo
        inc = self.inc

        def read(rel):
            for base in (repo, self.src):
                cand = os.path.join(base, rel)
                if os.path.isfile(cand):
                    return open(cand, "r", encoding="utf-8",
                                errors="replace").read()
            return open(os.path.join(repo, rel), "r", encoding="utf-8",
                        errors="replace").read()

        def load(rel):
            return json.load(open(os.path.join(repo, rel), "r", encoding="utf-8"))

        def path_exists(token):
            raw = token
            m = re.match(r"^(.*?):(\d+)(?:-(\d+))?$", token)
            if m:
                token = m.group(1)
            if token.startswith("cxx14/"):
                return os.path.exists(os.path.join(inc, token[len("cxx14/"):]))
            return os.path.exists(os.path.join(repo, token))

        # 1) 允许的债务 kind 仅限测试/兼容层（不允许任何放行机制条目）
        allowed_kinds = {"test_not_registered", "runtime_skip",
                         "known_diff_filter", "stale_evidence_doc",
                         "compat_shim"}
        removed_kinds = ("layer_allowlist_entry", "cpd_allowlist_entry",
                         "gate_disabled_rule", "platform_limited",
                         "test_include_exception", "design_boundary_forwarder",
                         "design_boundary_allowed_positions", "dead_mechanism")
        for e in debt:
            eid = e.get("id")
            self.check(e.get("kind") in allowed_kinds,
                       "债务条目不得是放行机制：%s (%s)" % (eid, e.get("kind")))
            self.check(e.get("type") == "stock_debt",
                       "债务条目 type=stock_debt：%s" % eid)
            self.check(e.get("status") == "open",
                       "债务条目 status=open（非豁免）：%s" % eid)
            self.check(e.get("must_fix") is True,
                       "债务条目 must_fix=true：%s" % eid)
            self.check(isinstance(e.get("count"), int) and e.get("count") >= 0,
                       "债务条目 count 非负整数：%s" % eid)
            self.check(bool(e.get("required_fix")),
                       "债务条目有 required_fix：%s" % eid)
            for token in (e.get("paths") or []) + (
                    [e["evidence"]] if e.get("evidence") else []):
                if isinstance(token, str):
                    self.check(path_exists(token),
                               "债务证据存在：%s / %s" % (eid, token))
        by_kind = {}
        for e in debt:
            by_kind[e.get("kind")] = by_kind.get(e.get("kind"), 0) + 1
        self.check(not any(k in removed_kinds for k in by_kind),
                   "不存在放行机制债务条目：%s" % sorted(by_kind))

        # 2) 删除不变量：配置/机制文件不得存在
        for rel in ("config/api_allowlist.json",
                    "config/layer_allowlist.json",
                    "config/cpd_allowlist.json"):
            self.check(not os.path.exists(os.path.join(repo, rel)),
                       "allowlist 文件不存在：%s" % rel)
        # 3) api_rules：无 gate/platform_limited/allowed 白名单
        api = load("config/api_rules.json")
        self.check(all("gate" not in r for r in api.get("rules") or []),
                   "api_rules 无 gate 字段（全规则硬失败）")
        self.check(not api.get("platform_limited"),
                   "api_rules 无 platform_limited 跳过即通过")
        self.check(all("allowed" not in r for r in api.get("rules") or []),
                   "api_rules 无 allowed 路径白名单（使用 owner_paths）")
        # 4) layer_rules：无 forwarders/select_interface_allow
        lr = load("config/layer_rules.json")
        self.check(not lr.get("forwarders"),
                   "layer_rules 无 forwarders 放行表")
        self.check(not lr.get("select_interface_allow"),
                   "layer_rules 无 select_interface_allow 白名单")
        # 5) 守卫代码：无白名单加载/放行参数
        pg = read("tools/platform_guard.py")
        for tok in ("BASELINE_" + "EXCEPTIONS", "def _allow(",
                    "def match_allow(", "def partition(",
                    "--" + "list-allow"):
            self.check(tok not in pg, "platform_guard 无 %s 放行机制" % tok)
        ag = read("tools/api_guard.py")
        self.check("def load_allowlist(" not in ag and
                   "--" + "allowlist" not in ag,
                   "api_guard 无 allowlist 加载/参数")
        lg = read("tools/layer_guard.py")
        self.check("def load_allowlist(" not in lg and
                   "--" + "allowlist" not in lg,
                   "layer_guard 无 allowlist 加载/参数")
        cg = read("tools/cpd_guard.py")
        self.check("def load_allowlist(" not in cg and
                   "--" + "baseline-out" not in cg,
                   "cpd_guard 无 allowlist/baseline 写放行机制")
        cl = read("tools/check_layout.py")
        self.check("DETAIL_TEST_ALLOW" not in cl and
                   "allow_fine" not in cl and "allow_detail" not in cl,
                   "check_layout 无 DETAIL_TEST_ALLOW/allow_fine 白名单")

        # 6) 计数一致性（剩余债务自身也不作为通过依据）
        self.check(dc.get("entries_total") == len(debt),
                   "债务清单 entries_total 一致")
        self.check(dc.get("by_kind") == by_kind,
                   "债务清单 by_kind 统计一致：%s" % by_kind)
        totals = counts.get("totals") or {}
        self.check(totals.get("debt_entries") == len(debt),
                   "totals.debt_entries 一致")
        self.check(totals.get("total_must_fix_entries") ==
                   totals.get("include_violations", 0) +
                   totals.get("raw_entries", 0) + len(debt),
                   "必修条目总数 = include + raw + 债务")
        info["debt"] = {"entries": len(debt), "by_kind": by_kind}

    # -- run ---------------------------------------------------------------
    def run(self):
        graph = self.load("config/module_graph.json")
        inv = self.load("config/violations_inventory.json")
        info = self.check_module_graph(graph) if graph else None
        if info and inv:
            self.check_inventory(inv, graph, info)
            self.check_debt(inv, info)
        if self.errors:
            print("[config_check] FAIL：%d 项检查，%d 个不一致" %
                  (self.checks, len(self.errors)))
            for e in self.errors[:40]:
                print("  - %s" % e)
            if len(self.errors) > 40:
                print("  ...")
            return 1
        counts = inv.get("counts") or {}
        blocking = counts.get("blocking") or {}
        own_info = counts.get("informational") or {}
        print("[config_check] PASS：%d 项检查；%d 模块 / %d 头；"
              "跨模块 detail=%d、platform detail=%d、无主 detail=%d"
              "（platform/基础=%d）、own detail=%d、raw 穿透=%d 条/%d 处；"
              "存量测试/兼容债务=%d 条（必修；放行机制已全部拆除）"
              % (self.checks, len(info["modules"]), len(info["headers"]),
                 blocking.get("cross_module_detail", 0),
                 blocking.get("platform_detail", 0),
                 blocking.get("unowned_detail", 0),
                 blocking.get("platform_basic_detail_total", 0),
                 own_info.get("own_detail_includes", 0),
                 blocking.get("raw_penetration_entries", 0),
                 blocking.get("raw_penetration_occurrences", 0),
                 len(inv.get("debt_inventory") or [])))
        return 0


def _run_self(repo):
    """以真实 CLI 方式运行自身，返回 (rc, merged_output)。"""
    proc = subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--repo", repo, "--gate"],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        env=dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1"))
    return proc.returncode, proc.stdout.decode("utf-8", "replace")


def _link_or_copy(src, dst):
    """临时合成树优先 symlink；无权限平台退回复制。"""
    if os.path.isdir(src):
        try:
            os.symlink(src, dst, target_is_directory=True)
            return
        except (OSError, NotImplementedError):
            shutil.copytree(src, dst)
    else:
        try:
            os.symlink(src, dst)
            return
        except (OSError, NotImplementedError):
            shutil.copy2(src, dst)


def selftest():
    """真实合成树自检：合法临时树必须 PASS，注入不一致必须 FAIL。

    * 正例：临时仓库的 config 复制自当前仓库，src/docs 链接当前树；
    * 反例：篡改临时树清单头文件计数后，config_check 必须 rc=1 且报不一致。
    不读取当前仓库的盘点结果作为放行依据；正/反例均走真实 CLI 路径。
    """
    checks = []
    tmp = tempfile.mkdtemp(prefix="config-check-selftest-")
    try:
        os.makedirs(os.path.join(tmp, "config"))
        shutil.copytree(os.path.join(DEFAULT_REPO, "config"),
                        os.path.join(tmp, "config"), dirs_exist_ok=True)
        # 标准模块化布局：include/ tools/ tests/ 在仓库根；src/ 只有库实现。
        _link_or_copy(os.path.join(DEFAULT_REPO, "include"),
                      os.path.join(tmp, "include"))
        _link_or_copy(os.path.join(DEFAULT_REPO, "tools"),
                      os.path.join(tmp, "tools"))
        _link_or_copy(os.path.join(DEFAULT_REPO, "tests"),
                      os.path.join(tmp, "tests"))
        _link_or_copy(os.path.join(DEFAULT_REPO, "src"),
                      os.path.join(tmp, "src"))
        _link_or_copy(os.path.join(DEFAULT_REPO, "CMakeLists.txt"),
                      os.path.join(tmp, "CMakeLists.txt"))
        _link_or_copy(os.path.join(DEFAULT_REPO, "cmake"),
                      os.path.join(tmp, "cmake"))
        _link_or_copy(os.path.join(DEFAULT_REPO, "docs"),
                      os.path.join(tmp, "docs"))
        rc, out = _run_self(tmp)
        checks.append(("合法合成树必须 PASS",
                       rc == 0 and "[config_check] PASS" in out,
                       "rc=%s" % rc))
        inv_path = os.path.join(tmp, "config", "violations_inventory.json")
        inv = json.load(open(inv_path, encoding="utf-8"))
        inv["counts"]["theory"]["headers_total"] = int(
            inv["counts"]["theory"]["headers_total"]) + 1
        json.dump(inv, open(inv_path, "w", encoding="utf-8"),
                  ensure_ascii=False, indent=1)
        rc, out = _run_self(tmp)
        checks.append(("清单不一致必须 FAIL",
                       rc == 1 and "[config_check] FAIL" in out
                       and "清单头文件总数与磁盘一致" in out,
                       "rc=%s" % rc))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    failed = [c for c in checks if not c[1]]
    if failed:
        print("SELFTEST FAIL: %d/%d 失败" % (len(failed), len(checks)))
        for name, _ok, detail in failed:
            print("  - %s（%s）" % (name, detail))
        return 1
    print("SELFTEST PASS: %d/%d 用例通过（合法合成树 PASS / 注入不一致 FAIL）"
          % (len(checks), len(checks)))
    return 0


def main(argv):
    ap = argparse.ArgumentParser(description="防底层穿透配置校验（基线，不实现门禁）")
    ap.add_argument("--repo", default=DEFAULT_REPO,
                    help="仓库根（默认从脚本位置上溯三级）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：存在不一致 exit 1（默认行为相同）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例自检")
    ap.add_argument("--print-audit", action="store_true",
                    help="额外打印静态审计计数/违规清单")
    args = ap.parse_args(argv)
    if args.selftest:
        return selftest()
    repo = os.path.abspath(args.repo)
    if not (os.path.isdir(os.path.join(repo, "include", "cxx14"))
            or os.path.isdir(os.path.join(repo, "src", "include", "cxx14"))):
        print("[config_check] ERROR：repo 下找不到 include/cxx14（新旧布局都试过）：%s"
              % repo, file=sys.stderr)
        return 2
    c = Checker(repo)
    rc = c.run()
    if args.print_audit and c.errors == []:
        graph = c.load("config/module_graph.json")
        inv = c.load("config/violations_inventory.json")
        info = c.check_module_graph(graph)
        aud = c.audit(info["modules"], info["headers"])
        print("\n[audit] cross_module_detail=%d platform_detail=%d "
              "unowned_detail=%d own_detail=%d" %
              (len(aud["cross_module_detail"]), len(aud["platform_detail"]),
               len(aud["unowned_detail"]), len(aud["own_detail"])))
        print("[audit] platform/基础 detail = %d" %
              (len(aud["platform_detail"]) + len(aud["unowned_detail"])))
        for key in ("cross_module_detail", "platform_detail", "unowned_detail"):
            print("\n[%s]" % key)
            for f, inc in sorted(aud[key]):
                print("  %-55s -> %s" % (f, inc))
        blocking = (inv.get("counts") or {}).get("blocking") or {}
        print("\n[raw_penetration] %d 条 / %d 处（raw_guard 当前扫描）" %
              (blocking.get("raw_penetration_entries", 0),
               blocking.get("raw_penetration_occurrences", 0)))
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
