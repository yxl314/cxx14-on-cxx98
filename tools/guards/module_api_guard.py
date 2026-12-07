#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""零容忍模块 API / 符号级门禁（module_api_guard.py）。

module_guard 查的是 include 层；本门禁查**公共头公开面里的符号泄漏**：
  * 18 模块聚合头 / 公开细头直接引用其他模块的 detail；
  * 公共头引用 detail::platform 或 platform::<backend> 等平台内部类型；
  * 公共头引用无主 detail（detail 根下未归属的基础设施）；
  * `using namespace ...` / `using ...::detail` 把内部名字引入公开命名空间；
  * 公开函数/类签名中出现 foreign detail 类型。

实现口径（零容忍）：
  * **不读取任何 allowlist / baseline / 盘点清单**；没有 --allow/--skip/--waiver 参数，
    未知参数直接由 argparse 拒绝（exit 2）；
  * 有 clang-query 时做 AST 级补充检查（using 指令 + 公开函数签名类型拼写）；
    AST 不可用/解析失败时退化为**去注释/去字符串的 token 扫描**，绝不静默放行；
  * 归属按**定义所在文件**判定：本模块 detail（含根 detail 下本模块定义的符号、
    `<module>::detail`）在实现内部使用不算违规；`detail/platform/support/**` 提供的
    根名（定宽整型、minimal、callable 等）是平台支持层内部设施，不误报为无主 detail；
  * 只有其他模块 detail、平台 backend、真正无主 detail 才违规；using 只有把
    foreign/无主 detail 引入公开命名空间才算泄漏，本模块内部 using 与
    platform/support 别名不计；`using namespace` 只在 foreign/platform 时报；
  * `--gate` 有任一违规 exit 1；当前 main 必须真实 FAIL（存量违规待修复，门禁不得
    给放行分支）。

用法：
    python3 tools/guards/module_api_guard.py --repo . --gate
    python3 tools/guards/module_api_guard.py --repo . --selftest

退出码：0 = 0 违规 / selftest 通过；1 = 有违规 / selftest 失败；2 = 用法/环境错误。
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
    "type_traits", "move", "variadic", "atomic", "smart_ptr", "container",
    "error", "tuple", "utility", "memory", "algorithm", "chrono", "iterator",
    "bitset", "typeindex", "concurrency", "functional",
)
MODULE_SET = frozenset(MODULES)
ALL_MODULE_SET = MODULE_SET | frozenset(("cxx14",))
UMBRELLA = "cxx14.hpp"
VERSION_HEADER = "version.hpp"
HEADER_SUFFIXES = (".hpp", ".h")
PLATFORM_NS = "platform"

RULES = (
    "foreign_module_detail_ref",       # 公共头引用其他模块 detail
    "platform_detail_ref",             # 公共头引用 detail::platform / platform::<backend>
    "unowned_detail_ref",              # 公共头引用 detail 根下无主 detail
    "using_namespace_leak",            # 公共头 using namespace ...
    "using_detail_leak",               # 公共头 using ...::detail / using detail::...
    "public_signature_foreign_detail", # 公开函数/类签名中出现 foreign/platform detail
)

# 去注释/去字符串后的 token 模式。只用于“公共头公开面”扫描。
DETAIL_RE = re.compile(r'(?<![A-Za-z0-9_])(?:::)?(?:cxx14::)?detail::([A-Za-z_]\w*)')
MODULE_DETAIL_RE = re.compile(r'\b([A-Za-z_]\w*)::detail\b')
PLATFORM_RE = re.compile(r'(?<![A-Za-z0-9_])platform::([A-Za-z_]\w*)')
USING_NS_RE = re.compile(r'\busing\s+namespace\s+([^;]+);')
USING_RE = re.compile(r'\busing\s+(?!namespace)([^;]+);')
NAMESPACE_RE = re.compile(
    r'\bnamespace\s+([A-Za-z_]\w*(?:::[A-Za-z_]\w*)*)\s*\{')
SIGNATURE_START_RE = re.compile(
    r'^(if|for|while|switch|return|catch|sizeof|case|else|do)\b')


class GuardError(Exception):
    pass


# ---------------------------------------------------------------------------
# 文本预处理：删除注释/字符串字面量，保留换行
# ---------------------------------------------------------------------------
def strip_cpp(text):
    out = []
    i = 0
    n = len(text)
    state = "code"  # code / line / block / str / chr
    while i < n:
        ch = text[i]
        if state == "code":
            if text.startswith("//", i):
                state = "line"
                out.extend("  ")
                i += 2
                continue
            if text.startswith("/*", i):
                state = "block"
                out.extend("  ")
                i += 2
                continue
            if ch == '"':
                state = "str"
                out.append(" ")
                i += 1
                continue
            if ch == "'":
                state = "chr"
                out.append(" ")
                i += 1
                continue
            out.append(ch)
            i += 1
        elif state == "line":
            if ch == "\n":
                state = "code"
                out.append("\n")
            else:
                out.append(" ")
            i += 1
        elif state == "block":
            if text.startswith("*/", i):
                state = "code"
                out.extend("  ")
                i += 2
            else:
                out.append("\n" if ch == "\n" else " ")
                i += 1
        else:  # str / chr
            if ch == "\\":
                out.extend("  ")
                i += 2
                continue
            if (state == "str" and ch == '"') or (state == "chr" and ch == "'"):
                state = "code"
                out.append(" ")
                i += 1
                continue
            out.append("\n" if ch == "\n" else " ")
            i += 1
    return "".join(out)


