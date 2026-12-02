#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""platform_guard.py —— 平台差异边界静态扫描门禁（方案 §门禁 platform_guard）。

背景
  平台层差异优化方案（见仓库根 平台层差异优化方案.md「门禁：platform_guard」）
  要求：`detail/platform/` 是**唯一**允许出现平台差异的地方；业务头只消费
  归一化宏 / platform_id / platform_traits / platform_backend，不再直接看原始
  平台事实。本工具用静态扫描把这条纪律变成 ctest 门禁（不依赖编译器）。

扫描范围
  src/include/cxx14/**/*.hpp（含 detail 内部头；测试/example 不在范围）。

规则（按目录分层，R1–R5 是五类 token，zone 决定哪几类被禁止）
  R1 raw_macro      原始 OS/编译器/架构/ABI 宏：_WIN32、__linux__、__APPLE__、
                    __GNUC__、__clang__、_MSC_VER、__i386__、__x86_64__、_M_X64、
                    __EXCEPTIONS、__has_builtin …（完整表见 RAW_PLATFORM_MACROS）
  R2 system_header  平台/编译器系统头：<pthread.h>、<windows.h>、<unistd.h>、
                    <sys/...>、<sched.h>、<intrin.h>、<process.h> …
  R3 attribute      裸属性：__attribute__、__declspec
  R4 inline_asm     内联汇编：__asm__ / __asm / asm
  R5 capability_if  预处理能力分支：条件行（#if/#ifdef/#ifndef/#elif）里出现
                    CXX14_PLATFORM_* 或 CXX14_HAS_* 宏（能力判断应走
                    platform_traits，条件 include 应走归一化宏/薄转发层）

分层（详见 detail/platform/README.md 与平台层差异优化方案.md）
  business（detail/platform/ 之外）    R1–R5 全部禁止
  detect.hpp                          只允许 R1（唯一原始探测边界；不含系统头）
  compiler/ os/ arch/ abi/ 后端轴      R1–R4 允许（对应系统头/属性/内建/asm）；
                                       R5 允许（后端内部按归一化宏收口）
  select/ 与 platform.hpp 等平台核心   R1–R5 全部禁止（只消费 ID/trait）
  例外：本工具不扫描 README/非 .hpp 文件；宏/头/属性出现在注释或字符串里不算。

白名单
  验收要求「当前基线在允许白名单下通过，且白名单有注释和清零计划」：P6a 阶段
  只登记**存量**业务头（见 BASELINE_EXCEPTIONS，每条 = 文件前缀 + 命中规则 +
  原因 + 清零批次 P6b-*），P6a 不修业务头、不清零；P6b 逐批清空整段白名单。
  新增违规**不得**加白名单，必须改到 platform 层；白名单只减不增。

用法
  python3 src/tools/platform_guard.py --repo src            # 报告（退出码 0）
  python3 src/tools/platform_guard.py --repo src --gate     # 门禁（有未登记违规退出 1）
  python3 src/tools/platform_guard.py --repo src --list-allow
  python3 src/tools/platform_guard.py --selftest --gate     # 合成违规自检
  python3 src/tools/platform_guard.py --repo src --json out.json
