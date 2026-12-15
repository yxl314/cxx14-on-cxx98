#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""platform_guard.py —— 平台差异边界静态扫描门禁（规则分层 + 小型显式例外表）。

detail/platform/ 是唯一允许出现平台差异的地方；业务头只消费归一化能力宏 /
platform_id / platform_traits / platform_backend。本工具用静态扫描把纪律变成门禁。

规则（按路径分层，R1–R8 门禁；R9 建议级不 FAIL）：
  R1 原始 OS/编译器/架构/ABI 宏；R2 平台/编译器系统头；R3 裸属性；
  R4 内联汇编；R5 语言标准版本分支（CXX14_LANG_VERSION/__cplusplus/_MSVC_LANG）。
     政策例外（用户裁决 A1/A2/A3/A4/B5）：type_traits 的 platform 层允许标准版本
     分支，但**精确到唯一文件** cxx14/detail/platform/compiler/type_traits_language.hpp
     （owner zone `tt_language`）；其余任何库头（detect/其它后端轴/业务头）仍禁止；
  R5+（identity_branch）公共业务头（include/cxx14/<module>/** 非 detail）的条件
     分支禁止直接使用编译器身份/后端选择宏：CXX14_COMPILER_{MSVC,GNU,CLANG,
     OTHER,VERSION}、CXX14_GTHREAD_*、CXX14_ABI_*、CXX14_ATOMIC_BACKEND*、
     CXX14_PLATFORM_*。只允许能力宏（CXX14_HAS_*、CXX14_CHRONO_HAS_*、CXX14_TT_*、
     CXX14_COMPILER_HAS_*、CXX14_COMPILER_<FAMILY>_{BEFORE,AT_LEAST}_N 等，定义见常量
     BUSINESS_ALLOWED_CAPABILITY_PATTERNS）。当前例外表只登记 atomic 模块公开头
     的后端分派（文件+宏+理由，见 R5_IDENTITY_EXCEPTIONS），不做目录级白名单。
  R6（single_owner）单 owner：选择宏（CXX14_GTHREAD_{PTHREAD,WIN32,SINGLE}、
     CXX14_*_ID、CXX14_ATOMIC_BACKEND_ID[_*]、CXX14_CLOCK_SOURCE_*、
     CXX14_EP_BACKEND* / CXX14_EP_LIBCXX_ABI_*）只允许一个文件 #define；
     include-window 宏走显式例外表（当前为空，见 SINGLE_OWNER_WINDOW_EXCEPTIONS）。
  R7（dead_macro）死宏：库头里 #define 后全仓零引用（不含注释/字符串）→ FAIL。
     结构性排除：生成族（同 stem 的数字后缀族 / 宏拼接表）、窗口宏（同仓存在
     #undef）、跨轴契约宏（见 DEAD_MACRO_CONTRACT_EXCEPTIONS，显式列出）。
  R8（R9 实现）警告级：同一复合条件（含 &&/||）在 ≥3 个文件出现 → 只输出建议。
分层（detect/compiler/os/arch/abi 后端轴按路径 owner 允许对应规则；select/ 与
平台核心禁止；公共业务头按 R5+ 能力宏白名单；模块私有 detail/ 不在 R5+ 范围）。
**按路径 owner 判定**，无 per-file 白名单；例外表只登记显式 (文件, 宏, 理由) 三元组。

用法：
  python3 tools/platform_guard.py --repo . [--json out.json]
  python3 tools/platform_guard.py --selftest
退出码：0 = 无违规；1 = 有违规；2 = 用法/输入错误。
"""
from __future__ import print_function

import argparse
import json
import os
import re
import sys

# 复用共享框架层 gate：Result 的统一 PASS/FAIL 输出与 summary、strip_code 的
# 去注释/字符串（全仓单一实现口径）。
_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from gate.console import configure_stdio  # noqa: E402
from gate import profile                          # noqa: E402
from gate.layout import resolve_repo              # noqa: E402
from gate.results import Results as Result        # noqa: E402
from gate.source import strip_comments, strip_code  # noqa: E402

PROF = profile.load()

# ---------------------------------------------------------------------------
# 1. 规则 token（R1–R8）
# ---------------------------------------------------------------------------
RULES = ("raw_macro", "system_header", "attribute", "inline_asm",
         "dialect_if", "identity_branch", "single_owner", "dead_macro")

RULE_LABEL = {
    "raw_macro": "R1 原始平台宏",
    "system_header": "R2 平台系统头",
    "attribute": "R3 裸属性",
    "inline_asm": "R4 内联汇编",
    "dialect_if": "R5 语言标准版本分支（__cplusplus/_MSVC_LANG/CXX14_LANG_VERSION）",
    "identity_branch": "R5+ 业务头编译器身份/后端选择分支",
    "single_owner": "R6 选择宏单 owner",
    "dead_macro": "R7 死宏（定义后零引用）",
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
    "_MSC_VER", "__INTEL_COMPILER",
    # 架构
    "__i386__", "__x86_64__", "_M_IX86", "_M_X64",
    "__aarch64__", "_M_ARM64", "__arm__", "_M_ARM",
    "__LP64__", "_LP64", "__ILP32__",
    # 数据模型/ABI
    "__BYTE_ORDER__", "__ORDER_LITTLE_ENDIAN__", "__ORDER_BIG_ENDIAN__",
    "__SIZEOF_POINTER__", "__SIZEOF_LONG__",
    "__GXX_ABI_VERSION", "__EXCEPTIONS", "_CPPUNWIND", "_CPPRTTI",
    # 编译器特性查询（收进 platform/compiler/）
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

# 平台核心/select 的预处理能力分支（不得 #if CXX14_PLATFORM_*/CXX14_HAS_*，
# 需要能力时走 platform_traits；公共业务头见 R5+ 白名单）。
CAPABILITY_MACRO_RE = re.compile(
    r"\bCXX14_(?:PLATFORM_[A-Za-z0-9_]+|HAS_[A-Za-z0-9_]+)\b")
CONDITIONAL_LINE_RE = re.compile(
    r"^[ \t]*#[ \t]*(?:if|ifdef|ifndef|elif)\b(.*)$")