def namespace_ranges(stripped):
    """返回 [(start_line, end_line, namespace_name)]；用于判断是否在 detail 命名空间内。"""
    ranges = []
    for m in NAMESPACE_RE.finditer(stripped):
        start = m.end() - 1  # '{'
        depth = 0
        end = None
        for i in range(start, len(stripped)):
            if stripped[i] == "{":
                depth += 1
            elif stripped[i] == "}":
                depth -= 1
                if depth == 0:
                    end = i
                    break
        if end is None:
            continue
        start_line = stripped.count("\n", 0, m.start()) + 1
        end_line = stripped.count("\n", 0, end) + 1
        ranges.append((start_line, end_line, m.group(1)))
    return ranges


def line_in_detail(ranges, lineno):
    for start, end, ns in ranges:
        if start <= lineno <= end:
            if "detail" in ns.split("::"):
                return True
    return False


def line_in_public_decl_scope(stripped):
    # 目前只需要区分 detail 命名空间；公开命名空间/类内均按公开面处理。
    return True


def file_owner_kind(rel):
    """按路径给出文件的 owner 类：模块名 / platform / unowned / cxx14。"""
    if rel.startswith("detail/platform/support/"):
        return "platform"       # 平台 support 层：内部支持设施
    if rel.startswith("detail/platform/"):
        return "platform"
    parts = rel.split("/")
    if parts[0] == "detail":
        if len(parts) >= 3 and parts[1] in MODULE_SET:
            return parts[1]
        return "unowned"
    if parts[0] in MODULE_SET:
        return parts[0]
    if rel in (UMBRELLA, VERSION_HEADER):
        return "cxx14"
    return "unowned"


