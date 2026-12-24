#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""测试纯净度门禁（test purity guard）——铁面规则（docs/铁面测试规范.md）。

口径：测试源码 = 测试内容；不得含平台/编译器/语言标准条件分支或探测宏、
不得按编译器/能力裁剪/分档/注入宏、不得弱化断言、不得用宿主 std 作为被测
语义的 oracle（非 ``tests/cxx14`` 或 ``tests/conformance`` 文件）；``tests/cxx14``
是 C++14 标准模式对拍目录；``tests/conformance`` 是 1.1.12 起的 std↔cxx14
统一对照目录（允许 std 对拍；唯一 ``#if CONFORMANCE_STD`` 切换点固定在
``tests/conformance/conformance_shim.hpp``，case 内仍禁条件分支与测试侧宏）。

范围：``tests/**/*.cpp`` 与 ``tests/**/*.hpp``（含负向、回归、支持/局部 helper、
``tests/support`` 白名单头），以及测试规则文档与测试 CMake：
  * 单元 ``tests/unit/<模块>/*_test.cpp``（gtest；``<stem>_<xxx>.cpp`` 为辅助 TU）；
  * 集成 ``tests/integration/*_test.cpp``；
  * 回归 ``tests/regression/<模块>/*_test.cpp``；
  * C++14 标准模式 ``tests/cxx14/<模块>/*_test.cpp``；
  * std↔cxx14 对照 ``tests/conformance/**``（唯一 shim 开关见上）；
  * 负向 ``tests/negative/**/*.cpp``（必须编译失败，独立规格 R7）；
  * 文档/构建规则：``tests/README.md``、``tests/cxx14/README.md``、
    ``tests/CMakeLists.txt``、项目档案 ``tools/gate/profiles/<name>.json``。

规则（每条独立 PASS/FAIL，零测试侧白名单；数据/异常类型白名单在 profile 声明）：
  R1  include 白名单：只许公开聚合头（伞头/顶层公开头/模块聚合头）、标准 C++
      头、gtest 头、本地测试 helper（``tests`` 内 .hpp），``support/`` 仅档案
      ``support_allowed_headers`` 白名单；禁 detail/细头、裸 ``<bits/*>``、
      未知系统头；
  R2  禁条件编译分支（唯一结构豁免：``#ifndef X`` + 次行 ``#define X`` + 文件末尾
      ``#endif`` 的 include guard）、禁 ``#pragma``、禁平台/编译器/标准探测
      标识符（``__cplusplus``/``_MSVC_LANG``/``_MSC_VER``/``__GNUC__``/
      ``__clang__``/``__GLIBCXX__``/``__has_*``/``_WIN32``/``__linux__`` 等）。
      唯一兼容层豁免：``tests/support/allocator_replacement_spec.hpp`` 内
      **恰为** ``#if defined(_MSC_VER)`` / ``#else`` / ``#endif`` 的固定三条分支，
      用于全局 ``operator new`` 替换的异常规范（Clang 需要 ``throw(std::bad_alloc)``，
      MSVC /W4 对显式动态异常规范报 C4290；详见头内注释与 R16 报告）；
  R3  禁系统/平台头（``<pthread.h>``/``<windows.h>``/``<unistd.h>``/``<sys/*>``
      等）；
  R4  禁相对/绝对路径 quoted include（``..``、``/`` 开头、Windows 盘符）；
  R5  gtest TU 禁自带 ``main()``、运行时跳过（``GTEST_SKIP``/``DISABLED_``/
      跳过文案）、恒真/恒假断言；
  R6  gtest TU 至少 1 个 ``TEST()/TEST_F()/TEST_P()``，且**每个** TEST 体内至少
      1 条 gtest 断言（直接断言或经本地无条件断言 helper 函数/宏传递；空测试/
      无断言测试 = 假 PASS）；
  R7  负向用例：恰 1 条 ``NEG-EXPECT`` + 必有 ``NEG-LINE``，措辞无关（不绑定
      编译器/诊断文案）；
  R8  禁引用已删资产（api_probe/oracle/CONFORMANCE-ROW/已删支持头等）且已删
      支持头不得重新出现；
  R9  禁测试侧分档/能力/配置宏（``CXX14_TEST_*``/``CXX14_TT_*``/
      ``CXX14_EXPECT_TRAIT_*``/``CXX14_STD14_*``/``CXX14_PLATFORM_*``/
      ``CXX14_COMPILER_*``/``CXX14_ARCH_*``/``CXX14_CHRONO_HAS_*``/
      ``CXX14_HAS_*``/``CXX14_GTHREAD_*``）与静默弱化（常量 ``if``、``|| true``/
      ``&& false``/``&& true``、``!(...) ||``、空断言、空操作宏、宏内条件/跳过/
      提前 ``return``、TEST 内提前 ``return``）；**无条件断言 helper 宏/函数合法**
      （所有机器执行同一断言集、含真实断言、实参求值；见 R6），R9 判红的是借宏
      隐藏条件执行/跳过/弱化；
  R10 非 ``tests/cxx14`` 文件的断言语句（含续行/嵌套括号）禁 ``std::`` oracle：
      ``std::`` 标识符仅允许 profile ``std_oracle_allowlist`` 的数据/异常类型
      （如 string/vector/pair/exception 族/时间类型）；算法、trait、
      ``std::move/swap/declval``、``std::less``、C 库函数等一律禁；
  R11 非 ``tests/cxx14`` 文件禁 include oracle 标准头（档案 ``oracle_headers``：
      algorithm/functional/type_traits/numeric/chrono/thread/mutex/atomic/
      future/condition_variable/shared_mutex/tuple/bitset/memory 等）；
  R12 禁 ``using namespace std``（任何文件）；非 ``tests/cxx14`` 文件禁
      ``using std::X``（``X`` 不在数据/异常白名单即违规）；
  R13 ``tests/README.md`` 与 ``tests/cxx14/README.md`` 不得残留旧的边界/分档/
      注入/旧旗标措辞（档案 ``stale_doc_tokens``）；
  R14 tests 不得引用内部实现：``CXX14_DETAIL_*`` 宏与 ``cxx14::detail::``
      命名空间（``CXX14_DETAIL_NOEXCEPT`` 是库内部宏，不是测试 API）；
  R15 ``tests/CMakeLists.txt`` 禁编译器/平台条件、测试专用旗标与宏注入
      （MSVC/CMAKE_CXX_COMPILER_*/``/wd*``/``-Wno-*``/``-fno-*``/``-m32``/
      ``CXX14_TEST_*``/``CXX14_TT_*``/``CXX14_STD14_A*``/CMAKE_REQUIRED_FLAGS/
      check_cxx_source_compiles 等）；profile 不得含 ``purity_capability_guards``
      或删除前的支持头/旧规则键；C++14 注册只允许语言能力门（构建层 helper）。
      R15 审 ``tests/CMakeLists.txt`` 与 profile；R16 审
      ``cmake/cxx14_cmake_compat.cmake``：测试目标不得施加任何按编译器/
      版本的告警或优化基线旗标（``-Wno-*``、``/wd*``、``-fno-*``、``-m32/64``
      及测试侧宏注入）；语言标准/能力探测只允许在构建层 helper。

设计约定：去注释/字符串、include 解析、文件遍历、PASS/FAIL 与统一小结复用
``tools/gate/``；项目事实（目录/白名单/oracle 头/旧规则词表）全部来自
``tools/gate/profiles/<name>.json``；测试侧零 allowlist（违规只能改测试）。

用法：
  python3 tools/test_purity.py --repo . --gate
  python3 tools/test_purity.py --repo . --module typeindex --gate
  python3 tools/test_purity.py --repo . --json
  python3 tools/test_purity.py --selftest