# R5：语言标准版本宏——纯 C++98 单标准库里任何库头都不允许据此分支。
# 预处理指令除条件行外还必须覆盖 `#define/#undef`：直接重定义宏、或定义
# “别名宏”（宏体含 __cplusplus 等）同样能绕开条件行扫描被 #if 消费，故一并
# 零容忍；`#else` 无宏体，纳入匹配只为统一逻辑行口径（不会产生误报）。
PREPROC_DIRECTIVE_RE = re.compile(
    r"^[ \t]*#[ \t]*(?P<dir>if|ifdef|ifndef|elif|else|define|undef)\b"
    r"(?P<body>.*)$")
DIALECT_MACRO_RE = re.compile(
    r"\b(?:CXX14_LANG_VERSION|__cplusplus|_MSVC_LANG)\b")
INCLUDE_LINE_RE = re.compile(
    r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]')
MACRO_TOKEN_RE = re.compile(r"\b(CXX14_[A-Za-z0-9_]+)\b")
DEFINE_LINE_RE = re.compile(
    r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_][A-Za-z0-9_]*)")
UNDEF_LINE_RE = re.compile(r"^[ \t]*#[ \t]*undef[ \t]+([A-Za-z_][A-Za-z0-9_]*)")


def is_system_header(name):
    name = name.strip()
    return name in SYSTEM_HEADER_NAMES or name.startswith(SYSTEM_HEADER_PREFIXES)


# ---------------------------------------------------------------------------
# 2. 目录分层规则
# ---------------------------------------------------------------------------
PLATFORM_ROOT = PROF.package + "/detail/platform/"
DETECT_HPP = PLATFORM_ROOT + "detect.hpp"
# 类型萃取标准版本分支探测头：R5 的唯一合法 owner（用户裁决的政策例外）。
TT_LANGUAGE_HPP = PLATFORM_ROOT + "compiler/type_traits_language.hpp"
BACKEND_PREFIXES = tuple(
    PLATFORM_ROOT + axis + "/" for axis in ("compiler", "os", "arch", "abi"))
SELECT_PREFIX = PLATFORM_ROOT + "select/"

# 规则 owner 表：每条规则列出声明的 owner zone（路径所有权，不是白名单）。
# 命中只有在“该规则声明的 owner zone”内才合法；其它 zone 一律违规。
RULE_OWNER_ZONES = {
    "raw_macro": ("detect", "backend"),
    "system_header": ("backend",),
    "attribute": ("backend",),
    "inline_asm": ("backend",),
    # R5 语言版本：默认所有路径禁止；唯一 owner zone 是 type_traits 语言探测头
    # （用户裁决 A1/A2/A3/A4/B5 的政策例外，精确到单文件，不做目录通配）。
    "dialect_if": ("tt_language",),
    # R5+ 只对公共业务头生效（见 scan_header 的 zone 判断）。
    "identity_branch": (),
    # R6/R7 是仓库级规则（跨文件），不走 per-file owner。
    "single_owner": (),
    "dead_macro": (),
}


def classify_zone(rel):
    """rel 相对 include 根（如 cxx14/atomic/atomic.hpp）。"""
    if rel == DETECT_HPP:
        return "detect"
    if rel == TT_LANGUAGE_HPP:
        return "tt_language"
    if rel.startswith(PLATFORM_ROOT):
        if any(rel.startswith(p) for p in BACKEND_PREFIXES):
            return "backend"
        if rel.startswith(SELECT_PREFIX):
            return "select"
        return "platform_core"
    return "business"


def is_public_business(rel):
    """公共业务头 = include/cxx14/<module>/**.hpp，且不在任何 detail/ 下。

    模块私有 detail（cxx14/detail/**、cxx14/<module>/detail/**）不在 R5+ 范围：
    它们不是对外业务头，仍受 R1–R5 与 R6/R7 约束。
    """
    if not rel.startswith(PROF.package + "/"):
        return False
    # HUNT-R3 硬化：伞头与顶层基础公开头同样是公共面，不得按身份/后端分支。
    if rel == PROF.umbrella:
        return True
    for name in PROF.top_allowed_files:
        if rel == PROF.package + "/" + name:
            return True
    rest = rel[len(PROF.package) + 1:]
    parts = rest.split("/")
    if len(parts) < 2:
        return False
    return "detail" not in parts[:-1]


# ---------------------------------------------------------------------------
# 3. R5+ 常量：禁止身份宏 / 允许能力宏 / 显式例外表
# ---------------------------------------------------------------------------
# 公共业务头条件分支禁止出现的“编译器身份/后端选择”宏（精确名前缀）。
BUSINESS_FORBIDDEN_IDENTITY_PATTERNS = tuple(re.compile(p) for p in (
    r"^CXX14_COMPILER_(?:MSVC|GNU|CLANG|OTHER|VERSION)$",
    r"^CXX14_GTHREAD_",
    r"^CXX14_ABI_",
    r"^CXX14_ATOMIC_BACKEND",
    r"^CXX14_PLATFORM_",
    # 架构身份宏（platform/arch/）：公共业务头不得按架构分支，能力判断走
    # traits/能力宏。R2 狩猎补登记（原列表遗漏 → 静默放行，gate 假阴性）。
    r"^CXX14_ARCH_",
))

# 允许的能力宏（白名单；集中一处、加注释）。新增能力宏时在此登记。
BUSINESS_ALLOWED_CAPABILITY_PATTERNS = tuple(re.compile(p) for p in (
    # 编译器能力（platform/compiler/traits.hpp）
    r"^CXX14_COMPILER_HAS_",
    # 版本阈值能力（platform/compiler/version.hpp；公共头禁止直写版本比较）
    r"^CXX14_COMPILER_(?:GNU|CLANG|MSVC)_(?:BEFORE|AT_LEAST)_[0-9]+$",
    # 时钟能力（os/backend.hpp 单次派生）
    r"^CXX14_CHRONO_HAS_",
    # 类型萃取内建能力（platform/compiler/type_traits_probe.hpp）
    r"^CXX14_TT_",
    # 编译器“已识别”能力位（platform/compiler/version.hpp）：chrono 仅在已知
    # 编译器上展开 push/pop 诊断窗口；是能力位而非编译器身份（身份宏见上方
    # CXX14_COMPILER_MSVC/GNU/... 禁用列表）。R2 狩猎显式登记，消除“未分类即
    # 放行”的静默行为。
    r"^CXX14_COMPILER_KNOWN$",
    # 平台层归一化能力宏（CXX14_HAS_RTTI / _ITANIUM_EH / _MSVC_EH / ...）
    r"^CXX14_HAS_[A-Za-z0-9_]+$",
))

