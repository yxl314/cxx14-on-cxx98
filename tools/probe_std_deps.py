#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""probe_std_deps.py —— 「仅依赖 C++98 标准库 + 编译器内建」依赖画像与门禁。

背景
  cxx14_on_cxx98 的目标平台是「任意 C++98 编译器 + 任意 C++98 标准库实现」，
  因此**不得**依赖 GNU libstdc++ 专有的头文件、宏、符号：
    * 不得 #include <bits/...> / <ext/...> / <tr1/...> / <parallel/...>
    * 不得 #include <cxxabi.h> / <unwind.h> 等 ABI/编译器专有头
    * 不得定义或引用 _GLIBCXX_* / __GTHREAD_* / __gnu_cxx:: / std::__* 等
      libstdc++ 专有名（本库自己的同名设施必须放在 namespace cxx14 内且用
      CXX14_ 前缀的宏）
    * 平台头（pthread/sys/windows/linux）只允许出现在平台 owner 目录里
    * C++98 标准头（<string>/<vector>/<iostream>/...）与 C89 头允许使用
    * 编译器内建（__builtin_* / __sync_* / __atomic_* / __attribute__ /
      __asm__ / __extension__）允许使用
    * C++ ABI 运行时符号（__cxa_* / _Unwind_* / __gxx_personality_v0 /
      typeinfo vtable）由编译器运行时提供，允许存在，但**不得依赖 libstdc++
      实现的专有符号**（如 __gnu_cxx::__exchange_and_add、std::__throw_*）

检查项
  S1 头文件 include 分类（标准库/C89/自库/平台 owner 目录/编译器 ABI；
     已登记的 MSVC 专属 C++11 标准头按 B 类登记，仅限确切的 (文件, 头) 对）
  S2 头文件 token 分类（禁止 libstdc++ 专有宏/名字；内建宏单列）
  S3 宏污染：本库 public 头里 #define 的宏必须全部以 CXX14_ 前缀
  S4 （--link-check）编译一个只含伞头的 TU，`nm -u` 不得出现 libstdc++ 专有符号
  S5 （--hostile）临时 TU 与宿主 libstdc++ 内部头（<bits/gthr.h>/<bitset>/
     <ext/atomicity.h>/<tr1/memory>）双向共存编译，必须 0 警告 0 错误
     （仅在检测到 libstdc++ 时执行；其它标准库实现自动跳过）

用法
  python3 tools/probe_std_deps.py --repo .
  python3 tools/probe_std_deps.py --repo . --cxx g++ --link-check --hostile
  python3 tools/probe_std_deps.py --repo . --json out.json --gate

退出码：0 = 通过；1 = 有 FAIL。
"""
from __future__ import print_function

import argparse
import glob
import json
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from gate.console import configure_stdio  # noqa: E402
from gate import profile                                    # noqa: E402
from gate.layout import resolve_repo                        # noqa: E402
from gate.proc import run as _run                           # noqa: E402
from gate.results import CLASS_LABEL                        # noqa: E402
from gate.results import Results as Result                  # noqa: E402
from gate.source import (COMMENT_RE, STRING_RE, parse_includes,  # noqa: E402
                         iter_files, read_text, rel_posix, strip_code)

PROF = profile.load()

# ---------------------------------------------------------------------------
# 允许的头文件集合
# ---------------------------------------------------------------------------
STD_CPP98 = set("""
algorithm bitset cassert cctype cerrno cfloat climits clocale cmath csetjmp
csignal cstdarg cstddef cstdio cstdlib cstring ctime cwchar cwctype exception
fstream functional iomanip ios iosfwd iostream istream iterator limits list
locale map memory new numeric ostream queue set sstream stack stdexcept
streambuf string strstream typeinfo utility valarray vector
""".split())
STD_C89 = set("""
assert.h ctype.h errno.h float.h limits.h locale.h math.h setjmp.h signal.h
stdarg.h stddef.h stdio.h stdlib.h string.h time.h wchar.h wctype.h iso646.h
""".split())
# C99 扩展头：C++98 标准没有，只允许在**回退分支**出现（platform/compiler/stdint.hpp）
C99_EXT = {"stdint.h", "inttypes.h", "stdbool.h"}
# 「已登记的 MSVC 专属 C++11 标准头」例外（B 类登记；不放宽其它文件/其它头）。
# 背景：commit 41d72db 在 MSVC 分支里 `#include <atomic>`（让 MSVC 宿主先拥有
# ATOMIC_*_LOCK_FREE，避免伞头改变宿主宏环境）。S1 是纯文本扫描，看不到
# `#if defined(_MSC_VER)` 条件；<atomic> 是 C++11 标准头、不在 C++98 集合内，
# 纯文本口径会判 UNKNOWN。这里只登记**确切的 (文件, 头) 二元组**：
#   * 仅 atomic_backend.hpp 的 <atomic>；
#   * 其它文件里的 <atomic>/其它 C++11 头仍判 UNKNOWN/FAIL；
#   * 仅作 B 类登记输出，不改退出码语义（有真实违规仍 FAIL）。
MSVC_ONLY_STD_HEADERS = {
    ("cxx14/detail/platform/compiler/atomic_backend.hpp", "atomic"),
}
# 编译器/ABI 头：必须为零（本库自声明 ABI；见 docs/cxx14兼容说明.md）
FORBIDDEN_HEADERS = {"unwind.h", "cxxabi.h", "unwind-arm.h", "unwind-cxx.h"}
# 平台层：只允许出现在平台 owner 目录里（目录所有权规则，不是 per-file 白名单）。
# P6b 之后平台系统头已全部收进 detail/platform/ 后端：业务头不再出现
# <pthread.h>/<windows.h>/<intrin.h>/<sys/*> 等（platform_guard R2 同样保证）。
PLATFORM_OWNER_PREFIXES = (
    "cxx14/detail/platform/compiler/",
    "cxx14/detail/platform/os/",
    "cxx14/detail/platform/arch/",
    "cxx14/detail/platform/abi/",
)
# C99 定宽类型头只允许出现在定宽类型头的 owner 目录（回退实现）。
C99_OWNER_PREFIXES = (
    "cxx14/detail/platform/compiler/",
    "cxx14/detail/bitset/",
)
# Windows OS 专属头：Linux 宿主编译必然命中 #error 守卫，必须用 mingw-w64 目标
# 实际编译才能给出真实结果（未验证=FAIL，不当作 PASS）。
WINDOWS_OS_HEADERS = (
    "cxx14/detail/platform/os/win32/clock.hpp",
    "cxx14/detail/platform/os/win32/gthread.hpp",
    "cxx14/detail/platform/os/win32/wait_address.hpp",
)
# MSVC 编译器专属头：本头在非 MSVC 上按设计 `#error`（契约见头内注释
# “本头只用于 MSVC（cl.exe / clang-cl）；GCC/Clang 请用 __atomic_*/__sync_* 后端”），
# mingw-w64 与 Linux 上的 clang-cl 都**无法**编译它（mingw 的 <intrin.h> 缺
# `_InterlockedExchange8`；Linux clang-cl 缺 MSVC 标准库头）。因此真实验证只有两条：
#   1) 本机可用的 MSVC 编译器（Windows 原生 cl.exe / clang-cl，或 CXX14_MSVC_CXX 指定）；
#   2) tools/config/msvc_header_evidence.json 记录的**原生 MSVC 编译证据**（逐头 sha256 绑定）：
#      头内容一变证据即失效（FAIL[C] 要求重新录制），不允许用旧证据掩盖新问题。
WINDOWS_MSVC_HEADERS = (
    "cxx14/detail/platform/compiler/msvc_atomic.hpp",
)
WINDOWS_HEADERS = WINDOWS_OS_HEADERS + WINDOWS_MSVC_HEADERS
# 原生 MSVC 证据文件（相对本脚本目录：tools/config/msvc_header_evidence.json）
MSVC_EVIDENCE_NAME = os.path.join("config", "msvc_header_evidence.json")
# S3 owner 路径：平台层（detail/platform/**）拥有编译器/OS/宿主词汇兼容宏
# （compat 别名、C++11 词汇桥、标准 ATOMIC_*_LOCK_FREE/Windows 宏卫生等），
# 这些非 CXX14_ 宏按 owner 归属判 B（不是 per-file 白名单）。
# 公共模块头中的非 CXX14_ 宏只有一种允许形态：同一文件内稍后用 #undef 恢复
# 的“瞬时词汇桥”（如 noexcept→throw() 后 #undef），否则判真实违规 A（宏泄漏）。
PLATFORM_MACRO_OWNER = "cxx14/detail/platform/"
# S4 规则：本库不定义/不依赖任何 GNU 风格设施（历史兼容层删除后已无 owner）。
# 保留空元组，规则形态仍为「无 owner → 任何命中都是真实违规（A）」；将来若确需
# 平台隔离层 owner，必须逐条登记并配可审计理由（不得使用目录级通配）。
GNU_STYLE_OWNERS = ()
OS_HEADER_RE = re.compile(
    r"^(?:sys/|linux/|windows\.h$|pthread\.h$|sched\.h$|unistd\.h$|semaphore\.h$|"
    r"dlfcn\.h$|fcntl\.h$|dirent\.h$|mach/|IOKit/|Carbon/)")

# ---------------------------------------------------------------------------
# token 规则
# ---------------------------------------------------------------------------
# 禁止：libstdc++ 专有**宏**（全局预处理名字，无法被命名空间隔离）
BANNED_TOKEN = re.compile(
    r"_GLIBCXX_[A-Za-z0-9_]*|__GLIBCXX__|\b__GTHREAD[A-Z_]*")
# 本库 cxx14 命名空间内的 GNU 风格设施（smart_ptr 逐段对照所需；零容忍：
# 存在即审计 FAIL，不由信息项掩盖）。
GNU_STYLE_RE = re.compile(
    r"__gnu_cxx::__[A-Za-z0-9_]+|std::__[A-Za-z0-9_]+|cxx14::__gnu_cxx")
# C++ ABI 运行时（不依赖 libstdc++ 实现；编译器运行时提供）
ABI_RUNTIME = re.compile(
    r"\b__cxa_[A-Za-z0-9_]+|\b_Unwind_[A-Za-z0-9_]+|\b__gxx_[A-Za-z0-9_]+")
# 编译器内建 / 扩展
BUILTIN = re.compile(
    r"\b__builtin_[A-Za-z0-9_]+|\b__sync_[A-Za-z0-9_]+|"
    r"\b__atomic_[A-Za-z0-9_]+|__attribute__|__extension__|__asm__|__typeof__|"
    r"__has_builtin|__has_include|__has_feature|__PRETTY_FUNCTION__")

DEFINE_RE = re.compile(
    r'^[ \t]*#[ \t]*define[ \t]+([A-Za-z_][A-Za-z0-9_]*)(.*)$', re.M)
# COMMENT_RE / STRING_RE / strip_code：统一取自 gate.source（单一实现口径）。
DIRECTIVE_RE = re.compile(
    r'^[ \t]*#[ \t]*(ifdef|ifndef|if|elif|else|endif)\b[ \t]*(.*)$', re.M)


def _apply_directive(kind, rest, entries, stack):
    """把一条条件指令压入/弹出条件栈；未知指令不影响栈。"""
    if kind == "ifndef":
        parts = rest.split()
        entry = {"name": parts[0] if parts else None, "alive": True}
        entries.append(entry)
        stack.append(entry)
    elif kind in ("ifdef", "if"):
        stack.append({"name": None, "alive": True})
    elif kind == "endif":
        if stack:
            stack.pop()
    elif kind in ("else", "elif"):
        if stack:
            stack[-1]["alive"] = False


def _guarded_entries(code):
    """收集 #ifndef 守卫条目与 #define 记录（含其条件栈路径）。"""
    entries = []   # 所有 #ifndef 守卫条目
    stack = []     # 当前条件栈（每层是 entry dict 或普通占位）
    records = []   # (define_name, tuple(stack_path))
    for line in code.splitlines():
        m = DIRECTIVE_RE.match(line)
        if m:
            _apply_directive(m.group(1), m.group(2).strip(), entries, stack)
            continue
        md = DEFINE_RE.match(line)
        if md:
            records.append((md.group(1), tuple(stack)))
    return entries, records