退出码：0 = 合规；1 = 有违规；2 = 用法/环境错误。
"""
from __future__ import print_function

import argparse
import contextlib
import io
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
from gate.layout import (EXIT_FAIL, EXIT_OK, EXIT_USAGE,    # noqa: E402
                         resolve_repo)
from gate.results import Results                            # noqa: E402
from gate.selftest import SelfChecks                        # noqa: E402
from gate.source import (iter_files, line_of, parse_includes,  # noqa: E402
                         read_text, rel_posix, strip_code, write_text)

PROF = profile.load()

# -- 项目事实（项目档案；铁面规则的测试体系约定在此集中声明） ------------------
PKG = PROF.package
UNIT_DIR = PROF.test("unit_dir", "tests/unit")
INTEGRATION_DIR = PROF.test("integration_dir", "tests/integration")
NEGATIVE_DIR = PROF.test("negative_dir", "tests/negative")
REGRESSION_DIR = PROF.test("regression_dir", "tests/regression")
STD14_DIR = PROF.test("std14_dir", "tests/cxx14")
CONFORMANCE_DIR = "tests/conformance"
CONFORMANCE_SHIM = "tests/conformance/conformance_shim.hpp"
TESTS_DIR = "tests"
README_FILES = ("tests/README.md", "tests/cxx14/README.md")
CMAKE_FILE = "tests/CMakeLists.txt"
PROFILE_FILE = "tools/gate/profiles/%s.json" % PROF.name
MODULES = PROF.modules + [PKG]
GTEST_SUFFIX = "_test.cpp"

# 规则编号 → 标题（顺序即输出顺序；FAIL 明细按此分组）。
RULES = (
    ("R1", "include 白名单：公开聚合头/标准头/gtest/本地 helper（support 白名单）"),
    ("R2", "禁条件编译分支（仅 include guard 与固定分配替换兼容头）/#pragma/平台编译器标准标识符"),
    ("R3", "禁系统/平台头（pthread.h/windows.h/unistd.h/sys/* 等）"),
    ("R4", "禁相对/绝对路径 quoted include"),
    ("R5", "gtest TU：禁自带 main()/运行时跳过/恒真恒假断言"),
    ("R6", "gtest TU：至少 1 个 TEST 且每个 TEST 内至少 1 条断言"),
    ("R7", "负向用例：恰 1 条 NEG-EXPECT + NEG-LINE + 措辞无关"),
    ("R8", "禁已删资产引用（api_probe/oracle/已删支持头等）"),
    ("R9", "禁测试侧分档/能力/配置宏与静默弱化（常量 if/||true/宏藏断言/提前 return）"),
    ("R10", "非 C++14 测试断言禁 std oracle（仅数据/异常类型白名单）"),
    ("R11", "非 C++14 测试禁 oracle 标准头（algorithm/functional/type_traits 等）"),
    ("R12", "禁 using namespace std；非 C++14 禁 using std:: 非白名单"),
    ("R13", "README 不得残留旧边界/分档/注入/旧旗标规则"),
    ("R14", "tests 不得引用内部实现（CXX14_DETAIL_*/cxx14::detail::）"),
    ("R15", "tests/CMakeLists.txt 与 profile 禁编译器条件/旗标/宏注入/旧键"),
    ("R16", "构建层测试目标禁编译器/版本基线旗标（无 -Wno-*//wd*/-fno-* 等）"),
)
RULE_IDS = tuple(rid for rid, _title in RULES)

# R1：伞头、顶层基础公开头与模块聚合头的合法形态。
UMBRELLA = PROF.umbrella or "%s/%s.hpp" % (PKG, PKG)
TOP_PUBLIC_HEADERS = frozenset(
    "%s/%s" % (PKG, name) for name in PROF.top_allowed_files)
AGGREGATE_RE = re.compile(
    r"^%s/([^/]+)/\1\.hpp$" % re.escape(PKG))

# R1：标准 C++ 头（通用语言/库头；oracle 头另由 R11 在非 tests/cxx14 禁用）。
STANDARD_HEADERS = frozenset((
    "algorithm", "any", "array", "atomic", "barrier", "bit", "bitset",
    "cassert", "ccomplex", "cctype", "cerrno", "cfenv", "cfloat", "charconv",
    "chrono", "cinttypes", "ciso646", "climits", "clocale", "cmath", "codecvt",
    "compare", "complex", "concepts", "condition_variable", "coroutine",
    "csetjmp", "csignal", "cstdarg", "cstdbool", "cstddef", "cstdint",
    "cstdio", "cstdlib", "cstring", "ctgmath", "ctime", "cuchar", "cwchar",
    "cwctype", "deque", "exception", "execution", "filesystem", "format",
    "forward_list", "fstream", "functional", "future", "initializer_list",
    "iomanip", "ios", "iosfwd", "iostream", "istream", "iterator", "latch",
    "limits", "list", "locale", "map", "memory", "memory_resource", "mutex",
    "new", "numbers", "numeric", "optional", "ostream", "queue", "random",
    "ranges", "ratio", "regex", "scoped_allocator", "semaphore", "set",
    "shared_mutex", "span", "sstream", "stack", "stdexcept", "stop_token",
    "streambuf", "string", "string_view", "strstream", "syncstream", "system_error",
    "thread", "tuple", "type_traits", "typeindex", "typeinfo", "unordered_map",
    "unordered_set", "utility", "valarray", "variant", "vector", "version",
    # C 库头（标准库 C 适配头之外的传统头）
    "assert.h", "complex.h", "ctype.h", "errno.h", "fenv.h", "float.h",
    "inttypes.h", "iso646.h", "limits.h", "locale.h", "math.h", "setjmp.h",
    "signal.h", "stdarg.h", "stdbool.h", "stddef.h", "stdint.h", "stdio.h",
    "stdlib.h", "string.h", "tgmath.h", "time.h", "uchar.h", "wchar.h",
    "wctype.h",
))
GTEST_PREFIX = "gtest/"

# R1：support 白名单（只许 timing_handshake.hpp；其余本地 helper 走 tests 内 .hpp）。
SUPPORT_ALLOWED = frozenset(
    PROF.test("support_allowed_headers", ("support/timing_handshake.hpp",)))

# R11/R10/R12：非 tests/cxx14 文件的 oracle 头与断言 std 标识符白名单（数据/异常）。
ORACLE_HEADERS = frozenset(PROF.test("oracle_headers", (
    "algorithm", "functional", "type_traits", "numeric", "chrono", "thread",
    "mutex", "atomic", "future", "condition_variable", "shared_mutex", "tuple",
    "bitset", "memory",
)))
STD_ORACLE_ALLOWLIST = frozenset(PROF.test("std_oracle_allowlist", (
    # 数据/容器/迭代器标签/流/时间/类型信息
    "size_t", "ptrdiff_t", "nullptr_t", "initializer_list",
    "string", "wstring", "u16string", "u32string", "string_view",
    "vector", "list", "deque", "map", "set", "multimap", "multiset",
    "unordered_map", "unordered_set", "unordered_multimap",
    "unordered_multiset", "pair", "allocator", "char_traits",
    "numeric_limits", "valarray", "complex",
    "input_iterator_tag", "output_iterator_tag", "forward_iterator_tag",
    "bidirectional_iterator_tag", "random_access_iterator_tag",
    "istream", "ostream", "iostream", "istringstream", "ostringstream",
    "stringstream", "wistringstream", "wostringstream", "wstringstream",
    "streambuf", "filebuf", "istream_iterator", "ostream_iterator",
    "istreambuf_iterator", "ostreambuf_iterator",
    "time_t", "clock_t", "tm", "type_info", "type_index",
    # 异常/错误类型与句柄（数据/异常白名单）
    "exception", "bad_exception", "bad_alloc", "bad_array_new_length",
    "bad_cast", "bad_typeid", "runtime_error", "logic_error", "domain_error",
    "invalid_argument", "length_error", "out_of_range", "overflow_error",
    "range_error", "underflow_error", "system_error", "error_code",
    "error_condition", "error_category", "future_error", "future_errc",
    "bad_weak_ptr", "bad_function_call", "exception_ptr", "nested_exception",
    "nothrow", "nothrow_t", "new_handler", "terminate_handler",
    "unexpected_handler", "set_new_handler", "get_new_handler",
    "set_terminate", "get_terminate", "terminate",
    "set_unexpected", "get_unexpected", "unexpected",
)))
STALE_DOC_TOKENS = tuple(PROF.test("stale_doc_tokens", (
    "边界", "分档", "能力分档", "能力探针", "编译器旗标", "标准档自检",
    "旧编译器", "CXX14_TEST_", "CXX14_TT_", "CXX14_STD14_",
    "CXX14_EXPECT_TRAIT_", "CXX14_CHRONO_HAS_", "CXX14_TT_EXACT_OR",
    "CXX14_DETAIL_POSIX", "CXX14_SANITIZER_SAFE",
    "cxx14_trait_exact.hpp", "cxx14_std14_checks.hpp",
    "purity_capability_guards", "-Wno-", "-fno-", "/wd4290",
)))

# R2：预处理分支 / pragma / 编译器与平台探测标识符。
# 唯一兼容层：全局 operator new 替换的异常规范在 Clang/GCC 与 MSVC 间无法统一
# 书写（Clang 缺 throw(std::bad_alloc) 报 -Wmissing-exception-spec；MSVC /W4 对显式
# 动态异常规范报 C4290），故仅此 support 头允许固定的 3 条分支；其余任何分支/探测
# 仍判红。文件缺失时本豁免不生效。
R2_COMPAT_ALLOC_HEADER = "tests/support/allocator_replacement_spec.hpp"
R2_COMPAT_BRANCHES = ("#if defined(_MSC_VER)", "#else", "#endif")
BRANCH_RE = re.compile(
    r"^[ \t]*#[ \t]*(?:if|ifdef|ifndef|elif|else|endif)\b")
DEFINE_RE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)(?:[ \t]+.*)?$")
PRAGMA_RE = re.compile(r"^[ \t]*#[ \t]*pragma\b", re.M)
PLATFORM_IDENT_RE = re.compile(
    r"\b(?:__cplusplus|_MSVC_LANG|_MSC_VER|_MSC_FULL_VER|__GNUC__|"
    r"__GNUC_MINOR__|__GNUC_PATCHLEVEL__|__GNUC_PREREQ|__clang__|"
    r"__clang_major__|__clang_minor__|__clang_patchlevel__|__GLIBCXX__|"
    r"_LIBCPP_VERSION|_WIN32|_WIN64|__linux__|__APPLE__|__unix__|"
    r"__x86_64__|__aarch64__|__i386__|__arm__|__SIZEOF_[A-Z0-9_]+|"
    r"__has_[A-Za-z0-9_]+)\b")

# R3：系统/平台头（显式集合 + 目录前缀；不把标准无后缀头误判为平台头）。
PLATFORM_HEADERS = frozenset((
    "pthread.h", "windows.h", "unistd.h", "dlfcn.h", "fcntl.h", "io.h",
    "process.h", "direct.h", "conio.h", "tchar.h", "crtdbg.h", "intrin.h",
    "x86intrin.h", "arm_neon.h", "winsock2.h", "ws2tcpip.h", "semaphore.h",
    "mach.h", "sysctl.h", "crtdefs.h", "vcruntime.h",
))
PLATFORM_PREFIXES = ("sys/", "mach/", "linux/", "asm/", "pthread/",
                     "windows/", "bits/", "winnt", "winsock",
                     "cxx14/detail/platform/")

# R4：quoted include 的相对/绝对路径。
WINDOWS_ABS_RE = re.compile(r"^[A-Za-z]:[\\/]")

# R5：gtest TU 自带 main / 运行时跳过 / 恒真恒假断言。
MAIN_RE = re.compile(r"^\s*int\s+main\s*\(", re.M)
SKIP_PATTERNS = (
    (re.compile(r"\bGTEST_SKIP\s*\("), "运行时 GTEST_SKIP()"),
    (re.compile(r"\bDISABLED_[A-Za-z0-9_]*\s*\("),
     "DISABLED_ 宏调用（被 gtest 跳过）"),
    (re.compile(r"\bTEST(?:_F|_P)?\s*\([^)\n]*\bDISABLED_[A-Za-z0-9_]+"),
     "DISABLED_ 前缀测试名（被 gtest 静默跳过）"),
    (re.compile(r'(?:printf|fprintf|std::cout|std::cerr)\b[^;]{0,300}'
                r'"[^"]*(?:SKIP|跳过|skip)'),
     "打印运行时跳过文案"),
)
TAUTOLOGY_PATTERNS = (
    (re.compile(r"\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*(?:true|1|!0)\s*\)"),
     "恒真断言 EXPECT_TRUE(true)"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_FALSE\s*\(\s*(?:false|0|!1)\s*\)"),
     "恒真断言 EXPECT_FALSE(false)"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_(?:EQ|NE)\s*\(\s*([A-Za-z_]\w*)\s*,"
                r"\s*\1\s*\)"), "同操作数 EXPECT_EQ(x, x)（恒真）"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*([A-Za-z_]\w*)\s*==\s*"
                r"\1\s*\)"), "同操作数 EXPECT_TRUE(x == x)（恒真）"),
    (re.compile(r"\bassert\s*\(\s*(?:true|1)\s*\)"), "恒真 assert(true)"),
    (re.compile(r"\bstatic_assert\s*\(\s*(?:true|1)\s*,"),
     "恒真 static_assert(true, ...)"),
)
# R5/R6：TEST 与断言宏（去注释/字符串后匹配；TEST_F/TEST_P 同列）。
TEST_MACRO_RE = re.compile(r"\bTEST(?:_F|_P)?\s*\(")
ASSERT_CALL_RE = re.compile(
    r"\b(?:EXPECT|ASSERT)_[A-Z0-9_]+\s*\(|\b(?:ADD_FAILURE|FAIL)\s*\(")
_STATIC_ASSERT_RE = re.compile(r"\bstatic_assert\s*\(")
_CALL_RE = re.compile(
    r"(?<![A-Za-z0-9_])([A-Za-z_]\w*)\s*(?:<[^;{}()]*>\s*)?\(")
# R6 helper 分析：函数定义头（返回类型/限定符可在左，参数表不含 ;{}）+ 函数体。
_FUNC_HEAD_RE = re.compile(
    r"(?<![A-Za-z0-9_])([A-Za-z_]\w*)\s*\([^;{}]*\)\s*"
    r"(?:(?:const|volatile|mutable|noexcept(?:\s*\([^)]*\))?|override|final|"
    r"&&?)\s*)*\{")
_CTRL_WORDS = frozenset((
    "if", "for", "while", "switch", "catch", "sizeof", "decltype", "alignof",
    "noexcept", "return", "throw", "TEST", "TEST_F", "TEST_P", "ASSERT",
    "EXPECT",
))

# R7：负向用例 NEG-EXPECT / NEG-LINE 与措辞无关守卫。
NEG_EXPECT_RE = re.compile(r"^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+?)[ \t]*$", re.M)
NEG_LINE_RE = re.compile(r"//[ \t]*NEG-LINE\b")
NEG_WORDING_BANNED = re.compile(
    r"\b(?:gcc|g\+\+|clang|clang\+\+|msvc|cc1plus|mingw)\b|"
    r"\bnote\s*:|\bwarning\s*:|\berror\s*:|<source>|in expansion of",
    re.IGNORECASE)

# R8：已删除的旧测试资产（新架构不再使用）+ 已删支持头不得复活。
DELETED_ASSETS = (
    (re.compile(r"api_probe", re.IGNORECASE),
     "引用已删除的 tests/api_probe 资产"),
    (re.compile(r"conformance\.hpp", re.IGNORECASE),
     "引用已删除的 tests/api_probe/conformance.hpp"),
    (re.compile(r"CONFORMANCE-ROW"),
     "引用已废弃的 CONFORMANCE-ROW 探针体系"),
    (re.compile(r"conformance_guard", re.IGNORECASE),
     "引用已删除的 tools/conformance_guard.py"),
    (re.compile(r"\boracle/", re.IGNORECASE),
     "引用已删除的 oracle/ 双标准差分资产"),
    (re.compile(r"\b_stdref\b", re.IGNORECASE),
     "引用已删除的 *_stdref.cpp 参考侧资产"),
    (re.compile(r"cxx14_trait_exact\.hpp", re.IGNORECASE),
     "引用已删除的 tests/support/cxx14_trait_exact.hpp"),
    (re.compile(r"cxx14_std14_checks\.hpp", re.IGNORECASE),
     "引用已删除的 tests/support/cxx14_std14_checks.hpp"),
)
DELETED_SUPPORT_FILES = (
    "tests/support/cxx14_trait_exact.hpp",
    "tests/support/cxx14_std14_checks.hpp",
)

# R9：测试侧分档/能力/配置宏（测试不得引用；库内部宏 CXX14_DETAIL_* 见 R14）。
BANNED_TEST_MACRO_RE = re.compile(
    r"\b(?:CXX14_TEST_[A-Za-z0-9_]*|CXX14_TT_[A-Za-z0-9_]*|"
    r"CXX14_EXPECT_TRAIT_[A-Za-z0-9_]*|CXX14_STD14_[A-Za-z0-9_]*|"
    r"CXX14_PLATFORM_[A-Za-z0-9_]*|CXX14_COMPILER_[A-Za-z0-9_]*|"
    r"CXX14_ARCH_[A-Za-z0-9_]*|CXX14_CHRONO_HAS_[A-Za-z0-9_]*|"
    r"CXX14_HAS_[A-Za-z0-9_]*|CXX14_GTHREAD_[A-Za-z0-9_]*)\b")
CONST_IF_RE = re.compile(
    r"\bif\s*\(\s*!?\s*(?:false|true|[01])\s*\)")
# `do { ... } while (0)` 是标准宏/语句惯用法：由 `_const_while_matches` 排除；
# 其余 `while (常量)`（真实跳过循环/块）判违规。
CONST_WHILE_RE = re.compile(
    r"\bwhile\s*\(\s*!?\s*(?:false|true|[01])\s*\)")
WEAK_BOOL_RE = re.compile(
    r"\|\|\s*true\b|&&\s*false\b|&&\s*true\b|!\s*\([^()\n]*\)\s*\|\|")
EMPTY_ASSERT_RE = re.compile(
    r"\b(?:EXPECT|ASSERT)_[A-Z0-9_]+\s*\(\s*\)")
DEFINE_STMT_RE = re.compile(
    r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)"
    r"(?:\([^)\n]*\))?(.*)$", re.M)
HIDDEN_ASSERT_RE = re.compile(
    r"\b(?:EXPECT|ASSERT)_[A-Z0-9_]+\b|\bstatic_assert\b|"
    r"\bADD_FAILURE\b|\bFAIL\s*\(|NEG-EXPECT")
NOOP_BODIES = frozenset((
    "", "(void)0", "((void)0)", "do { } while (0)", "do{}while(0)",
    "do { } while(0)", "do{} while(0)", "do { } while ( 0 )",
))

# R10：断言语句与 std:: 标识符。
ASSERT_START_RE = re.compile(
    r"\b(?P<mac>(?:EXPECT|ASSERT)_[A-Z0-9_]+|ADD_FAILURE|FAIL|SUCCEED|"
    r"static_assert)\s*\(")
STD_TOKEN_RE = re.compile(r"(?<![A-Za-z0-9_])(?:::)?std\s*::\s*([A-Za-z_]\w*)")

# R12：using namespace std / using std::X。
USING_NS_STD_RE = re.compile(r"\busing\s+namespace\s+(?:::)?std\s*;")
USING_STD_RE = re.compile(r"\busing\s+(?:::)?std\s*::\s*([A-Za-z_]\w*)")

# R14：内部实现引用（CXX14_DETAIL_* 宏与 cxx14::detail::）。
DETAIL_MACRO_RE = re.compile(r"\bCXX14_DETAIL_[A-Za-z0-9_]*\b")
DETAIL_NS_RE = re.compile(
    r"(?<![A-Za-z0-9_])(?:::)?cxx14\s*::\s*detail\b")

# R15：tests/CMakeLists.txt 禁项；profile 旧键/旧资产键。
CMAKE_FORBIDDEN = (
    (re.compile(r"\bMSVC\b"), "tests/CMakeLists.txt 禁 MSVC 平台分支"),
    (re.compile(r"CMAKE_CXX_COMPILER_ID|CMAKE_CXX_COMPILER_VERSION"),
     "tests/CMakeLists.txt 禁编译器身份/版本条件"),
    (re.compile(r"CMAKE_REQUIRED_FLAGS|check_cxx_source_compiles|try_compile"),
     "tests/CMakeLists.txt 禁测试侧能力探测（语言能力门只在构建层 helper）"),
    (re.compile(r"-Wno-[A-Za-z0-9_+-]+"),
     "tests/CMakeLists.txt 禁测试专用 -Wno-* 旗标"),
    (re.compile(r"-fno-[A-Za-z0-9_=+-]+"),
     "tests/CMakeLists.txt 禁测试专用 -fno-* 旗标"),
    (re.compile(r"/wd[0-9]+"),
     "tests/CMakeLists.txt 禁 /wd* 诊断抑制旗标"),
    (re.compile(r"-m(?:32|64)\b"),
     "tests/CMakeLists.txt 禁 -m32/-m64 目标位宽旗标"),
    (re.compile(r"CXX14_TEST_[A-Za-z0-9_]*"),
     "tests/CMakeLists.txt 禁注入 CXX14_TEST_* 测试宏"),
    (re.compile(r"CXX14_TT_[A-Za-z0-9_]*"),
     "tests/CMakeLists.txt 禁注入 CXX14_TT_* 测试宏"),
    (re.compile(r"CXX14_STD14_(?:A[0-9]+_[A-Za-z0-9_]*|MOVE_[A-Za-z0-9_]*|"
                r"NOTHROW_[A-Za-z0-9_]*|VALUE_[A-Za-z0-9_]*|PROBE[A-Za-z0-9_]*)"),
     "tests/CMakeLists.txt 禁注入 CXX14_STD14_* 分档宏"),
    (re.compile(r"CXX14_EXPECT_TRAIT_[A-Za-z0-9_]*"),
     "tests/CMakeLists.txt 禁注入 CXX14_EXPECT_TRAIT_* 宏"),
    (re.compile(r"CXX14_SANITIZER_SAFE"),
     "tests/CMakeLists.txt 禁 CXX14_SANITIZER_SAFE 测试裁剪开关"),
)
COMPAT_FILE = "cmake/cxx14_cmake_compat.cmake"
COMPAT_FORBIDDEN = (
    (re.compile(r"-Wno-[A-Za-z0-9_+-]+"),
     "构建层测试目标禁 -Wno-* 编译器基线旗标"),
    (re.compile(r"/wd[0-9]+"),
     "构建层测试目标禁 /wd* 诊断抑制旗标"),
    (re.compile(r"-fno-[A-Za-z0-9_=+-]+"),
     "构建层测试目标禁 -fno-* 优化/语义基线旗标"),
    (re.compile(r"-m(?:32|64)\b"),
     "构建层测试目标禁 -m32/-m64 目标位宽旗标"),
    (re.compile(r"CXX14_TEST_[A-Za-z0-9_]*|CXX14_TT_[A-Za-z0-9_]*|"
                r"CXX14_STD14_(?:A[0-9]+_[A-Za-z0-9_]*|MOVE_[A-Za-z0-9_]*|"
                r"NOTHROW_[A-Za-z0-9_]*|VALUE_[A-Za-z0-9_]*|PROBE[A-Za-z0-9_]*)"),
     "构建层测试目标禁注入 CXX14_TEST_/CXX14_TT_/CXX14_STD14_* 宏"),
    (re.compile(r"apply_test_baseline"),
     "构建层测试目标禁 apply_test_baseline 基线钩子"),
)
PROFILE_FORBIDDEN_KEYS = ("purity_capability_guards",)
PROFILE_REQUIRED_KEYS = ("support_allowed_headers", "oracle_headers",
                         "std_oracle_allowlist", "stale_doc_tokens")


class ScanResult(object):
    """一次扫描的登记簿：按规则分组的违规 + 各类被检文件清单。"""

    def __init__(self):
        self.violations = dict((rid, []) for rid in RULE_IDS)
        self.gtest = []                 # gtest TU（单元 + 集成 + 回归 + C++14）
        self.aux = []                   # 辅助 TU（非 _test.cpp）
        self.negative = []              # 负向用例
        self.headers = []               # tests/**/*.hpp（helper/support/局部头）
        self.regression = []            # 回归目录下的 .cpp（gtest + 辅助）
        self.std14 = []                 # C++14 标准模式目录下的 .cpp

    def add(self, rule, rel, lineno, why):
        loc = rel if lineno is None else "%s:%d" % (rel, lineno)
        self.violations[rule].append("%s: %s" % (loc, why))

    def total(self):
        return sum(len(items) for items in self.violations.values())

    def files_checked(self):
        # regression/std14 的 .cpp 已分别计入 gtest/aux（不重复计数）。
        return len(self.gtest) + len(self.aux) + len(self.negative)

    def headers_checked(self):
        return len(self.headers)


# ---------------------------------------------------------------------------
# 逐文件规则
# ---------------------------------------------------------------------------
def _is_platform_header(header):
    h = header.lower().replace("\\", "/")
    return h in PLATFORM_HEADERS or any(h.startswith(p) for p in PLATFORM_PREFIXES)


def _is_public_header(header):
    return header == UMBRELLA or header in TOP_PUBLIC_HEADERS \
        or bool(AGGREGATE_RE.match(header))


def _is_quoted_rel(h):
    return (".." in h or h.startswith("/")
            or bool(WINDOWS_ABS_RE.match(h)) or h.startswith("~"))


def _check_local_include(res, rel, lineno, h):
    if h.startswith("support/"):
        if h not in SUPPORT_ALLOWED:
            res.add("R1", rel, lineno,
                    'tests/support 只许白名单 helper（%s）："%s"'
                    % (", ".join(sorted(SUPPORT_ALLOWED)), h))
        return
    if "detail" in h.split("/") or not h.endswith(".hpp"):
        res.add("R1", rel, lineno,
                '只许 include tests 内本地 .hpp helper（禁 detail/非头）：'
                '"%s"' % h)


def _check_include_item(res, rel, lineno, h, quote):
    if _is_platform_header(h):
        res.add("R3", rel, lineno,
                "禁止系统/平台头：%s（测试必须跨平台语义一致）" % h)
        return
    if quote == '"' and _is_quoted_rel(h):
        res.add("R4", rel, lineno,
                '禁止相对/绝对路径 include："%s"' % h)
        return
    if h.startswith(PKG + "/"):
        if not _is_public_header(h):
            res.add("R1", rel, lineno,
                    "只许 include 公开聚合头（伞头 %s / 顶层公开头 / "
                    "<%s>/<m>/<m>.hpp）；禁止细头/detail：%s"
                    % (UMBRELLA, PKG, h))
        return
    if quote == '"':
        _check_local_include(res, rel, lineno, h)
        return
    if h not in STANDARD_HEADERS and not h.startswith(GTEST_PREFIX):
        res.add("R1", rel, lineno,
                "不在白名单的 include：<%s>（只许标准 C++ 头、gtest 头、公开"
                "聚合头；oracle 头见 R11）" % h)


def check_includes(res, rel, raw):
    """R1 白名单、R3 平台头、R4 相对/绝对 quoted include。"""
    # HUNT-R3：续行合并后解析，`#include \\` + 头名不得绕过 R1/R3/R4。
    for lineno, header, quote in parse_includes(raw):
        _check_include_item(res, rel, lineno, header.replace("\\", "/"),
                            quote)


def _include_guard_name(stripped):
    """取文件唯一标准 include guard 名（首行非空 #ifndef X 后紧跟 #define X）。"""
    lines = stripped.splitlines()
    for i, line in enumerate(lines):
        m = re.match(r"^[ \t]*#[ \t]*ifndef[ \t]+([A-Za-z_]\w*)[ \t]*$", line)
        if not m:
            continue
        j = i + 1
        while j < len(lines) and not lines[j].strip():
            j += 1
        if (j < len(lines)
                and re.match(r"^[ \t]*#[ \t]*define[ \t]+"
                             + re.escape(m.group(1)) + r"(?:[ \t]|$)",
                             lines[j])):
            return m.group(1)
    return None