# R5+ 显式例外表（文件, 宏, 理由）：只登记逐条可审计的残留分支，禁止目录级/前缀
# 通配。当前仅 atomic 模块公开头：它就是 GCC 原文的后端实现体（原子操作按单值
# ID/能力宏在同一 TU 内分派），把分派下沉到 detail/ 属于模块布局重构，不在本次
# 「宏分支重构」范围；ID/能力宏本身仍由 detail/platform/ 唯一探测/单值化。
_R5_ATOMIC_REASON = (
    "atomic 模块公开头即后端实现体（GCC 原文代码路径）：原子操作按 "
    "CXX14_ATOMIC_BACKEND_ID 在同一 TU 内分派；选择事实仍由 "
    "detail/platform/compiler/atomic_backend.hpp 唯一探测（单值 ID+能力宏）")
R5_IDENTITY_EXCEPTIONS = tuple(
    ("cxx14/atomic/atomic.hpp", macro, _R5_ATOMIC_REASON)
    for macro in (
        "CXX14_ATOMIC_BACKEND_ID", "CXX14_ATOMIC_BACKEND_ID_ATOMIC",
        "CXX14_ATOMIC_BACKEND_ID_LOCK", "CXX14_ATOMIC_BACKEND_ID_MSVC",
        "CXX14_ATOMIC_BACKEND_ID_SYNC",
    ))

_R5_EXCEPTION_MAP = frozenset((f, m) for f, m, _r in R5_IDENTITY_EXCEPTIONS)


# ---------------------------------------------------------------------------
# 3b. R6/R7 常量
# ---------------------------------------------------------------------------
# 选择宏：单值 ID / 后端选择（只允许一个文件 #define）。
SELECTION_MACRO_PATTERNS = tuple(re.compile(p) for p in (
    r"^CXX14_GTHREAD_(?:PTHREAD|WIN32|SINGLE)$",
    r"^CXX14_[A-Z0-9_]+_ID$",
    r"^CXX14_ATOMIC_BACKEND_ID_[A-Z]+$",
    r"^CXX14_CLOCK_SOURCE_[A-Z_]+$",
    r"^CXX14_EP_(?:BACKEND|LIBCXX_ABI)_[A-Z_]+$",
))
# include-window 选择宏例外（当前为空：选择宏都只有一个定义文件；新增窗口选择
# 宏时必须在此登记 (宏名, 理由)，R6 才允许其在多个文件 define/undef 配对）。
SINGLE_OWNER_WINDOW_EXCEPTIONS = (
    # ("CXX14_EXAMPLE_SELECT", "理由：..."),
)

# R7 死宏的结构性契约例外（显式 (宏名, 理由)）：只登记“定义后无消费但属于平台层
# 文档化导出契约”的宏；每次新增都必须改本表并在 README 记录原因。
DEAD_MACRO_CONTRACT_EXCEPTIONS = (
    # 旧名兼容族必须**整族**保留：CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_<X>
    # 是既有测试/历史调用方的比较写法；若只保留被引用的成员，缺失成员在 #if 里
    # 按 0 展开会静默改变分支（0 == 0 恒真，真事故：atomic_backend 测试曾因此
    # 误入 LOCK 分支）。族内无单独消费的成员在此显式登记。
    ("CXX14_ATOMIC_BACKEND_ATOMIC",
     "旧名兼容族完整成员（前向映射到 CXX14_ATOMIC_BACKEND_ID_ATOMIC；"
     "缺失会让 #if 比较静默按 0 展开）"),
    ("CXX14_ATOMIC_BACKEND_MSVC",
     "旧名兼容族完整成员（前向映射到 CXX14_ATOMIC_BACKEND_ID_MSVC；"
     "缺失会让 #if 比较静默按 0 展开）"),
)


def _matches_any(patterns, name):
    return any(p.match(name) for p in patterns)


# ---------------------------------------------------------------------------
# 4. 单文件扫描（R1–R5 + R5+）
# ---------------------------------------------------------------------------
def _logical_lines(lines):
    """把反斜杠续行合并为 (起始行号, 逻辑行文本) 序列。"""
    out, buf, start = [], [], None
    for ln, line in enumerate(lines, 1):
        if start is None:
            start = ln
        stripped = line.rstrip()
        if stripped.endswith("\\"):
            buf.append(stripped[:-1])
            continue
        buf.append(line)
        out.append((start, " ".join(buf)))
        buf, start = [], None
    if buf:
        out.append((start, " ".join(buf)))
    return out


def _violation(rel, rule, lineno, token, snippet):
    """构造一条违规记录（统一去首尾空白并把 snippet 截断到 160 字符）。"""
    return {
        "file": rel,
        "rule": rule,
        "line": lineno,
        "token": token,
        "snippet": (snippet or "").strip()[:160],
    }


def _line_of(code, pos):
    return code.count("\n", 0, pos) + 1


def _line_text(lines, lineno):
    """物理行文本；越界返回空串（与历史 snippet 口径一致）。"""
    return lines[lineno - 1] if lineno <= len(lines) else ""


def _scan_code_tokens(rel, rule, regex, code, lines):
    """R1/R3/R4 共用：在去注释代码上按物理行记 token 违规。"""
    out = []
    for m in regex.finditer(code):
        lineno = _line_of(code, m.start())
        out.append(_violation(rel, rule, lineno, m.group(0),
                              _line_text(lines, lineno)))
    return out


def _scan_system_headers(rel, include_lines):
    """R2：逻辑行上的系统头 include（`#include \\` 续行不得绕过）。"""
    out = []
    for lineno, line in _logical_lines(include_lines):
        m = INCLUDE_LINE_RE.match(line)
        if m and is_system_header(m.group(1)):
            out.append(_violation(rel, "system_header", lineno,
                                  m.group(1).strip(), line))
    return out


def _unique_tokens(regex, text):
    """按出现顺序返回 text 中 regex 命中的去重 token。"""
    out, seen = [], set()
    for m in regex.finditer(text):
        token = m.group(0)
        if token in seen:
            continue
        seen.add(token)
        out.append(token)
    return out


def _scan_dialect_directives(rel, logical):
    """R5：预处理指令（#if/#ifdef/#define/...）上的语言标准版本宏。"""
    out = []
    for lineno, text in logical:
        m = PREPROC_DIRECTIVE_RE.match(text)
        if not m:
            continue
        for token in _unique_tokens(DIALECT_MACRO_RE, m.group("body")):
            out.append(_violation(rel, "dialect_if", lineno, token, text))
    return out