退出码：0 = 通过；1 = 有未登记违规（--gate）；2 = 用法/输入错误。
"""
from __future__ import print_function

import argparse
import json
import os
import re
import sys

# 复用 src/tools 现有 guard 框架：Result 的统一 PASS/FAIL 输出与 summary、
# strip_code 的去注释/字符串（与 probe_std_deps.py 同一实现，避免两套口径）。
_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from probe_std_deps import Result, strip_code  # noqa: E402

# ---------------------------------------------------------------------------
# 1. 规则 token（R1–R5）
# ---------------------------------------------------------------------------
RULES = ("raw_macro", "system_header", "attribute", "inline_asm",
         "capability_if")

RULE_LABEL = {
    "raw_macro": "R1 原始平台宏",
    "system_header": "R2 平台系统头",
    "attribute": "R3 裸属性",
    "inline_asm": "R4 内联汇编",
    "capability_if": "R5 CXX14_PLATFORM_*/CXX14_HAS_* 能力分支",
}

# 原始 OS/编译器/架构/ABI 事实宏：只允许出现在 detail/platform/detect.hpp
# （探针）与各后端轴；业务头必须改用 detect.hpp 归一化出来的 CXX14_* 宏/ID。
RAW_PLATFORM_MACROS = (
    # OS
    "_WIN32", "_WIN64", "__APPLE__", "__MACH__", "__linux__", "__unix__",
    "__FreeBSD__", "__CYGWIN__", "__MINGW32__", "__MINGW64__", "__MSYS__",
    "__ANDROID__", "_POSIX_TIMERS",
    # 编译器
    "__GNUC__", "__GNUC_MINOR__", "__GNUC_PATCHLEVEL__",
    "__clang__", "__clang_major__", "__clang_minor__",
    "_MSC_VER", "_MSVC_LANG", "__INTEL_COMPILER",
    # 架构
    "__i386__", "__x86_64__", "_M_IX86", "_M_X64",
    "__aarch64__", "_M_ARM64", "__arm__", "_M_ARM",
    "__LP64__", "_LP64", "__ILP32__",
    # 数据模型/ABI
    "__BYTE_ORDER__", "__ORDER_LITTLE_ENDIAN__", "__ORDER_BIG_ENDIAN__",
    "__SIZEOF_POINTER__", "__SIZEOF_LONG__",
    "__GXX_ABI_VERSION", "__EXCEPTIONS", "_CPPUNWIND", "_CPPRTTI",
    # 编译器特性查询（P4a 收进 platform/compiler/）
    "__has_builtin", "__has_include", "__has_feature", "__has_attribute",
    "__has_cpp_attribute", "__has_declspec_attribute",
)
RAW_PLATFORM_MACRO_RE = re.compile(
    r"\b(?:" + "|".join(re.escape(n) for n in RAW_PLATFORM_MACROS) + r")\b")

# 平台/编译器系统头：detail/platform/ 之外禁止；后端轴允许。
SYSTEM_HEADER_NAMES = frozenset("""
windows.h pthread.h sched.h unistd.h semaphore.h dlfcn.h fcntl.h dirent.h
process.h intrin.h immintrin.h x86intrin.h emmintrin.h arm_neon.h
winsock2.h ws2tcpip.h winbase.h synchapi.h
""".split())
SYSTEM_HEADER_PREFIXES = ("sys/", "linux/", "mach/", "IOKit/", "Carbon/",
                          "windows/")

ATTRIBUTE_RE = re.compile(r"\b(?:__attribute__|__declspec)\b")
INLINE_ASM_RE = re.compile(r"\b(?:__asm__|__asm|asm)\b")

# 业务头的预处理能力分支：CXX14_PLATFORM_*（含 HAS_*）与 CXX14_HAS_* 家族。
CAPABILITY_MACRO_RE = re.compile(
    r"\bCXX14_(?:PLATFORM_[A-Za-z0-9_]+|HAS_[A-Za-z0-9_]+)\b")
CONDITIONAL_LINE_RE = re.compile(
    r"^[ \t]*#[ \t]*(?:if|ifdef|ifndef|elif)\b(.*)$")
INCLUDE_LINE_RE = re.compile(r"^[ \t]*#[ \t]*include[ \t]*<([^>]+)>")


def is_system_header(name):
    name = name.strip()
    return name in SYSTEM_HEADER_NAMES or name.startswith(SYSTEM_HEADER_PREFIXES)


# ---------------------------------------------------------------------------
# 2. 目录分层规则
# ---------------------------------------------------------------------------
PLATFORM_ROOT = "cxx14/detail/platform/"
DETECT_HPP = PLATFORM_ROOT + "detect.hpp"
BACKEND_PREFIXES = tuple(
    PLATFORM_ROOT + axis + "/" for axis in ("compiler", "os", "arch", "abi"))
SELECT_PREFIX = PLATFORM_ROOT + "select/"

# zone -> 该 zone 需要检查的规则；不在集合里的规则按设计豁免。
ZONE_CHECKS = {
    "business": RULES,
    "detect": ("system_header", "attribute", "inline_asm"),
    "backend": (),
    "select": RULES,
    "platform_core": RULES,
}


def classify_zone(rel):
    if rel == DETECT_HPP:
        return "detect"
    if rel.startswith(PLATFORM_ROOT):
        if any(rel.startswith(p) for p in BACKEND_PREFIXES):
            return "backend"
        if rel.startswith(SELECT_PREFIX):
            return "select"
        return "platform_core"
    return "business"


# ---------------------------------------------------------------------------
# 3. 存量白名单（P6a 只登记；P6b 清零。只减不增！）
# ---------------------------------------------------------------------------
def _allow(prefix, rules, reason, plan):
    return {"prefix": prefix, "rules": frozenset(rules),
            "reason": reason, "plan": plan}


# 说明（审查纪律）：
#   * 这里全部是 **detail/platform/ 之外** 的存量业务头；平台层自身由
#     ZONE_CHECKS 统一放行，**不需要**进白名单（新增平台层文件也不应加）。
#   * 每条 = 文件前缀（startswith 匹配）+ 允许的规则集合 + 原因 + 清零批次。
#   * P6b 计划：对应迁移任务（P4a 编译器/属性、P4b 异常 ABI、P5 原子/架构、
#     P2/P3 OS 线程与公开层）落地后，逐条删除，最终整段 BASELINE_EXCEPTIONS
#     清空；删除后同一违规会自动变红，防止回潮。
#   * 新代码产生平台差异 → 必须改到 detail/platform/，禁止在此加条目。
BASELINE_EXCEPTIONS = (
    # ---- P6b-P4a：编译器内建/属性/版本探测（P4a 收进 platform/compiler/）----
    _allow("cxx14/type_traits/type_traits.hpp",
           ("raw_macro", "capability_if"),
           "类型萃取的编译器内建探测（__GNUC__/__clang__/_MSC_VER/__has_builtin）"
           "与 CXX14_HAS_TT_* 实现选择分支仍在业务头",
           "P6b-P4a"),
    _allow("cxx14/smart_ptr/shared_ptr.hpp", ("capability_if",),
           "CXX14_HAS_RTTI 能力分支（RTTI 可用性选择实现）", "P6b-P4a"),
    _allow("cxx14/smart_ptr/shared_ptr_base.hpp", ("capability_if",),
           "CXX14_HAS_RTTI 能力分支（3 处）", "P6b-P4a"),
    _allow("cxx14/smart_ptr/unique_ptr.hpp", ("raw_macro",),
           "_MSC_VER 特判（MSVC 编译器差异）", "P6b-P4a"),
    _allow("cxx14/move/move.hpp", ("raw_macro", "capability_if"),
           "__EXCEPTIONS 与 CXX14_HAS_ALIGNOF/ALIGNAS/BUILTIN_IS_CLASS 能力分支",
           "P6b-P4a"),
    _allow("cxx14/functional/function.hpp", ("raw_macro", "capability_if"),
           "__GNUC__/__GNUC_MINOR__ 编译器版本判断与 CXX14_HAS_RTTI 分支",
           "P6b-P4a"),
    _allow("cxx14/detail/cxx98_vocab.hpp", ("raw_macro",),
           "C++11 词汇兼容用的 __GNUC__/__clang__/__EXCEPTIONS 探测", "P6b-P4a"),
    _allow("cxx14/detail/ext_shim.hpp", ("raw_macro", "inline_asm",
                                        "capability_if"),
           "宿主宏 shim 的 __GNUC__/_MSC_VER/__asm__ 与 CXX14_HAS_* 分支",
           "P6b-P4a"),
    _allow("cxx14/detail/ext_shim_end.hpp", ("raw_macro",),
           "__GNUC__ shim 收尾", "P6b-P4a"),
    _allow("cxx14/detail/ext_shim_variadic.hpp", ("raw_macro",),
           "__GNUC__ 变参宏 shim", "P6b-P4a"),
    _allow("cxx14/detail/nullptr_obj.hpp", ("raw_macro",),
           "_MSC_VER nullptr shim", "P6b-P4a"),
    _allow("cxx14/detail/pre47_compat.hpp", ("raw_macro",),
           "GCC<4.7 兼容探测（__GNUC__/__GNUC_MINOR__/__clang__）", "P6b-P4a"),
    _allow("cxx14/detail/variadic_pp.hpp", ("raw_macro",),
           "__GNUC__ 变参宏兼容", "P6b-P4a"),
    _allow("cxx14/detail/compiler/compiler.hpp",
           ("raw_macro", "attribute", "capability_if"),
           "__GNUC__/__clang__/_MSC_VER/__has_builtin + __attribute__/"
           "__declspec + CXX14_HAS_BUILTIN（P4a 目标文件本身，迁移中）",
           "P6b-P4a"),
    _allow("cxx14/detail/bitset/stdint.hpp", ("raw_macro",),
           "C++98 回退 stdint 的编译器宏探测", "P6b-P4a"),
    _allow("cxx14/detail/container/hashtable_policy.hpp", ("raw_macro",),
           "_MSC_VER 特判", "P6b-P4a"),
    _allow("cxx14/container/deque.hpp", ("raw_macro",),
           "__clang__/__has_builtin 兼容分支", "P6b-P4a"),
    _allow("cxx14/container/forward_list.hpp", ("raw_macro",),
           "__EXCEPTIONS 分支", "P6b-P4a"),
    _allow("cxx14/container/list.hpp", ("raw_macro",),
           "__EXCEPTIONS 分支", "P6b-P4a"),
    _allow("cxx14/container/priority_queue.hpp", ("raw_macro",),
           "__GNUC__ 老版本兼容", "P6b-P4a"),
    _allow("cxx14/chrono/ratio.hpp", ("raw_macro",),
           "__GNUC__ 兼容", "P6b-P4a"),

    # ---- P6b-P4b：异常 ABI（P4b 收进 platform/abi/ + exception_ops）----
    _allow("cxx14/error/exception.hpp",
           ("raw_macro", "attribute", "capability_if"),
           "_MSC_VER + __attribute__（noreturn 等）+ CXX14_HAS_ITANIUM_EH 分支",
           "P6b-P4b"),
    _allow("cxx14/detail/exception/abi.hpp",
           ("raw_macro", "attribute", "inline_asm", "capability_if"),
           "Itanium/MSVC EH ABI 探测 + __attribute__ + __asm__ thiscall + "
           "CXX14_HAS_ITANIUM_EH", "P6b-P4b"),
    _allow("cxx14/detail/exception/msvc_exception.hpp",
           ("raw_macro", "attribute", "capability_if"),
           "_MSC_VER/_M_X64/_M_ARM64 + __declspec + CXX14_HAS_ITANIUM_EH",
           "P6b-P4b"),

    # ---- P6b-P5：原子/架构（P5 收进 platform/{os,arch,compiler}）----
    _allow("cxx14/atomic/atomic.hpp",
           ("raw_macro", "attribute", "inline_asm", "capability_if"),
           "atomic 后端探测/选择：__GNUC__/__clang__/_MSC_VER/架构宏/"
           "__has_builtin + __attribute__ + __asm__ + CXX14_HAS_* 能力分支",
           "P6b-P5"),
    _allow("cxx14/detail/atomic/atomic_futex.hpp",
           ("raw_macro", "system_header", "attribute", "inline_asm",
            "capability_if"),
           "futex 后端：__GNUC__/__clang__/_MSC_VER + <linux/futex.h> 等系统头"
           " + __asm__ + CXX14_PLATFORM_HAS_* 分支", "P6b-P5"),
    _allow("cxx14/detail/atomic/msvc_atomic.hpp", ("raw_macro", "system_header"),
           "MSVC 原子后端：_MSC_VER/_M_X64/_M_IX86 + <intrin.h>", "P6b-P5"),
    _allow("cxx14/detail/concurrency/atomicity.hpp", ("raw_macro", "attribute"),
           "_MSC_VER 与 __attribute__", "P6b-P5"),

    # ---- P6b-P2P3：OS 线程/时钟/公开层接线（P2/P3 收进 platform/os + 公开层）----
    _allow("cxx14/detail/concurrency/win32_thread.hpp",
           ("raw_macro", "system_header"),
           "_WIN32/__CYGWIN__ + <windows.h>/<process.h>（真实 Win32 线程实现，"
           "P2b 迁入 platform/os/win32/）", "P6b-P2P3"),
    _allow("cxx14/concurrency/condition_variable.hpp",
           ("system_header", "capability_if"),
           "<pthread.h> + CXX14_PLATFORM_HAS_PTHREAD 分支", "P6b-P2P3"),
    _allow("cxx14/concurrency/mutex.hpp", ("system_header", "capability_if"),
           "<pthread.h> + CXX14_PLATFORM_HAS_PTHREAD 分支", "P6b-P2P3"),
    _allow("cxx14/concurrency/thread.hpp",
           ("raw_macro", "system_header", "capability_if"),
           "__GNUC__/__MINGW32__ + <unistd.h> + CXX14_PLATFORM_POSIX 分支",
           "P6b-P2P3"),
    _allow("cxx14/concurrency/future.hpp", ("raw_macro", "capability_if"),
           "__GNUC__/__clang__/_MSC_VER + CXX14_HAS_ITANIUM_EH", "P6b-P2P3"),
    _allow("cxx14/chrono/chrono.hpp",
           ("raw_macro", "system_header", "capability_if"),
           "__GNUC__ + <windows.h>/<sys/time.h>/<sys/syscall.h>/<unistd.h> + "
           "CXX14_PLATFORM_* 分支", "P6b-P2P3"),
)


def match_allow(rel, rule, allowlist):
    """返回命中的白名单条目下标，未命中返回 None。按文件前缀 + 规则匹配。"""
    for idx, entry in enumerate(allowlist):
        if rel.startswith(entry["prefix"]) and rule in entry["rules"]:
            return idx
    return None


def partition(violations, allowlist):
    """把违规分成 (白名单覆盖, 未登记)；同时统计每条白名单命中数。"""
    allowed, unallowed = [], []
    hits = [0] * len(allowlist)
    for v in violations:
        idx = match_allow(v["file"], v["rule"], allowlist)
        if idx is None:
            unallowed.append(v)
        else:
            allowed.append(v)
            hits[idx] += 1
    return allowed, unallowed, hits


# ---------------------------------------------------------------------------
# 4. 扫描器
# ---------------------------------------------------------------------------
def scan_header(rel, raw_text):
    """扫描单个头文件，返回违规列表（不应用白名单）。"""
    code = strip_code(raw_text)
    lines = code.splitlines()
    checks = ZONE_CHECKS[classify_zone(rel)]
    violations = []

    def add(rule, lineno, token, snippet):
        violations.append({
            "file": rel,
            "rule": rule,
            "line": lineno,
            "token": token,
            "snippet": (snippet or "").strip()[:160],
        })

    def line_of(pos):
        return code.count("\n", 0, pos) + 1

    if "raw_macro" in checks:
        for m in RAW_PLATFORM_MACRO_RE.finditer(code):
            ln = line_of(m.start())
            add("raw_macro", ln, m.group(0),
                lines[ln - 1] if ln <= len(lines) else "")

    if "system_header" in checks:
        for ln, line in enumerate(lines, 1):
            m = INCLUDE_LINE_RE.match(line)
            if m and is_system_header(m.group(1)):
                add("system_header", ln, m.group(1).strip(), line)

    if "attribute" in checks:
        for m in ATTRIBUTE_RE.finditer(code):
            ln = line_of(m.start())
            add("attribute", ln, m.group(0),
                lines[ln - 1] if ln <= len(lines) else "")

    if "inline_asm" in checks:
        for m in INLINE_ASM_RE.finditer(code):
            ln = line_of(m.start())
            add("inline_asm", ln, m.group(0),
                lines[ln - 1] if ln <= len(lines) else "")

    if "capability_if" in checks:
        # 预处理条件可以以反斜杠续行；按「逻辑行」匹配，行号取起始行。
        logical = []
        buf, start = [], None
        for ln, line in enumerate(lines, 1):
            if start is None:
                start = ln
            stripped = line.rstrip()
            if stripped.endswith("\\"):
                buf.append(stripped[:-1])
                continue
            buf.append(line)
            logical.append((start, " ".join(buf)))
            buf, start = [], None
        if buf:
            logical.append((start, " ".join(buf)))
        for ln, text in logical:
            m = CONDITIONAL_LINE_RE.match(text)
            if not m:
                continue
            for cm in CAPABILITY_MACRO_RE.finditer(m.group(1)):
                add("capability_if", ln, cm.group(0), text)

    return violations


def iter_headers(include_root):
    """按相对路径排序迭代 include_root/cxx14/**/*.hpp。"""
    inc_root = os.path.join(include_root, "cxx14")
    out = []
    for dirpath, _dirnames, filenames in os.walk(inc_root):
        for fn in filenames:
            if not fn.endswith(".hpp"):
                continue
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, include_root).replace(os.sep, "/")
            out.append((rel, path))
    out.sort(key=lambda x: x[0])
    return out


def read_text(path):
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        return fh.read()


class Scan(object):
    def __init__(self, headers, violations, allowlist):
        self.headers = headers
        self.violations = violations
        self.allowed, self.unallowed, self.allow_hits = partition(
            violations, allowlist)
        self.allowlist = allowlist

    def by_rule(self):
        stats = {}
        for rule in RULES:
            total = [v for v in self.violations if v["rule"] == rule]
            bad = [v for v in self.unallowed if v["rule"] == rule]
            stats[rule] = {
                "total": len(total), "allowed": len(total) - len(bad),
                "unallowed": len(bad), "examples": bad[:5],
            }
        return stats


def resolve_scan_root(repo):
    """接受「仓库根」或「src 目录」，返回 (src_root, include_root)。"""
    repo = os.path.abspath(repo)
    if os.path.isdir(os.path.join(repo, "include", "cxx14")):
        return repo, os.path.join(repo, "include")
    src = os.path.join(repo, "src")
    if os.path.isdir(os.path.join(src, "include", "cxx14")):
        return src, os.path.join(src, "include")
    raise SystemExit("[platform_guard] ERROR: 找不到 include/cxx14：%s" % repo)


def scan_repo(src_root, allowlist):
    include_root = os.path.join(src_root, "include")
    headers, violations = [], []
    for rel, path in iter_headers(include_root):
        headers.append(rel)
        violations.extend(scan_header(rel, read_text(path)))
    return Scan(headers, violations, allowlist)


# ---------------------------------------------------------------------------
# 5. 自检：合成违规必须被检出（--selftest）
# ---------------------------------------------------------------------------
SELFTEST_BUSINESS_BAD = """\
#ifndef _DEMO_BAD_HPP
#define _DEMO_BAD_HPP 1
#include <windows.h>
#include <pthread.h>
#if defined(_WIN32) || defined(__GNUC__)
# define DEMO_PLATFORM 1
#endif
#if CXX14_PLATFORM_POSIX
# define DEMO_POSIX 1
#elif CXX14_HAS_PTHREAD
# define DEMO_PTHREAD 1
#endif
#if defined(CXX14_HAS_RTTI)
# define DEMO_RTTI 1
#endif
static inline void demo(void) __attribute__((unused));
static __declspec(noreturn) void demo2(void);
static inline void demo3(void) { __asm__ volatile("nop"); }
#endif
"""

SELFTEST_BUSINESS_CLEAN = """\
#ifndef _DEMO_CLEAN_HPP
#define _DEMO_CLEAN_HPP 1
// 注释里出现 _WIN32 / __GNUC__ / __attribute__ / __asm__ 不算违规
/* #include <windows.h> 也不算（注释） */
#include <cstddef>
#if defined(CXX14_GTHREAD_PTHREAD)
# include <cxx14/detail/platform/os/posix/gthread.hpp>
#endif
static const char *demo_text = "pthread.h __asm__ __attribute__";
#endif
"""

SELFTEST_DETECT_OK = """\
#ifndef _DEMO_DETECT_HPP
#define _DEMO_DETECT_HPP 1
#if defined(_WIN32) && !defined(__CYGWIN__)
# define DEMO_WINDOWS 1
#else
# define DEMO_WINDOWS 0
#endif
#if defined(__GNUC__) || defined(__clang__) || defined(_MSC_VER)
# define DEMO_COMPILER 1
#endif
#if defined(__i386__) || defined(__x86_64__)
# define DEMO_X86 1
#endif
#endif
"""

SELFTEST_DETECT_BAD = """\
#ifndef _DEMO_DETECT_BAD_HPP
#define _DEMO_DETECT_BAD_HPP 1
#include <windows.h>
static inline void demo(void) __attribute__((unused));
#endif
"""

SELFTEST_BACKEND_OK = """\
#ifndef _DEMO_BACKEND_HPP
#define _DEMO_BACKEND_HPP 1
#include <pthread.h>
#include <sys/time.h>
#if defined(_WIN32) || defined(__APPLE__) || defined(__linux__)
# define DEMO_OS 1
#endif
#if CXX14_PLATFORM_HAS_PTHREAD
# define DEMO_PTHREAD 1
#endif
static inline void demo(void) __attribute__((unused));
static inline void demo2(void) { __asm__ volatile("nop"); }
#endif
"""

SELFTEST_SELECT_BAD = """\
#ifndef _DEMO_SELECT_BAD_HPP
#define _DEMO_SELECT_BAD_HPP 1
#include <windows.h>
#if defined(_MSC_VER)
# define DEMO_MSVC 1
#endif
static __declspec(noreturn) void demo(void);
static inline void demo2(void) { __asm__ volatile("nop"); }
#endif
"""

SELFTEST_LEGACY_ALLOWED = """\
#ifndef _DEMO_LEGACY_HPP
#define _DEMO_LEGACY_HPP 1
#if defined(_WIN32)
# define DEMO_WINDOWS 1
#endif
#endif
"""


def selftest():
    """合成违规自检：证明 scanner 对业务头/select/平台核心违规会判 FAIL，
    对 detect/后端轴的合法用法不误伤，且白名单按「文件前缀 + 规则」生效。"""
    results = Result()

    def case(name, rel, text, expect_rules):
        got = sorted({v["rule"] for v in scan_header(rel, text)})
        exp = sorted(set(expect_rules))
        results.add("自检：" + name,
                    "检出 %s" % (",".join(got) if got else "无"),
                    got == exp, "期望 %s，实际 %s" % (exp, got))
        return got

    case("业务头五类违规全检出", "cxx14/demo/bad.hpp",
         SELFTEST_BUSINESS_BAD, RULES)
    case("业务头干净代码零误报", "cxx14/demo/clean.hpp",
         SELFTEST_BUSINESS_CLEAN, ())
    case("detect.hpp 原始宏合法", "cxx14/detail/platform/detect.hpp",
         SELFTEST_DETECT_OK, ())
    case("detect.hpp 系统头/裸属性不允许", "cxx14/detail/platform/detect.hpp",
         SELFTEST_DETECT_BAD, ("system_header", "attribute"))
    case("os 后端系统头/原始宏/属性/asm 合法",
         "cxx14/detail/platform/os/posix/demo.hpp",
         SELFTEST_BACKEND_OK, ())
    case("select/ 不允许原始宏/系统头/属性/asm",
         "cxx14/detail/platform/select/demo.hpp",
         SELFTEST_SELECT_BAD,
         ("raw_macro", "system_header", "attribute", "inline_asm"))
    case("平台核心 platform.hpp 不允许原始宏",
         "cxx14/detail/platform/platform.hpp",
         "#if defined(_MSC_VER)\n#endif\n",
         ("raw_macro",))

    # 能力分支必须能识别 #if / #ifdef / #ifndef / #elif 的多种写法。
    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/caps.hpp",
        "#if CXX14_PLATFORM_POSIX\n#endif\n"
        "#ifdef CXX14_HAS_RTTI\n#endif\n"
        "#ifndef CXX14_PLATFORM_SINGLE\n#endif\n"
        "#elif defined(CXX14_HAS_ITANIUM_EH)\n#endif\n")})
    results.add("自检：能力分支 #if/#ifdef/#ifndef/#elif 全识别",
                "命中 %d 个宏" % len(got),
                got == sorted(["CXX14_PLATFORM_POSIX", "CXX14_HAS_RTTI",
                               "CXX14_PLATFORM_SINGLE",
                               "CXX14_HAS_ITANIUM_EH"]),
                "实际 %s" % got)

    # 白名单：按「文件前缀 + 规则」放行，且不扩大放行其它规则。
    legacy_allow = (_allow("cxx14/demo/legacy.hpp", ("raw_macro",),
                           "自检用", "selftest"),)
    v = scan_header("cxx14/demo/legacy.hpp", SELFTEST_LEGACY_ALLOWED)
    allowed, unallowed, hits = partition(v, legacy_allow)
    results.add("自检：白名单命中文件前缀+规则即放行",
                "放行 %d 处，未登记 %d 处" % (len(allowed), len(unallowed)),
                len(allowed) == 1 and len(unallowed) == 0 and hits[0] == 1,
                "实际 allowed=%d unallowed=%d hits=%s"
                % (len(allowed), len(unallowed), hits))
    # 同一文件出现未登记规则（attribute）时必须仍然失败。
    v2 = scan_header("cxx14/demo/legacy.hpp",
                     SELFTEST_LEGACY_ALLOWED.replace(
                         "#endif\n#endif",
                         "#endif\nstatic void d(void) __attribute__((unused));\n#endif"))
    _a2, u2, _h2 = partition(v2, legacy_allow)
    results.add("自检：白名单不掩盖同文件未登记规则",
                "未登记 %d 处" % len(u2), len(u2) == 1,
                "实际未登记=%d" % len(u2))
    # 白名单前缀不命中其它文件。
    v3 = scan_header("cxx14/demo/other.hpp", SELFTEST_LEGACY_ALLOWED)
    _a3, u3, _h3 = partition(v3, legacy_allow)
    results.add("自检：白名单前缀不外溢到其它文件",
                "未登记 %d 处" % len(u3), len(u3) == 1,
                "实际未登记=%d" % len(u3))

    print("\n[platform_guard] 自检完成：%d 项" % len(results.rows))
    return results.summary()


# ---------------------------------------------------------------------------
# 6. 报告 / CLI
# ---------------------------------------------------------------------------
def print_allowlist(allowlist, hits=None):
    print("\n存量白名单（P6b 清零目标：只减不增）共 %d 项：" % len(allowlist))
    print("  %-58s %-46s %-10s %s"
          % ("文件前缀", "允许规则", "清零批次", "命中" if hits else ""))
    for idx, entry in enumerate(allowlist):
        print("  %-58s %-46s %-10s %s"
              % (entry["prefix"], ",".join(sorted(entry["rules"])),
                 entry["plan"], ("%d" % hits[idx]) if hits else ""))
        print("      原因：%s" % entry["reason"])


def report(scan, include_root, gate, list_allow):
    stats = scan.by_rule()
    results = Result()
    print("== platform_guard：%s" % include_root)
    print("   扫描 %d 个头文件（cxx14/**/*.hpp）" % len(scan.headers))
    print("   违规合计 %d 处：白名单覆盖 %d 处，未登记 %d 处"
          % (len(scan.violations), len(scan.allowed), len(scan.unallowed)))
    print("   白名单 %d 项（%d 处命中）"
          % (len(scan.allowlist), sum(scan.allow_hits)))

    for rule in RULES:
        st = stats[rule]
        detail = "总 %d 处；白名单 %d 处；未登记 %d 处" % (
            st["total"], st["allowed"], st["unallowed"])
        results.add(RULE_LABEL[rule], detail, st["unallowed"] == 0,
                    "；".join("%s:%d %s" % (v["file"], v["line"], v["token"])
                             for v in st["examples"]))

    # 平台层分层约束：detect / select / platform_core 的违规必须为 0（后端豁免）。
    platform_bad = [v for v in scan.unallowed
                    if classify_zone(v["file"]) != "business"]
    results.add("平台层分层约束（detect/select/platform.hpp 不得越界）",
                "未登记 %d 处" % len(platform_bad), not platform_bad,
                "；".join("%s:%d %s" % (v["file"], v["line"], v["token"])
                         for v in platform_bad[:5]))

    # 白名单卫生：未命中的条目已是「代码已清零」，提示 P6b 删除对应条目。
    # 属信息项，不判 FAIL —— 避免其它迁移任务先清零时阻塞它们合并；
    # P6b 的验收是「白名单只减不增」，清零后必须在同一提交里删条目。
    stale = [e for i, e in enumerate(scan.allowlist) if scan.allow_hits[i] == 0]
    results.add("白名单卫生（信息项：未命中条目 = 代码已清零，可删条目）",
                "%d/%d 条命中；未命中（可删）%d 条"
                % (len(scan.allowlist) - len(stale), len(scan.allowlist),
                   len(stale)), True,
                "；".join(e["prefix"] for e in stale[:5]))

    if list_allow or scan.unallowed:
        print_allowlist(scan.allowlist, scan.allow_hits)
    else:
        print("\n白名单批次分布（P6b 清零计划）：")
        plans = {}
        for idx, entry in enumerate(scan.allowlist):
            plans.setdefault(entry["plan"], [0, 0])
            plans[entry["plan"]][0] += 1
            plans[entry["plan"]][1] += scan.allow_hits[idx]
        for plan in sorted(plans):
            print("   %-10s %2d 项 / %4d 处" % (plan, plans[plan][0],
                                              plans[plan][1]))
        print("   （--list-allow 打印全部条目与原因；P6b 逐批删除后本段清空）")

    if scan.unallowed:
        print("\n未登记违规（必须先修代码，不得加白名单）：")
        for v in scan.unallowed[:40]:
            print("  %s:%d [%s] %s  | %s"
                  % (v["file"], v["line"], v["rule"], v["token"],
                     v["snippet"]))
        if len(scan.unallowed) > 40:
            print("  ... 共 %d 处" % len(scan.unallowed))

    rc = results.summary()
    return rc if gate else 0


def main():
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认本工具上一级）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式：有未登记违规时退出码 1")
    ap.add_argument("--selftest", action="store_true",
                    help="合成违规自检（不扫描真实仓库）")
    ap.add_argument("--list-allow", action="store_true",
                    help="打印存量白名单全部条目（含原因/清零批次）")
    ap.add_argument("--json", default=None, help="写出 JSON 结果")
    args = ap.parse_args()

    if args.selftest:
        if args.json:
            print("[platform_guard] --selftest 不支持 --json")
        rc = selftest()
        return rc if args.gate else 0

    if args.repo is None:
        args.repo = os.path.dirname(os.path.abspath(__file__))
    src_root, include_root = resolve_scan_root(args.repo)
    scan = scan_repo(src_root, BASELINE_EXCEPTIONS)
    rc = report(scan, include_root, args.gate, args.list_allow)

    if args.json:
        payload = {
            "tool": "platform_guard",
            "include_root": include_root,
            "headers": len(scan.headers),
            "violations": len(scan.violations),
            "allowlisted": len(scan.allowed),
            "unallowlisted": len(scan.unallowed),
            "gate": bool(args.gate),
            "rows": [
                {"rule": rule, "total": st["total"],
                 "allowed": st["allowed"], "unallowed": st["unallowed"]}
                for rule, st in scan.by_rule().items()
            ],
            "allowlist": [
                {"prefix": e["prefix"], "rules": sorted(e["rules"]),
                 "plan": e["plan"], "reason": e["reason"],
                 "hits": scan.allow_hits[i]}
                for i, e in enumerate(scan.allowlist)
            ],
            "unallowlisted_examples": scan.unallowed[:50],
        }
        with open(args.json, "w", encoding="utf-8") as fh:
            fh.write(json.dumps(payload, ensure_ascii=False, indent=2))
    return rc


if __name__ == "__main__":
    sys.exit(main())