def _include_guard_ok(stripped):
    """识别唯一允许的预处理条件：include guard（#ifndef X + 次行 #define X + 末 #endif）。"""
    lines = stripped.splitlines()
    dirs = [(i + 1, l) for i, l in enumerate(lines) if BRANCH_RE.match(l)]
    if not dirs:
        return True
    if len(dirs) != 2:
        return False
    m_if = re.match(r"^[ \t]*#[ \t]*ifndef[ \t]+([A-Za-z_]\w*)[ \t]*$",
                    dirs[0][1])
    m_end = re.match(r"^[ \t]*#[ \t]*endif\b", dirs[1][1])
    if not m_if or not m_end:
        return False
    # #define 必须紧跟在 #ifndef 之后的下一条非空去注释行
    nxt = dirs[0][0]  # 1-based line index of #ifndef
    define_ln = None
    for i in range(nxt, len(lines)):
        if lines[i].strip():
            md = DEFINE_RE.match(lines[i])
            if md:
                define_ln = (i + 1, md.group(1))
            break
    if define_ln is None or define_ln[1] != m_if.group(1):
        return False
    # 最后一个非空行必须是该 #endif
    last_nonempty = 0
    for i, l in enumerate(lines, 1):
        if l.strip():
            last_nonempty = i
    return last_nonempty == dirs[1][0]