def _identity_branch_body(line):
    """R5+ 待判文本：条件行取条件体，`#define/#undef` 行取整行，否则 None。"""
    m = CONDITIONAL_LINE_RE.match(line)
    if m:
        return m.group(1)
    if DEFINE_LINE_RE.match(line) or UNDEF_LINE_RE.match(line):
        return line
    return None


def _scan_business_identity(rel, logical):
    """R5+：公共业务头条件行/宏定义行里的身份与后端选择宏。

    先查能力宏白名单（库内合法能力派发），再查显式例外表 (文件, 宏)；
    普通代码里的身份宏使用不判（合法的值比较/初始化器）。
    """
    out = []
    for lineno, text in logical:
        body = _identity_branch_body(text)
        if body is None:
            continue
        for token in _unique_tokens(MACRO_TOKEN_RE, body):
            if _matches_any(BUSINESS_ALLOWED_CAPABILITY_PATTERNS, token):
                continue
            if not _matches_any(BUSINESS_FORBIDDEN_IDENTITY_PATTERNS, token):
                continue
            if (rel, token) in _R5_EXCEPTION_MAP:
                continue
            out.append(_violation(rel, "identity_branch", lineno, token, text))
    return out


def _scan_capability_branch(rel, logical):
    """R5+（select/平台核心）：#if CXX14_PLATFORM_*/CXX14_HAS_* 必须 FAIL。"""
    out = []
    for lineno, text in logical:
        m = CONDITIONAL_LINE_RE.match(text)
        if not m:
            continue
        for cm in CAPABILITY_MACRO_RE.finditer(m.group(1)):
            out.append(_violation(rel, "identity_branch", lineno,
                                  cm.group(0), text))
    return out


def _owned_rules(zone):
    """该路径 zone 声明的 owner 规则（不在集合内的规则对该 zone 生效）。"""
    rules = set()
    for rule, zones in RULE_OWNER_ZONES.items():
        if zone in zones:
            rules.add(rule)
    return frozenset(rules)


def scan_header(rel, raw_text):
    """扫描单个头文件，返回违规列表（R1–R5 + R5+；仓库级规则见 scan_repo）。"""
    code = strip_code(raw_text)
    lines = code.splitlines()
    include_lines = strip_comments(raw_text).splitlines()
    zone = classify_zone(rel)
    owned = _owned_rules(zone)
    violations = []

    if "raw_macro" not in owned:
        violations.extend(_scan_code_tokens(
            rel, "raw_macro", RAW_PLATFORM_MACRO_RE, code, lines))
    if "system_header" not in owned:
        violations.extend(_scan_system_headers(rel, include_lines))
    if "attribute" not in owned:
        violations.extend(_scan_code_tokens(
            rel, "attribute", ATTRIBUTE_RE, code, lines))
    if "inline_asm" not in owned:
        violations.extend(_scan_code_tokens(
            rel, "inline_asm", INLINE_ASM_RE, code, lines))

    logical = _logical_lines(lines)
    if "dialect_if" not in owned:
        violations.extend(_scan_dialect_directives(rel, logical))
    # R5+：公共业务头的身份/选择分支；select/ 与平台核心仍按旧 R5 纪律
    # （不得 #if CXX14_PLATFORM_*/CXX14_HAS_*，能力判断走 platform_traits）。
    if is_public_business(rel):
        violations.extend(_scan_business_identity(rel, logical))
    elif zone in ("select", "platform_core"):
        violations.extend(_scan_capability_branch(rel, logical))
    return violations


# ---------------------------------------------------------------------------
# 5. 仓库级扫描（R6 单 owner / R7 死宏 / R9 建议）
# ---------------------------------------------------------------------------
def _iter_repo_texts(repo_root, include_root):
    """返回 {rel(posix, 相对 repo_root): 去注释代码文本}，覆盖 include/tests/src。

    include 根用 include_root（相对路径以 include 为根，与头文件 rel 一致）；
    tests/src 用 repo_root 相对路径（只用于引用计数，不参与定义所有权）。
    """
    texts = {}
    for dp, _dn, fn in os.walk(include_root):
        for f in fn:
            if not f.endswith(".hpp"):
                continue
            path = os.path.join(dp, f)
            rel = os.path.relpath(path, include_root).replace(os.sep, "/")
            texts[rel] = strip_code(
                open(path, "r", encoding="utf-8", errors="replace").read())
    for sub in ("tests", "src"):
        root = os.path.join(repo_root, sub)
        for dp, _dn, fn in os.walk(root):
            for f in fn:
                if not f.endswith((".hpp", ".h", ".cpp", ".cc", ".c")):
                    continue
                path = os.path.join(dp, f)
                rel = os.path.relpath(path, repo_root).replace(os.sep, "/")
                texts[rel] = strip_code(
                    open(path, "r", encoding="utf-8",
                         errors="replace").read())
    return texts


def _collect_defines(text):
    """-> [(line, name)]（去注释代码文本上的 #define 行）。"""
    out = []
    for ln, line in enumerate(text.splitlines(), 1):
        m = DEFINE_LINE_RE.match(line)
        if m:
            out.append((ln, m.group(1)))
    return out


def _collect_undefs(text):
    out = set()
    for line in text.splitlines():
        m = UNDEF_LINE_RE.match(line)
        if m:
            out.add(m.group(1))
    return out


def _is_define_name_position(text, pos, name):
    """pos 处的 name 若正好是同一行 `#define name` 的被定义名 → True。"""
    line_start = text.rfind("\n", 0, pos) + 1
    line_end = text.find("\n", pos)
    line = text[line_start:line_end if line_end >= 0 else len(text)]
    m = DEFINE_LINE_RE.match(line)
    if not m or m.group(1) != name:
        return False
    return line.find(name, m.start(1) - line_start) == pos - line_start


def scan_single_owner(header_texts):
    """R6：选择宏只允许一个文件 #define。返回违规列表。"""
    owners = {}
    for rel, raw in header_texts.items():
        text = strip_code(raw)
        for _ln, name in _collect_defines(text):
            if not _matches_any(SELECTION_MACRO_PATTERNS, name):
                continue
            owners.setdefault(name, {}).setdefault(rel, 0)
            owners[name][rel] += 1
    window = dict(SINGLE_OWNER_WINDOW_EXCEPTIONS)
    violations = []
    for name, files in sorted(owners.items()):
        if len(files) <= 1:
            continue
        if name in window:
            continue
        violations.append({
            "file": ", ".join(sorted(files)),
            "rule": "single_owner",
            "line": 0,
            "token": name,
            "snippet": "定义于 %d 个文件：%s"
                       % (len(files), ", ".join(sorted(files))),
        })
    return violations