def _self_defining_guards(entries, records):
    """返回「在自身 #ifndef 分支内定义了自己」的守卫名集合。"""
    self_defining = set()
    for entry in entries:
        gname = entry.get("name")
        if not gname:
            continue
        for dname, path in records:
            if dname == gname and entry in path:
                self_defining.add(gname)
                break
    return self_defining


def _guarded_allowed(records, self_defining):
    """返回处于仍存活的自定义守卫分支内的 #define 名字集合。"""
    allowed = set()
    for dname, path in records:
        for entry in path:
            if entry.get("alive") and entry.get("name") in self_defining:
                allowed.add(dname)
                break
    return allowed


def guarded_define_names(code):
    """返回处于“宿主词汇回退块”内的 #define 名字集合。

    结构规则（不维护文件/宏名清单）：
      * 回退块 = 仍处于 `#ifndef <G>` 的“未定义”分支，且该块内定义了 G 本身
        （宿主已定义则不覆盖、宿主缺失才补的典型词汇兼容形态，如
        `#ifndef __try` 内补 `__try/__catch/__throw_exception_again`）；
      * 同一回退块内的同族词汇宏（如 __catch/__throw_exception_again 跟随
        __try 一起补）一并视为 B 类宿主词汇回退，而不是宏泄漏。
    `#else`/`#elif` 分支（宿主已定义路径）不享受该规则。
    """
    entries, records = _guarded_entries(code)
    return _guarded_allowed(records, _self_defining_guards(entries, records))


# 零容忍：不存在“允许的未定义符号”名单。任何 libstdc++ 扩展/实现符号
# （__gnu_cxx / _GLIBCXX_* / _ZSt* / _ZNSt* 等宿主实现细节）都判 FAIL。
LINK_BANNED_RE = re.compile(r"__gnu_cxx|_GLIBCXX")
LINK_STDIMPL_RE = re.compile(r"^_ZSt|^_ZNSt|^_ZNKSt|^_ZTVNSt")


# 违规分类（任务零容忍口径，不参与 PASS/FAIL 判定，只用于报告/交接）：
#   A = 真实库代码违规（必须修代码，本次只列精确清单）；
#   B = 工具误报/owner 边界（按 owner 路径规则修正 probe，不加 allowlist）；
#   C = 客观未验证（平台/libc++/mingw-w64/MSVC 交叉证据等当前环境无法验证）：
#       明细保留在报告中；默认**登记为 C 类、不计入门禁 FAIL**（task-141：
#       centos6 等无交叉工具链的机器不应因纯环境缺证据挡住验收）；
#       带 --strict-c 时恢复旧行为（C 也计 FAIL，用于有完整交叉环境的机器）。
# CLASS_LABEL 与 Result（逐项 PASS/FAIL + 分类小结）统一取自 gate.results。


def classify_header(rel, name):
    """返回 (kind, ok, hint)。kind ∈ {OWN,STD,C89,C99,PLATFORM,FORBIDDEN}"""
    if name.startswith("cxx14/"):
        return "OWN", True, ""
    if name in STD_CPP98:
        return "STD", True, ""
    if name in STD_C89:
        return "C89", True, ""
    if name in C99_EXT:
        # 只允许在定宽类型头的 owner 目录（回退实现）
        ok = rel.startswith(C99_OWNER_PREFIXES)
        return "C99", ok, "C99 扩展头只允许定宽类型头 owner 目录（platform/compiler、bitset）"
    if (rel, name) in MSVC_ONLY_STD_HEADERS:
        # 已登记的 MSVC 专属 C++11 标准头：B 类（owner 边界），仅此文件此头。
        return "MSVC_STD", True, ""
    if name in FORBIDDEN_HEADERS:
        return "FORBIDDEN", False, "禁止包含编译器/ABI 专有头（本库自声明 ABI）"
    if OS_HEADER_RE.match(name) or name in ("pthread.h", "sched.h",
                                            "unistd.h", "windows.h",
                                            "process.h", "intrin.h"):
        ok = rel.startswith(PLATFORM_OWNER_PREFIXES)
        return "PLATFORM", ok, "平台头只允许出现在平台 owner 目录（detail/platform 后端）"
    # 其它：可能是自带引号头（"shared_ptr.hpp" 形式已按 quote 归 OWN）
    return "UNKNOWN", False, "未分类 include（需登记）"


def _locate_scan_root(repo_root):
    """定位源码根下的 include/cxx14（兼容新/旧布局）。"""
    inc_root = os.path.join(repo_root, "include", "cxx14")
    if not os.path.isdir(inc_root):
        inc_root = os.path.join(repo_root, "src", "include", "cxx14")
    return inc_root


def _load_scan_units(inc_root):
    """一次读取全部头文件（rel/原文/去注释代码），供 S1/S2/S3/GNU 多轮复用。"""
    base = os.path.dirname(inc_root)  # .../include
    units = []
    for path in iter_files(inc_root, (".hpp",)):
        raw = read_text(path)
        units.append((rel_posix(path, base), raw, strip_code(raw)))
    return units


def _scan_includes(units):
    """S1/S5/S6：include 分类与平台/C99 owner 越界收集。"""
    bad_inc, c99_hits, registered_inc = [], [], []
    platform_files = set()
    for rel, raw, _code in units:
        for _ln, name, quote in parse_includes(raw):
            if quote == '"':
                continue  # 同目录相对包含 = 本库
            kind, ok, hint = classify_header(rel, name)
            if kind == "C99":
                c99_hits.append((rel, name))
            if kind == "MSVC_STD":
                registered_inc.append((rel, name))
            if not ok:
                bad_inc.append((rel, name, hint))
            if kind == "PLATFORM":
                platform_files.add(rel)
    return bad_inc, c99_hits, registered_inc, platform_files


def _scan_tokens(units):
    """S2：libstdc++ 专有宏/名字（历史兼容层删除后全仓零容忍）。"""
    bad_tok = []
    for rel, _raw, code in units:
        if rel in GNU_STYLE_OWNERS:
            continue
        for match in BANNED_TOKEN.finditer(code):
            line = code.count("\n", 0, match.start()) + 1
            bad_tok.append((rel, line, match.group(0)))
    return bad_tok