def _last_nonempty_line(lines):
    last_nonempty = 0
    for i, l in enumerate(lines, 1):
        if l.strip():
            last_nonempty = i
    return last_nonempty


def _r2_compat_shape_ok(stripped, lines, dirs):
    """兼容头必须恰好是 include guard + 三条固定分支（顺序固定）；"""
    if len(dirs) != len(R2_COMPAT_BRANCHES) + 2:
        return False
    guard_name = _include_guard_name(stripped)
    if not guard_name:
        return False
    if dirs[0][1].strip() != "#ifndef " + guard_name:
        return False
    if dirs[-1][1].strip() != "#endif":
        return False
    if _last_nonempty_line(lines) != dirs[-1][0]:
        return False
    return tuple(l.strip() for _, l in dirs[1:-1]) == R2_COMPAT_BRANCHES


def _report_r2_dirs(res, rel, dirs):
    for lineno, _line in dirs:
        res.add("R2", rel, lineno,
                "禁止条件编译分支（#if/#ifdef/#ifndef/#elif/#else）；"
                "唯一豁免是 include guard（#ifndef X + 次行 #define X + "
                "文件末尾 #endif）")


def _report_r2_pragmas(res, rel, stripped):
    for m in PRAGMA_RE.finditer(stripped):
        res.add("R2", rel, line_of(stripped, m.start()),
                "禁止 #pragma（编译器抑制/平台开关/once 均不得出现在测试）")


def _report_r2_idents(res, rel, stripped, lines, compat):
    for m in PLATFORM_IDENT_RE.finditer(stripped):
        lineno = line_of(stripped, m.start())
        if (compat and m.group(0) == "_MSC_VER"
                and lines[lineno - 1].strip() == "#if defined(_MSC_VER)"):
            continue
        res.add("R2", rel, lineno,
                "禁止平台/编译器/标准探测标识符：%s" % m.group(0))


def _conformance_shim_shape_ok(stripped):
    """conformance shim 唯一允许的条件分支形状：include guard + 一个 CONFORMANCE_STD 开关。"""
    branches = [l.strip() for l in stripped.splitlines() if BRANCH_RE.match(l)]
    return branches == ["#ifndef CXX14_CONFORMANCE_SHIM_HPP", "#if CONFORMANCE_STD",
                        "#else", "#endif", "#endif"]


def check_platform_branch(res, rel, stripped):
    """R2 条件编译分支（仅 include guard 豁免）、pragma/平台/编译器/标准标识符。"""
    lines = stripped.splitlines()
    dirs = [(i + 1, l) for i, l in enumerate(lines) if BRANCH_RE.match(l)]
    compat = rel == R2_COMPAT_ALLOC_HEADER
    if compat and _r2_compat_shape_ok(stripped, lines, dirs):
        dirs = []
    shim = rel == CONFORMANCE_SHIM and _conformance_shim_shape_ok(stripped)
    if shim:
        dirs = []
    if dirs and not _include_guard_ok(stripped):
        _report_r2_dirs(res, rel, dirs)
    _report_r2_pragmas(res, rel, stripped)
    _report_r2_idents(res, rel, stripped, lines, compat)


def _extract_test_bodies(stripped):
    """解析 TEST/TEST_F/TEST_P 宏体：返回 [(起始行, 正文偏移, 正文)]。"""
    out = []
    for m in TEST_MACRO_RE.finditer(stripped):
        i = stripped.find("{", m.end())
        if i < 0:
            continue
        depth = 0
        j = i
        while j < len(stripped):
            c = stripped[j]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    j += 1
                    break
            j += 1
        out.append((line_of(stripped, m.start()), i, stripped[i:j]))
    return out


def _matching_open_brace(text, close):
    depth = 0
    j = close
    while j >= 0:
        if text[j] == "}":
            depth += 1
        elif text[j] == "{":
            depth -= 1
            if depth == 0:
                return j
        j -= 1
    return -1


def _is_do_while_tail(text, while_pos):
    k = while_pos - 1
    while k >= 0 and text[k] in " \t\r\n\\":
        k -= 1
    if k < 0 or text[k] != "}":
        return False
    j = _matching_open_brace(text, k)
    if j <= 0:
        return False
    return bool(re.search(r"\bdo\s*\\?\s*$",
                          text[:j].rstrip(" \t\r\n\\")))


def _const_while_matches(text):
    """`while (常量)` 中排除 `do { ... } while (常量)` 的闭合 do-while。"""
    return [m for m in CONST_WHILE_RE.finditer(text)
            if not _is_do_while_tail(text, m.start())]


def _check_weakening_patterns(res, rel, stripped):
    guard = _include_guard_name(stripped)
    for m in BANNED_TEST_MACRO_RE.finditer(stripped):
        # include guard 合法：文件自身 guard 名允许出现在 #ifndef/#define/#endif
        # 预处理行上（不得作为测试代码里的宏使用）。
        if guard and m.group(0) == guard:
            ls = stripped.rfind("\n", 0, m.start()) + 1
            le = stripped.find("\n", m.start())
            line = stripped[ls:le if le >= 0 else len(stripped)].lstrip()
            if line.startswith("#"):
                continue
        res.add("R9", rel, line_of(stripped, m.start()),
                "禁止测试侧分档/能力/配置宏：%s（测试不得按编译器/平台/能力"
                "分档或自注入；C++14 对拍走 tests/cxx14 独立目录）" % m.group(0))
    for pattern, why in (
            (CONST_IF_RE, "禁常量条件 if（false/0/true/1 包裹断言 = 静默跳过）"),
            (WEAK_BOOL_RE, "禁弱化布尔式（`|| true`/`&& false`/`&& true`/`!(...) ||`）"),
            (EMPTY_ASSERT_RE, "禁空断言（EXPECT_*/ASSERT_* 无参数）")):
        for m in pattern.finditer(stripped):
            res.add("R9", rel, line_of(stripped, m.start()), why)
    for m in _const_while_matches(stripped):
        res.add("R9", rel, line_of(stripped, m.start()),
                "禁常量条件 while（false/true/0/1 真实跳过块；"
                "do{}while(0) 宏/语句惯用法除外）")


def _next_define_line(raw_lines, i):
    """取一条（含续行的）#define 逻辑行；返回 (起行索引, 合并文本, 下一索引)。"""
    start = i
    line = raw_lines[i]
    while line.rstrip().endswith("\\") and i + 1 < len(raw_lines):
        i += 1
        line = line.rstrip()[:-1] + " " + raw_lines[i]
    return start, line, i + 1


def _parse_define(line):
    md = re.match(
        r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)"
        r"(?:\(([^)]*)\))?[ \t]*(.*)$", line)
    if not md:
        return None
    return md.group(1), md.group(2) is not None, (md.group(3) or "").strip()


def _define_weakening_reasons(body):
    bad = []
    if CONST_IF_RE.search(body) or _const_while_matches(body):
        bad.append("常量条件")
    if WEAK_BOOL_RE.search(body):
        bad.append("弱化布尔")
    if re.search(r"\breturn\b", body):
        bad.append("提前 return")
    if re.search(r"\b(?:GTEST_SKIP|DISABLED_)", body):
        bad.append("运行时跳过")
    return bad


def _check_define_weakening(res, rel, stripped):
    raw_lines = stripped.splitlines()
    i = 0
    while i < len(raw_lines):
        start, line, i = _next_define_line(raw_lines, i)
        if not re.match(r"^[ \t]*#[ \t]*define\b", line):
            continue
        parsed = _parse_define(line)
        if not parsed:
            continue
        name, is_func, body = parsed
        # include guard 形态：#define X 无 body
        if not body and not is_func:
            continue
        if is_func and body in NOOP_BODIES:
            res.add("R9", rel, start + 1,
                    "空宏/无操作宏（#define %s(...) 无实际断言或操作）" % name)
            continue
        if not HIDDEN_ASSERT_RE.search(body):
            continue
        # 无条件断言 helper 宏允许（如 STRICT_VALUE_EQ：所有机器执行同一断言集）；
        # 但宏内按常量条件执行/弱化/跳过/提前 return 一律禁止（= 隐藏裁剪）。
        bad = _define_weakening_reasons(body)
        if bad:
            res.add("R9", rel, start + 1,
                    "宏藏条件/弱化断言（#define %s 含 %s；断言宏不得按条件执行、"
                    "跳过或弱化）" % (name, "/".join(bad)))


_TRAILING_QUAL_RE = re.compile(
    r"(?:\b(?:const|volatile|mutable|override|final)\b|&&?)\s*$")
_TRAILING_NOEXCEPT_RE = re.compile(
    r"\bnoexcept(?:\s*\([^()]*\))?\s*$")


def _strip_trailing_qualifiers(text):
    while True:
        m = _TRAILING_QUAL_RE.search(text)
        if m and m.start() < len(text):
            text = text[:m.start()].rstrip()
            continue
        m = _TRAILING_NOEXCEPT_RE.search(text)
        if m and m.start() < len(text):
            text = text[:m.start()].rstrip()
            continue
        break
    return text


def _matching_open_paren(text):
    depth = 0
    k = len(text) - 1
    while k >= 0:
        if text[k] == ")":
            depth += 1
        elif text[k] == "(":
            depth -= 1
            if depth == 0:
                return k
        k -= 1
    return -1


def _paren_brace_kind(text):
    k = _matching_open_paren(text)
    before = text[:k].rstrip() if k >= 0 else ""
    wm = re.search(r"([A-Za-z_]\w*)$", before)
    word = wm.group(1) if wm else ""
    if word in _CTRL_WORDS:
        return "block"
    if before.endswith("]"):
        return "fn"
    if word == "throw" and before.endswith(")"):
        return "fn"
    if word in ("sizeof", "decltype", "alignof", "noexcept", "static_assert",
                "return", "throw"):
        return "block"
    return "fn"


def _brace_kind(prev):
    """按 `{` 之前文本判定块类别：fn（lambda/函数体）、class（局部类）、
    block（TEST 体/控制块/初始化块）。用于区分真正的 TEST 提前 return 与
    lambda/局部类方法内部 return。"""
    text = _strip_trailing_qualifiers(prev.rstrip())
    if not text:
        return "block"
    if text.endswith("]"):
        return "fn"
    if text.endswith(")"):
        return _paren_brace_kind(text)
    if re.search(r"\b(?:struct|class|union)\b[^{};]*$", text):
        return "class"
    return "block"


def _is_ident_char(ch):
    return ch.isalnum() or ch == "_"


def _returns_at(body, i):
    if not body.startswith("return", i):
        return False
    if i > 0 and _is_ident_char(body[i - 1]):
        return False
    nxt = i + 6
    return nxt >= len(body) or not _is_ident_char(body[nxt])


