#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""防底层穿透配置校验器（task-67 基线，不实现完整门禁）。

只校验三件事（不构建、不跑库测试）：
  1. `config/module_graph.json`：18 个公共模块/模块头/owner 映射/platform facade/
     允许依赖表完整、路径真实存在、owner 覆盖每个头文件、依赖图无环自洽；
  2. `config/violations_inventory.json`：违规清单按路径/类型逐条存在，计数与
     对 `src/include/cxx14` 的静态 include 审计一致（19 跨模块 detail +
     29 platform + 32 无主 detail = 61 platform/基础 detail，另 6 条 raw 穿透）；
  3. 零容忍约束：清单只作为缺陷盘点（门禁不得读取它放行），无 allowlist/豁免
     文件、无通配符路径、无 waiver/skip/expiry 字段。

本脚本是整改期的一次性配置校验，不是最终门禁；最终门禁（module_include_guard
等）由后续批次实现，只读规则与当前代码、禁止读 `violations_inventory.json`。

用法：
  python3 src/tools/guards/config_check.py [--repo REPO] [--print-audit]

退出码：0 = 全部通过；1 = 有不一致；2 = 环境/用法错误。
"""

from __future__ import print_function

import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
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
        self.inc = os.path.join(repo, "src", "include", "cxx14")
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
        self.check(len(names) == 18 and len(set(names)) == 18,
                   "module_graph 有 18 个唯一模块（实际 %d/%d）" %
                   (len(names), len(set(names))))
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
        self.check(len(owner_map) >= 18 + 5 + 1,
                   "owner_map 条目数合理（实际 %d）" % len(owner_map))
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
        self.check(len(headers) == 132, "头文件总数 = 132（实际 %d）" % len(headers))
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
            self.check(os.path.isfile(os.path.join(self.repo, "src/include", h)),
                       "facade include 存在：%s" % h)
        for d in plat.get("backend_dirs") or []:
            self.check(os.path.isdir(os.path.join(self.repo, "src/include", d)),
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
        for root, dirs, files in os.walk(os.path.join(self.repo, "src", "tools")):
            for fn in files:
                if fn in ("config_check.py",):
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
        self.check(blocking.get("cross_module_detail") == 19,
                   "跨模块 detail = 19")
        self.check(blocking.get("platform_basic_detail_total") == 61,
                   "platform/基础 detail = 61")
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
                       os.path.isfile(os.path.join(self.repo, "src/include", inc)),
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
        # raw 穿透
        raws = inv.get("raw_penetration") or []
        self.check(len(raws) == 6 and
                   blocking.get("raw_penetration_entries") == 6,
                   "raw 穿透 6 条（实际 %d）" % len(raws))
        occ_sum = 0
        for r in raws:
            f = r.get("file", "")
            self.check(not WILDCARD_RE.search(f), "raw 条目无通配符：%s" % r.get("id"))
            self.check(os.path.isfile(os.path.join(self.inc, f)),
                       "raw 文件存在：%s" % f)
            text = open(os.path.join(self.inc, f), "r", encoding="utf-8",
                        errors="replace").read()
            for sym in r.get("symbols") or []:
                self.check(not WILDCARD_RE.search(sym),
                           "raw symbol 无通配符：%s" % sym)
                self.check(sym in text, "raw 符号存在：%s / %s" % (f, sym))
            occ = self.count_raw(r)
            self.check(occ == r.get("occurrences"),
                       "raw 出现次数一致：%s（清单 %s / 审计 %s）" %
                       (r.get("id"), r.get("occurrences"), occ))
            lines = r.get("lines") or []
            self.check(len(lines) == r.get("occurrences"),
                       "raw 行号条数一致：%s" % r.get("id"))
            src = text.splitlines()
            for ln in lines:
                self.check(isinstance(ln, int) and 1 <= ln <= len(src),
                           "raw 行号有效：%s:%s" % (r.get("id"), ln))
                if isinstance(ln, int) and 1 <= ln <= len(src):
                    self.check(bool(src[ln - 1].strip()),
                               "raw 行非空：%s:%d" % (r.get("id"), ln))
            occ_sum += occ
        self.check(occ_sum == blocking.get("raw_penetration_occurrences"),
                   "raw 出现总次数一致：%d" % occ_sum)
        info["audit"] = aud
        info["raw_total"] = occ_sum

    def count_raw(self, r):
        rel = r.get("file")
        subtype = r.get("subtype")
        lines = open(os.path.join(self.inc, rel), "r", encoding="utf-8",
                     errors="replace").read().splitlines()

        def code(l):
            s = l.strip()
            return not (s.startswith("//") or s.startswith("*"))

        if subtype == "smart_ptr_raw_atomic":
            syms = r.get("symbols") or []
            return sum(1 for l in lines if code(l) and any(s in l for s in syms))
        if subtype == "concurrency_raw_backend_glue":
            return sum(1 for l in lines if code(l) and
                       ("__gthread_" in l or "current_concurrency_backend" in l))
        if subtype == "atomic_futex_raw_platform":
            inc = sum(1 for l in lines if l.lstrip().startswith("#include") and
                      "detail/platform" in l)
            cod = sum(1 for l in lines if code(l) and
                      not l.lstrip().startswith("#include") and
                      "detail::platform::" in l)
            return inc + cod
        return -1

    # -- 存量豁免/机制债务盘点 ---------------------------------------------
    def check_debt(self, inv, info):
        """校验 debt_inventory：全部是必修缺陷，计数/证据与源文件一致。

        注意：本方法只做清单与源文件的一致性校验，绝不把债务当豁免放行；
        债务条目的最终验收标准是“从清单删除/机制代码删除”，不是改状态。
        """
        debt = inv.get("debt_inventory") or []
        counts = inv.get("counts") or {}
        dc = counts.get("debt") or {}
        repo = self.repo
        inc = self.inc

        def read(rel):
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
            if token.startswith("src/") or token.startswith("config/"):
                return os.path.exists(os.path.join(repo, token))
            return os.path.exists(os.path.join(repo, token))

        kinds = {"layer_allowlist_entry", "cpd_allowlist_entry",
                 "gate_disabled_rule", "platform_limited",
                 "test_not_registered", "test_include_exception",
                 "runtime_skip", "known_diff_filter", "stale_evidence_doc",
                 "compat_shim", "design_boundary_forwarder",
                 "design_boundary_allowed_positions", "dead_mechanism"}
        for e in debt:
            eid = e.get("id")
            self.check(e.get("type") == "stock_debt", "债务条目 type=stock_debt：%s" % eid)
            self.check(e.get("status") == "open", "债务条目 status=open（非豁免）：%s" % eid)
            self.check(e.get("must_fix") is True, "债务条目 must_fix=true：%s" % eid)
            self.check(e.get("kind") in kinds, "债务条目 kind 合法：%s" % eid)
            self.check(isinstance(e.get("count"), int) and e.get("count") >= 0,
                       "债务条目 count 非负整数：%s" % eid)
            self.check(e.get("batch") in range(1, 7), "债务条目 batch 1..6：%s" % eid)
            self.check(bool(e.get("required_fix")), "债务条目有 required_fix：%s" % eid)
            for token in (e.get("paths") or []) + ([e["evidence"]] if e.get("evidence") else []):
                if isinstance(token, str):
                    self.check(path_exists(token), "债务证据存在：%s / %s" % (eid, token))

        by_kind = {}
        for e in debt:
            by_kind[e.get("kind")] = by_kind.get(e.get("kind"), 0) + 1

        def count_kind(kind):
            return sum(e.get("count", 0) for e in debt if e.get("kind") == kind)

        # 1) layer_allowlist：2 条
        la = load("config/layer_allowlist.json").get("entries") or []
        self.check(len(la) == 2 and count_kind("layer_allowlist_entry") == len(la) == 2,
                   "layer_allowlist 条目 2 条与债务清单一致")
        # 2) cpd_allowlist：7 条 entry / 10 组
        cpd = load("config/cpd_allowlist.json").get("entries") or []
        self.check(len(cpd) == 7 and by_kind.get("cpd_allowlist_entry") == 7,
                   "cpd_allowlist 7 条 entry 与债务清单一致")
        self.check(sum(int(x.get("count", 1)) for x in cpd) == count_kind("cpd_allowlist_entry") == 10,
                   "cpd_allowlist 10 组与债务清单一致")
        # 3) api_rules：3 条 gate=false + platform_limited 2 项
        api = load("config/api_rules.json")
        gate_false = [x.get("id") for x in api.get("rules") or [] if x.get("gate") is False]
        self.check(len(gate_false) == 3 and by_kind.get("gate_disabled_rule") == 3,
                   "api_rules gate=false 规则 3 条与债务清单一致")
        self.check(set(gate_false) == {"gthread_direct", "raw_builtin_abort", "win32_time_api"},
                   "api_rules gate=false 规则 id 正确：%s" % sorted(gate_false))
        self.check(len(api.get("platform_limited") or []) == 2 and
                   count_kind("platform_limited") == 2,
                   "api_rules.platform_limited 2 项与债务清单一致")
        allowed_prefixes = 0
        for x in api.get("rules") or []:
            if x.get("id") in ("backend_clock_direct", "gthread_direct"):
                allowed_prefixes += len(x.get("allowed") or [])
        self.check(allowed_prefixes == 6 and count_kind("design_boundary_allowed_positions") == 6,
                   "api_rules backend_clock/gthread 设计边界允许位置 6 个与债务清单一致")
        raw_abort = [x for x in api.get("rules") or [] if x.get("id") == "raw_builtin_abort"]
        self.check(len(raw_abort) == 1 and by_kind.get("gate_disabled_rule", 0) >= 1,
                   "raw_builtin_abort gate=false 规则存在")
        # 4) CMake WIN32 跳过 5 个并发运行时测试
        cmake = read("src/CMakeLists.txt").splitlines()
        skip_tests = []
        for line in cmake:
            m = re.search(r"unit/concurrency/\(([^)]+)\)_test", line)
            if m:
                skip_tests.extend(m.group(1).split("|"))
        self.check("if(WIN32 AND rel MATCHES" in "\n".join(cmake),
                   "CMake WIN32 跳过块存在")
        self.check(len(skip_tests) == 5 and count_kind("test_not_registered") == 5,
                   "CMake WIN32 跳过测试 5 个与债务清单一致：%s" % skip_tests)
        # 5) check_layout DETAIL_TEST_ALLOW 9 个
        cl = read("src/tools/check_layout.py")
        block = cl.split("DETAIL_TEST_ALLOW = {", 1)
        det = re.findall(r'"([^"]+)"', block[1].split("\nAGGREGATE", 1)[0]) if len(block) == 2 else []
        self.check(len(det) == 9 and count_kind("test_include_exception") == 9,
                   "DETAIL_TEST_ALLOW 9 个测试文件与债务清单一致")
        declared = set()
        for e in debt:
            if e.get("kind") == "test_include_exception":
                declared = set(e.get("tests") or [])
        self.check(declared == set(det), "DETAIL_TEST_ALLOW 名单与债务清单一致")
        # 6) future UAF skip 1 处
        fut = read("src/tests/unit/concurrency/future_test.cpp")
        self.check("CXX14_OLD_CPP_ABI" in fut and
                   "provider_destroyed_before_get" in fut and
                   "[SKIP] provider-destroyed-before-get" in fut,
                   "future_test CXX14_OLD_CPP_ABI SKIP 存在")
        self.check(count_kind("runtime_skip") == 1, "运行时跳过 1 处与债务清单一致")
        # 7) k_known 48 条
        difft = read("src/tests/integration/type_traits/type_traits_cxx14_diff_test.cpp")
        km = re.search(r"static const KnownDiff k_known\[\] = \{(.*?)\n\};", difft, re.S)
        kcnt = len(re.findall(r'\{"[^"]+",\s*"[^"]+"\}', km.group(1))) if km else -1
        self.check(kcnt == 48 and count_kind("known_diff_filter") == 48,
                   "k_known 已知差分 48 条与债务清单一致（实际 %d）" % kcnt)
        # 8) gcc README 7 行 / 6 个未复核
        gcc = read("src/tests/gcc/fail_lib_repros/README.md")
        rows = re.findall(r"^\| `([^`]+\.cpp)` \|", gcc, re.M)
        self.check(len(rows) == 7 and count_kind("stale_evidence_doc") == 7,
                   "gcc fail_lib_repros README 7 行与债务清单一致")
        unverified = [r for r in rows if r != "allocate_shared_private_dtor.cpp"]
        self.check(len(unverified) == 6, "gcc README 6 个未复核根因")
        # 9) msvc 兼容层 3 个
        shims = ["pthread.h", "unistd.h", "sys/time.h"]
        for f in shims:
            self.check(os.path.isfile(os.path.join(repo, "src/tests/msvc", f)),
                       "MSVC 兼容层文件存在：%s" % f)
        self.check(count_kind("compat_shim") == 3, "MSVC 兼容层 3 个文件与债务清单一致")
        # 10) layer_rules forwarders 3 条
        lr = load("config/layer_rules.json").get("forwarders") or {}
        self.check(len(lr) == 3 and count_kind("design_boundary_forwarder") == 3,
                   "layer_rules forwarders 3 条与债务清单一致")
        # 11) 空白名单机制 2 个
        aal = load("config/api_allowlist.json").get("entries")
        self.check(aal is not None and len(aal) == 0, "api_allowlist entries=0（空机制待删除）")
        pg = read("src/tools/platform_guard.py")
        self.check("BASELINE_EXCEPTIONS = ()" in pg, "platform_guard BASELINE_EXCEPTIONS 为空")
        self.check("def _allow(" in pg and "def match_allow(" in pg and "def partition(" in pg,
                   "platform_guard 空白名单机制代码仍存在（待删除）")
        self.check(by_kind.get("dead_mechanism") == 2 and
                   count_kind("dead_mechanism") == 0,
                   "空机制 2 个与债务清单一致")
        # 汇总一致性
        self.check(dc.get("entries_total") == len(debt) == 23,
                   "债务清单 23 条")
        self.check(dc.get("by_kind") == by_kind, "债务清单按 kind 统计一致")
        totals = counts.get("totals") or {}
        self.check(totals.get("include_violations") == 80 and
                   totals.get("raw_entries") == 6 and
                   totals.get("debt_entries") == len(debt) and
                   totals.get("total_must_fix_entries") == 80 + 6 + len(debt),
                   "必修条目总数 109 = 80 include + 6 raw + 23 债务")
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
        print("[config_check] PASS：%d 项检查；18 模块 / 132 头；"
              "跨模块 detail=19、platform detail=29、无主 detail=32"
              "（platform/基础=61）、own detail=117、raw 穿透=6 条/98 处；"
              "存量机制债务=23 条（必修，见 debt_inventory）"
              % self.checks)
        return 0


def main(argv):
    ap = argparse.ArgumentParser(description="防底层穿透配置校验（基线，不实现门禁）")
    ap.add_argument("--repo", default=DEFAULT_REPO,
                    help="仓库根（默认从脚本位置上溯三级）")
    ap.add_argument("--print-audit", action="store_true",
                    help="额外打印静态审计计数/违规清单")
    args = ap.parse_args(argv)
    repo = os.path.abspath(args.repo)
    if not os.path.isdir(os.path.join(repo, "src", "include", "cxx14")):
        print("[config_check] ERROR：repo 下找不到 src/include/cxx14：%s" % repo,
              file=sys.stderr)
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
        print("\n[raw_penetration] %d 条 / %d 处" %
              (len(inv["raw_penetration"]),
               sum(c.count_raw(r) for r in inv["raw_penetration"])))
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