def _scan_macros_unit(rel, code, buckets):
    """S3：单个头文件的 #define 归类（合规/owner/undef 恢复/守卫回退/违规）。"""
    bad_mac, platform_mac, restored_mac, guarded_mac = buckets
    undef_names = set(re.findall(
        r'^[ \t]*#[ \t]*undef[ \t]+([A-Za-z_][A-Za-z0-9_]*)', code, re.M))
    guarded_names = guarded_define_names(code)
    for match in DEFINE_RE.finditer(code):
        name = match.group(1)
        line = code.count("\n", 0, match.start()) + 1
        ok_prefix = (name.startswith("CXX14_")
                     or re.match(r"^_CXX14_[A-Z0-9_]*$", name) is not None)
        if ok_prefix:
            continue
        if rel.startswith(PLATFORM_MACRO_OWNER):
            platform_mac.append((rel, line, name))
        elif name in undef_names:
            restored_mac.append((rel, line, name))
        elif name in guarded_names:
            guarded_mac.append((rel, line, name))
        else:
            bad_mac.append((rel, line, name))


def _scan_macros(units):
    """S3：public 头宏前缀/owner/瞬时词汇桥/宿主词汇回退分类。"""
    buckets = ([], [], [], [])
    for rel, _raw, code in units:
        _scan_macros_unit(rel, code, buckets)
    return buckets


def _scan_builtins(units):
    """收集内建/ABI 数量用于统计报告（不参与通过判定）。"""
    compile_files = []
    for rel, _raw, code in units:
        builtins = len(BUILTIN.findall(code))
        abi = len(ABI_RUNTIME.findall(code))
        if builtins or abi:
            compile_files.append((rel, builtins, abi))
    return compile_files


def _scan_gnu_style(units):
    """S4：本库 GNU 风格设施命中（owner 内外分列）。"""
    gn, gn_owner = [], []
    for rel, _raw, code in units:
        for match in GNU_STYLE_RE.finditer(code):
            line = code.count("\n", 0, match.start()) + 1
            item = (rel, line, match.group(0))
            if rel in GNU_STYLE_OWNERS:
                gn_owner.append(item)
            else:
                gn.append(item)
    return gn, gn_owner


def _report_s1(results, unit_count, bad_inc, registered_inc):
    """S1：include 分类结果登记（含 MSVC 专属标准头 B 类登记输出）。"""
    detail = "%d 个头文件；违规 %d 处" % (unit_count, len(bad_inc))
    if registered_inc:
        detail += ("；B 类登记（MSVC 专属 C++11 标准头，仅限登记对）%d 处：%s"
                   % (len(registered_inc),
                      "；".join("%s -> <%s>" % x for x in registered_inc)))
    results.add("S1 include 分类（UNKNOWN/平台/ABI 头违规）",
                detail, not bad_inc,
                "；".join("%s -> <%s>（%s）" % x for x in bad_inc[:6]),
                klass=("A" if bad_inc else ("B" if registered_inc else None)))
    if registered_inc:
        print("  [B] 已登记 MSVC 专属 C++11 标准头（仅登记对，不放宽其它文件）：%s"
              % "；".join("%s -> <%s>" % x for x in registered_inc))


def _report_s2(results, bad_tok):
    """S2：libstdc++ 专有宏/名字命中登记。"""
    results.add("S2 libstdc++ 专有宏/名字（应为 0）",
                "命中 %d 处" % len(bad_tok), not bad_tok,
                "；".join("%s:%d %s" % x for x in bad_tok[:6]))


def _report_s3(results, bad_mac, platform_mac, restored_mac, guarded_mac):
    """S3：public 头 #define 前缀规则结果登记。"""
    results.add("S3 public 头 #define 一律 CXX14_ 前缀",
                "公共头未恢复的非 CXX14_ 宏 %d 个（A）；平台 owner 宏 %d 个（B）；"
                "同文件 #undef 恢复 %d 个（B）；同名 #ifndef 宿主词汇回退 %d 个（B）"
                % (len(bad_mac), len(platform_mac), len(restored_mac),
                   len(guarded_mac)),
                not bad_mac,
                "；".join("%s:%d %s" % x for x in bad_mac[:12]),
                klass=("A" if bad_mac else "B"))


def _report_s4(results, gn, gn_owner):
    """S4：GNU 风格设施命中登记（零容忍：owner 外一律真实违规）。"""
    results.add("S4 本库 GNU 风格设施（应为 0，禁止信息项掩盖）",
                "owner 隔离层定义/导入 %d 处（B）；owner 外命中 %d 处（A）"
                % (len(gn_owner), len(gn)), not gn,
                "；".join("%s:%d %s" % x for x in gn[:10]),
                klass=("A" if gn else "B"))


def _report_s5(results, platform_files):
    """S5：平台头 owner 目录越界登记。"""
    bad_platform = [rel for rel in platform_files
                    if not rel.startswith(PLATFORM_OWNER_PREFIXES)]
    results.add("S5 平台头只出现在平台 owner 目录",
                "平台头文件 %d 个；越界 %d 个"
                % (len(platform_files), len(bad_platform)),
                not bad_platform, "；".join(bad_platform[:6]))


def _report_s6(results, c99_hits):
    """S6：C99 扩展头 owner 目录越界登记。"""
    bad_c99 = [rel for rel, _name in c99_hits
               if not rel.startswith(C99_OWNER_PREFIXES)]
    results.add("S6 C99 头只在定宽类型头 owner 目录",
                "C99 命中 %d 处；越界 %d 处"
                % (len(c99_hits), len(bad_c99)), not bad_c99,
                "；".join(bad_c99[:6]))


def _print_builtin_stats(compile_files):
    """内建/ABI 使用分布仅作统计打印，不参与通过判定（无放行语义）。"""
    top = sorted(compile_files, key=lambda item: -(item[1] + item[2]))[:5]
    print("\n[统计] 内建/ABI 运行时使用 Top5：" +
          "；".join("%s(builtin=%d,abi=%d)" % item for item in top))


def scan(repo_root, results):
    """S1–S6：include/token/宏/GNU 风格/平台 owner 静态扫描。"""
    inc_root = _locate_scan_root(repo_root)
    if not os.path.isdir(inc_root):
        results.add("S1 头文件扫描", "目录不存在: %s" % inc_root, False)
        return
    units = _load_scan_units(inc_root)
    bad_inc, c99_hits, registered_inc, platform_files = _scan_includes(units)
    bad_tok = _scan_tokens(units)
    bad_mac, platform_mac, restored_mac, guarded_mac = _scan_macros(units)
    gn, gn_owner = _scan_gnu_style(units)
    compile_files = _scan_builtins(units)
    _report_s1(results, len(units), bad_inc, registered_inc)
    _report_s2(results, bad_tok)
    _report_s3(results, bad_mac, platform_mac, restored_mac, guarded_mac)
    _report_s4(results, gn, gn_owner)
    _report_s5(results, platform_files)
    _report_s6(results, c99_hits)
    _print_builtin_stats(compile_files)
    return [rel for rel, _raw, _code in units]


def find_cxx(arg_cxx):
    if arg_cxx:
        return arg_cxx
    for cand in ("g++", "clang++", "c++"):
        for d in os.environ.get("PATH", "").split(os.pathsep):
            if d and os.path.exists(os.path.join(d, cand)):
                return os.path.join(d, cand)
    return "g++"


def run(cmd, cwd=None):
    return _run(cmd, timeout=600, cwd=cwd)


STRICT_FLAGS = ["-std=c++98", "-Wall", "-Wextra", "-pedantic",
                "-fsyntax-only"]


def compile_tu(cxx, inc, body, tmpdir, name, extra=None):
    """把 body 写成 ``tmpdir/name`` 并按统一 C++98 严告警旗标 -fsyntax-only
    编译；返回 (rc, 告警行列表, 全部输出)。S8/S9/S11/S11b 共用同一旗标口径。"""
    tu = os.path.join(tmpdir, name)
    with open(tu, "w", encoding="utf-8") as fp:
        fp.write(body)
    cmd = [cxx] + STRICT_FLAGS + ["-I", inc] + list(extra or []) + [tu]
    rc, out = run(cmd)
    warns = [l for l in out.splitlines() if "warning:" in l]
    return rc, warns, out


def compiler_target(cxx):
    """返回编译器目标三元组（-dumpmachine）；不可用时返回空串。"""
    rc, out = run([cxx, "-dumpmachine"])
    return out.strip() if rc == 0 else ""


def _is_mingw(cxx):
    """是否 MinGW-w64 目标（gcc 三元组含 mingw；clang 为 *-w64-windows-gnu）。"""
    target = compiler_target(cxx).lower()
    return ("mingw" in target or "windows-gnu" in target or "w64" in target)