def _check_early_returns(res, rel, stripped, test_bodies):
    for _lineno, off, body in test_bodies:
        stack = ["test"]
        n = len(body)
        i = 0
        while i < n:
            ch = body[i]
            if ch == "{":
                stack.append(_brace_kind(body[:i]))
                i += 1
                continue
            if ch == "}":
                if len(stack) > 1:
                    stack.pop()
                i += 1
                continue
            if _returns_at(body, i):
                if "fn" not in stack and "class" not in stack:
                    res.add("R9", rel, line_of(stripped, off + i),
                            "TEST 内禁止提前 return 跳过断言")
                i += 6
                continue
            i += 1


def check_weakening(res, rel, stripped, test_bodies):
    """R9 测试侧分档/能力/配置宏与静默弱化（常量 if / ||true / 宏藏条件断言 /
    提前 return）；无条件断言 helper 宏与 guard 名合法。"""
    _check_weakening_patterns(res, rel, stripped)
    _check_define_weakening(res, rel, stripped)
    _check_early_returns(res, rel, stripped, test_bodies)


def _iter_define_defs(stripped):
    """产出 (宏名, 宏体)：合并续行；用于 R6 helper 断言传递分析。"""
    raw_lines = stripped.splitlines()
    i = 0
    while i < len(raw_lines):
        _start, line, i = _next_define_line(raw_lines, i)
        md = re.match(
            r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)"
            r"(?:\(([^)]*)\))?[ \t]*(.*)$", line)
        if md:
            yield md.group(1), (md.group(3) or "")


def _brace_slice(stripped, start):
    depth = 0
    j = start
    n = len(stripped)
    while j < n:
        c = stripped[j]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                j += 1
                break
        j += 1
    return stripped[start:j]


def _collect_defs_from_text(stripped, defs):
    for m in _FUNC_HEAD_RE.finditer(stripped):
        name = m.group(1)
        if name in _CTRL_WORDS:
            continue
        defs.append((name, _brace_slice(stripped, m.end() - 1)))
    for name, body in _iter_define_defs(stripped):
        defs.append((name, body))


def _closure_asserting(defs):
    symbols = set()
    changed = True
    while changed:
        changed = False
        for name, body in defs:
            if name in symbols:
                continue
            if (ASSERT_CALL_RE.search(body) or _STATIC_ASSERT_RE.search(body)
                    or any(cm.group(1) in symbols
                           for cm in _CALL_RE.finditer(body))):
                symbols.add(name)
                changed = True
    return symbols


def _collect_asserting_symbols(root):
    """收集「无条件断言 helper」符号：函数体/函数宏直接含断言或 static_assert，
    或传递调用此类符号（本地 helper 函数/宏）。仅用于 R6：TEST 可以通过调用
    本地 helper 获得断言；R9 仍禁止条件/弱化/空操作宏。"""
    defs = []
    for path in _walk_tests(root):
        _collect_defs_from_text(strip_code(read_text(path)), defs)
    return _closure_asserting(defs)


def _body_has_assertion(body, asserting):
    """TEST 体是否直接断言，或调用/展开含断言的无条件 helper。"""
    if ASSERT_CALL_RE.search(body) or _STATIC_ASSERT_RE.search(body):
        return True
    for m in _CALL_RE.finditer(body):
        if m.group(1) in asserting:
            return True
    return False


def check_gtest(res, rel, raw, stripped, asserting=None):
    """R5 gtest TU 纪律、R6 每个 TEST 必须非空且有断言。"""
    tests = _extract_test_bodies(stripped)
    asserting = asserting or set()
    if not tests:
        res.add("R6", rel, None,
                "没有任何 TEST()/TEST_F()/TEST_P()（空测试 = 假 PASS）")
    for lineno, _off, body in tests:
        if not _body_has_assertion(body, asserting):
            res.add("R6", rel, lineno,
                    "TEST 体内没有任何断言（含本地 helper 传递断言；空/无断言"
                    "测试 = 假 PASS）")
    m = MAIN_RE.search(stripped)
    if m:
        res.add("R5", rel, line_of(stripped, m.start()),
                "禁止自带 main()（gtest_main 提供入口）")
    for pattern, why in TAUTOLOGY_PATTERNS:
        for m in pattern.finditer(stripped):
            res.add("R5", rel, line_of(stripped, m.start()), why)
    for pattern, why in SKIP_PATTERNS:
        for m in pattern.finditer(raw):
            res.add("R5", rel, line_of(raw, m.start()), why)
    return tests


def _iter_assertions(stripped):
    """按平衡括号切出断言语句（含续行）；返回 [(行号, 语句文本)]。"""
    out = []
    n = len(stripped)
    for m in ASSERT_START_RE.finditer(stripped):
        i = m.end() - 1
        depth = 0
        j = i
        while j < n:
            c = stripped[j]
            if c == "(":
                depth += 1
            elif c == ")":
                depth -= 1
                if depth == 0:
                    j += 1
                    break
            j += 1
        out.append((line_of(stripped, m.start()), stripped[m.start():j]))
    return out


def _check_nonstd_oracle(res, rel, raw, stripped):
    for lineno, header, quote in parse_includes(raw):
        if quote == "<" and header in ORACLE_HEADERS:
            res.add("R11", rel, lineno,
                    "非 tests/cxx14 测试禁止 oracle 标准头：<%s>（std 只能"
                    "作输入数据/异常类型，不得作为被测语义 oracle）" % header)
    seen = set()
    for lineno, stmt in _iter_assertions(stripped):
        for m in STD_TOKEN_RE.finditer(stmt):
            ident = m.group(1)
            if ident in STD_ORACLE_ALLOWLIST:
                continue
            key = (lineno, ident)
            if key in seen:
                continue
            seen.add(key)
            res.add("R10", rel, lineno,
                    "断言中禁止 std oracle：std::%s（仅允许数据/异常类型"
                    "白名单；改用 cxx14 被测语义或字面期望值）" % ident)


def _check_using_std(res, rel, stripped, is_cxx14):
    for m in USING_NS_STD_RE.finditer(stripped):
        res.add("R12", rel, line_of(stripped, m.start()),
                "禁止 using namespace std（任何文件）")
    if is_cxx14:
        return
    for m in USING_STD_RE.finditer(stripped):
        ident = m.group(1)
        if ident not in STD_ORACLE_ALLOWLIST:
            res.add("R12", rel, line_of(stripped, m.start()),
                    "非 tests/cxx14 文件禁止 using std::%s（仅数据/异常白名单；"
                    "禁止 using std::swap/declval/move 等）" % ident)


def check_std_oracle(res, rel, raw, stripped, is_cxx14):
    """R10 非 C++14 断言 std oracle 白名单、R11 oracle 头、R12 using std。"""
    if not is_cxx14:
        _check_nonstd_oracle(res, rel, raw, stripped)
    _check_using_std(res, rel, stripped, is_cxx14)


def check_internal_refs(res, rel, stripped):
    """R14 tests 不得引用内部实现（CXX14_DETAIL_* 宏 / cxx14::detail::）。"""
    for m in DETAIL_MACRO_RE.finditer(stripped):
        res.add("R14", rel, line_of(stripped, m.start()),
                "tests 不得引用内部实现宏 %s（库内部宏不是测试 API）"
                % m.group(0))
    for m in DETAIL_NS_RE.finditer(stripped):
        res.add("R14", rel, line_of(stripped, m.start()),
                "tests 不得直接引用 cxx14::detail:: 内部命名空间")


def check_negative(res, rel, raw):
    """R7 负向用例规格（NEG-EXPECT 恰 1 条 + NEG-LINE + 措辞无关）。"""
    expects = NEG_EXPECT_RE.findall(raw)
    if len(expects) != 1:
        res.add("R7", rel, None,
                "NEG-EXPECT 必须恰有 1 条（实际 %d 条）" % len(expects))
    else:
        banned = NEG_WORDING_BANNED.search(expects[0])
        if banned:
            res.add("R7", rel, None,
                    "NEG-EXPECT 绑定编译器/诊断文案 %r；负向正则必须措辞无关"
                    "（只描述语言语义）" % banned.group(0))
    if not NEG_LINE_RE.search(raw):
        res.add("R7", rel, None, "缺少 NEG-LINE 标记")


def check_deleted_assets(res, rel, raw):
    """R8 不得引用已删除的旧测试资产/已删支持头。"""
    for pattern, why in DELETED_ASSETS:
        for m in pattern.finditer(raw):
            res.add("R8", rel, line_of(raw, m.start()), why)


def check_docs(res, root):
    """R13 README 不得残留旧边界/分档/注入/旧旗标规则措辞。"""
    for rel in README_FILES:
        path = os.path.join(root, rel)
        if not os.path.isfile(path):
            res.add("R13", rel, None, "测试规则文档缺失（须存在并按铁面规则重写）")
            continue
        raw = read_text(path)
        for tok in STALE_DOC_TOKENS:
            for i, line in enumerate(raw.splitlines(), 1):
                if tok in line:
                    res.add("R13", rel, i,
                            "README 残留旧规则词 %r（旧边界/分档/注入/旧旗标"
                            "规则；须按铁面规则重写）" % tok)


def _check_cmake_forbidden(res, root):
    path = os.path.join(root, CMAKE_FILE)
    if not os.path.isfile(path):
        res.add("R15", CMAKE_FILE, None, "测试 CMake 文件缺失")
        return
    raw = read_text(path)
    for i, line in enumerate(raw.splitlines(), 1):
        for pattern, why in CMAKE_FORBIDDEN:
            if pattern.search(line):
                res.add("R15", CMAKE_FILE, i, why)


def _check_profile(res, root):
    ppath = os.path.join(root, PROFILE_FILE)
    if not os.path.isfile(ppath):
        res.add("R15", PROFILE_FILE, None, "项目档案缺失")
        return
    try:
        with open(ppath, "r", encoding="utf-8") as fp:
            data = json.load(fp)
    except ValueError as exc:
        res.add("R15", PROFILE_FILE, None, "项目档案不是合法 JSON：%s" % exc)
        return
    test = data.get("test", {}) if isinstance(data, dict) else {}
    for key in PROFILE_FORBIDDEN_KEYS:
        if key in test:
            res.add("R15", PROFILE_FILE, None,
                    "profile.test 残留旧键 %s（能力守卫已废除：所有 #if 分支"
                    "一律禁止）" % key)
    for key in PROFILE_REQUIRED_KEYS:
        if key not in test:
            res.add("R15", PROFILE_FILE, None,
                    "profile.test 缺少铁面规则键 %s（白名单/词表须在档案声明）"
                    % key)
    for key, value in test.items():
        if key == "stale_doc_tokens":
            continue
        blob = "%r" % (value,)
        for tok in ("cxx14_trait_exact.hpp", "cxx14_std14_checks.hpp"):
            if tok in blob:
                res.add("R15", PROFILE_FILE, None,
                        "profile 字段 %s 引用已删支持头 %s" % (key, tok))


def _check_compat_forbidden(res, root):
    """R16 构建层 compat helper 禁测试目标编译器/版本基线旗标。"""
    path = os.path.join(root, COMPAT_FILE)
    if not os.path.isfile(path):
        return
    raw = read_text(path)
    for i, line in enumerate(raw.splitlines(), 1):
        for pattern, why in COMPAT_FORBIDDEN:
            if pattern.search(line):
                res.add("R16", COMPAT_FILE, i, why)


def check_cmake_profile(res, root):
    """R15 tests/CMakeLists.txt 与 profile 禁编译器条件/旗标/宏注入/旧键；
    R16 构建层 compat helper 禁测试目标编译器/版本基线旗标。"""
    _check_cmake_forbidden(res, root)
    _check_profile(res, root)
    _check_compat_forbidden(res, root)


# ---------------------------------------------------------------------------
# 扫描
# ---------------------------------------------------------------------------
def _walk_cpp(root):
    return iter_files(root, (".cpp",)) if os.path.isdir(root) else []