def _generated_family(name, all_defs, repo_texts):
    """生成族判定：同 stem 的数字后缀族，或宏拼接表（stem 紧邻 ##）。"""
    m = re.match(r"^(.*)_([0-9]+)$", name)
    if not m:
        return False
    stem = m.group(1) + "_"
    siblings = [n for n in all_defs
                if re.match(re.escape(stem) + r"[0-9]+$", n)]
    if len(siblings) >= 2:
        return True
    paste = re.compile(re.escape(stem) + r"\s*##|##\s*" + re.escape(stem))
    for text in repo_texts.values():
        if paste.search(text):
            return True
    return False


def _header_define_index(header_texts):
    """-> {宏名: [(rel, line)]}：库头里 `#define CXX14_*` 的定义位置。"""
    defs = {}
    for rel, text in header_texts.items():
        for lineno, name in _collect_defines(text):
            if not name.startswith("CXX14_"):
                continue
            defs.setdefault(name, []).append((rel, lineno))
    return defs


def _referenced_names(repo_texts, header_defs):
    """-> 真正消费宏名的引用集合（`#define` 被定义名位置不算引用）。"""
    refs = set()
    for text in repo_texts.values():
        for m in MACRO_TOKEN_RE.finditer(text):
            name = m.group(1)
            if name not in header_defs:
                continue
            if _is_define_name_position(text, m.start(), name):
                continue
            refs.add(name)
    return refs


def _undef_names(repo_texts):
    """-> 仓库代码里出现 `#undef` 的宏名集合（窗口宏结构排除）。"""
    names = set()
    for text in repo_texts.values():
        names |= _collect_undefs(text)
    return names


def _is_dead_macro(name, referenced, undef_names, contract, header_defs,
                   repo_texts):
    """单宏死宏判定：有引用/窗口/契约例外/生成族 → 不算死宏。"""
    if name in referenced or name in contract or name in undef_names:
        return False
    return not _generated_family(name, header_defs, repo_texts)


def _dead_macro_violation(name, sites):
    return {
        "file": ", ".join(sorted(set(p for p, _l in sites))),
        "rule": "dead_macro",
        "line": sites[0][1],
        "token": name,
        "snippet": "定义后零引用（%s）" % ", ".join(
            "%s:%d" % (p, ln) for p, ln in sites[:3]),
    }


def scan_dead_macros(header_texts, repo_texts):
    """R7：库头定义后全仓（代码）零引用 → FAIL。

    repo_texts 包含头文件与 tests/src 的去注释代码文本（头部 rel 以 include 为
    根；tests/src rel 为仓库相对路径）。排除：窗口宏（定义 + 同仓 #undef）、
    生成族（数字后缀/宏拼接表）、显式契约例外表。
    """
    header_texts = {rel: strip_code(text)
                    for rel, text in header_texts.items()}
    header_defs = _header_define_index(header_texts)
    if not header_defs:
        return []
    repo_texts = {rel: strip_code(text) for rel, text in repo_texts.items()}
    referenced = _referenced_names(repo_texts, header_defs)
    undef_names = _undef_names(repo_texts)
    contract = dict(DEAD_MACRO_CONTRACT_EXCEPTIONS)
    return [_dead_macro_violation(name, sites)
            for name, sites in sorted(header_defs.items())
            if _is_dead_macro(name, referenced, undef_names, contract,
                              header_defs, repo_texts)]


def scan_duplicate_conditions(header_texts):
    """R9（警告级）：同一复合条件在 ≥3 个文件重复 → 建议清单（不 FAIL）。"""
    groups = {}
    for rel, text in header_texts.items():
        for _ln, textline in _logical_lines(strip_code(text).splitlines()):
            m = CONDITIONAL_LINE_RE.match(textline)
            if not m:
                continue
            body = " ".join(m.group(1).split())
            if "&&" not in body and "||" not in body:
                continue
            groups.setdefault(body, set()).add(rel)
    out = [{"condition": cond, "files": sorted(files),
            "count": len(files)}
           for cond, files in groups.items() if len(files) >= 3]
    out.sort(key=lambda x: (-x["count"], x["condition"]))
    return out


def scan_repo(src_root):
    include_root = os.path.join(src_root, "include")
    headers, violations = [], []
    for rel, path in iter_headers(include_root):
        headers.append(rel)
        violations.extend(scan_header(
            rel,
            open(path, "r", encoding="utf-8", errors="replace").read()))
    repo_texts = _iter_repo_texts(src_root, include_root)
    header_texts = {}
    for rel, path in iter_headers(include_root):
        header_texts[rel] = strip_code(
            open(path, "r", encoding="utf-8", errors="replace").read())
    violations.extend(scan_single_owner(header_texts))
    violations.extend(scan_dead_macros(header_texts, repo_texts))
    return Scan(headers, violations, scan_duplicate_conditions(header_texts))


def iter_headers(include_root):
    """按相对路径排序迭代 ``include_root/<pkg>/**/*.hpp``。"""
    from gate.source import iter_headers as _iter
    return _iter(include_root, PROF.package, exts=(".hpp",))


def read_text(path):
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        return fh.read()


class Scan(object):
    def __init__(self, headers, violations, r9_suggestions=None):
        self.headers = headers
        self.violations = violations
        self.unallowed = violations
        self.r9_suggestions = r9_suggestions or []

    def by_rule(self):
        stats = {}
        for rule in RULES:
            bad = [v for v in self.violations if v["rule"] == rule]
            stats[rule] = {"total": len(bad), "unallowed": len(bad),
                           "examples": bad[:5]}
        return stats


def resolve_scan_root(repo):
    """接受「仓库根」或「src 目录」，返回 (src_root, include_root)。"""
    r = resolve_repo(repo, PROF.package, tool="platform_guard")
    return r.src, r.include