def classify_link_symbols(uniq, mingw):
    """S7 未定义符号分类：返回 (bad, klass, hint)。

    区分「真实宿主符号泄漏」与「宿主标准库实现差异（C 类未验证）」：
      * ``__gnu_cxx`` / ``_GLIBCXX`` 等 libstdc++ **专有扩展**符号：任何平台
        都是真实违规（A，必须修代码）；
      * 其它 ``_ZSt*`` / ``_ZNSt*`` 标准实现符号：Linux/gcc/clang 上伞头 TU
        应为 0（出现即回归，A）；MinGW-w64 宿主 libstdc++ 的 <string> 内联
        实例化口径不同（gcc16.2 实测：error 模块虚函数体里的 std::string
        构造会引用 _ZNSt7__cxx11...basic_string::_M_create / _ZSt19__throw_
        logic_error），属**宿主实现差异、当前环境无法交叉验证**，登记 C 类
        未验证、不判门禁 FAIL（矩阵 C-6/R33）。
    """
    banned = sorted(set(s for s in uniq if LINK_BANNED_RE.search(s)))
    stdimpl = sorted(set(s for s in uniq if LINK_STDIMPL_RE.search(s)))
    bad = sorted(set(banned + stdimpl))
    if not bad:
        return bad, None, ""
    hint = "；".join(bad[:8])
    if banned:
        return bad, "A", "libstdc++ 专有扩展符号（真实违规）：" + hint
    if mingw:
        return bad, "C", ("MinGW 宿主 libstdc++ 标准实现符号（环境相关，未验证）："
                          + hint)
    return bad, "A", "宿主标准库实现符号（真实违规）：" + hint


def link_check(repo_root, cxx, results, tmpdir):
    inc = os.path.join(repo_root, "include")
    tu = os.path.join(tmpdir, "std_deps_link.cpp")
    open(tu, "w").write("#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n")
    obj = os.path.join(tmpdir, "std_deps_link.o")
    rc, out = run([cxx, "-std=c++98", "-O2", "-I", inc, "-c", tu, "-o", obj])
    if rc != 0:
        results.add("S6 link-check 编译伞头 TU", "rc=%d" % rc, False, out[:400])
        return
    nm = "nm"
    rc, out = run([nm, "-u", obj])
    if rc != 0:
        results.add("S6 link-check nm", "nm 不可用：%s" % out[:200], False)
        return
    syms = []
    for line in out.splitlines():
        parts = line.split()
        if parts:
            syms.append(parts[-1].split("@")[0])
    uniq = sorted(set(syms))
    all_bad, klass, hint = classify_link_symbols(uniq, _is_mingw(cxx))
    detail = "未定义符号 %d 个；扩展/实现符号 %d 个" % (len(uniq), len(all_bad))
    if klass == "C":
        detail += "（C 类未验证：宿主实现差异，不计门禁 FAIL）"
    results.add("S7 伞头 TU 不引入 libstdc++ 扩展/实现符号（nm -u）",
                detail, not all_bad, hint, klass=klass)


def detect_libstdcxx(cxx, tmpdir):
    tu = os.path.join(tmpdir, "detect.cpp")
    open(tu, "w").write("#include <string>\nint main() { return 0; }\n")
    obj = os.path.join(tmpdir, "detect.o")
    rc, out = run([cxx, "-std=c++98", "-c", tu, "-o", obj])
    if rc != 0:
        return False
    rc, out = run(["nm", "-u", obj])
    if rc == 0 and ("_ZNSs" in out or "_ZNSt" in out or "__cxx" in out):
        return True
    # 用预定义宏再判一次：<string> 里定义了 __GLIBCXX__
    tu2 = os.path.join(tmpdir, "detect2.cpp")
    open(tu2, "w").write(
        "#include <string>\n"
        "#if defined(__GLIBCXX__)\n"
        "int libstdcxx_marker = 1;\n"
        "#else\n"
        "int libstdcxx_marker = 0;\n"
        "#endif\n")
    rc, out = run([cxx, "-std=c++98", "-E", tu2, "-o", "-"])
    return rc == 0 and "int libstdcxx_marker = 1;" in out


def hostile_check(repo_root, cxx, results, tmpdir):
    """与宿主 libstdc++ 内部头双向共存：0 警告 0 错误。"""
    inc = os.path.join(repo_root, "include")
    cases = [
        ("<bits/gthr.h>", "bits/gthr.h"),
        ("<bitset>", "bitset"),
        ("<ext/atomicity.h>", "ext/atomicity.h"),
        ("<tr1/memory>", "tr1/memory"),
        ("<string>", "string"),
        ("<vector>", "vector"),
    ]
    fails = []
    for shown, inc_name in cases:
        for order in ("before", "after"):
            name = "hostile_%s_%s.cpp" % (re.sub(r"\W", "_", inc_name), order)
            tu = os.path.join(tmpdir, name)
            body = ("#include <%s>\n#include <cxx14/cxx14.hpp>\n"
                    "int main() { return 0; }\n" % inc_name) if order == "before" \
                else ("#include <cxx14/cxx14.hpp>\n#include <%s>\n"
                      "int main() { return 0; }\n" % inc_name)
            open(tu, "w").write(body)
            obj = os.path.join(tmpdir, name + ".o")
            rc, out = run([cxx, "-std=c++98", "-Wall", "-Wextra", "-pedantic",
                           "-I", inc, "-c", tu, "-o", obj])
            warns = [l for l in out.splitlines() if "warning:" in l]
            if rc != 0 or warns:
                fails.append("%s(%s): rc=%d warn=%d %s" %
                             (shown, order, rc, len(warns),
                              (warns[:2] or out.splitlines()[:2])))
    results.add("S7 与宿主 libstdc++ 内部头双向共存（0 警告 0 错误）",
                "用例 %d 个；失败 %d 个" % (len(cases) * 2, len(fails)),
                not fails, "；".join(fails[:4]))


def degraded_compile_checks(repo_root, cxx, results, tmpdir):
    """平台/特性退化编译（S8/S9）：确保可移植性退化路径不被回归破坏。"""
    inc = os.path.join(repo_root, "include")
    cases = [
        ("S8 平台退化（GTHREAD_SINGLE + NO_POSIX）",
         "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n",
         ["-DCXX14_GTHREAD_SINGLE", "-DCXX14_PLATFORM_NO_POSIX"]),
        ("S9 特性退化（-fno-rtti）",
         "#include <cxx14/cxx14.hpp>\nint main() { return 0; }\n",
         ["-fno-rtti"]),
        ("S9 特性退化（CXX14_HAS_ITANIUM_EH=0 下 error 模块）",
         "#include <cxx14/error/error.hpp>\nint main() { return 0; }\n",
         ["-DCXX14_HAS_ITANIUM_EH=0"]),
    ]
    for label, body, extra in cases:
        name = "degraded_" + re.sub(r"\W+", "_", label)[:40] + ".cpp"
        rc, warns, out = compile_tu(cxx, inc, body, tmpdir, name, extra)
        results.add(label, "rc=%d warn=%d" % (rc, len(warns)),
                    rc == 0 and not warns,
                    (warns[:2] or out.splitlines()[:2]) and "；".join(
                        (warns[:2] or out.splitlines()[:2])))
    return


S12_VOLATILE_FILES = (
    "cxx14/atomic/atomic.hpp",
    "cxx14/detail/atomic/atomic_futex.hpp",
    "cxx14/smart_ptr/shared_ptr_atomic.hpp",
    "cxx14/concurrency/future.hpp",
    "cxx14/concurrency/shared_mutex.hpp",
    "cxx14/concurrency/mutex.hpp",
    "cxx14/concurrency/thread.hpp",
    "cxx14/concurrency/condition_variable.hpp",
)

S12_NEGATIVES = (
    ("传 order 实参",
     '#include <cxx14/atomic/atomic.hpp>\n'
     'int main() { cxx14::atomic<int> __a; '
     '(void)__a.load(cxx14::memory_order_seq_cst); return 0; }\n',
     ("memory_order", "no matching", "too many arguments", "not a member")),
    ("volatile 原子对象",
     '#include <cxx14/atomic/atomic.hpp>\n'
     'int main() { volatile cxx14::atomic<int> __a; '
     '(void)__a.load(); return 0; }\n',
     ("volatile", "discards qualifiers", "no matching", "deleted")),
    ("explicit 函数",
     '#include <cxx14/atomic/atomic.hpp>\n'
     'int main() { cxx14::atomic<int> __a; '
     'cxx14::atomic_load_explicit(&__a, '
     'cxx14::memory_order_seq_cst); return 0; }\n',
     ("explicit", "memory_order", "not a member", "was not declared")),
    ("公开 fence",
     '#include <cxx14/atomic/atomic.hpp>\n'
     'int main() { cxx14::atomic_thread_fence(); '
     'cxx14::atomic_signal_fence(); return 0; }\n',
     ("fence", "not a member", "was not declared", "no matching")),
)

S12_POSITIVE_SOURCE = (
    "#include <cstdio>\n"
    "#include <cxx14/atomic/atomic.hpp>\n"
    "int main()\n"
    "{\n"
    "  cxx14::atomic<int> __i; __i.store(1);\n"
    "  if (__i.load() != 1) return 2;\n"
    "  if (__i.exchange(2) != 1 || __i.load() != 2) return 3;\n"
    "  int __e = 2; if (!__i.compare_exchange_strong(__e, 3) "
    "|| __i.load() != 3) return 4;\n"
    "  __i.fetch_add(2); __i.fetch_sub(1); if (__i.load() != 4) return 5;\n"
    "  cxx14::atomic_flag __f; if (__f.test_and_set()) return 6; __f.clear();\n"
    "  int __arr[2] = {0, 0}; cxx14::atomic<int*> __p(&__arr[0]);\n"
    "  __p.fetch_add(1); if (__p.load() != &__arr[1]) return 7;\n"
    "  (void)cxx14::atomic_is_lock_free(&__i);\n"
    "  std::printf(\"SINGLE_ORDER_OK %d\\n\", __i.load());\n"
    "  return 0;\n"
    "}\n")