def _walk_tests(root):
    base = os.path.join(root, TESTS_DIR)
    return iter_files(base, (".cpp", ".hpp")) if os.path.isdir(base) else []


def _in_scope(rel, modules):
    if not modules:
        return True
    parts = rel.split("/")
    # tests/<kind>/<module>/...
    if len(parts) >= 4 and parts[1] in ("unit", "regression", "negative",
                                        "cxx14") and parts[2] in modules:
        return True
    # tests/support 共享 helper 始终纳入规则检查
    return len(parts) >= 3 and parts[1] == "support"


def _scope_files(root, modules, kind):
    """返回某个测试类别下待检的 .cpp 绝对路径（--module 过滤）。"""
    sub = {"unit": UNIT_DIR, "integration": INTEGRATION_DIR,
           "negative": NEGATIVE_DIR, "regression": REGRESSION_DIR,
           "std14": STD14_DIR}[kind]
    base = os.path.join(root, sub)
    if modules and kind != "integration":
        out = []
        for module in modules:
            out.extend(_walk_cpp(os.path.join(base, module)))
        return sorted(out)
    return _walk_cpp(base)


def _is_oracle_dir(rel):
    return (rel.startswith(STD14_DIR + "/")
            or rel.startswith(CONFORMANCE_DIR + "/"))


def _rel_kind(rel):
    """按路径判定测试类别：negative/unit/integration/regression/std14。"""
    prefix = rel + "/"
    if (NEGATIVE_DIR + "/") == prefix[:len(NEGATIVE_DIR) + 1] \
            or rel.startswith(NEGATIVE_DIR + "/"):
        return "negative"
    if rel.startswith(STD14_DIR + "/"):
        return "std14"
    if rel.startswith(CONFORMANCE_DIR + "/"):
        return "conformance"
    if rel.startswith(REGRESSION_DIR + "/"):
        return "regression"
    if rel.startswith(INTEGRATION_DIR + "/"):
        return "integration"
    if rel.startswith(UNIT_DIR + "/"):
        return "unit"
    return "support"


def scan(root, modules=None):
    """扫描 tests 全树（.cpp/.hpp）+ 测试规则文档/CMake/profile，返回 ScanResult。

    modules 缺省 = 全量；给定 --module 时只查该模块的单元/回归/负向/C++14 测试
    + tests/support 共享头；集成测试无法按模块归属，模块模式不纳入；规则文档、
    CMake、profile 始终检查。
    """
    res = ScanResult()
    asserting = _collect_asserting_symbols(root)
    for path in _walk_tests(root):
        rel = rel_posix(path, root)
        if not _in_scope(rel, modules):
            continue
        raw = read_text(path)
        stripped = strip_code(raw)
        is_cxx14 = _is_oracle_dir(rel)
        is_hpp = rel.endswith(".hpp")
        kind = _rel_kind(rel)
        test_bodies = []
        if is_hpp:
            res.headers.append(rel)
        elif kind == "negative":
            res.negative.append(rel)
        else:
            is_gtest = rel.endswith(GTEST_SUFFIX)
            if is_gtest:
                res.gtest.append(rel)
            else:
                res.aux.append(rel)
            if kind == "regression":
                res.regression.append(rel)
            if kind == "std14":
                res.std14.append(rel)
            if is_gtest:
                test_bodies = check_gtest(res, rel, raw, stripped, asserting)
        check_includes(res, rel, raw)
        check_platform_branch(res, rel, stripped)
        check_weakening(res, rel, stripped, test_bodies)
        check_std_oracle(res, rel, raw, stripped, is_cxx14)
        check_internal_refs(res, rel, stripped)
        check_deleted_assets(res, rel, raw)
        if kind == "negative":
            check_negative(res, rel, raw)
    # R8：已删支持头不得重新出现
    for rel in DELETED_SUPPORT_FILES:
        if os.path.exists(os.path.join(root, rel)):
            res.add("R8", rel, None, "已删除的支持头重新出现（须删除）")
    check_docs(res, root)
    check_cmake_profile(res, root)
    return res


# ---------------------------------------------------------------------------
# 报告
# ---------------------------------------------------------------------------
def report(root, res, gate_mode=True, verbose=False):
    """打印检查报告并返回进程退出码（违规 1 / 全绿 0）。"""
    total = res.total()
    print("== 测试纯净度门禁（铁面规则；profile=%s）" % PROF.name)
    print("   仓库根：%s" % root)
    print("   扫描：gtest TU %d 个（%s、%s、%s、%s）；辅助 TU %d 个；负向用例"
          " %d 个；测试 helper 头 %d 个；合计 %d 个测试源文件"
          "（其中回归目录 %d 个、C++14 标准模式目录 %d 个）"
          % (len(res.gtest), UNIT_DIR, INTEGRATION_DIR, REGRESSION_DIR,
             STD14_DIR or "<未声明>", len(res.aux), len(res.negative),
             len(res.headers), res.files_checked() + len(res.headers),
             len(res.regression), len(res.std14)))
    print("   白名单：公开聚合头/标准头/gtest/本地 helper；断言的 std:: 仅数据/"
          "异常类型（profile 声明）；测试侧零豁免")
    if verbose:
        print("   扫描清单：")
        for label, files in (("gtest", res.gtest), ("aux", res.aux),
                             ("negative", res.negative),
                             ("header", res.headers)):
            for rel in files:
                print("     [%-8s] %s" % (label, rel))
    if total:
        print("\n违规明细（共 %d 处）：" % total)
        for rid, _title in RULES:
            for item in res.violations[rid]:
                print("  [%s] %s" % (rid, item))
        print("")
    results = Results()
    for rid, title in RULES:
        bad = res.violations[rid]
        hint = "；".join(bad[:3]) + ("；…" if len(bad) > 3 else "")
        results.add("%s %s" % (rid, title), "违规 %d 处" % len(bad),
                    not bad, hint, klass=("A" if bad else None))
    print("\n   规则计数：%s" % "  ".join(
        "%s=%d" % (rid, len(res.violations[rid])) for rid in RULE_IDS))
    print("   门禁模式：%s（违规退出 1，全绿退出 0）"
          % ("--gate" if gate_mode else "手工（同一判定口径）"))
    rc = results.summary()
    return EXIT_OK if rc == 0 else EXIT_FAIL


# ---------------------------------------------------------------------------
# 自检：合成树正例/反例（每类违规都必须被判 FAIL；干净树必须 PASS）
# ---------------------------------------------------------------------------
_CLEAN_GTEST = """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>
#include <string>
#include "support/timing_handshake.hpp"
#include "unit/move/support_move_types.hpp"

namespace {

bool clean_helper(int value)
{
    EXPECT_GT(value, 0);
    return value > 0;
}

#define CLEAN_CHECK(value) do { EXPECT_TRUE(clean_helper(value)); } while (0)

} // namespace

TEST(MoveSmoke, Basic)
{
    std::string label("move");
    EXPECT_EQ(label.size(), 4u);
    EXPECT_EQ(2, 1 + 1);
}

TEST(MoveSmoke, ThrowsRuntimeErrorAsData)
{
    EXPECT_THROW(throw std::runtime_error("x"), std::runtime_error);
}

TEST(MoveSmoke, HelperMacroDoWhileAndLambdaReturn)
{
    CLEAN_CHECK(2);
    do { EXPECT_TRUE(clean_helper(2)); } while (0);
    int (*fn)() = []() { return 1; };
    EXPECT_EQ(1, fn());
}
"""

_CLEAN_AUX = """\
#include <cxx14/move/move.hpp>

int move_probe_aux = 0;
"""

_CLEAN_HEADER = """\
#ifndef CXX14_TESTS_MOVE_SUPPORT_MOVE_TYPES_HPP
#define CXX14_TESTS_MOVE_SUPPORT_MOVE_TYPES_HPP

struct MoveProbeType
{
    int value;
};

#endif
"""

_CLEAN_NEGATIVE = """\
// NEG-EXPECT: no matching function
// NEG-LINE
#include <cxx14/move/move.hpp>

int main()
{
    return 0;
}
"""

_CLEAN_STD14_GTEST = """\
#include <cxx14/type_traits/type_traits.hpp>
#include <gtest/gtest.h>
#include <type_traits>

using std::declval;

static_assert(std::is_same<int, int>::value, "std oracle allowed in C++14");

TEST(TypeTraitsCxx14Purity, Clean)
{
    EXPECT_TRUE(noexcept(1 + 1));
    EXPECT_TRUE((std::is_same<int, int>::value));
}
"""

_CLEAN_BAD_STD14 = """\
#include <cxx14/type_traits/type_traits.hpp>
#include <gtest/gtest.h>

#if __cplusplus >= 201402L
TEST(TypeTraitsCxx14Purity, BadBranch)
{
    EXPECT_EQ(3, 1 + 2);
}
#endif
"""

_CLEAN_SUPPORT = """\
#ifndef CXX14_TESTS_SUPPORT_TIMING_HANDSHAKE_HPP
#define CXX14_TESTS_SUPPORT_TIMING_HANDSHAKE_HPP

#include <cxx14/concurrency/concurrency.hpp>

#endif
"""

_CLEAN_README = """\
# 测试铁面规则（摘要，详见 docs/铁面测试规范.md）

- 测试源只允许公开聚合头、标准 C++ 头、gtest 头与 tests 内本地 .hpp helper；
  `tests/support/` 只放白名单 helper。
- 禁止任何条件编译分支（include guard 除外）、`#pragma`、平台/编译器/标准
  探测标识符。
- 禁止测试侧宏/能力开关/配置注入；C++14 对拍只走 `tests/cxx14/`，
  仅由构建层语言能力门注册。
- 断言直接写在 TEST 内，或经本地无条件断言 helper（函数/宏）传递；不得弱化、
  恒真、跳过、空操作或借宏隐藏条件执行；helper 在所有机器执行同一断言集。
- 非 `tests/cxx14/` 测试不得用 std 算法/trait/工具函数作为 oracle；std 只作
  输入数据与异常类型（白名单见 profile）。
- 约定：R1 include 白名单；R2 禁条件分支/探测标识符；R3 禁平台头；R4 禁相对
  include；R5 gtest 纪律；R6 每个 TEST 有断言；R7 负向规格；R8 禁已删资产；
  R9 禁测试侧宏与弱化；R10 断言禁 std oracle；R11 禁 oracle 头；R12 using std；
  R13 README 禁旧规则；R14 禁内部实现引用；R15 CMake/profile 禁编译器条件与
  注入。
"""

_CLEAN_README_CXX14 = """\
# C++14 标准模式测试（tests/cxx14）

本目录由构建层 C++14 语言能力门注册，只做 C++14 标准模式下的标准对拍：
允许 `std::` 对照与直接 `noexcept(...)` / `std::is_same` 等对拍写法；同样
禁止条件分支、平台/编译器/标准探测标识符、测试侧宏与内部实现引用。

- 目录：`tests/cxx14/<module>/<topic>_test.cpp`；公开聚合头 + std + gtest。
- 登记：`CXX14_ENABLE_CXX14_TESTS=AUTO` 时构建层探测 C++14 语言能力；失败
  只告警不注册，不裁剪/不注入测试源码宏。
- 标签：`cxx14_public;cxx14_std14;cxx14_module_<module>`。
- 断言直接写在 TEST 内或经本地无条件断言 helper 传递；不得弱化/跳过/空操作/借宏
  隐藏条件。
"""

_CLEAN_CMAKE = """\
# tests/CMakeLists.txt（铁面规则：只保留 GLOB/目标/标签/语言模式注册）
cxx14_configure_std14_tests(CXX14_STD14_ENABLED)
if(CXX14_STD14_ENABLED)
    file(GLOB_RECURSE CXX14_STD14_TEST_SOURCES "cxx14/*/*_test.cpp")
    foreach(src IN LISTS CXX14_STD14_TEST_SOURCES)
        cxx14_add_test_exe("${src}" STD14)
    endforeach()
endif()
"""