# ---------------------------------------------------------------------------
# 6. 自检：合成违规必须被检出（--selftest）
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
#if CXX14_COMPILER_MSVC || CXX14_GTHREAD_PTHREAD
# define DEMO_IDENTITY 1
#endif
#if CXX14_ATOMIC_BACKEND_ID
# define DEMO_ATOMIC 1
#endif
#if CXX14_ARCH_X86
# define DEMO_ARCH 1
#endif
#if __cplusplus >= 201103L
# define DEMO_DIALECT 1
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
#if CXX14_HAS_RTTI
# define DEMO_RTTI 1
#endif
#if CXX14_COMPILER_GNU_BEFORE_4006
# define DEMO_OLD_GCC 1
#endif
#if CXX14_CHRONO_HAS_STEADY_CLOCK
# define DEMO_STEADY 1
#endif
#if CXX14_TT_CLASSIC
# define DEMO_TT 1
#endif
#if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE
# define DEMO_PROBE 1
#endif
static const char *demo_text = "pthread.h __asm__ __attribute__";
#endif
"""

SELFTEST_BUSINESS_ATOMIC_EXCEPTION = """\
#ifndef _DEMO_ATOMIC_EXC_HPP
#define _DEMO_ATOMIC_EXC_HPP 1
#if CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_LOCK
# define DEMO_LOCK 1
#endif
#if CXX14_HAS_ATOMIC_BUILTINS
# define DEMO_BUILTINS 1
#endif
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
#if CXX14_COMPILER_MSVC
# define DEMO_MSVC 1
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
#if CXX14_HAS_RTTI
# define DEMO_RTTI 1
#endif
static __declspec(noreturn) void demo(void);
static inline void demo2(void) { __asm__ volatile("nop"); }
#endif
"""


def _selftest_case(results, name, rel, text, expect_rules):
    """登记一条 scan_header 自检：违规规则集合必须与期望完全一致。"""
    got = sorted({v["rule"] for v in scan_header(rel, text)})
    exp = sorted(set(expect_rules))
    results.add("自检：" + name,
                "检出 %s" % (",".join(got) if got else "无"),
                got == exp, "期望 %s，实际 %s" % (exp, got))


def _selftest_rule_cases(results):
    """公共业务头各规则正/反例（R1–R5 + R5+ 六类违规全检出）。"""
    _selftest_case(results, "公共业务头六类违规全检出（含 R5+ 身份分支）",
                   "cxx14/demo/bad.hpp", SELFTEST_BUSINESS_BAD,
                   ("attribute", "dialect_if", "identity_branch",
                    "inline_asm", "raw_macro", "system_header"))
    _selftest_case(results, "公共业务头能力宏零误报", "cxx14/demo/clean.hpp",
                   SELFTEST_BUSINESS_CLEAN, ())
    _selftest_case(results, "R5+ 架构身份宏 CXX14_ARCH_* 必须检出（R2 补登记）",
                   "cxx14/demo/arch.hpp",
                   "#if CXX14_ARCH_X86\n#endif\n", ("identity_branch",))
    _selftest_case(results, "R5+ CXX14_COMPILER_KNOWN 登记为能力宏（零误报）",
                   "cxx14/demo/known.hpp",
                   "#if CXX14_COMPILER_KNOWN\n#endif\n", ())
    _selftest_case(results, "R5+ 例外表允许 atomic 公开头后端分派",
                   "cxx14/atomic/atomic.hpp",
                   SELFTEST_BUSINESS_ATOMIC_EXCEPTION, ())


def _selftest_zone_cases(results):
    """路径分层 owner zone 正/反例（detect / 后端 / select / 平台核心）。"""
    _selftest_case(results, "detect.hpp 原始宏合法",
                   "cxx14/detail/platform/detect.hpp", SELFTEST_DETECT_OK, ())
    _selftest_case(results, "detect.hpp 系统头/裸属性不允许",
                   "cxx14/detail/platform/detect.hpp", SELFTEST_DETECT_BAD,
                   ("system_header", "attribute"))
    _selftest_case(results, "os 后端系统头/原始宏/属性/asm/身份分支合法",
                   "cxx14/detail/platform/os/posix/demo.hpp",
                   SELFTEST_BACKEND_OK, ())
    _selftest_case(results, "select/ 不允许原始宏/系统头/属性/asm/能力分支",
                   "cxx14/detail/platform/select/demo.hpp",
                   SELFTEST_SELECT_BAD,
                   ("raw_macro", "system_header", "attribute", "inline_asm",
                    "identity_branch"))
    _selftest_case(results, "detect.hpp 也不允许语言标准分支",
                   "cxx14/detail/platform/detect.hpp",
                   "#if __cplusplus >= 201103L\n#endif\n", ("dialect_if",))
    _selftest_case(results, "平台核心 platform.hpp 不允许语言标准分支",
                   "cxx14/detail/platform/platform.hpp",
                   "#if defined(_MSVC_LANG)\n#endif\n", ("dialect_if",))
    _selftest_case(results,
                   "type_traits 语言探测头允许标准版本分支（政策例外唯一 owner）",
                   "cxx14/detail/platform/compiler/type_traits_language.hpp",
                   "#if defined(__cplusplus) && __cplusplus >= 201103L\n"
                   "# define CXX14_TT_CXX11 1\n#else\n"
                   "# define CXX14_TT_CXX11 0\n#endif\n", ())
    _selftest_case(results, "同一标准版本分支放在 compiler 其它后端头仍禁止",
                   "cxx14/detail/platform/compiler/type_traits_probe.hpp",
                   "#if __cplusplus >= 201103L\n#endif\n", ("dialect_if",))
    _selftest_case(results, "平台核心 platform.hpp 不允许原始宏",
                   "cxx14/detail/platform/platform.hpp",
                   "#if defined(_MSC_VER)\n#endif\n", ("raw_macro",))


def _selftest_boundary_cases(results):
    """R5+ 边界：模块私有 detail / 普通代码 / 定义体别名 / 公共面硬化。"""
    _selftest_case(results, "模块私有 detail 不属于 R5+ 范围（只受 R1 约束）",
                   "cxx14/detail/container/demo.hpp",
                   "#if CXX14_COMPILER_MSVC\n#endif\n", ())
    _selftest_case(results,
                   "R5+ 普通代码中的身份宏使用不判（库内合法能力派发；边界登记）",
                   "cxx14/demo/plain_use.hpp",
                   "inline int demo_arch() { return CXX14_ARCH_X86; }\n",
                   ())
    _selftest_case(results, "R5+ 别名宏定义体内身份宏必须检出（HUNT-R3 回归）",
                   "cxx14/demo/alias.hpp",
                   "#define DEMO_ALIAS CXX14_COMPILER_MSVC\n"
                   "#if DEMO_ALIAS\n#endif\n", ("identity_branch",))
    _selftest_case(results, "R5+ 业务头定义身份宏必须检出（HUNT-R3 回归）",
                   "cxx14/demo/define_identity.hpp",
                   "#define CXX14_ARCH_X86 1\n", ("identity_branch",))
    _selftest_case(results, "伞头身份分支必须检出（HUNT-R3 公共面硬化）",
                   "cxx14/cxx14.hpp", "#if CXX14_ARCH_X86\n#endif\n",
                   ("identity_branch",))
    _selftest_case(results, "顶层公开头身份分支必须检出（HUNT-R3 公共面硬化）",
                   "cxx14/version.hpp", "#if CXX14_COMPILER_MSVC\n#endif\n",
                   ("identity_branch",))
    _selftest_case(results, "业务头续行 include 系统头必须检出（HUNT-R3 回归）",
                   "cxx14/demo/cont_inc.hpp", "#include \\\n<windows.h>\n",
                   ("system_header",))


def _selftest_dialect_cases(results):
    """R5 语言版本宏 token 级聚合判定（#if/#ifdef/#define/#undef）。"""
    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/dialect.hpp",
        "#if CXX14_LANG_VERSION < 201103L\n#endif\n"
        "#if defined(__cplusplus)\n#endif\n"
        "#ifdef _MSVC_LANG\n#endif\n")})
    results.add("自检：R5 三种语言版本宏 #if/#ifdef 全识别",
                "命中 %d 个宏" % len(got),
                got == sorted(["CXX14_LANG_VERSION", "__cplusplus",
                               "_MSVC_LANG"]), "实际 %s" % got)
    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/dialect_define.hpp",
        "#define CXX14_LANG_VERSION __cplusplus\n"
        "#undef _MSVC_LANG\n"
        "#define LANG (__cplusplus >= 201103L)\n")})
    results.add("自检：R5 #define/#undef/宏别名 全识别",
                "命中 %d 个宏" % len(got),
                got == sorted(["CXX14_LANG_VERSION", "__cplusplus",
                               "_MSVC_LANG"]), "实际 %s" % got)