def _volatile_hits(inc, rel):
    """S12a：指定文件里词边界匹配的 volatile 命中（零容忍，无按行放行）。

    词边界匹配保证 ``remove_volatile`` 等标识符不是 volatile 关键字，
    旧实现用子串 "volatile" 会误报（B 类工具误报）。
    """
    path = os.path.join(inc, rel)
    if not os.path.isfile(path):
        return []
    code = strip_code(open(path, encoding="utf-8", errors="replace").read())
    return ["%s:%d volatile" % (rel, lineno)
            for lineno, line in enumerate(code.splitlines(), 1)
            if re.search(r"\bvolatile\b", line)]


def _s12_static_scan(inc, inc_root):
    """S12a：静态扫描 memory_order/explicit/fence 与指定文件 volatile。"""
    banned_pat = re.compile(
        r"\bmemory_order[A-Za-z_]*\b|\batomic_[a-z_]+_explicit\b|"
        r"\batomic_thread_fence\b|\batomic_signal_fence\b")
    all_headers = iter_files(inc_root, (".hpp",))
    static_bad = []
    for path in all_headers:
        rel = rel_posix(path, inc)
        code = strip_code(read_text(path))
        for match in banned_pat.finditer(code):
            line = code.count("\n", 0, match.start()) + 1
            static_bad.append("%s:%d %s" % (rel, line, match.group(0)))
    for rel in S12_VOLATILE_FILES:
        static_bad.extend(_volatile_hits(inc, rel))
    return all_headers, static_bad


def _s12_negative_reason(name, rc, out, hints):
    """S12b：单条负向用例判定；None = 按预期失败，否则返回违例说明。"""
    if rc == 0:
        return "%s：居然编译通过" % name
    if any(hint in out for hint in hints):
        return None
    return "%s：失败原因不符（%s）" % (name, out.splitlines()[-1][:80])


def _s12_negatives(cxx, inc, tmpdir):
    """S12b：负向编译用例（order/volatile/explicit/fence 必须失败）。"""
    neg_bad = []
    for name, body, hints in S12_NEGATIVES:
        tu = os.path.join(tmpdir, "s12_neg_%d.cpp" % len(neg_bad))
        open(tu, "w").write(body)
        rc, out = run([cxx, "-std=c++98", "-fsyntax-only", "-I", inc, tu])
        reason = _s12_negative_reason(name, rc, out, hints)
        if reason:
            neg_bad.append(reason)
    return neg_bad


def _s12_positive(cxx, inc, tmpdir, results):
    """S12c：新 API 正向冒烟（编译+链接+运行）。"""
    src = os.path.join(tmpdir, "s12_positive.cpp")
    open(src, "w").write(S12_POSITIVE_SOURCE)
    exe = os.path.join(tmpdir, "s12_positive")
    rc, out = run([cxx, "-std=c++98", "-I", inc, src, "-o", exe, "-pthread"])
    if rc != 0:
        results.add("S12c 新 API 正向冒烟", "编译/链接失败 rc=%d" % rc,
                    False, out[:400])
        return
    rc, out = run([exe])
    ok = rc == 0 and "SINGLE_ORDER_OK 4" in out
    results.add("S12c 新 API 正向冒烟（原子/flag/指针）",
                "运行 rc=%d" % rc, ok, (out or "")[:300])


def single_order_check(repo_root, cxx, results, tmpdir):
    """S12：原子层「单一内存序 seq_cst + 去 volatile」政策门禁。

    政策（用户 2026-12-01 决策 v1）：原子模块只提供 seq_cst 语义，删除
    memory_order 类型/全部 order 形参/全部 *_explicit 函数/volatile 原子接口/
    公开 fence。本检查三部分：
      1) 静态：头文件中不得出现 memory_order* 标识符、atomic_*_explicit 名称、
         atomic_thread_fence/atomic_signal_fence；指定并发/原子文件中不得出现
         volatile（零容忍：不存在 __asm__/remove_volatile/addressof 等按行放行）；
      2) 负向编译：传 order 实参 / volatile 原子对象 / explicit 函数 / fence
         必须编译失败；
      3) 正向：新 API 冒烟程序编译、链接、运行通过。
    """
    inc = os.path.join(repo_root, "include")
    inc_root = os.path.join(inc, "cxx14")
    label = "S12 原子层单序 seq_cst + 无 volatile（静态/负向/正向）"
    if not os.path.isdir(inc_root):
        results.add(label, "找不到 %s" % inc_root, False)
        return
    all_headers, static_bad = _s12_static_scan(inc, inc_root)
    results.add("S12a 静态扫描（memory_order/explicit/fence/volatile=0）",
                "头文件 %d 个；违例 %d 处（词边界匹配，remove_volatile 等标识符不误报）"
                % (len(all_headers), len(static_bad)),
                not static_bad, "；".join(static_bad[:6]),
                klass=("A" if static_bad else "B"))
    neg_bad = _s12_negatives(cxx, inc, tmpdir)
    results.add("S12b 负向编译（order/volatile/explicit/fence 必须失败）",
                "用例 %d 个；违例 %d 个" % (len(S12_NEGATIVES), len(neg_bad)),
                not neg_bad, "；".join(neg_bad[:4]))
    _s12_positive(cxx, inc, tmpdir, results)


def header_selfcontained_check(repo_root, cxx, results, tmpdir):
    """S11：逐头自足性——每个 .hpp 单独 include 编译必须 0 警告 0 错误。

    范围：include/cxx14/**/*.hpp（含 detail 内部头）。检查头是否漏包含
    自己用到的依赖（历史上 condition_variable 漏 mutex、uses_allocator 漏
    addressof 所在头，只有包含顺序正确时才编过；跨标准库/包含顺序变化即暴露）。
    """
    inc_root = os.path.join(repo_root, "include", "cxx14")
    base = os.path.dirname(inc_root)
    headers = [rel_posix(p, base) for p in iter_files(inc_root, (".hpp",))]
    bad = []
    unverified = []
    for rel in sorted(headers):
        if rel in WINDOWS_HEADERS:
            continue  # 由 S11b 的 mingw-w64 交叉编译给真实结果
        rc, warns, out = compile_tu(
            cxx, os.path.join(repo_root, "include"),
            "#include <%s>\nint main() { return 0; }\n" % rel,
            tmpdir, "header_selfcontained.cpp")
        if rc != 0 or warns:
            errs = [l for l in out.splitlines() if "error:" in l][:1]
            text = "%s(rc=%d,w=%d)%s" % (rel, rc, len(warns),
                                         (" " + errs[0]) if errs else "")
            # 平台专属后端头在非目标宿主编译必然命中本头的 #error 平台守卫：
            # 这是客观未验证（C），不是“不自足”（A）。保持 FAIL，不得 PASS。
            intentional = (rc != 0 and not warns
                           and "error: #error" in out
                           and rel.startswith(PLATFORM_OWNER_PREFIXES))
            if intentional:
                unverified.append(text)
            else:
                bad.append(text)
    detail = ("检查 %d 个头文件；不自足 %d 个（A）；"
              "平台专属头未验证 %d 个（C，保持 FAIL）"
              % (len(headers), len(bad), len(unverified)))
    hint = ""
    if bad:
        hint += "不自足(A)：" + "；".join(bad[:6])
    if unverified:
        hint += (" | 平台专属未验证(C)：" + "；".join(unverified[:6]))
    results.add("S11 每个头文件自足（单头 include 编译，零跳过）",
                detail, not bad and not unverified, hint,
                klass=("A" if bad else ("C" if unverified else None)))
    # Windows 专属头：mingw-w64 目标真实编译（无编译器/编译器报错均明确 FAIL）
    _windows_cross_check(repo_root, results, tmpdir)


def _find_mingw_cxx():
    explicit = os.environ.get("CXX14_MINGW_GXX", "")
    if explicit and os.path.isfile(explicit) and os.access(explicit, os.X_OK):
        return explicit
    for name in ("x86_64-w64-mingw32-g++", "x86_64-w64-mingw32-g++-posix",
                 "x86_64-w64-mingw32-g++-win32"):
        path = shutil.which(name)
        if path:
            return path
    return None


def _first_error_line(out):
    """返回编译输出中的首条 error 行；没有则返回空串。"""
    errors = [line for line in out.splitlines() if "error:" in line][:1]
    return errors[0] if errors else ""


def _cross_row(rel, rc, warns, out):
    """S11b：单个 Windows 头 mingw 交叉编译结果分类行。"""
    guard = rc != 0 and not warns and "error: #error" in out
    if rc == 0 and not warns:
        state = "PASS"
    elif guard:
        state = "UNVERIFIED"
    elif rc == 0:
        state = "WARN"
    else:
        state = "FAIL"
    first = warns[0] if warns else _first_error_line(out)
    return (rel, state, rc, len(warns), first)