_CLEAN_PROFILE = {
    "name": "cxx14",
    "package": "cxx14",
    "umbrella": "cxx14/cxx14.hpp",
    "top_allowed_files": ["cxx14.hpp", "version.hpp", "cstdint.hpp",
                          "cstddef.hpp"],
    "modules": ["move", "type_traits", "concurrency"],
    "test": {
        "unit_dir": "tests/unit",
        "integration_dir": "tests/integration",
        "negative_dir": "tests/negative",
        "regression_dir": "tests/regression",
        "std14_dir": "tests/cxx14",
        "support_allowed_headers": ["support/timing_handshake.hpp"],
        "oracle_headers": ["algorithm", "functional", "type_traits",
                           "numeric", "chrono", "thread", "mutex", "atomic",
                           "future", "condition_variable", "shared_mutex",
                           "tuple", "bitset", "memory"],
        "std_oracle_allowlist": ["size_t", "string", "runtime_error"],
        "stale_doc_tokens": ["边界", "分档", "CXX14_TEST_", "CXX14_TT_"],
    },
}


def _write_tree_files(root, files):
    for rel, text in files:
        write_text(os.path.join(root, rel), text)


def _build_clean_tree(root):
    """全部规则都合规的合成树（正例：单元/集成/回归/C++14 + 辅助 TU + 负向 + 头 + 文档/CMake/profile）。"""
    _write_tree_files(root, (
        ("tests/unit/move/move_smoke_test.cpp", _CLEAN_GTEST),
        ("tests/unit/move/move_smoke_tu1.cpp", _CLEAN_AUX),
        ("tests/unit/move/support_move_types.hpp", _CLEAN_HEADER),
        ("tests/support/timing_handshake.hpp", _CLEAN_SUPPORT),
        ("tests/integration/move_algo_test.cpp", _CLEAN_GTEST),
        ("tests/regression/move/hunt_r1_c1_01_test.cpp", _CLEAN_GTEST),
        ("tests/negative/move/neg_swap_nocopy.cpp", _CLEAN_NEGATIVE),
        ("tests/cxx14/type_traits/type_traits_cxx14_clean_test.cpp",
         _CLEAN_STD14_GTEST),
        ("tests/README.md", _CLEAN_README),
        ("tests/cxx14/README.md", _CLEAN_README_CXX14),
        ("tests/CMakeLists.txt", _CLEAN_CMAKE),
        ("tools/gate/profiles/cxx14.json",
         json.dumps(_CLEAN_PROFILE, ensure_ascii=False, indent=2) + "\n"),
    ))