def _selftest_identity_cases(results):
    """R5+ 身份/选择宏全识别与能力宏白名单零误报。"""
    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/identity.hpp",
        "#if CXX14_COMPILER_MSVC || CXX14_GTHREAD_PTHREAD\n#endif\n"
        "#if CXX14_ABI_ITANIUM\n#endif\n"
        "#if CXX14_ATOMIC_BACKEND_ID\n#endif\n"
        "#if CXX14_PLATFORM_ID\n#endif\n")})
    results.add("自检：R5+ 身份/选择宏全识别",
                "命中 %d 个宏" % len(got),
                got == sorted(["CXX14_COMPILER_MSVC", "CXX14_GTHREAD_PTHREAD",
                               "CXX14_ABI_ITANIUM",
                               "CXX14_ATOMIC_BACKEND_ID",
                               "CXX14_PLATFORM_ID"]), "实际 %s" % got)
    got = sorted({v["token"] for v in scan_header(
        "cxx14/demo/caps.hpp",
        "#if CXX14_HAS_RTTI\n#endif\n"
        "#if CXX14_COMPILER_GNU_AT_LEAST_12000\n#endif\n"
        "#if CXX14_CHRONO_HAS_STEADY_CLOCK\n#endif\n"
        "#if CXX14_TT_CLASSIC\n#endif\n"
        "#if CXX14_HAS_ITANIUM_EH\n#endif\n")})
    results.add("自检：R5+ 能力宏白名单零误报", "违规 %d 处" % len(got),
                got == [], "实际 %s" % got)


def _selftest_single_owner_cases(results):
    """R6 单 owner：跨文件重复定义选择宏必须 FAIL，单文件/非选择宏放行。"""
    two = scan_single_owner({
        "cxx14/a/one.hpp": "#define CXX14_ATOMIC_BACKEND_ID 1\n",
        "cxx14/b/two.hpp": "#define CXX14_ATOMIC_BACKEND_ID 2\n",
    })
    results.add("自检：R6 同一选择宏两文件定义必须 FAIL",
                "违规 %d 处" % len(two), len(two) == 1, "实际 %d" % len(two))
    one = scan_single_owner({"cxx14/a/one.hpp":
                             "#define CXX14_CLOCK_SOURCE_ID 1\n"})
    results.add("自检：R6 单文件定义 PASS", "违规 %d 处" % len(one),
                not one, "实际 %d" % len(one))
    gthread = scan_single_owner({
        "cxx14/detail/platform/detect.hpp":
            "#define CXX14_GTHREAD_PTHREAD 1\n",
        "cxx14/other.hpp": "#define CXX14_GTHREAD_PTHREAD 1\n",
    })
    results.add("自检：R6 GTHREAD 选择宏跨文件定义必须 FAIL",
                "违规 %d 处" % len(gthread), len(gthread) == 1,
                "实际 %d" % len(gthread))


def _selftest_dead_macro_cases(results):
    """R7 死宏：零引用 FAIL；引用/窗口/生成族/契约例外均排除。"""
    dead = scan_dead_macros(
        {"cxx14/demo/dead.hpp": "#define CXX14_DEMO_DEAD 1\n"},
        {"cxx14/demo/dead.hpp": "#define CXX14_DEMO_DEAD 1\n"})
    results.add("自检：R7 定义后零引用必须 FAIL",
                "违规 %d 处" % len(dead), len(dead) == 1,
                "实际 %d" % len(dead))
    alive = scan_dead_macros(
        {"cxx14/demo/alive.hpp": "#define CXX14_DEMO_ALIVE 1\n"},
        {"cxx14/demo/alive.hpp": "#define CXX14_DEMO_ALIVE 1\n",
         "tests/t.cpp": "int x = CXX14_DEMO_ALIVE;\n"})
    results.add("自检：R7 有引用 PASS", "违规 %d 处" % len(alive),
                not alive, "实际 %d" % len(alive))
    window = scan_dead_macros(
        {"cxx14/demo/win.hpp": "#define CXX14_DEMO_WIN 1\n"},
        {"cxx14/demo/win.hpp":
         "#define CXX14_DEMO_WIN 1\n#undef CXX14_DEMO_WIN\n"})
    results.add("自检：R7 窗口宏（define+undef）排除",
                "违规 %d 处" % len(window), not window,
                "实际 %d" % len(window))
    family = scan_dead_macros(
        {"cxx14/demo/gen.hpp":
         "#define CXX14_DEMO_GEN_1 a\n#define CXX14_DEMO_GEN_2 b\n"},
        {"cxx14/demo/gen.hpp":
         "#define CXX14_DEMO_GEN_1 a\n#define CXX14_DEMO_GEN_2 b\n",
         "cxx14/demo/use.hpp":
         "#define CXX14_DEMO_CAT(a, b) a##b\n"
         "CXX14_DEMO_CAT(CXX14_DEMO_GEN_, 1)\n"})
    results.add("自检：R7 生成族（数字后缀/宏拼接）排除",
                "违规 %d 处" % len(family), not family,
                "实际 %d" % len(family))
    comment_only = scan_dead_macros(
        {"cxx14/demo/c.hpp": "#define CXX14_DEMO_C 1\n"},
        {"cxx14/demo/c.hpp":
         "#define CXX14_DEMO_C 1\n// CXX14_DEMO_C\n"})
    results.add("自检：R7 注释提及不算引用（仍 FAIL）",
                "违规 %d 处" % len(comment_only), len(comment_only) == 1,
                "实际 %d" % len(comment_only))