def _mingw_extra_flags():
    """解析 CXX14_MINGW_FLAGS 指定的额外交叉编译旗标。"""
    raw_flags = os.environ.get("CXX14_MINGW_FLAGS", "")
    if not raw_flags:
        return []
    import shlex
    return shlex.split(raw_flags)


def _windows_cross_check(repo_root, results, tmpdir):
    """S11b：用 mingw-w64 目标实际编译 3 个 Windows OS 专属头。

    （MSVC 编译器专属头 msvc_atomic.hpp 由 S11c 的 MSVC 原生验证负责：
     mingw-w64 的 <intrin.h> 缺 `_InterlockedExchange8` 等 MSVC 内建，按设计无法编译它。）

    真实结果分类（未验证=FAIL，不 PASS）：
      * 编译通过且 0 告警：PASS；
      * 编译通过但有告警：FAIL（记录告警原文）；
      * 命中平台守卫 #error：未验证=FAIL；
      * 无 mingw 编译器：未验证=FAIL（给出安装/环境变量契约）。
    """
    cxx = _find_mingw_cxx()
    label = "S11b Windows OS 专属头 mingw-w64 交叉编译（真实结果，未验证=FAIL）"
    if not cxx:
        results.add(label, "未验证（C）：找不到 x86_64-w64-mingw32-g++；"
                    "请安装 mingw-w64 或设 CXX14_MINGW_GXX", False, klass="C")
        return
    extra = _mingw_extra_flags()
    inc = os.path.join(repo_root, "include")
    rows = []
    for rel in WINDOWS_OS_HEADERS:
        rc, warns, out = compile_tu(
            cxx, inc, "#include <%s>\nint main() { return 0; }\n" % rel,
            tmpdir, "win_cross.cpp", extra)
        rows.append(_cross_row(rel, rc, warns, out))
    bad = [row for row in rows if row[1] in ("WARN", "FAIL")]
    unverified = [row for row in rows if row[1] == "UNVERIFIED"]
    detail = ("mingw=%s；3 头：PASS %d、告警 %d、未验证 %d、失败 %d"
              % (cxx, sum(1 for row in rows if row[1] == "PASS"),
                 sum(1 for row in rows if row[1] == "WARN"),
                 len(unverified), sum(1 for row in rows if row[1] == "FAIL")))
    hint = "；".join("%s=%s(rc=%d,w=%d)%s" %
                     (row[0].split("/")[-1], row[1], row[2], row[3],
                      (" " + row[4][:120]) if row[4] else "") for row in rows)
    results.add(label, detail, not bad and not unverified, hint,
                klass=("C" if unverified and not bad else ("A" if bad else None)))


# ---------------------------------------------------------------------------
# S11c：MSVC 编译器专属头的真实验证
# ---------------------------------------------------------------------------
def _find_msvc_cxx():
    """找可用的 MSVC 兼容编译器（cl.exe / clang-cl）用于真实验证。"""
    explicit = os.environ.get("CXX14_MSVC_CXX", "")
    if explicit:
        p = shutil.which(explicit) or (explicit if os.path.isfile(explicit) else None)
        if p:
            return p
    for name in ("cl", "cl.exe", "clang-cl", "clang-cl.exe"):
        p = shutil.which(name)
        if p:
            return p
    return None


def _sha256_file(path):
    import hashlib
    h = hashlib.sha256()
    with open(path, "rb") as f:
        h.update(f.read())
    return h.hexdigest()


def _msvc_toolchain_usable(cxx, tmpdir):
    """判断找到的 cl/clang-cl 是否具备**可用的 MSVC 标准库**。

    Linux 上的 clang-cl（LLVM 自带）能识别 /nologo 但找不到 MSVC 的 <cstddef>，
    用它验证 msvc_atomic 只会得到 "file not found" 的假失败 —— 必须视为不可用并
    回落到原生证据路径，否则会把"环境缺头"误报成 A 类真实违规。
    """
    tu = os.path.join(tmpdir, "msvc_usable.cpp")
    open(tu, "w", encoding="utf-8").write(
        "#include <cstddef>\nint main() { return 0; }\n")
    base = os.path.basename(cxx).lower()
    if base.startswith("cl"):
        cmd = [cxx, "/nologo", "/std:c++14", "/EHsc", "/c", "/Fo"
               + os.path.join(tmpdir, "msvc_usable.obj"), tu]
    else:
        cmd = [cxx, "-fsyntax-only", tu]
    rc, _out = run(cmd)
    return rc == 0


def _msvc_evidence_path(repo_root):
    """证据文件与本脚本同目录（tools/），不依赖 --repo 的新/旧布局。"""
    return os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        MSVC_EVIDENCE_NAME)


def _compile_msvc_header(cxx, repo_root, rel, tmpdir):
    """用 MSVC 兼容编译器编译一个专属头；返回 (rc, warning 数, 首条消息)。"""
    tu = os.path.join(tmpdir, "msvc_head.cpp")
    open(tu, "w", encoding="utf-8").write(
        "#include <%s>\nint main() { return 0; }\n" % rel)
    inc = os.path.join(repo_root, "include")
    base = os.path.basename(cxx).lower()
    if base.startswith("cl"):
        # cl.exe / clang-cl：MSVC 前端
        obj = os.path.join(tmpdir, "msvc_head.obj")
        cmd = [cxx, "/nologo", "/std:c++14", "/EHsc", "/W4", "/c",
               "/I", inc, "/Fo" + obj, tu]
    else:
        cmd = [cxx, "-std=c++98", "-Wall", "-Wextra", "-pedantic",
               "-fsyntax-only", "-I", inc, tu]
    rc, out = run(cmd)
    warns = [l for l in out.splitlines() if " warning " in l or "warning:" in l]
    errs = [l for l in out.splitlines() if "error" in l.lower()][:1]
    msg = (warns[0] if warns else (errs[0] if errs else ""))[:200]
    return rc, len(warns), msg


def record_msvc_evidence(repo_root):
    """在装有 MSVC 的机器上录制原生编译证据（逐头 sha256 绑定）。"""
    import platform as _platform
    import time as _time
    cxx = _find_msvc_cxx()
    if not cxx:
        print("录制失败（C）：找不到 MSVC 编译器（cl / clang-cl）；"
              "可用 CXX14_MSVC_CXX 指定路径")
        return 1
    tmpdir = tempfile.mkdtemp(prefix="cxx14_msvc_evidence_")
    rec = {"machine": _platform.node(), "compiler": cxx,
           "recorded_at": _time.strftime("%Y-%m-%dT%H:%M:%S%z"),
           "headers": {}}
    rc_all = 0
    for rel in WINDOWS_MSVC_HEADERS:
        rc, nwarn, msg = _compile_msvc_header(cxx, repo_root, rel, tmpdir)
        ok = (rc == 0 and nwarn == 0)
        rec["headers"][rel] = {
            "sha256": _sha256_file(os.path.join(repo_root, "include", rel)),
            "result": "pass" if ok else "fail",
            "rc": rc, "warnings": nwarn, "detail": msg,
        }
        print("  %-60s rc=%d warn=%d %s" % (rel, rc, nwarn, msg))
        rc_all = rc_all or (0 if ok else 1)
    out = _msvc_evidence_path(repo_root)
    if os.path.dirname(out):
        os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, "w", encoding="utf-8").write(
        json.dumps(rec, ensure_ascii=False, indent=2) + "\n")
    print("证据已写出：%s" % out)
    return rc_all


def _msvc_native_result(cxx, repo_root, tmpdir):
    """S11c 原生路径：编译全部 MSVC 专属头，返回 (detail, hint, ok)。"""
    rows = []
    for rel in WINDOWS_MSVC_HEADERS:
        rc, nwarn, msg = _compile_msvc_header(cxx, repo_root, rel, tmpdir)
        rows.append((rel, rc == 0 and nwarn == 0,
                     "rc=%d,w=%d%s" % (rc, nwarn, (" " + msg) if msg else "")))
    bad = [row for row in rows if not row[1]]
    detail = "原生编译器=%s；%d 头：PASS %d、失败 %d" % (
        os.path.basename(cxx), len(WINDOWS_MSVC_HEADERS),
        sum(1 for row in rows if row[1]), len(bad))
    hint = "；".join("%s(%s)" % (row[0].split("/")[-1], row[2])
                    for row in (bad or rows))
    return detail, hint, not bad


def _msvc_evidence_findings(ev, repo_root):
    """S11c 证据路径：逐头比对 sha256 与录制结果，返回 (stale, missing, fails)。"""
    stale, missing, fails = [], [], []
    for rel in WINDOWS_MSVC_HEADERS:
        item = (ev.get("headers") or {}).get(rel)
        if not item:
            missing.append(rel)
            continue
        try:
            current = _sha256_file(os.path.join(repo_root, "include", rel))
        except OSError:
            missing.append(rel)
            continue
        if item.get("sha256") != current:
            stale.append(rel)
        elif item.get("result") != "pass":
            fails.append(rel)
    return stale, missing, fails