# (相对路径, 内容)；每条规则至少一个反例文件。
_BAD_FIXTURES = (
    # R1：detail 细头 / 模块内细头 / support 非白名单 / 未知系统头
    ("tests/unit/move/detail_include_test.cpp", """\
#include <cxx14/move/detail/impl.hpp>
#include <gtest/gtest.h>

TEST(MoveDetailInclude, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R2：条件编译分支 + 编译器探测宏
    ("tests/unit/move/platform_branch_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

#if defined(_MSC_VER)
#define MOVE_PLATFORM 1
#endif

TEST(MovePlatformBranch, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R2+R9：能力宏守卫形态（#ifdef / #if defined(M)&&M 均已废除，一律 R2/R9）
    ("tests/unit/move/bad_guard_test.cpp", """\
#include <cxx14/chrono/chrono.hpp>
#include <gtest/gtest.h>

#ifdef CXX14_CHRONO_HAS_STEADY_CLOCK
TEST(ChronoBadGuard, Ifdef)
{
    EXPECT_EQ(2, 1 + 1);
}
#endif
"""),
    # R2：pragma 编译器抑制
    ("tests/unit/move/pragma_test.cpp", """\
#pragma GCC diagnostic ignored "-Wunused"
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MovePragma, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R3：系统/平台头
    ("tests/unit/move/sys_header_test.cpp", """\
#include <pthread.h>
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveSysHeader, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R4：相对路径 quoted include
    ("tests/unit/move/relative_include_test.cpp", """\
#include "../move/impl.hpp"
#include <gtest/gtest.h>

TEST(MoveRelativeInclude, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R5：自带 main / GTEST_SKIP / DISABLED_ / 恒真断言
    ("tests/unit/move/own_main_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveOwnMain, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}

int main()
{
    return 0;
}
"""),
    ("tests/unit/move/runtime_skip_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveRuntimeSkip, Bad)
{
    GTEST_SKIP();
    EXPECT_EQ(2, 1 + 1);
}
"""),
    ("tests/unit/move/disabled_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveDisabled, DISABLED_Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    ("tests/unit/move/tautology_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveTautology, Bad)
{
    EXPECT_TRUE(true);
}
"""),
    # R6：空测试（无 TEST/断言）与 TEST 内无断言
    ("tests/unit/move/empty_test.cpp", """\
/* 空测试：既无 TEST() 也无断言。 */
int move_empty_probe = 0;
"""),
    ("tests/unit/move/test_without_assert_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveNoAssert, Bad)
{
    int value = 1;
    value += 1;
}
"""),
    ("tests/unit/move/helper_no_assert_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

namespace {
void move_helper_no_assert(int value)
{
    value += 1;
    (void)value;
}
}

TEST(MoveHelperNoAssert, Bad)
{
    move_helper_no_assert(1);
}
"""),
    # 辅助 TU：只受 R1–R4/R8–R12/R14 约束，不要求 TEST/断言。
    ("tests/unit/move/aux_detail_tu1.cpp", """\
#include <cxx14/move/detail/impl.hpp>

int move_aux_bad = 0;
"""),
    # R7：负向规格缺失 / 措辞绑定
    ("tests/negative/move/neg_bad_spec.cpp", """\
#include <cxx14/move/move.hpp>
"""),
    ("tests/negative/move/neg_bad_wording.cpp", """\
// NEG-EXPECT: gcc: error: no matching function
// NEG-LINE
#include <cxx14/move/move.hpp>
"""),
    # 回归目录同样纳入全部规则（不是扫描盲区）。
    ("tests/regression/move/hunt_r1_c1_02_test.cpp", """\
#include <cxx14/move/detail/impl.hpp>
#include <gtest/gtest.h>

// REGRESSION: HUNT-R1-C1-02
TEST(MoveRegressionDetailInclude, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R8：已删资产引用 + 已删支持头复活
    ("tests/unit/move/deleted_asset_test.cpp", """\
/* 旧 assets：api_probe/conformance.hpp + CONFORMANCE-ROW 已删除。 */
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveDeletedAsset, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    ("tests/support/cxx14_trait_exact.hpp", """\
#ifndef CXX14_SUPPORT_TRAIT_EXACT_HPP
#define CXX14_SUPPORT_TRAIT_EXACT_HPP

#endif
"""),
    # R9：测试侧分档/能力宏 + 静默弱化（常量 if、||true、宏藏断言、提前 return、空宏）
    ("tests/unit/move/weakening_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

#define CHECK_ALWAYS(x) EXPECT_TRUE(x)
#define CHECK_COND(x) if (false) EXPECT_TRUE(x)
#define MY_NOOP(x) do { } while (0)

TEST(MoveWeakening, Bad)
{
    int value = 1;
    if (false)
        EXPECT_EQ(value, 2);
    while (false)
        EXPECT_TRUE(value == 1);
    if (value == 1)
        return;
    EXPECT_TRUE(value == 1 || true);
    CHECK_ALWAYS(value == 1);
    CHECK_COND(value == 1);
    MY_NOOP(value);
    EXPECT_EQ(CXX14_TEST_STD_LEVEL, 0);
    EXPECT_TRUE(CXX14_CHRONO_HAS_STEADY_CLOCK);
}
"""),
    # R10：非 C++14 断言 std oracle（含续行），同时用数据白名单做正例对照
    ("tests/unit/move/std_oracle_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>
#include <string>

TEST(MoveStdOracle, Bad)
{
    std::string data("x");
    EXPECT_EQ(data.size(), 1u);
    EXPECT_TRUE(std::is_same<int, int>::value);
    EXPECT_TRUE((std::is_same<int, int>::value));
    EXPECT_EQ(std::strlen("abc"), 3u);
    EXPECT_EQ(
        std::distance(data.begin(), data.end()),
        1);
    EXPECT_TRUE(std::less<int>()(1, 2));
}
"""),
    # R11：非 C++14 测试 include oracle 标准头
    ("tests/unit/move/oracle_header_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>
#include <functional>

TEST(MoveOracleHeader, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R12：using namespace std / 非 C++14 using std::swap
    ("tests/unit/move/using_std_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

using std::swap;

TEST(MoveUsingStd, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    ("tests/unit/move/using_ns_std_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

using namespace std;

TEST(MoveUsingNsStd, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R14：内部实现引用（宏 / 命名空间）
    ("tests/unit/move/internal_ref_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveInternalRef, Bad)
{
    int a = sizeof(CXX14_DETAIL_NOEXCEPT);
    int b = sizeof(cxx14::detail::__move_probe);
    EXPECT_EQ(a + b, 0);
}
"""),
    # R2+R6+R10+R13/R15 由独立文档/CMake/profile 夹具覆盖（见 _BAD_DOC_FILES）。
    # R2：C++14 目录同样禁分支/探测宏；R1：C++14 目录同禁 detail
    ("tests/cxx14/type_traits/type_traits_cxx14_branch_test.cpp", _CLEAN_BAD_STD14),
    ("tests/cxx14/type_traits/detail_include_test.cpp", """\
#include <cxx14/type_traits/detail/impl.hpp>
#include <gtest/gtest.h>

TEST(TypeTraitsCxx14Detail, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
)

_BAD_DOC_FILES = (
    ("tests/README.md", """\
# 旧规则残留

- 边界：旧编译器按条件分档；CXX14_TEST_STD_LEVEL 由 CMake 注入。
- 能力分档：CXX14_TT_TRAIT_EXACT / CXX14_STD14_A3_EXACT。
- 编译器旗标：-Wno-c++11-long-long / /wd4290。
"""),
    ("tests/CMakeLists.txt", """\
# 旧测试 CMake：编译器条件与宏注入
if(MSVC)
    target_compile_options(demo PRIVATE /wd4290)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(demo PRIVATE -Wno-c++11-long-long)
endif()
target_compile_definitions(demo PRIVATE CXX14_TEST_STD_LEVEL=__cplusplus)
check_cxx_source_compiles("#include <type_traits>" CXX14_STD14_PROBE)
"""),
    ("tools/gate/profiles/cxx14.json",
     json.dumps({"name": "cxx14", "package": "cxx14", "test": {
         "unit_dir": "tests/unit",
         "purity_capability_guards": ["CXX14_CHRONO_HAS_STEADY_CLOCK"],
     }}, ensure_ascii=False, indent=2) + "\n"),
    ("cmake/cxx14_cmake_compat.cmake", """\
# 旧构建基线：按编译器/版本追加旗标
if(MSVC)
    target_compile_options(demo PRIVATE /wd4290)
endif()
target_compile_options(demo PRIVATE -Wno-c++11-long-long -fno-strict-aliasing)
"""),
)


def _build_bad_tree(root):
    _build_clean_tree(root)
    for rel, text in _BAD_FIXTURES:
        write_text(os.path.join(root, rel), text)
    for rel, text in _BAD_DOC_FILES:
        write_text(os.path.join(root, rel), text)


def _std14_scope_checks(tmp, checks):
    """C++14 标准模式目录的扫描自证：纳入扫描、std 对拍允许、但分支/detail 仍禁。"""
    clean = os.path.join(tmp, "std14_clean")
    _build_clean_tree(clean)
    res = scan(clean, None)
    checks.expect("干净合成树 C++14 目录：1 个 TU、std 对拍 0 违规",
                  len(res.std14) == 1 and res.total() == 0,
                  "std14=%s 违规 %d：%s" % (
                      res.std14, res.total(),
                      [x for r in RULE_IDS for x in res.violations[r]][:4]))
    mod_res = scan(clean, ["type_traits"])
    checks.expect("C++14 标准模式目录 --module 过滤生效",
                  len(mod_res.std14) == 1 and mod_res.total() == 0,
                  "std14=%s 违规 %d" % (mod_res.std14, mod_res.total()))
    bad = os.path.join(tmp, "std14_bad")
    _build_clean_tree(bad)
    write_text(os.path.join(
        bad, STD14_DIR, "type_traits/type_traits_cxx14_branch_test.cpp"),
        _CLEAN_BAD_STD14)
    write_text(os.path.join(
        bad, STD14_DIR, "type_traits/detail_include_test.cpp"),
        "#include <cxx14/type_traits/detail/impl.hpp>\n")
    bad_res = scan(bad, None)
    checks.expect("C++14 目录非盲区：__cplusplus 分支/探测宏判 R2",
                  any("type_traits_cxx14_branch" in x
                      for x in bad_res.violations["R2"]),
                  "R2=%s" % [x for x in bad_res.violations["R2"][:2]])
    checks.expect("C++14 目录仍受 R1（禁 detail/细头）约束",
                  any("detail_include" in x
                      for x in bad_res.violations["R1"]),
                  "R1=%s" % [x for x in bad_res.violations["R1"][:2]])


def _selftest_clean_tree(tmp, checks):
    """干净合成树：0 违规、文件计数、回归/C++14 纳入、模块过滤、--gate 退出 0。"""
    clean = os.path.join(tmp, "clean")
    _build_clean_tree(clean)
    clean_res = scan(clean, None)
    checks.expect("干净合成树 0 违规", clean_res.total() == 0,
                  "违规 %d 处：%s" % (
                      clean_res.total(),
                      [x for r in RULE_IDS
                       for x in clean_res.violations[r]][:5]))
    checks.expect(
        "干净合成树文件计数（4 gtest + 1 辅助 + 1 负向 + 2 helper 头）",
        (len(clean_res.gtest), len(clean_res.aux),
         len(clean_res.negative), len(clean_res.headers)) == (4, 1, 1, 2),
        "%d/%d/%d/%d" % (len(clean_res.gtest), len(clean_res.aux),
                         len(clean_res.negative), len(clean_res.headers)))
    checks.expect("干净合成树回归/C++14 目录纳入扫描（各 1 个 .cpp）",
                  len(clean_res.regression) == 1
                  and len(clean_res.std14) == 1,
                  "regression=%d std14=%d" % (
                      len(clean_res.regression), len(clean_res.std14)))
    checks.expect("干净合成树 R13/R15 文档/CMake/profile 检查为 0",
                  not clean_res.violations["R13"]
                  and not clean_res.violations["R15"],
                  "R13=%s R15=%s" % (clean_res.violations["R13"][:2],
                                     clean_res.violations["R15"][:2]))
    module_res = scan(clean, ["move"])
    checks.expect("干净合成树 --module move 0 违规",
                  module_res.total() == 0,
                  "%d 处：%s" % (
                      module_res.total(),
                      [x for r in RULE_IDS
                       for x in module_res.violations[r]][:5]))
    with contextlib.redirect_stdout(io.StringIO()):
        clean_rc = report(clean, clean_res, gate_mode=True)
    checks.expect("干净合成树 --gate 退出 0", clean_rc == 0,
                  "rc=%d" % clean_rc)

    _std14_scope_checks(tmp, checks)


def _selftest_bad_scan(bad, checks):
    """违规合成树：R1–R16 全类命中，核对 R1/R5/R6/R9/R10 细项。"""
    _build_bad_tree(bad)
    # HUNT-R3 回归：续行 include 细头必须命中 R1。
    write_text(os.path.join(bad, "tests/unit/demo/bad_cont_include_test.cpp"),
               "#include \\\n<cxx14/demo/extra.hpp>\n"
               "TEST(DemoCont, X) { EXPECT_EQ(1, 1); }\n")
    bad_res = scan(bad, None)
    got = set(rid for rid in RULE_IDS if bad_res.violations[rid])
    for rid, title in RULES:
        checks.expect("违规合成树命中 %s" % title, rid in got,
                      "未命中 %s" % rid)
    checks.expect("违规合成树覆盖全部 %d 类规则" % len(RULE_IDS),
                  got == set(RULE_IDS), "实际 %s" % sorted(got))
    checks.expect("R5 命中 GTEST_SKIP 与 DISABLED_",
                  any("GTEST_SKIP" in x for x in bad_res.violations["R5"])
                  and any("DISABLED_" in x
                          for x in bad_res.violations["R5"]),
                  "；".join(bad_res.violations["R5"][:4]))
    checks.expect("R6 逐个 TEST 判空（test_without_assert 命中）",
                  any("test_without_assert" in x
                      for x in bad_res.violations["R6"]),
                  "；".join(bad_res.violations["R6"][:3]))
    checks.expect("R6 helper 无断言仍判空（helper_no_assert 命中）",
                  any("helper_no_assert" in x
                      for x in bad_res.violations["R6"]),
                  "；".join(bad_res.violations["R6"][:3]))
    r9 = "；".join(bad_res.violations["R9"])
    checks.expect("R9 命中 CXX14_TEST_*/CXX14_CHRONO_HAS_* 宏与 if(false)/return/宏藏断言",
                  all(tok in r9 for tok in ("CXX14_TEST_STD_LEVEL",
                                            "CXX14_CHRONO_HAS_STEADY_CLOCK",
                                            "weakening_test", "CHECK_COND",
                                            "常量条件 while")),
                  r9[:200])
    r10 = "；".join(bad_res.violations["R10"])
    checks.expect("R10 命中 std::is_same / std::strlen / 续行 std::distance / std::less",
                  all(tok in r10 for tok in ("std::is_same", "std::strlen",
                                             "std::distance", "std::less")),
                  r10[:200])
    checks.expect("R10 不误报 std 数据/异常白名单（std::string/runtime_error）",
                  "std::string" not in r10 and "std::runtime_error" not in r10,
                  r10[:160])
    return bad_res


def _selftest_bad_edges(bad, bad_res, checks):
    """违规合成树：R11–R15、R1 续行、R7 文案、回归/辅助 TU、R8、--gate 退出码。"""
    def v(rid):
        return "；".join(bad_res.violations[rid])
    checks.expect("R11 命中 oracle 头 <functional>（非 C++14）",
                  "<functional>" in v("R11"), v("R11")[:120])
    checks.expect("R12 命中 using namespace std 与非 C++14 using std::swap",
                  "using namespace std" in v("R12")
                  and "using std::swap" in v("R12"), v("R12")[:160])
    checks.expect("R13 命中 README 旧规则词（边界/能力分档/CXX14_TEST_）",
                  "README.md" in v("R13"), v("R13")[:160])
    checks.expect("R14 命中 CXX14_DETAIL_NOEXCEPT 与 cxx14::detail::",
                  "CXX14_DETAIL_NOEXCEPT" in v("R14")
                  and "cxx14::detail::" in v("R14"), v("R14")[:160])
    checks.expect("R15 命中 CMake MSVC//wd/-Wno-/CXX14_TEST_ 注入与 profile 旧键",
                  "tests/CMakeLists.txt" in v("R15")
                  and "purity_capability_guards" in v("R15"), v("R15")[:160])
    checks.expect("R16 命中构建层 compat 基线旗标（/wd/-Wno-/-fno-）",
                  "cmake/cxx14_cmake_compat.cmake" in v("R16"), v("R16")[:160])
    checks.expect("R1 续行 include 细头不得绕过（HUNT-R3 回归）",
                  "bad_cont_include" in v("R1"), v("R1")[:160])
    checks.expect("R7 绑定编译器文案被拒", "gcc" in v("R7"), v("R7")[:120])
    checks.expect("回归目录纳入 R1 检查（不是扫描盲区）",
                  "regression/" in v("R1"), v("R1")[:160])
    checks.expect("辅助 TU 纳入 R1 但不报 R6",
                  "aux_detail_tu1" in v("R1")
                  and "aux_detail_tu1" not in v("R6"),
                  "R1=%s R6=%s" % (v("R1")[:80], v("R6")[:80]))
    checks.expect("R8 判已删支持头重新出现",
                  "cxx14_trait_exact" in v("R8"), v("R8")[:160])
    with contextlib.redirect_stdout(io.StringIO()):
        bad_rc = report(bad, bad_res, gate_mode=True)
    checks.expect("违规合成树 --gate 退出 1", bad_rc == 1, "rc=%d" % bad_rc)


def _selftest_bad_tree(tmp, checks):
    """违规合成树：R1–R16 全类命中、逐条规则断言、--gate 退出 1。"""
    bad = os.path.join(tmp, "bad")
    bad_res = _selftest_bad_scan(bad, checks)
    _selftest_bad_edges(bad, bad_res, checks)


def selftest():
    """合成树自证：每类违规都判 FAIL；干净合成树判 PASS（退出 0）。"""
    checks = SelfChecks()
    tmp = tempfile.mkdtemp(prefix="test-purity-selftest-")
    try:
        _selftest_clean_tree(tmp, checks)
        _selftest_bad_tree(tmp, checks)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return checks.report("干净合成树 PASS + 每类违规 FAIL + 退出码 0/1；"
                         "C++14 标准模式目录纳入扫描、std 对拍允许但分支/内部实现仍禁")


def main():
    configure_stdio()
    ap = argparse.ArgumentParser(
        description="测试纯净度门禁（铁面规则：include 白名单/禁条件编译与探测宏/"
                    "禁测试侧宏与弱化/断言禁 std oracle/README/CMake/profile）")
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认：本工具上一级）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式（CTest 契约：违规退出 1；判定口径与手工相同）")
    ap.add_argument("--module", default="",
                    help="只检查某个模块（tests/unit/<模块>/、"
                         "tests/regression/<模块>/、tests/cxx14/<模块>/、"
                         "tests/negative/<模块>/ 与 tests/support；集成测试不纳入"
                         "模块模式）")
    ap.add_argument("--selftest", action="store_true",
                    help="合成树正例/反例自检（不扫描真实仓库）")
    ap.add_argument("--json", action="store_true",
                    help="输出机器可读 JSON（不打印人工报告）")
    ap.add_argument("--verbose", action="store_true",
                    help="打印被检文件清单")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    layout = resolve_repo(args.repo or ".", PKG, tool="test_purity")
    root = layout.root
    modules = None
    if args.module:
        if args.module not in MODULES:
            print("test_purity: ERROR: 未知模块 %s（可选：%s）"
                  % (args.module, ", ".join(MODULES)))
            return EXIT_USAGE
        modules = [args.module]
    for sub in (UNIT_DIR, NEGATIVE_DIR, REGRESSION_DIR):
        if not os.path.isdir(os.path.join(layout.src, sub)):
            print("test_purity: ERROR: 测试目录缺失：%s（拒绝空扫描 = 假 PASS）"
                  % os.path.join(layout.src, sub))
            return EXIT_USAGE

    res = scan(root, modules)
    rc = EXIT_OK if res.total() == 0 else EXIT_FAIL
    if args.json:
        payload = {
            "tool": "test_purity",
            "profile": PROF.name,
            "repo": root,
            "scope": {
                "unit_dir": UNIT_DIR,
                "integration_dir": INTEGRATION_DIR,
                "negative_dir": NEGATIVE_DIR,
                "regression_dir": REGRESSION_DIR,
                "std14_dir": STD14_DIR,
                "modules": modules or list(MODULES),
                "gtest_tus": len(res.gtest),
                "aux_tus": len(res.aux),
                "negative_cases": len(res.negative),
                "helper_headers": len(res.headers),
                "regression_files": len(res.regression),
                "std14_files": len(res.std14),
            },
            "rules": [
                {"id": rid, "title": title,
                 "violations": list(res.violations[rid])}
                for rid, title in RULES
            ],
            "files_checked": res.files_checked(),
            "headers_checked": res.headers_checked(),
            "violations": res.total(),
            "ok": res.total() == 0,
            "exit": rc,
        }
        print(json.dumps(payload, ensure_ascii=False, indent=2))
        return rc
    return report(root, res, gate_mode=args.gate, verbose=args.verbose)


if __name__ == "__main__":
    sys.exit(main())