def _selftest_r9_cases(results):
    """R9 建议级：同一复合条件 ≥3 文件重复只出建议（不 FAIL）。"""
    dup_files = {
        "cxx14/a/one.hpp": "#if defined(CXX14_TT_CLASSIC) && 1\n#endif\n",
        "cxx14/a/two.hpp": "#if defined(CXX14_TT_CLASSIC) && 1\n#endif\n",
        "cxx14/a/three.hpp": "#if defined(CXX14_TT_CLASSIC) && 1\n#endif\n",
    }
    sugg = scan_duplicate_conditions(dup_files)
    results.add("自检：R9 复合条件 ≥3 文件重复出建议",
                "建议 %d 条" % len(sugg),
                len(sugg) == 1 and sugg[0]["count"] == 3,
                "实际 %r" % [s["count"] for s in sugg])


def _selftest_fail_closed_cases(results):
    """门禁闭环：存在违规必须 FAIL；不得有宽白名单/放行机制。"""
    bad_scan = Scan(["cxx14/bad.hpp"],
                    scan_header("cxx14/bad.hpp", SELFTEST_BUSINESS_BAD))
    results.add("自检：存在违规必须 FAIL",
                "违规 %d 处" % len(bad_scan.violations),
                bool(bad_scan.violations),
                "实际 %d" % len(bad_scan.violations))
    results.add("自检：无宽白名单/放行机制",
                "例外表为显式 (文件,宏,理由) 三元组",
                ("BASELINE_" + "EXCEPTIONS") not in open(
                    __file__, encoding="utf-8").read())


def selftest():
    """合成违规自检：违规必须检出并判 FAIL；无宽白名单/目录级放行分支。"""
    results = Result()
    _selftest_rule_cases(results)
    _selftest_zone_cases(results)
    _selftest_boundary_cases(results)
    _selftest_dialect_cases(results)
    _selftest_identity_cases(results)
    _selftest_single_owner_cases(results)
    _selftest_dead_macro_cases(results)
    _selftest_r9_cases(results)
    _selftest_fail_closed_cases(results)
    print("\n[platform_guard] 自检完成：%d 项" % len(results.rows))
    return results.summary()


# ---------------------------------------------------------------------------
# 7. 报告 / CLI
# ---------------------------------------------------------------------------
def report(scan, include_root):
    stats = scan.by_rule()
    results = Result()
    print("== platform_guard：%s（分层规则 + 显式例外表）" % include_root)
    print("   扫描 %d 个头文件（cxx14/**/*.hpp）" % len(scan.headers))
    print("   违规合计 %d 处" % len(scan.violations))
    for rule in RULES:
        st = stats[rule]
        results.add(RULE_LABEL[rule], "违规 %d 处" % st["unallowed"],
                    st["unallowed"] == 0,
                    "；".join("%s:%d %s" % (v["file"], v["line"], v["token"])
                             for v in st["examples"]))
    # R9 建议级：只输出清单，不参与 PASS/FAIL。
    results.add("R9 复合条件重复（建议级，不 FAIL）",
                "建议 %d 条" % len(scan.r9_suggestions), True, "")
    platform_bad = [v for v in scan.violations
                    if classify_zone(v["file"]) != "business"]
    results.add("平台层分层约束（detect/select/platform.hpp 不得越界）",
                "违规 %d 处" % len(platform_bad), not platform_bad,
                "；".join("%s:%d %s" % (v["file"], v["line"], v["token"])
                         for v in platform_bad[:5]))
    if scan.violations:
        print("\n违规（必须改到 detail/platform/ 或登记显式例外表）：")
        for v in scan.violations[:40]:
            print("  %s:%d [%s] %s  | %s"
                  % (v["file"], v["line"], v["rule"], v["token"],
                     v["snippet"]))
        if len(scan.violations) > 40:
            print("  ... 共 %d 处" % len(scan.violations))
    if scan.r9_suggestions:
        print("\nR9 建议（警告级；同一复合条件在 ≥3 个文件重复）：")
        for s in scan.r9_suggestions[:20]:
            print("  [%d 文件] %s" % (s["count"], s["condition"][:110]))
            print("       %s" % ", ".join(s["files"][:6]))
    rc = results.summary()
    return 1 if rc != 0 else 0


def main():
    configure_stdio()
    ap = argparse.ArgumentParser(
        description=__doc__.split("\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认本工具上一级）")
    ap.add_argument("--gate", action="store_true",
                    help="兼容参数；有违规时始终退出 1")
    ap.add_argument("--selftest", action="store_true",
                    help="合成违规自检（不扫描真实仓库）")
    ap.add_argument("--json", default=None, help="写出 JSON 结果")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    if args.repo is None:
        from gate.layout import default_repo
        args.repo = default_repo()
    src_root, include_root = resolve_scan_root(args.repo)
    scan = scan_repo(src_root)
    rc = report(scan, include_root)
    if args.json:
        payload = {
            "tool": "platform_guard",
            "include_root": include_root,
            "headers": len(scan.headers),
            "violations": len(scan.violations),
            "rows": [
                {"rule": rule, "total": st["total"],
                 "unallowed": st["unallowed"]}
                for rule, st in scan.by_rule().items()
            ],
            "violation_examples": scan.violations[:50],
            "r9_suggestions": scan.r9_suggestions,
            "status": "FAIL" if scan.violations else "PASS",
        }
        with open(args.json, "w", encoding="utf-8") as fh:
            fh.write(json.dumps(payload, ensure_ascii=False, indent=2))
    return rc


if __name__ == "__main__":
    sys.exit(main())