def _msvc_evidence_parts(stale, missing, fails):
    """S11c 证据路径：把 stale/missing/fails 转成人类可读的明细片段。"""
    parts = []
    if stale:
        parts.append("证据过期（头内容已变，请重新录制）："
                     + ",".join(os.path.basename(x) for x in stale))
    if missing:
        parts.append("证据缺项：" + ",".join(os.path.basename(x) for x in missing))
    if fails:
        parts.append("录制结果为失败：" + ",".join(os.path.basename(x) for x in fails))
    return parts


def _msvc_evidence_check(repo_root, results, label):
    """S11c 证据路径：缺失/损坏/过期/失败分别登记，ok 时放行。"""
    ev_path = _msvc_evidence_path(repo_root)
    if not os.path.isfile(ev_path):
        results.add(label,
                    "未验证（C）：本机无 MSVC，且缺少 %s；请在装有 MSVC 的机器上运行 "
                    "`python3 tools/probe_std_deps.py --record-msvc-evidence`"
                    % os.path.basename(ev_path), False, klass="C")
        return
    try:
        ev = json.load(open(ev_path, encoding="utf-8"))
    except Exception as exc:  # noqa: BLE001 - 证据损坏一律判 C
        results.add(label, "未验证（C）：证据文件无法解析：%s" % exc, False, klass="C")
        return
    stale, missing, fails = _msvc_evidence_findings(ev, repo_root)
    ok = not (stale or missing or fails)
    detail = "原生 MSVC 证据：%s / %s / %s；sha256 校验 %d/%d" % (
        ev.get("machine", "?"), os.path.basename(str(ev.get("compiler", "?"))),
        ev.get("recorded_at", "?"),
        len(WINDOWS_MSVC_HEADERS) - len(stale) - len(missing),
        len(WINDOWS_MSVC_HEADERS))
    hint = "；".join(_msvc_evidence_parts(stale, missing, fails))
    results.add(label, detail, ok, hint, klass=(None if ok else "C"))


def _msvc_native_check(repo_root, results, tmpdir):
    """S11c：MSVC 编译器专属头的真实验证（原生 MSVC，或已录制的原生证据）。"""
    label = "S11c MSVC 专属头原生编译（cl/clang-cl 或原生证据，未验证=FAIL）"
    cxx = _find_msvc_cxx()
    if cxx and not _msvc_toolchain_usable(cxx, tmpdir):
        cxx = None
    if cxx:
        detail, hint, ok = _msvc_native_result(cxx, repo_root, tmpdir)
        results.add(label, detail, ok, hint, klass=("A" if not ok else None))
        return
    _msvc_evidence_check(repo_root, results, label)


LIBCXX_SMOKE_SOURCE = (
    "#include <cstdio>\n"
    "#include <string>\n"
    "#include <cxx14/cxx14.hpp>\n"
    "int main()\n"
    "{\n"
    "  cxx14::shared_ptr<int> p(new int(41));\n"
    "  cxx14::vector<int> v; v.push_back(1);\n"
    "  cxx14::bitset<8> b; b.set(2);\n"
    "  cxx14::mutex m; m.lock(); m.unlock();\n"
    "  cxx14::exception_ptr ep;\n"
    "  try { throw std::runtime_error(\"x\"); } catch (...) "
    "{ ep = cxx14::current_exception(); }\n"
    "  if (!p || v.size() != 1 || b.count() != 1) return 2;\n"
    "  if (!ep || ep.CXX14_EXCEPTION_TYPE_CXA() != "
    "&typeid(std::runtime_error)) return 3;\n"
    "  std::printf(\"LIBCXX_CROSS_OK %d\\n\", *p);\n"
    "  return 0;\n"
    "}\n")


def _find_libcxx_root():
    """定位 libc++ 前缀：优先 CXX14_LIBCXX_ROOT，其次系统安装位置。"""
    root = os.environ.get("CXX14_LIBCXX_ROOT", "")
    if root:
        return root
    # 系统安装的 libc++（/usr/include/c++/v1 + 运行时库）直接可用；否则
    # 必须显式给 CXX14_LIBCXX_ROOT（解包前缀），不能静默 PASS。
    for cand in ("/", "/usr", "/usr/local"):
        if (os.path.isdir(os.path.join(cand, "usr", "include", "c++", "v1"))
                or os.path.isdir(os.path.join(cand, "include", "c++", "v1"))):
            return cand
    return ""


def _find_clang_cxx():
    """在 PATH 中查找 clang++/clang（libc++ 交叉验证的驱动）。"""
    for cand in ("clang++", "clang"):
        for directory in os.environ.get("PATH", "").split(os.pathsep):
            if directory and os.path.exists(os.path.join(directory, cand)):
                return os.path.join(directory, cand)
    return None


def _find_libcxx_libdir(root):
    """在 libc++ 前缀下查找含 libc++.so* 的库目录；找不到返回 None。"""
    libdirs = []
    for base in ("usr/lib/llvm-*/lib", "usr/lib/x86_64-linux-gnu",
                 "usr/lib64", "usr/lib"):
        libdirs.extend(glob.glob(os.path.join(root, base)))
    for directory in libdirs:
        if glob.glob(os.path.join(directory, "libc++.so*")):
            return directory
    return None


def _libcxx_run_smoke(results, label, cxx, inc, libdir, tmpdir):
    """S10：编译并运行 libc++ 交叉冒烟程序（含 exception_ptr/mutex/vector）。"""
    src = os.path.join(tmpdir, "libcxx_cross.cpp")
    open(src, "w").write(LIBCXX_SMOKE_SOURCE)
    exe = os.path.join(tmpdir, "libcxx_cross")
    repo_inc = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(
        __file__))), "include")
    cmd = [cxx, "-std=c++98", "-stdlib=libc++", "-nostdinc++",
           "-I", inc, "-I", repo_inc, src,
           "-L", libdir, "-Wl,-rpath," + libdir, "-lc++abi", "-pthread",
           "-o", exe]
    rc, out = run(cmd)
    if rc != 0:
        results.add(label, "编译/链接失败 rc=%d" % rc, False, out[:500])
        return
    rc, out = run([exe])
    ok = rc == 0 and "LIBCXX_CROSS_OK 41" in out
    results.add(label, "libc++ 运行冒烟（含 exception_ptr/mutex/vector/bitset）",
                ok, (out or "")[:300])


def libcxx_cross_check(results, tmpdir):
    """S10：libc++/libc++abi 交叉验证（可选，CXX14_LIBCXX_ROOT 指定前缀）。

    libc++ 头/库不是系统安装也能验证：把 libc++-dev / libc++1 的 .deb 用
    dpkg-deb -x 解包到某前缀后，设置 CXX14_LIBCXX_ROOT=<前缀> 即可。
    该检查用 clang++（唯一支持 -stdlib=libc++ 的驱动）编译一个冒烟程序并运行。
    """
    label = "S10 libc++/libc++abi 交叉验证（真实结果，未验证=FAIL）"
    root = _find_libcxx_root()
    if not root or not os.path.isdir(root):
        results.add(label, "未验证（C）：未设置 CXX14_LIBCXX_ROOT 且系统无 "
                    "libc++ 头；libc++/libc++abi 交叉编译未执行，保持 FAIL",
                    False, klass="C")
        return
    cxx = _find_clang_cxx()
    if not cxx:
        results.add(label, "未验证（C）：找不到 clang++，libc++ 交叉编译未执行，"
                    "保持 FAIL", False, klass="C")
        return
    inc = os.path.join(root, "usr", "include", "c++", "v1")
    libdir = _find_libcxx_libdir(root)
    if not (os.path.isdir(inc) and libdir):
        results.add(label, "未验证（C）：%s 下找不到 libc++ 头/库，保持 FAIL"
                    % root, False, "需要 libc++-*-dev 与 libc++1 解包",
                    klass="C")
        return
    _libcxx_run_smoke(results, label, cxx, inc, libdir, tmpdir)