def _matching_brace(text, open_pos):
    depth = 0
    for i in range(open_pos, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
    return None


def namespace_intervals(stripped):
    """返回 [(char_start, char_end, full_ns_chain)]，用于定义归属分析。"""
    intervals = []
    for m in NAMESPACE_RE.finditer(stripped):
        start = m.end() - 1
        if start < 0 or start >= len(stripped) or stripped[start] != "{":
            continue
        end = _matching_brace(stripped, start)
        if end is None:
            continue
        parent = chain_at(intervals, m.start() - 1)
        intervals.append((m.start(), end, parent + [m.group(1)]))
    return intervals


def chain_at(intervals, pos):
    best = None
    for start, end, chain in intervals:
        if start <= pos <= end and (best is None or start > best[0]):
            best = (start, chain)
    return list(best[1]) if best else []


def brace_intervals(stripped):
    """返回 [(start_line, end_line, kind)]；kind ∈ namespace/class/function/init/other。"""
    chars = list(stripped)
    offset = 0
    for line in stripped.splitlines(True):
        if line.lstrip().startswith("#"):
            for j in range(offset, offset + len(line)):
                if chars[j] != "\n":
                    chars[j] = " "
        offset += len(line)
    code = "".join(chars)
    out = []
    stack = []
    last_delim = 0
    for i, ch in enumerate(code):
        if ch == "{":
            seg = code[last_delim:i]
            kind = "other"
            if re.search(r'\bnamespace\b', seg):
                kind = "namespace"
            elif re.search(r'\b(?:class|struct|union|enum)\b', seg):
                kind = "class"
            elif ")" in seg:
                kind = "function"
            elif "=" in seg:
                kind = "init"
            stack.append((i, kind))
            last_delim = i
        elif ch == "}":
            if stack:
                start, kind = stack.pop()
                start_line = code.count("\n", 0, start) + 1
                end_line = code.count("\n", 0, i) + 1
                out.append((start_line, end_line, kind))
            last_delim = i
        elif ch == ";":
            last_delim = i
    return out


DEF_NAME_RES = (
    re.compile(r'\b(?:struct|class|union|enum)\s+([A-Za-z_]\w*)'),
    re.compile(r'\btypedef\b[^;{}]*?\b([A-Za-z_]\w*)\s*;'),
    re.compile(r'\busing\s+([A-Za-z_]\w*)\s*='),
    re.compile(r'\busing\s+[^;{}]*?::\s*([A-Za-z_]\w*)\s*;'),
)


# ---------------------------------------------------------------------------
# 门禁
# ---------------------------------------------------------------------------
class ModuleApiGuard(object):
    def __init__(self, repo):
        self.repo = os.path.abspath(repo)
        # 标准模块化布局：include/cxx14 在仓库根（无 src/ 前缀）；旧布局回退。
        if os.path.isdir(os.path.join(self.repo, "include", "cxx14")):
            self.inc = os.path.join(self.repo, "include", "cxx14")
        else:
            self.inc = os.path.join(self.repo, "src", "include", "cxx14")
        if not os.path.isdir(self.inc):
            raise GuardError("找不到 include 根目录：%s" % self.inc)
        self.headers = []   # [(rel, owner, stripped_text, original_lines)]
        self.header_map = {}
        self.violations = []
        self.own_detail_refs = 0
        self.support_refs = 0
        self.platform_internal_refs = 0
        self.using_detail_refs = 0
        self.using_namespace_refs = 0
        self.symbol_owners = {}
        self.module_has_detail = set()
        self._body_lines = {}
        self._detail_lines = {}
        self.ast_mode = "unavailable"
        self.ast_notes = []

    # -- 公共头枚举 --------------------------------------------------------
    def public_headers(self):
        out = []
        for entry in sorted(os.listdir(self.inc)):
            path = os.path.join(self.inc, entry)
            if os.path.isfile(path) and entry in (UMBRELLA, VERSION_HEADER):
                out.append((entry, "cxx14"))
                continue
            if not os.path.isdir(path) or entry not in MODULE_SET:
                continue
            for fn in sorted(os.listdir(path)):
                if not fn.endswith(HEADER_SUFFIXES):
                    continue
                full = os.path.join(path, fn)
                if not os.path.isfile(full):
                    continue
                # 模块私有 detail/ 子目录不属于 public fine header。
                rel = "%s/%s" % (entry, fn)
                out.append((rel, entry))
        out.sort()
        return out

    def load_headers(self):
        for rel, owner in self.public_headers():
            path = os.path.join(self.inc, rel)
            with open(path, "r", encoding="utf-8", errors="replace") as fp:
                raw = fp.read()
            stripped = strip_cpp(raw)
            self.headers.append((rel, owner, stripped, raw.splitlines()))
            self.header_map[rel] = (owner, stripped, raw.splitlines())
        self.headers.sort(key=lambda item: item[0])
        self.build_symbol_owners()

    # -- 违规登记 ----------------------------------------------------------
    def add(self, rule, owner, rel, line, symbol):
        if rule not in RULES:
            raise GuardError("未知规则：%s" % rule)
        key = (rule, rel, int(line), symbol)
        for v in self.violations:
            if (v["rule"], v["file"], v["line"], v["symbol"]) == (
                    rule, "include/cxx14/" + rel, int(line), symbol):
                return
        self.violations.append({
            "rule": rule,
            "owner": owner,
            "file": "include/cxx14/" + rel,
            "line": int(line),
            "symbol": symbol,
        })

    # -- 符号 owner 解析 --------------------------------------------------
    def build_symbol_owners(self):
        """扫描全部头，建立“detail 符号名 -> owner 集合”。

        规则：收集定义在 `cxx14::detail`（含子命名空间）下的 namespace/struct/
        class/enum 枚举项/typedef/using/函数名；owner 由定义文件路径决定：
          * <module>/** 或 detail/<module>/** -> 模块
          * detail/platform/**（含 support/compiler） -> platform
          * detail/*.hpp -> unowned
        模块自己定义的 detail 符号在其公共头内使用属 B 类实现内部使用；
        platform/support 定义根名属 C 类（平台迁移后的支持设施，不是无主 detail）。
        """
        for root, dirs, files in os.walk(self.inc):
            dirs.sort()
            for fn in sorted(files):
                if not fn.endswith(HEADER_SUFFIXES):
                    continue
                path = os.path.join(root, fn)
                rel = os.path.relpath(path, self.inc).replace(os.sep, "/")
                owner = file_owner_kind(rel)
                try:
                    with open(path, "r", encoding="utf-8",
                              errors="replace") as fp:
                        text = strip_cpp(fp.read())
                except OSError:
                    continue
                nss = namespace_intervals(text)
                for _st, _en, chain in nss:
                    if (len(chain) >= 3 and chain[0] == "cxx14" and
                            chain[1] in MODULE_SET and chain[2] == "detail"):
                        self.module_has_detail.add(chain[1])
                # namespace 名字本身（如 detail::minimal / atomic_builtin_shim）
                for m in NAMESPACE_RE.finditer(text):
                    parent = chain_at(nss, m.start() - 1)
                    if parent[:2] == ["cxx14", "detail"]:
                        self.symbol_owners.setdefault(
                            m.group(1), set()).add(owner)
                for rx in DEF_NAME_RES:
                    for m in rx.finditer(text):
                        chain = chain_at(nss, m.start())
                        if chain[:2] == ["cxx14", "detail"]:
                            self.symbol_owners.setdefault(
                                m.group(1), set()).add(owner)
                # enum 枚举项也是 detail 根符号（如 atomic_backend_lock）。
                for m in re.finditer(
                        r'\benum\s+(?:class\s+)?([A-Za-z_]\w*)'
                        r'\s*(?::[^{]+)?\{([^}]*)\}', text, re.S):
                    chain = chain_at(nss, m.start())
                    if chain[:2] != ["cxx14", "detail"]:
                        continue
                    self.symbol_owners.setdefault(
                        m.group(1), set()).add(owner)
                    for em in re.finditer(r'\b([A-Za-z_]\w*)\s*(?:=|,|$)',
                                          m.group(2)):
                        self.symbol_owners.setdefault(
                            em.group(1), set()).add(owner)
                # 根 detail 下的函数定义（如 tuple_swap_one/atomic_ref_*）：
                # 只取不在函数体内的行首定义，避免把调用点算成定义。
                body_lines = set()
                for st, en, kind in brace_intervals(text):
                    if kind == "function":
                        body_lines.update(range(st, en + 1))
                func_re = re.compile(
                    r'^(?:[ \t]*)(?:template\s*<[^>{}]*>\s*)?(?:inline\s+)?'
                    r'(?:[A-Za-z_][\w:<>,\s*&]*?\s+)?([A-Za-z_]\w*)'
                    r'\s*\(', re.M)
                for m in func_re.finditer(text):
                    line = text.count("\n", 0, m.start()) + 1
                    if line in body_lines:
                        continue
                    if chain_at(nss, m.start(1)) != ["cxx14", "detail"]:
                        continue
                    tail = text[m.end():m.end() + 600]
                    if "{" not in tail and ";" not in tail:
                        continue
                    self.symbol_owners.setdefault(
                        m.group(1), set()).add(owner)

    def classify_root_detail(self, name, owner):
        owners = self.symbol_owners.get(name)
        if not owners:
            return "unowned"
        if owner in owners:
            return "own"
        if "platform" in owners:
            return "platform_support"
        if "unowned" in owners:
            return "unowned"
        return "foreign"

    def classify_detail_name(self, name, owner, ctx_chain=None,
                             qualified_root=False):
        if not qualified_root and ctx_chain:
            cur = None
            if (len(ctx_chain) >= 2 and ctx_chain[0] == "cxx14" and
                    ctx_chain[1] in MODULE_SET):
                cur = ctx_chain[1]
            if cur in self.module_has_detail:
                # 在 namespace cxx14::<module> 内，未限定 detail:: 指向
                # <module>::detail（本模块实现内部），不是根 detail；
                # 即使首名恰好等于模块名（functional::detail::container）
                # 也仍是本模块私有实现。
                return "own"
        if name == PLATFORM_NS:
            return "platform"
        if name in MODULE_SET:
            return "own" if name == owner else "foreign"
        return self.classify_root_detail(name, owner)

    def classify_using_target(self, target, owner, ctx_chain=None):
        """返回 (kind, symbol)；kind ∈ own/platform_support/platform/foreign/unowned/none。"""
        t = target.strip()
        while t.startswith(":"):
            t = t[1:]
        if t.startswith("cxx14::"):
            t = t[len("cxx14::"):]
        if not t.startswith("detail::"):
            m = re.match(r'([A-Za-z_]\w*)::detail(?:::|$)', t)
            if not m:
                return "none", target
            first = m.group(1)
            if first in MODULE_SET:
                return ("own" if first == owner else "foreign"), target
            if first == PLATFORM_NS:
                return "platform", target
            return "unowned", target
        rest = t[len("detail::"):]
        if not rest:
            return "unowned", target
        first = rest.split("::")[0]
        if first == PLATFORM_NS:
            return "platform", target
        if first in MODULE_SET:
            sm = re.search(r'::\s*([A-Za-z_]\w*)', rest[len(first):])
            if sm:
                owners = self.symbol_owners.get(sm.group(1))
                if owners and owner in owners:
                    return "own", target
            return ("own" if first == owner else "foreign"), target
        if ctx_chain:
            cur = None
            if (len(ctx_chain) >= 2 and ctx_chain[0] == "cxx14" and
                    ctx_chain[1] in MODULE_SET):
                cur = ctx_chain[1]
            if cur in self.module_has_detail:
                return "own", target
        kind = self.classify_root_detail(first, owner)
        return kind, target

    @staticmethod
    def base_rule(kind):
        if kind == "unowned":
            return "unowned_detail_ref"
        return "foreign_module_detail_ref"

    @staticmethod
    def is_signature_line(line):
        s = line.strip()
        if not s or s.startswith("#"):
            return False
        if s.startswith("using") or s.startswith("typedef"):
            return True
        if SIGNATURE_START_RE.match(s):
            return False
        if "(" in s:
            # 函数声明起始行可能只有 '('（参数跨行）；控制语句在函数体内，
            # 调用方已用 body 标志排除。
            return True
        if re.search(r'\b(class|struct|enum)\b', s) and (";" in s or "{" in s or ":" in s):
            return True
        return False

    @staticmethod
    def symbol_for_detail(name):
        if name == PLATFORM_NS:
            return "detail::platform"
        return "detail::" + name

    def add_detail_ref(self, rel, owner, lineno, kind, symbol, in_detail,
                       signature, in_body=False, preproc=False,
                       in_class=False):
        if kind == "own":
            self.own_detail_refs += 1
            return
        if kind == "platform_support":
            self.support_refs += 1
            return
        public = (signature and not in_detail and not in_body and not preproc)
        if kind == "platform":
            if public and not in_class:
                self.add("platform_detail_ref", owner, rel, lineno, symbol)
            else:
                # 类内私有成员/实现 typedef、函数体内部：平台层实现细节，
                # 由 layer/platform 守卫处理；API 门禁不把它当公开面。
                self.platform_internal_refs += 1
            return
        if public:
            self.add("public_signature_foreign_detail", owner, rel, lineno,
                     symbol)
        else:
            self.add(self.base_rule(kind), owner, rel, lineno, symbol)

    # -- token 扫描（去注释/去字符串；AST 不可用或作为补充都执行） ----------
    def scan_tokens(self):
        for rel, owner, stripped, raw_lines in self.headers:
            ranges = namespace_ranges(stripped)
            nss = namespace_intervals(stripped)
            body_lines = set()
            class_lines = set()
            for start, end, kind in brace_intervals(stripped):
                if kind == "function":
                    # 声明行（含 `{` 的多行签名末尾）仍可能含参数类型，
                    # 不整体算实现体；从 `{` 后一行开始计入函数体。
                    body_lines.update(range(start + 1, end + 1))
                    # 函数体花括号单独出现在行首（如 `{ return ...; }`）
                    # 时，整行都是实现体。
                    if start - 1 < len(raw_lines) and \
                            raw_lines[start - 1].strip().startswith("{"):
                        body_lines.add(start)
                elif kind == "class":
                    class_lines.update(range(start + 1, end + 1))
            detail_lines = set()
            pending_paren = 0
            decl_angle = 0
            line_offsets = []
            off = 0
            for _line in stripped.splitlines():
                line_offsets.append(off)
                off += len(_line) + 1
            for lineno, line in enumerate(stripped.splitlines(), 1):
                ctx_chain = chain_at(nss, line_offsets[lineno - 1])
                in_class = lineno in class_lines
                own_context = line_in_detail(ranges, lineno)
                if own_context:
                    detail_lines.add(lineno)
                in_body = lineno in body_lines
                preproc = line.lstrip().startswith("#")
                continuation = pending_paren > 0
                angle_cont = decl_angle > 0
                pending_paren += line.count("(") - line.count(")")
                if pending_paren < 0:
                    pending_paren = 0
                if preproc:
                    # 宏定义属于实现内部；只把 foreign/unowned 根名留作
                    # 可解释的宏层违规，platform support/own 不计。
                    for kind, sym in self.detail_refs_in_text(
                            line, owner, ctx_chain):
                        if kind in ("foreign", "unowned"):
                            self.add(self.base_rule(kind), owner, rel, lineno,
                                     sym)
                    continue
                m = USING_NS_RE.search(line)
                if m:
                    target = m.group(1).strip()
                    kind, _sym = self.classify_using_target(
                        target, owner, ctx_chain)
                    self.using_namespace_refs += 1
                    if own_context or in_body:
                        continue
                    if kind in ("own", "platform_support"):
                        continue
                    self.add("using_namespace_leak", owner, rel, lineno,
                             "using namespace " + target)
                    continue
                m = USING_RE.search(line)
                if m:
                    target = m.group(1).strip()
                    if self.target_has_detail(target):
                        kind, _sym = self.classify_using_target(
                            target, owner, ctx_chain)
                        self.using_detail_refs += 1
                        if own_context or in_body:
                            continue
                        if kind in ("own", "platform_support"):
                            continue
                        self.add("using_detail_leak", owner, rel, lineno,
                                 "using " + target)
                    continue
                # 类继承列表行（`: public detail::...`）也是公开声明面。
                base_cont = (line.lstrip().startswith(":") and
                             not in_class and not in_body and
                             not own_context)
                signature = (continuation or angle_cont or base_cont or
                             self.is_signature_line(line)) and not in_body
                seen = set()
                for kind, sym in self.detail_refs_in_text(
                        line, owner, ctx_chain):
                    if sym in seen:
                        continue
                    seen.add(sym)
                    self.add_detail_ref(rel, owner, lineno, kind, sym,
                                        own_context, signature,
                                        in_body=in_body, preproc=preproc,
                                        in_class=in_class)
                # 裸 platform::<backend>（不是 detail::platform:: 的子串）
                for m in PLATFORM_RE.finditer(line):
                    if m.start() >= 8 and line[m.start() - 8:m.start()] == "detail::":
                        continue
                    backend = m.group(1)
                    sym = "platform::" + backend
                    if sym in seen:
                        continue
                    seen.add(sym)
                    self.add_detail_ref(rel, owner, lineno, "platform", sym,
                                        own_context, signature,
                                        in_body=in_body, preproc=preproc,
                                        in_class=in_class)
                if not in_body and not own_context and not preproc:
                    stripped_line = line.strip()
                    starts_angle = bool(re.match(
                        r'(?:template\s*<|(?:struct|class)\b[^;{]*<)',
                        stripped_line))
                    if angle_cont or starts_angle:
                        decl_angle += line.count("<") - line.count(">")
                        if "{" in line or ";" in line:
                            decl_angle = 0
                        if decl_angle < 0:
                            decl_angle = 0
            self._body_lines[rel] = body_lines
            self._detail_lines[rel] = detail_lines

    @staticmethod
    def target_has_detail(target):
        return bool(DETAIL_RE.search(target) or
                    re.search(r'\b(?:%s)::detail\b' % "|".join(MODULES), target))

    def detail_refs_in_text(self, text, owner, ctx_chain=None):
        """返回 [(kind, symbol)]；kind ∈ own/foreign/platform/platform_support/unowned。"""
        found = []
        for m in DETAIL_RE.finditer(text):
            name = m.group(1)
            matched = m.group(0)
            qualified_root = matched.lstrip(":").startswith("cxx14::")
            prefix = text[:m.start()].rstrip()
            if prefix.endswith("::") and not qualified_root:
                # <module>::detail::... 已由 MODULE_DETAIL_RE 处理。
                continue
            kind = self.classify_detail_name(name, owner, ctx_chain,
                                             qualified_root)
            # detail::<module>::<symbol>：若该 symbol 实际就在本模块头里
            # 定义（如 functional 扩写 detail::container::__is_transparent），
            # 则是本模块实现内部扩展，不是跨模块引用。
            if name in MODULE_SET:
                sm = re.match(r'\s*::\s*([A-Za-z_]\w*)',
                              text[m.end():])
                if sm:
                    owners = self.symbol_owners.get(sm.group(1))
                    if owners and owner in owners:
                        kind = "own"
            found.append((kind, self.symbol_for_detail(name)))
        for m in MODULE_DETAIL_RE.finditer(text):
            name = m.group(1)
            if name in ("cxx14",):
                # `cxx14::detail::...` 已由 DETAIL_RE 处理，避免重复。
                continue
            if name in MODULE_SET:
                kind = "own" if name == owner else "foreign"
                found.append((kind, name + "::detail"))
        return found

    # -- clang-query AST 补充检查 -----------------------------------------
    @staticmethod
    def find_clang_query():
        for name in ("clang-query", "clang-query-22", "clang-query-21",
                     "clang-query-20", "clang-query-19", "clang-query-18"):
            path = shutil.which(name)
            if path:
                return path
        return None

    def run_clang_query(self, commands, timeout=240):
        cq = self.find_clang_query()
        if not cq:
            return None, "clang-query 不可用"
        tmpdir = tempfile.mkdtemp(prefix="module-api-ast-")
        tu = os.path.join(tmpdir, "tu.cpp")
        try:
            with open(tu, "w", encoding="utf-8") as fp:
                fp.write("#include <cxx14/cxx14.hpp>\n")
            cmd = [cq,
                   "-extra-arg=-std=c++98",
                   "-extra-arg=-I" + self.inc]
            for c in commands:
                cmd.extend(["-c", c])
            cmd.append(tu)
            proc = subprocess.run(cmd, stdout=subprocess.PIPE,
                                  stderr=subprocess.PIPE, timeout=timeout)
            out = proc.stdout.decode("utf-8", "replace")
            err = proc.stderr.decode("utf-8", "replace")
            if proc.returncode != 0:
                return None, "clang-query rc=%d" % proc.returncode
            self.ast_notes.append("clang-query rc=0")
            return out, None
        except subprocess.TimeoutExpired:
            return None, "clang-query 超时"
        except OSError as exc:
            return None, "clang-query 无法执行：%s" % exc
        finally:
            shutil.rmtree(tmpdir, ignore_errors=True)

    def rel_of_ast_path(self, path):
        path = os.path.abspath(path)
        inc = os.path.abspath(self.inc)
        if path == inc or not path.startswith(inc + os.sep):
            return None
        rel = os.path.relpath(path, inc).replace(os.sep, "/")
        return rel if rel in self.header_map else None

    def scan_ast_using(self):
        cmds = ["set output diag",
                "match usingDirectiveDecl()",
                "match usingDecl()"]
        out, err = self.run_clang_query(cmds)
        if out is None:
            return False
        # clang-query 的 diag 输出：/path/file:line:col: note: "root" binds here
        loc_re = re.compile(r'^(.+?):(\d+):(\d+): note: "root" binds here\s*$')
        for line in out.splitlines():
            m = loc_re.match(line.strip())
            if not m:
                continue
            rel = self.rel_of_ast_path(m.group(1))
            if not rel:
                continue
            owner, _stripped, raw_lines = self.header_map[rel]
            lineno = int(m.group(2))
            if lineno < 1 or lineno > len(raw_lines):
                continue
            # 实现体/本模块 detail 命名空间内的 using 属内部实现，不报公开泄漏。
            if lineno in self._body_lines.get(rel, set()):
                continue
            if lineno in self._detail_lines.get(rel, set()):
                continue
            src = raw_lines[lineno - 1]
            if USING_NS_RE.search(src):
                target = USING_NS_RE.search(src).group(1).strip()
                kind, _sym = self.classify_using_target(target, owner)
                if kind in ("own", "platform_support"):
                    continue
                self.add("using_namespace_leak", owner, rel, lineno,
                         "using namespace " + target)
            elif USING_RE.search(src):
                target = USING_RE.search(src).group(1).strip()
                if not self.target_has_detail(target):
                    continue
                kind, _sym = self.classify_using_target(target, owner)
                if kind in ("own", "platform_support"):
                    continue
                self.add("using_detail_leak", owner, rel, lineno,
                         "using " + target)
        return True

    def scan_ast_signatures(self):
        cmds = ["set output detailed-ast",
                'match functionDecl(hasAncestor(namespaceDecl(hasName("cxx14"))), '
                'unless(hasAncestor(namespaceDecl(hasName("detail")))))']
        out, err = self.run_clang_query(cmds, timeout=300)
        if out is None:
            return False
        decl_re = re.compile(
            r'^\s*(?:FunctionDecl|CXXMethodDecl|CXXConstructorDecl|'
            r'CXXConversionDecl|CXXDestructorDecl)\b')
        loc_re = re.compile(r'<([^<>]+):(\d+):(\d+)')
        for line in out.splitlines():
            if not decl_re.match(line):
                continue
            m = loc_re.search(line)
            if not m:
                continue
            rel = self.rel_of_ast_path(m.group(1))
            if not rel:
                continue
            owner, _stripped, _raw = self.header_map[rel]
            seen = set()
            for kind, sym in self.detail_refs_in_text(line, owner):
                if sym in seen:
                    continue
                seen.add(sym)
                if kind in ("own", "platform_support"):
                    continue
                if kind == "platform":
                    self.add("platform_detail_ref", owner, rel,
                             int(m.group(2)), sym)
                else:
                    self.add("public_signature_foreign_detail", owner, rel,
                             int(m.group(2)), sym)
            for pm in PLATFORM_RE.finditer(line):
                if pm.start() >= 8 and line[pm.start() - 8:pm.start()] == "detail::":
                    continue
                sym = "platform::" + pm.group(1)
                if sym in seen:
                    continue
                seen.add(sym)
                self.add("platform_detail_ref", owner, rel,
                         int(m.group(2)), sym)
        return True

    def scan_ast(self):
        if not self.find_clang_query():
            self.ast_mode = "token-fallback"
            self.ast_notes.append("clang-query 不可用，使用 token 扫描")
            return
        using_ok = self.scan_ast_using()
        sig_ok = self.scan_ast_signatures()
        if not using_ok and not sig_ok:
            self.ast_mode = "token-fallback"
            self.ast_notes.append("clang-query AST 检查失败，使用 token 扫描")
        else:
            self.ast_mode = "clang-query"
            self.ast_notes.append("AST using=%s signatures=%s" %
                                  (using_ok, sig_ok))

    # -- 执行 --------------------------------------------------------------
    def run(self):
        self.load_headers()
        if not self.headers:
            raise GuardError("没有找到公共模块头：%s" % self.inc)
        self.scan_tokens()
        self.scan_ast()
        self.violations.sort(key=lambda v: (v["file"], v["line"], v["rule"],
                                            v["symbol"]))
        return self.violations

    def counts(self):
        counts = dict((r, 0) for r in RULES)
        for v in self.violations:
            counts[v["rule"]] += 1
        counts["own_detail_refs"] = self.own_detail_refs
        counts["support_refs"] = self.support_refs
        counts["platform_internal_refs"] = self.platform_internal_refs
        counts["using_detail_refs"] = self.using_detail_refs
        counts["using_namespace_refs"] = self.using_namespace_refs
        counts["headers"] = len(self.headers)
        return counts


# ---------------------------------------------------------------------------
def print_report(guard):
    counts = guard.counts()
    print("MODULE-API-GUARD repo=%s headers=%d ast=%s" %
          (guard.repo, counts["headers"], guard.ast_mode))
    for note in guard.ast_notes:
        print("AST-NOTE: %s" % note)
    for v in guard.violations:
        print("VIOLATION rule=%s owner=%s file=%s:%d symbol=%s" %
              (v["rule"], v["owner"], v["file"], v["line"], v["symbol"]))
    print("SUMMARY violations=%d %s" %
          (len(guard.violations),
           " ".join("%s=%d" % (r, counts[r]) for r in RULES)))
    print("SUMMARY headers=%d own_detail_refs=%d support_refs=%d "
          "platform_internal_refs=%d using_detail_refs=%d "
          "using_namespace_refs=%d" %
          (counts["headers"], counts["own_detail_refs"],
           counts["support_refs"], counts["platform_internal_refs"],
           counts["using_detail_refs"], counts["using_namespace_refs"]))
    if guard.violations:
        print("GATE FAIL: %d violation(s)" % len(guard.violations))
        return 1
    print("GATE PASS: 0 violation(s)")
    return 0


# ---------------------------------------------------------------------------
# selftest：合成树正例 + 反例 + 无放行分支 + token fallback
# ---------------------------------------------------------------------------
def _write(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def _base_tree(root):
    inc = os.path.join(root, "src", "include", "cxx14")
    for mod in MODULES:
        _write(os.path.join(inc, mod, mod + ".hpp"),
               "#ifndef _%s_HPP\n#define _%s_HPP\n#endif\n" % (mod.upper(),
                                                              mod.upper()))
    mods = "".join("#include <cxx14/%s/%s.hpp>\n" % (m, m) for m in MODULES)
    _write(os.path.join(inc, "cxx14.hpp"),
           "#ifndef _CXX14_HPP\n#define _CXX14_HPP\n"
           "#include <cxx14/version.hpp>\n" + mods + "#endif\n")
    _write(os.path.join(inc, "version.hpp"),
           "#ifndef _CXX14_VERSION_HPP\n#define _CXX14_VERSION_HPP\n"
           "#define CXX14_VERSION 0\n#endif\n")
    # 合法正例：公共头只在实现内部使用本模块 detail，不引平台/他模块 detail。
    _write(os.path.join(inc, "atomic", "atomic.hpp"),
           "#ifndef _ATOMIC_HPP\n#define _ATOMIC_HPP\n"
           "#include <cxx14/detail/atomic/atomic_impl.hpp>\n"
           "namespace cxx14 { namespace detail { namespace atomic {\n"
           "struct helper {};\n"
           "} } }\n"
           "namespace cxx14 { namespace atomic {\n"
           "inline detail::atomic::helper make_helper() {\n"
           "  return detail::atomic::helper();\n"
           "}\n"
           "} }\n"
           "#endif\n")
    _write(os.path.join(inc, "detail", "atomic", "atomic_impl.hpp"),
           "#ifndef _ATOMIC_IMPL_HPP\n#define _ATOMIC_IMPL_HPP\n"
           "namespace cxx14 { namespace detail { namespace atomic {\n"
           "struct helper;\n"
           "} } }\n"
           "#endif\n")


def _append_public(inc, text):
    path = os.path.join(inc, "atomic", "atomic.hpp")
    raw = open(path, encoding="utf-8").read()
    idx = raw.rfind("#endif")
    _write(path, raw[:idx] + text + "\n" + raw[idx:])


def _append_module(inc, module, text):
    path = os.path.join(inc, module, module + ".hpp")
    raw = open(path, encoding="utf-8").read()
    idx = raw.rfind("#endif")
    _write(path, raw[:idx] + text + "\n" + raw[idx:])


def _set_foreign_container(inc):
    """把 foreign detail::container 定义放到 container 模块头，避免
    “定义写进 atomic 头 -> 被归属成 atomic 自己的 detail” 的假正例。"""
    _append_module(inc, "container",
                   "namespace cxx14 { namespace detail { namespace "
                   "container { struct pair {}; } } }\n")


def _run_guard(repo, extra_env=None):
    env = dict(os.environ)
    env.pop("PYTHONPATH", None)
    if extra_env:
        env.update(extra_env)
    return subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--repo", repo, "--gate"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)


def _check_case(name, mutate, expect_rule, token_fallback=False):
    tmp = tempfile.mkdtemp(prefix="module-api-guard-selftest-")
    try:
        _base_tree(tmp)
        mutate(os.path.join(tmp, "src", "include", "cxx14"))
        env = {"PATH": ""} if token_fallback else None
        res = _run_guard(tmp, env)
        out = res.stdout.decode("utf-8", "replace")
        err = res.stderr.decode("utf-8", "replace")
        if res.returncode != 1:
            print("SELFTEST FAIL [%s] 期望 exit=1，实际 %d\n%s%s" %
                  (name, res.returncode, out, err))
            return False
        if ("rule=%s " % expect_rule) not in out:
            print("SELFTEST FAIL [%s] 未报出规则 %s\n%s" %
                  (name, expect_rule, out))
            return False
        if token_fallback and "token-fallback" not in out:
            print("SELFTEST FAIL [%s] 未进入 token fallback\n%s" % (name, out))
            return False
        return True
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _check_positive(name, mutate=None):
    tmp = tempfile.mkdtemp(prefix="module-api-guard-positive-")
    try:
        _base_tree(tmp)
        if mutate:
            mutate(os.path.join(tmp, "src", "include", "cxx14"))
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        if res.returncode != 0 or "GATE PASS" not in out:
            print("SELFTEST FAIL [%s] 期望 exit=0\n%s" % (name, out))
            return False
        return True
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def selftest():
    checks = []

    # 1) 正例：本模块 detail 内部使用，0 违规。
    tmp = tempfile.mkdtemp(prefix="module-api-guard-positive-")
    try:
        _base_tree(tmp)
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        checks.append(("正例：本模块 detail 内部使用 PASS",
                       res.returncode == 0 and "GATE PASS" in out, out))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    # 1b) 正例：模块私有 namespace detail（`<module>::detail`）内部使用。
    def module_private_detail(inc):
        _append_module(
            inc, "atomic",
            "namespace cxx14 { namespace atomic {\n"
            "namespace detail { struct local_helper {}; }\n"
            "inline detail::local_helper make_local() {\n"
            "  return detail::local_helper();\n"
            "}\n"
            "} }\n")
    checks.append(("正例：模块私有 detail 内部使用 PASS",
                   _check_positive("module_private_detail",
                                   module_private_detail), None))

    # 1c) 正例：platform/support 提供的 detail 根名（C 类，不误报无主）。
    def support_detail(inc):
        _write(os.path.join(inc, "detail", "platform", "support",
                            "traits_minimal.hpp"),
               "#ifndef _SUPPORT_TRAITS_MINIMAL_HPP\n"
               "#define _SUPPORT_TRAITS_MINIMAL_HPP\n"
               "namespace cxx14 { namespace detail { namespace minimal {\n"
               "struct false_type {};\n"
               "} } }\n"
               "#endif\n")
        _append_public(inc,
                       "namespace cxx14 { using detail::minimal::false_type; }\n")
    checks.append(("正例：platform/support detail 内部使用 PASS",
                   _check_positive("support_detail", support_detail), None))

    # 2) 公开签名 foreign detail。
    def foreign_signature(inc):
        _set_foreign_container(inc)
        _append_public(inc,
                       "namespace cxx14 { namespace atomic {\n"
                       "inline detail::container::pair make_pair(\n"
                       "    detail::container::pair v) { return v; }\n"
                       "} }\n")
    checks.append(("反例：公开签名 foreign detail",
                   _check_case("foreign_signature", foreign_signature,
                               "public_signature_foreign_detail"), None))

    # 2b) 公开类继承列表 foreign detail（类基列表也是公开签名面）。
    def public_class_base(inc):
        _set_foreign_container(inc)
        _append_public(inc,
                       "namespace cxx14 { namespace atomic {\n"
                       "struct foreign_base\n"
                       "  : public detail::container::pair {};\n"
                       "} }\n")
    checks.append(("反例：公开类基列表 foreign detail",
                   _check_case("public_class_base", public_class_base,
                               "public_signature_foreign_detail"), None))

    # 3) using namespace 泄漏。
    def using_namespace(inc):
        _append_public(inc,
                       "namespace cxx14 { namespace detail { namespace "
                       "platform { struct backend_clock {}; } } }\n"
                       "namespace cxx14 { using namespace detail::platform; }\n")
    checks.append(("反例：using namespace 泄漏",
                   _check_case("using_namespace", using_namespace,
                               "using_namespace_leak"), None))

    # 4) using other::detail 泄漏。
    def using_detail(inc):
        _set_foreign_container(inc)
        _append_public(inc,
                       "namespace cxx14 { using detail::container::pair; }\n")
    checks.append(("反例：using foreign detail",
                   _check_case("using_detail", using_detail,
                               "using_detail_leak"), None))

    # 5) platform backend 类型。
    def platform_backend(inc):
        _append_public(inc,
                       "namespace cxx14 { namespace detail { namespace "
                       "platform { struct backend_clock; } } }\n"
                       "namespace cxx14 { namespace atomic {\n"
                       "inline detail::platform::backend_clock *clock_fn();\n"
                       "} }\n")
    checks.append(("反例：platform backend 类型",
                   _check_case("platform_backend", platform_backend,
                               "platform_detail_ref"), None))

    # 6) 无主 detail 引用。
    def unowned_detail(inc):
        _append_public(inc,
                       "namespace cxx14 { namespace atomic {\n"
                       "detail::minimal::false_type flag;\n"
                       "} }\n")
    checks.append(("反例：无主 detail 引用",
                   _check_case("unowned_detail", unowned_detail,
                               "unowned_detail_ref"), None))

    # 7) token fallback：隐藏 clang-query 后仍必须检出违规。
    checks.append(("token fallback 仍检出违规",
                   _check_case("token_fallback", foreign_signature,
                               "public_signature_foreign_detail",
                               token_fallback=True), None))

    # 8) 配置文件不能放行违规（门禁不读取任何 allowlist/盘点文件）。
    tmp = tempfile.mkdtemp(prefix="module-api-guard-nobypass-")
    try:
        _base_tree(tmp)
        _write(os.path.join(tmp, "config", "module_api_allowlist.json"),
               '{"entries": [{"file": "*", "rule": "*"}]}\n')
        _write(os.path.join(tmp, "config", "guard_override.json"),
               '{"debt_inventory": []}\n')
        foreign_signature(os.path.join(tmp, "src", "include", "cxx14"))
        res = _run_guard(tmp)
        out = res.stdout.decode("utf-8", "replace")
        checks.append(("配置文件无法放行违规", res.returncode == 1, out))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    # 9) 无 allow/baseline/skip 参数（未知参数 exit 2，不得被当作放行）。
    for bad in (["--allow", "x"], ["--baseline", "x"], ["--skip", "x"],
                ["--exempt", "x"]):
        res = subprocess.run(
            [sys.executable, os.path.abspath(__file__)] + bad,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        checks.append(("拒绝参数 %s" % bad[0], res.returncode == 2,
                       res.stderr.decode("utf-8", "replace")))

    failed = [c for c in checks if not c[1]]
    for name, ok, detail in checks:
        if not ok:
            print("SELFTEST FAIL: %s\n%s" % (name, detail or ""))
    if failed:
        print("SELFTEST FAIL: %d/%d 失败" % (len(failed), len(checks)))
        return 1
    print("SELFTEST PASS: %d/%d 用例通过（正例 + 反例 + 无放行分支 + "
          "token fallback）" % (len(checks), len(checks)))
    return 0


# ---------------------------------------------------------------------------
def main(argv):
    ap = argparse.ArgumentParser(
        description="零容忍模块 API/符号级门禁（无 allow/baseline/skip 参数）")
    ap.add_argument("--repo", default=os.path.normpath(os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..", "..")),
        help="仓库根目录（默认自动推导）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：有任一违规 exit 1（默认行为相同）")
    ap.add_argument("--selftest", action="store_true",
                    help="运行合成树正例/反例/token fallback selftest")
    args = ap.parse_args(argv)
    if args.selftest:
        return selftest()
    try:
        guard = ModuleApiGuard(args.repo)
        guard.run()
    except GuardError as exc:
        print("MODULE-API-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2
    except OSError as exc:
        print("MODULE-API-GUARD ERROR: %s" % exc, file=sys.stderr)
        return 2
    return print_report(guard)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