def _selftest_tree(tmp):
    """构造 selftest 合成树：违规树 + 各类 owner/正例/反例头文件。"""
    inc = os.path.join(tmp, "include", "cxx14")
    os.makedirs(os.path.join(inc, "demo"))
    with open(os.path.join(inc, "demo", "bad.hpp"), "w", encoding="utf-8") as fh:
        fh.write("#include <pthread.h>\n"
                 "#include <cxx14/detail/platform/detect.hpp>\n"
                 "#define nullptr 0\n"
                 "#define CXX14_OK 1\n"
                 "static inline void f() { __asm__ __volatile__(\"nop\"); }\n")
    os.makedirs(os.path.join(inc, "detail", "platform", "compiler"))
    with open(os.path.join(inc, "detail", "platform", "compiler", "ok.hpp"),
              "w", encoding="utf-8") as fh:
        fh.write("#include <pthread.h>\nstatic int x;\n")
    # 已登记 MSVC 专属头例外（B 类）正/反例：仅放行确切的
    # (atomic_backend.hpp, <atomic>) 登记对；其它文件的同名 <atomic>
    # 必须仍是 UNKNOWN/FAIL（证明例外不放宽）。
    with open(os.path.join(inc, "detail", "platform", "compiler",
                           "atomic_backend.hpp"), "w",
              encoding="utf-8") as fh:
        fh.write("#include <atomic>\nstatic int ab_marker;\n")
    with open(os.path.join(inc, "demo", "atomic_leak.hpp"), "w",
              encoding="utf-8") as fh:
        fh.write("#include <atomic>\n")
    # 平台层 compat 目录的旧名别名仍按平台 owner 规则放行（与 S4 无关）。
    os.makedirs(os.path.join(inc, "detail", "platform", "compat"))
    with open(os.path.join(inc, "detail", "platform", "compat",
                           "raw_names.hpp"), "w", encoding="utf-8") as fh:
        fh.write("#define __compat_alias CXX14_OK\n")
    # S4 反例：任何头（含 detail/）使用 GNU 风格设施都必须判真实违规（A）。
    with open(os.path.join(inc, "demo", "uses_gnu.hpp"),
              "w", encoding="utf-8") as fh:
        fh.write("namespace cxx14 { namespace demo {\n"
                 "typedef __gnu_cxx::__mutex mutex_alias;\n} }\n")
    # S3 正例：公共头里的瞬时词汇桥（同文件稍后 #undef 恢复）不算泄漏。
    with open(os.path.join(inc, "demo", "restored_vocab.hpp"),
              "w", encoding="utf-8") as fh:
        fh.write("#define __restored_vocab 1\n"
                 "static int restored_vocab_marker;\n"
                 "#undef __restored_vocab\n")
    # S3 正例：同名 #ifndef 守卫的宿主词汇回退（宿主缺失才补）。
    with open(os.path.join(inc, "demo", "guarded_vocab.hpp"),
              "w", encoding="utf-8") as fh:
        fh.write("#ifndef __host_vocab_fallback\n"
                 "# define __host_vocab_fallback 1\n"
                 "#endif\n")


def _selftest_cases(results):
    """selftest 断言矩阵：违规必须 FAIL；owner/登记/恢复规则不得误报。"""
    rows = {row["item"]: row for row in results.rows}
    cases = [
        ("违规树：S1 平台头越界必须 FAIL",
         rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["ok"] is False),
        ("违规树：S3 非 CXX14_ 宏必须 FAIL",
         rows["S3 public 头 #define 一律 CXX14_ 前缀"]["ok"] is False),
        ("owner 目录平台头不误报",
         "cxx14/detail/platform/compiler/ok.hpp" not in
         rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["hint"]),
        ("已登记 MSVC 专属头仅放行确切登记对、不放宽其它文件",
         "atomic_backend.hpp" not in
         rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["hint"]
         and "atomic_leak.hpp" in
         rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["hint"]),
        ("S3 compat owner 兼容别名不误报",
         "__compat_alias" not in
         rows["S3 public 头 #define 一律 CXX14_ 前缀"]["hint"]
         and "raw_names.hpp" not in
         rows["S3 public 头 #define 一律 CXX14_ 前缀"]["hint"]),
        ("S3 同文件 #undef 恢复的瞬时词汇桥不误报",
         "__restored_vocab" not in
         rows["S3 public 头 #define 一律 CXX14_ 前缀"]["hint"]),
        ("S3 同名 #ifndef 宿主词汇回退不误报",
         "__host_vocab_fallback" not in
         rows["S3 public 头 #define 一律 CXX14_ 前缀"]["hint"]),
        ("S4 任意头使用 GNU 风格设施均 FAIL(A)",
         rows["S4 本库 GNU 风格设施（应为 0，禁止信息项掩盖）"]["ok"]
         is False
         and "uses_gnu.hpp" in
         rows["S4 本库 GNU 风格设施（应为 0，禁止信息项掩盖）"]["hint"]),
        ("无 per-file/存量放行名单",
         not any(hasattr(sys.modules[__name__], n) for n in
                 ("PLATFORM_" + "ALLOWED", "COMPAT_" + "MACRO_ALLOW",
                  "vol_" + "allow", "LINK_" + "ALLOW_SYMS"))),
        ("无放行参数（" + "--" + "allowlist/" + "--" + "baseline 等）",
         not any(x in open(__file__, encoding="utf-8").read()
                 for x in ("--" + "allowlist", "--" + "baseline"))),
        ("违规总体必须 FAIL", results.summary(strict_c=True) != 0),
        ("S7 专有扩展符号任何平台判真实违规(A)",
         classify_link_symbols(["_ZN9__gnu_cxx17__normal_iterator"],
                               mingw=True)[1] == "A"),
        ("S7 非 MinGW 的标准实现符号判真实违规(A)",
         classify_link_symbols(["_ZNSt7__cxx1112basic_stringIcSt11char_"
                                "traitsIcESaIcEE9_M_createERyy"],
                               mingw=False)[1] == "A"),
        ("S7 MinGW 宿主实现差异登记 C 类未验证",
         classify_link_symbols(["_ZSt19__throw_logic_errorPKc"],
                               mingw=True)[1] == "C"),
        ("S7 无符号时 PASS（klass=None）",
         classify_link_symbols([], mingw=True) == ([], None, "")),
    ]
    return cases


def selftest():
    """合成树证明：违规必须 FAIL；常量里不存在任何允许名单/放行分支。"""
    tmp = tempfile.mkdtemp(prefix="std_deps_selftest_")
    try:
        _selftest_tree(tmp)
        results = Result()
        headers = scan(tmp, results)
        cases = _selftest_cases(results)
        bad = [name for name, ok in cases if not ok]
        for name, ok in cases:
            print("  %-58s %s" % (name, "PASS" if ok else "FAIL"))
        print("\n[probe_std_deps selftest] 头文件 %d；PASS %d/%d"
              % (len(headers), len(cases) - len(bad), len(cases)))
        return 0 if not bad else 1
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    configure_stdio()
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--repo", default=None, help="仓库根或 src 目录")
    ap.add_argument("--cxx", default=None, help="编译器（默认自动探测）")
    ap.add_argument("--json", default=None, help="写出 JSON 结果")
    ap.add_argument("--gate", action="store_true", help="门禁模式（退出码非 0 即失败）")
    ap.add_argument("--strict-c", dest="strict_c", action="store_true",
                    help="C 类纯环境未验证也计 FAIL（默认登记明细、不计 FAIL；"
                         "有完整交叉工具链的机器使用）")
    ap.add_argument("--link-check", action="store_true", help="执行 nm -u 检查")
    ap.add_argument("--hostile", action="store_true",
                    help="与宿主 libstdc++ 内部头做共存编译检查")
    ap.add_argument("--no-degraded", action="store_true",
                    help="跳过 S8/S9 平台/特性退化编译检查（默认执行）")
    ap.add_argument("--no-selfcontained", action="store_true",
                    help="跳过 S11 逐头自足性检查（默认执行）")
    ap.add_argument("--no-single-order", action="store_true",
                    help="跳过 S12 原子单序/去 volatile 政策检查（默认执行）")
    ap.add_argument("--selftest", action="store_true",
                    help="合成树自检：违规必须 FAIL、无放行名单")
    ap.add_argument("--record-msvc-evidence", action="store_true",
                    help="在装有 MSVC 的机器上录制 Windows MSVC 专属头的原生编译证据"
                         "（写出 tools/config/msvc_header_evidence.json，逐头 sha256 绑定）")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    here = os.path.dirname(os.path.abspath(__file__))
    repo = args.repo or os.path.join(here, "..")
    repo = os.path.abspath(repo)
    # 源码根定位（新布局 include/<pkg> / 旧布局 src/include/<pkg>）统一由
    # gate.layout 提供；定位失败即报错退出，不再静默回退。
    scan_root = resolve_repo(repo, PROF.package, tool="probe_std_deps").src
    if args.record_msvc_evidence:
        return record_msvc_evidence(scan_root)
    print("== probe_std_deps：%s" % scan_root)
    results = Result()
    # 每次运行使用独立临时目录：多个 agent/ctest 并行时，固定目录
    # /tmp/cxx14_std_deps_probe 会互相覆盖 TU，造成假失败。
    tmpdir = tempfile.mkdtemp(prefix="cxx14_std_deps_probe_")
    scan(scan_root, results)
    cxx = find_cxx(args.cxx)
    if args.link_check:
        link_check(scan_root, cxx, results, tmpdir)
    if not args.no_degraded:
        degraded_compile_checks(scan_root, cxx, results, tmpdir)
    if not args.no_selfcontained:
        header_selfcontained_check(scan_root, cxx, results, tmpdir)
    if not args.no_single_order:
        single_order_check(scan_root, cxx, results, tmpdir)
    libcxx_cross_check(results, tmpdir)
    _msvc_native_check(scan_root, results, tmpdir)
    if args.hostile:
        if detect_libstdcxx(cxx, tmpdir):
            hostile_check(scan_root, cxx, results, tmpdir)
        else:
            results.add("S7 与宿主 libstdc++ 内部头双向共存（0 警告 0 错误）",
                        "宿主非 libstdc++，跳过", True)
    if args.json:
        open(args.json, "w", encoding="utf-8").write(
            json.dumps({"rows": results.rows}, ensure_ascii=False, indent=2))
    rc = results.summary(strict_c=args.strict_c)
    return rc if args.gate else rc


if __name__ == "__main__":
    sys.exit(main())
