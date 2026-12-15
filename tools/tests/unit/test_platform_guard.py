# -*- coding: utf-8 -*-
"""platform_guard.py 单元测试。

覆盖：R1–R5 单文件规则、R5+ 身份分支/能力白名单、R6 单 owner、R7 死宏、
R9 重复条件、仓库扫描、报告与 CLI/--selftest。合成仓库全部建在
``tmp_path`` 下，不依赖真实仓库头文件与外部工具。
"""
from __future__ import print_function

import json
import os
import runpy
import sys

import pytest

import platform_guard


# ---------------------------------------------------------------------------
# fixture 辅助
# ---------------------------------------------------------------------------
def _write(path, text, encoding="utf-8"):
    parent = os.path.dirname(str(path))
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(str(path), "w", encoding=encoding) as fh:
        fh.write(text)
    return str(path)


def build_repo(tmp_path):
    """合成仓库：include/cxx14 头 + tests/src 引用。返回仓库根。"""
    repo = tmp_path / "repo"
    inc = repo / "include" / "cxx14"
    _write(inc / "atomic" / "atomic.hpp",
           "#define CXX14_ATOMIC_BACKEND_ID 1\n"
           "#define CXX14_DEMO_DEAD 1\n"
           "#include <windows.h>\n"
           "static inline void demo(void) __attribute__((unused));\n")
    _write(inc / "other.hpp",
           "#define CXX14_ATOMIC_BACKEND_ID 2\n"
           "#if CXX14_COMPILER_MSVC\n"
           "#endif\n")
    _write(inc / "detail" / "platform" / "select" / "backend.hpp",
           "#if CXX14_HAS_RTTI\n"
           "#endif\n"
           "#if defined(_WIN32)\n"
           "#endif\n"
           "#include <windows.h>\n")
    for name in ("one", "two", "three"):
        _write(inc / "dup" / (name + ".hpp"),
               "#if defined(CXX14_TT_CLASSIC) && 1\n"
               "#endif\n")
    _write(repo / "tests" / "t.cpp",
           "int x = CXX14_ATOMIC_BACKEND_ID;\n")
    (repo / "cmake").mkdir()
    return str(repo)


def scan_text(rel, text):
    return platform_guard.scan_header(rel, text)


# ---------------------------------------------------------------------------
# 基础判定辅助
# ---------------------------------------------------------------------------
def test_is_system_header():
    assert platform_guard.is_system_header("windows.h")
    assert platform_guard.is_system_header("  pthread.h  ")
    assert platform_guard.is_system_header("sys/time.h")
    assert platform_guard.is_system_header("IOKit/IOKitLib.h")
    assert platform_guard.is_system_header("windows/win.h")
    assert not platform_guard.is_system_header("cstddef")
    assert not platform_guard.is_system_header("cxx14/atomic/atomic.hpp")


def test_classify_zone_all_zones():
    assert platform_guard.classify_zone(
        "cxx14/detail/platform/detect.hpp") == "detect"
    assert platform_guard.classify_zone(
        "cxx14/detail/platform/compiler/type_traits_language.hpp"
    ) == "tt_language"
    assert platform_guard.classify_zone(
        "cxx14/detail/platform/os/posix/clock.hpp") == "backend"
    assert platform_guard.classify_zone(
        "cxx14/detail/platform/select/backend.hpp") == "select"
    assert platform_guard.classify_zone(
        "cxx14/detail/platform/platform.hpp") == "platform_core"
    assert platform_guard.classify_zone(
        "cxx14/atomic/atomic.hpp") == "business"


def test_is_public_business():
    f = platform_guard.is_public_business
    assert not f("other/x.hpp")
    assert f("cxx14/cxx14.hpp")            # 伞头
    assert f("cxx14/version.hpp")          # 顶层公开头
    assert f("cxx14/atomic/atomic.hpp")
    assert not f("cxx14/detail.hpp")       # 顶层文件，无模块子目录
    assert not f("cxx14/container/detail/x.hpp")
    assert not f("cxx14/detail/platform/detect.hpp")


def test_matches_any():
    patterns = platform_guard.BUSINESS_ALLOWED_CAPABILITY_PATTERNS
    assert platform_guard._matches_any(patterns, "CXX14_HAS_RTTI")
    assert not platform_guard._matches_any(patterns, "CXX14_COMPILER_MSVC")


def test_logical_lines_merges_continuations():
    assert platform_guard._logical_lines(["a \\", "b", "c"]) == [
        (1, "a  b"), (3, "c")]
    # 末尾仍处于续行（无后续物理行）时也要输出。
    assert platform_guard._logical_lines(["#include \\"]) == [
        (1, "#include ")]
    assert platform_guard._logical_lines([]) == []


# ---------------------------------------------------------------------------
# 拆分后的单规则 helper（scan_header 编排，规则实现逐个可测）
# ---------------------------------------------------------------------------
def test_owned_rules_by_zone():
    f = platform_guard._owned_rules
    assert f("detect") == frozenset(["raw_macro"])
    assert f("backend") == frozenset(
        ["raw_macro", "system_header", "attribute", "inline_asm"])
    assert f("tt_language") == frozenset(["dialect_if"])
    assert f("select") == frozenset()
    assert f("business") == frozenset()


def test_line_text_and_violation_record():
    lines = ["a", "b"]
    assert platform_guard._line_text(lines, 1) == "a"
    assert platform_guard._line_text(lines, 5) == ""
    rec = platform_guard._violation("f.hpp", "raw_macro", 2, "_WIN32",
                                    "  " + "x" * 200)
    assert rec["file"] == "f.hpp"
    assert rec["rule"] == "raw_macro"
    assert rec["line"] == 2
    assert rec["token"] == "_WIN32"
    assert rec["snippet"] == "x" * 160
    assert platform_guard._violation(
        "f.hpp", "raw_macro", 2, "_WIN32", None)["snippet"] == ""


def test_unique_tokens():
    tokens = platform_guard._unique_tokens(
        platform_guard.MACRO_TOKEN_RE, "CXX14_A CXX14_A CXX14_B")
    assert tokens == ["CXX14_A", "CXX14_B"]


def test_identity_branch_body():
    f = platform_guard._identity_branch_body
    assert f("#if CXX14_COMPILER_MSVC") == " CXX14_COMPILER_MSVC"
    assert f("#define A CXX14_ARCH_X86") == "#define A CXX14_ARCH_X86"
    assert f("#undef CXX14_PLATFORM_ID") == "#undef CXX14_PLATFORM_ID"
    assert f("#endif") is None
    assert f("int x;") is None


# ---------------------------------------------------------------------------
# scan_header：R1–R5
# ---------------------------------------------------------------------------
BUSINESS_BAD = """\
#include <windows.h>
#include <pthread.h>
#if defined(_WIN32) || defined(__GNUC__)
# define DEMO_PLATFORM 1
#endif
#if CXX14_PLATFORM_POSIX
# define DEMO_POSIX 1
#endif
#if CXX14_COMPILER_MSVC || CXX14_GTHREAD_PTHREAD
# define DEMO_IDENTITY 1
#endif
#if __cplusplus >= 201103L
# define DEMO_DIALECT 1
#endif
static inline void demo(void) __attribute__((unused));
static __declspec(noreturn) void demo2(void);
static inline void demo3(void) { __asm__ volatile("nop"); }
"""


def test_scan_header_quoted_system_header():
    got = scan_text("cxx14/demo/q.hpp", '#include "windows.h"\n')
    assert [v["rule"] for v in got] == ["system_header"]
    assert got[0]["token"] == "windows.h"


def test_scan_header_business_all_rules():
    violations = scan_text("cxx14/demo/bad.hpp", BUSINESS_BAD)
    got = sorted((v["rule"], v["line"], v["token"]) for v in violations)
    assert got == [
        ("attribute", 15, "__attribute__"),
        ("attribute", 16, "__declspec"),
        ("dialect_if", 12, "__cplusplus"),
        ("identity_branch", 6, "CXX14_PLATFORM_POSIX"),
        ("identity_branch", 9, "CXX14_COMPILER_MSVC"),
        ("identity_branch", 9, "CXX14_GTHREAD_PTHREAD"),
        ("inline_asm", 17, "__asm__"),
        ("raw_macro", 3, "_WIN32"),
        ("raw_macro", 3, "__GNUC__"),
        ("system_header", 1, "windows.h"),
        ("system_header", 2, "pthread.h"),
    ]
    assert all(v["file"] == "cxx14/demo/bad.hpp" for v in violations)


def test_scan_header_business_capabilities_clean():
    text = """\
#ifndef _CLEAN_HPP
#define _CLEAN_HPP 1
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
#if CXX14_COMPILER_KNOWN
# define DEMO_KNOWN 1
#endif
#if CXX14_COMPILER_GNU_AT_LEAST_12000
# define DEMO_AT_LEAST 1
#endif
static const char *demo_text = "pthread.h __asm__ __attribute__ _WIN32";
#endif
"""
    assert scan_text("cxx14/demo/clean.hpp", text) == []


def test_scan_header_identity_define_undef_alias():
    text = """\
#define DEMO_ALIAS CXX14_COMPILER_MSVC
#define CXX14_ARCH_X86 1
#undef CXX14_PLATFORM_ID
#define CXX14_HAS_RTTI 1
#undef CXX14_HAS_RTTI
#define CXX14_VERSION_MAJOR 1
#define DEMO_PLAIN 1
"""
    got = sorted((v["rule"], v["line"], v["token"])
                 for v in scan_text("cxx14/demo/identity.hpp", text))
    assert got == [
        ("identity_branch", 1, "CXX14_COMPILER_MSVC"),
        ("identity_branch", 2, "CXX14_ARCH_X86"),
        ("identity_branch", 3, "CXX14_PLATFORM_ID"),
    ]


def test_scan_header_identity_token_dedup():
    violations = scan_text(
        "cxx14/demo/dup.hpp",
        "#if CXX14_COMPILER_MSVC || CXX14_COMPILER_MSVC\n#endif\n")
    assert [(v["rule"], v["token"]) for v in violations] == [
        ("identity_branch", "CXX14_COMPILER_MSVC")]


def test_scan_header_atomic_exception_table():
    rel = "cxx14/atomic/atomic.hpp"
    for macro in ("CXX14_ATOMIC_BACKEND_ID",
                  "CXX14_ATOMIC_BACKEND_ID_ATOMIC",
                  "CXX14_ATOMIC_BACKEND_ID_LOCK",
                  "CXX14_ATOMIC_BACKEND_ID_MSVC",
                  "CXX14_ATOMIC_BACKEND_ID_SYNC"):
        assert scan_text(rel, "#if %s\n#endif\n" % macro) == []
    # 同样的宏放在其它业务头仍违规。
    violations = scan_text("cxx14/demo/x.hpp",
                           "#if CXX14_ATOMIC_BACKEND_ID\n#endif\n")
    assert [v["token"] for v in violations] == ["CXX14_ATOMIC_BACKEND_ID"]


def test_scan_header_dialect_token_dedup():
    violations = scan_text(
        "cxx14/demo/dialect.hpp",
        "#if __cplusplus || __cplusplus\n#endif\n")
    assert [(v["rule"], v["token"]) for v in violations] == [
        ("dialect_if", "__cplusplus")]


def test_scan_header_no_conditional_token_skipped():
    # 非条件行里的身份宏使用不判（库内合法能力派发）。
    assert scan_text(
        "cxx14/demo/plain_use.hpp",
        "inline int demo_arch() { return CXX14_ARCH_X86; }\n") == []
    # 普通 #define 没有 CXX14_ token。
    assert scan_text("cxx14/demo/plain_define.hpp",
                     "#define FOO 1\n") == []


# ---------------------------------------------------------------------------
# scan_header：平台层分区（detect / tt_language / backend / select/core）
# ---------------------------------------------------------------------------
def test_scan_header_detect_zone():
    text = ("#if defined(_WIN32)\n#endif\n"
            "#include <windows.h>\n"
            "static __declspec(x) void f(void);\n"
            "static void g(void) { __asm__(\"nop\"); }\n")
    got = sorted(v["rule"] for v in scan_text(
        "cxx14/detail/platform/detect.hpp", text))
    assert got == ["attribute", "inline_asm", "system_header"]
    # debug/detect 也不允许语言标准分支。
    assert [v["rule"] for v in scan_text(
        "cxx14/detail/platform/detect.hpp",
        "#if __cplusplus >= 201103L\n#endif\n")] == ["dialect_if"]


def test_scan_header_tt_language_zone():
    rel = "cxx14/detail/platform/compiler/type_traits_language.hpp"
    assert scan_text(rel, "#if defined(__cplusplus) && __cplusplus >= 201103L\n"
                          "#endif\n") == []
    # 原始宏不属于 tt_language owner，仍违规。
    assert [v["rule"] for v in scan_text(
        rel, "#if defined(_WIN32)\n#endif\n")] == ["raw_macro"]


def test_scan_header_backend_zone():
    rel = "cxx14/detail/platform/os/posix/demo.hpp"
    text = ("#include <pthread.h>\n"
            "#if defined(_WIN32)\n"
            "static __declspec(x) void f(void);\n"
            "static void g(void) { __asm__(\"nop\"); }\n"
            "#endif\n")
    assert scan_text(rel, text) == []
    assert [v["rule"] for v in scan_text(
        rel, "#if __cplusplus >= 201103L\n#endif\n")] == ["dialect_if"]


def test_scan_header_select_and_platform_core_capability_branch():
    text = ("#if CXX14_HAS_RTTI\n#endif\n"
            "#if CXX14_PLATFORM_ID\n#endif\n"
            "#if defined(CXX14_HAS_RTTI) && defined(CXX14_PLATFORM_ID)\n"
            "#endif\n"
            "#if defined(X)\n#endif\n")
    for rel in ("cxx14/detail/platform/select/demo.hpp",
                "cxx14/detail/platform/platform.hpp"):
        tokens = sorted(v["token"] for v in scan_text(rel, text))
        assert tokens == ["CXX14_HAS_RTTI", "CXX14_HAS_RTTI",
                          "CXX14_PLATFORM_ID", "CXX14_PLATFORM_ID"]


def test_scan_header_private_detail_not_r5_plus():
    # 模块私有 detail 不在 R5+ 范围，但 R1 原始宏仍受约束。
    assert scan_text("cxx14/detail/container/demo.hpp",
                     "#if CXX14_COMPILER_MSVC\n#endif\n") == []
    assert [v["rule"] for v in scan_text(
        "cxx14/detail/container/demo.hpp",
        "#if defined(_WIN32)\n#endif\n")] == ["raw_macro"]


def test_scan_header_snippet_and_line_numbers():
    # 块注释保留行号：include 在第 4 行。
    violations = scan_text("cxx14/demo/lines.hpp",
                            "#if 0\n/* comment\n   more */\n"
                            "#include <windows.h>\n#endif\n")
    assert [(v["rule"], v["line"]) for v in violations] == [
        ("system_header", 4)]
    # snippet 截断到 160 字符。
    long_line = "int " + "x" * 200 + " = _WIN32;"
    truncated = scan_text("cxx14/demo/long.hpp", long_line + "\n")
    assert len(truncated) == 1
    assert len(truncated[0]["snippet"]) == 160


# ---------------------------------------------------------------------------
# 仓库级辅助
# ---------------------------------------------------------------------------
def test_iter_repo_texts(tmp_path):
    repo = tmp_path / "repo"
    inc = repo / "include"
    _write(inc / "cxx14" / "a.hpp", "// comment\nint x = _WIN32;\n")
    _write(inc / "cxx14" / "readme.txt", "ignored")
    _write(repo / "tests" / "t.cpp", "// c\nint y = _WIN32;\n")
    _write(repo / "tests" / "t.h", "int z;\n")
    _write(repo / "tests" / "note.md", "ignored")
    _write(repo / "src" / "s.cc", "int a;\n")
    _write(repo / "src" / "s.c", "int b;\n")
    texts = platform_guard._iter_repo_texts(str(repo), str(inc))
    assert sorted(texts) == ["cxx14/a.hpp", "src/s.c", "src/s.cc",
                             "tests/t.cpp", "tests/t.h"]
    assert texts["tests/t.cpp"] == "\nint y = _WIN32;\n"


def test_collect_defines_and_undefs():
    text = "#define A 1\n  #define B 2\n#undef A\nint C;\n"
    assert platform_guard._collect_defines(text) == [(1, "A"), (2, "B")]
    assert platform_guard._collect_undefs(text) == {"A"}


def test_is_define_name_position():
    text = "#define CXX14_A 1\n"
    assert platform_guard._is_define_name_position(
        text, text.index("CXX14_A"), "CXX14_A")
    # 同一行 RHS 上的 token 不是被定义名。
    assert not platform_guard._is_define_name_position(
        text, text.index("1"), "CXX14_A")
    # 非 #define 行。
    other = "int x = CXX14_A;\n"
    assert not platform_guard._is_define_name_position(
        other, other.index("CXX14_A"), "CXX14_A")
    # 定义名不匹配。
    assert not platform_guard._is_define_name_position(
        text, text.index("CXX14_A"), "CXX14_B")


def test_scan_single_owner_cases():
    r6 = platform_guard.scan_single_owner
    assert r6({}) == []
    assert r6({"cxx14/a/one.hpp": "#define CXX14_CLOCK_SOURCE_ID 1\n"}) == []
    # 非选择宏跨文件定义不判。
    assert r6({
        "cxx14/a/one.hpp": "#define CXX14_DEMO 1\n",
        "cxx14/b/two.hpp": "#define CXX14_DEMO 2\n",
    }) == []
    # 注释掉的 #define 不算定义。
    assert r6({
        "cxx14/a/one.hpp": "// #define CXX14_CLOCK_SOURCE_ID 1\n",
    }) == []
    violations = r6({
        "cxx14/a/one.hpp": "#define CXX14_ATOMIC_BACKEND_ID 1\n",
        "cxx14/b/two.hpp": "#define CXX14_ATOMIC_BACKEND_ID 2\n",
    })
    assert violations == [{
        "file": "cxx14/a/one.hpp, cxx14/b/two.hpp",
        "rule": "single_owner",
        "line": 0,
        "token": "CXX14_ATOMIC_BACKEND_ID",
        "snippet": "定义于 2 个文件：cxx14/a/one.hpp, cxx14/b/two.hpp",
    }]


def test_scan_single_owner_window_exception(monkeypatch):
    monkeypatch.setattr(platform_guard, "SINGLE_OWNER_WINDOW_EXCEPTIONS",
                        (("CXX14_ATOMIC_BACKEND_ID", "窗口例外"),))
    assert platform_guard.scan_single_owner({
        "cxx14/a/one.hpp": "#define CXX14_ATOMIC_BACKEND_ID 1\n",
        "cxx14/b/two.hpp": "#define CXX14_ATOMIC_BACKEND_ID 2\n",
    }) == []


def test_generated_family():
    f = platform_guard._generated_family
    assert not f("CXX14_PLAIN", {"CXX14_PLAIN": []}, {})
    siblings = {"CXX14_GEN_1": [], "CXX14_GEN_2": []}
    assert f("CXX14_GEN_1", siblings, {})
    single = {"CXX14_GEN_1": []}
    assert f("CXX14_GEN_1", single, {"x": "CXX14_GEN_ ## y"})
    assert not f("CXX14_GEN_1", single, {})
    assert not f("CXX14_GEN_1", single, {"x": "no paste here"})


def test_header_define_index_and_referenced_names():
    headers = {"cxx14/a.hpp": "#define CXX14_A 1\n#define FOO 2\n"}
    index = platform_guard._header_define_index(headers)
    assert index == {"CXX14_A": [("cxx14/a.hpp", 1)]}
    repo = {"cxx14/a.hpp": "#define CXX14_A 1\n",
            "tests/t.cpp": "int x = CXX14_A;\n",
            "src/s.c": "#define CXX14_A 1\n"}
    assert platform_guard._referenced_names(repo, index) == {"CXX14_A"}


def test_undef_names_and_dead_macro_predicate():
    assert platform_guard._undef_names(
        {"x": "#undef A\n#undef B\n", "y": "#undef C\n"}) \
        == {"A", "B", "C"}
    index = {"CXX14_DEAD": [("a.hpp", 1)]}
    f = platform_guard._is_dead_macro
    assert f("CXX14_DEAD", set(), set(), {}, index, {})
    assert not f("CXX14_DEAD", {"CXX14_DEAD"}, set(), {}, index, {})
    assert not f("CXX14_DEAD", set(), {"CXX14_DEAD"}, {}, index, {})
    assert not f("CXX14_DEAD", set(), set(), {"CXX14_DEAD": "契约"}, index, {})


def test_scan_dead_macros_cases():
    r7 = platform_guard.scan_dead_macros
    # 没有 CXX14_ 定义头。
    assert r7({}, {}) == []
    assert r7({"cxx14/a.hpp": "#define FOO 1\n"}, {}) == []
    # 定义后零引用 → FAIL。
    dead = r7({"cxx14/demo/dead.hpp": "#define CXX14_DEMO_DEAD 1\n"},
              {"cxx14/demo/dead.hpp": "#define CXX14_DEMO_DEAD 1\n"})
    assert len(dead) == 1
    assert dead[0]["rule"] == "dead_macro"
    assert dead[0]["token"] == "CXX14_DEMO_DEAD"
    assert dead[0]["line"] == 1
    # 有引用（tests/src 也算）→ PASS。
    assert r7({"cxx14/demo/alive.hpp": "#define CXX14_DEMO_ALIVE 1\n"},
              {"cxx14/demo/alive.hpp": "#define CXX14_DEMO_ALIVE 1\n",
               "tests/t.cpp": "int x = CXX14_DEMO_ALIVE;\n"}) == []
    # 窗口宏（define + 同仓 #undef）排除。
    assert r7({"cxx14/demo/win.hpp": "#define CXX14_DEMO_WIN 1\n"},
              {"cxx14/demo/win.hpp":
               "#define CXX14_DEMO_WIN 1\n#undef CXX14_DEMO_WIN\n"}) == []
    # 显式契约例外表排除。
    assert r7({"cxx14/demo/c.hpp": "#define CXX14_ATOMIC_BACKEND_ATOMIC 1\n"
                                  "#define CXX14_ATOMIC_BACKEND_MSVC 1\n"},
              {"cxx14/demo/c.hpp": "int x;\n"}) == []
    # 生成族（数字后缀）排除。
    assert r7({"cxx14/demo/gen.hpp":
               "#define CXX14_DEMO_GEN_1 a\n#define CXX14_DEMO_GEN_2 b\n"},
              {"cxx14/demo/gen.hpp":
               "#define CXX14_DEMO_GEN_1 a\n#define CXX14_DEMO_GEN_2 b\n"}) \
        == []
    # 生成族（宏拼接表）排除。
    assert r7({"cxx14/demo/gen.hpp": "#define CXX14_DEMO_GEN_1 a\n"},
              {"cxx14/demo/gen.hpp": "#define CXX14_DEMO_GEN_1 a\n",
               "cxx14/demo/use.hpp":
               "#define CXX14_CAT(x) CXX14_DEMO_GEN_##x\n"}) == []
    # 注释/字符串里的提及不算引用 → 仍 FAIL。
    comment_only = r7({"cxx14/demo/c.hpp": "#define CXX14_DEMO_C 1\n"},
                      {"cxx14/demo/c.hpp":
                       "#define CXX14_DEMO_C 1\n// CXX14_DEMO_C\n"
                       "const char *s = \"CXX14_DEMO_C\";\n"})
    assert len(comment_only) == 1
    # 自引用（#define X X 的 RHS 是真正的消费引用）。
    assert r7({"cxx14/demo/self.hpp": "#define CXX14_DEMO_SELF CXX14_DEMO_SELF\n"},
              {"cxx14/demo/self.hpp":
               "#define CXX14_DEMO_SELF CXX14_DEMO_SELF\n"}) == []
    # 非头文件的 #define 名位置不计入引用（宏仍判定为死宏）。
    assert len(r7({"cxx14/demo/x.hpp": "#define CXX14_DEMO_X 1\n"},
                  {"cxx14/demo/x.hpp": "#define CXX14_DEMO_X 1\n",
                   "tests/gen.cpp": "#define CXX14_DEMO_X 1\n"})) == 1
    # 多处定义：snippet 汇总前 3 个位置。
    multi = r7({
        "cxx14/a.hpp": "#define CXX14_DEMO_M 1\n",
        "cxx14/b.hpp": "#define CXX14_DEMO_M 2\n",
    }, {
        "cxx14/a.hpp": "#define CXX14_DEMO_M 1\n",
        "cxx14/b.hpp": "#define CXX14_DEMO_M 2\n",
    })
    assert len(multi) == 1
    assert multi[0]["file"] == "cxx14/a.hpp, cxx14/b.hpp"
    assert "定义后零引用" in multi[0]["snippet"]


def test_scan_duplicate_conditions_cases():
    r9 = platform_guard.scan_duplicate_conditions
    assert r9({}) == []
    assert r9({"a.hpp": "#if defined(A) && defined(B)\n#endif\n"}) == []
    assert r9({"a.hpp": "#if defined(A)\n#endif\n"}) == []
    assert r9({"a.hpp": "int x;\n"}) == []
    files = {"cxx14/a/one.hpp": "#if defined(A) && defined(B)\n#endif\n",
             "cxx14/a/two.hpp": "#if defined(A) && defined(B)\n#endif\n",
             "cxx14/a/three.hpp": "#if defined(A) && defined(B)\n#endif\n",
             "cxx14/a/four.hpp":
                 "#if defined(A) && \\\n defined(B)\n#endif\n"}
    suggestions = r9(files)
    assert len(suggestions) == 1
    assert suggestions[0]["condition"] == "defined(A) && defined(B)"
    assert suggestions[0]["count"] == 4
    # 不同条件按重复文件数降序、条件字典序排列。
    more = {
        "cxx14/x/one.hpp": "#if A || B\n#endif\n",
        "cxx14/x/two.hpp": "#if A || B\n#endif\n",
        "cxx14/x/three.hpp": "#if A || B\n#endif\n",
        "cxx14/y/one.hpp": "#if C && D\n#endif\n",
        "cxx14/y/two.hpp": "#if C && D\n#endif\n",
        "cxx14/y/three.hpp": "#if C && D\n#endif\n",
        "cxx14/y/four.hpp": "#if C && D\n#endif\n",
    }
    ordered = r9(more)
    assert [s["condition"] for s in ordered] == ["C && D", "A || B"]


# ---------------------------------------------------------------------------
# 仓库扫描 / 报告
# ---------------------------------------------------------------------------
def build_scan():
    violations = [
        {"file": "cxx14/atomic/atomic.hpp", "rule": "raw_macro", "line": 3,
         "token": "_WIN32", "snippet": "#if defined(_WIN32)"},
        {"file": "cxx14/detail/platform/select/backend.hpp",
         "rule": "system_header", "line": 3, "token": "windows.h",
         "snippet": "#include <windows.h>"},
        {"file": "cxx14/other.hpp", "rule": "identity_branch", "line": 2,
         "token": "CXX14_COMPILER_MSVC", "snippet": "#if CXX14_COMPILER_MSVC"},
    ]
    return platform_guard.Scan(
        ["cxx14/atomic/atomic.hpp", "cxx14/detail/platform/select/backend.hpp",
         "cxx14/other.hpp"],
        violations,
        [{"condition": "A && B", "files": ["a", "b", "c"], "count": 3}])


def test_scan_repo_synthetic(tmp_path):
    repo = build_repo(tmp_path)
    scan = platform_guard.scan_repo(repo)
    assert isinstance(scan, platform_guard.Scan)
    assert scan.headers == sorted(scan.headers)
    assert "cxx14/atomic/atomic.hpp" in scan.headers
    rules = {v["rule"] for v in scan.violations}
    assert {"raw_macro", "system_header", "attribute",
            "identity_branch", "single_owner", "dead_macro"} <= rules
    assert any(v["rule"] == "single_owner"
               and v["token"] == "CXX14_ATOMIC_BACKEND_ID"
               for v in scan.violations)
    assert any(v["rule"] == "dead_macro"
               and v["token"] == "CXX14_DEMO_DEAD"
               for v in scan.violations)
    assert scan.r9_suggestions
    assert scan.r9_suggestions[0]["condition"] == \
        "defined(CXX14_TT_CLASSIC) && 1"


def test_iter_headers(tmp_path):
    inc = tmp_path / "include"
    _write(inc / "cxx14" / "b.hpp", "")
    _write(inc / "cxx14" / "a.h", "")
    _write(inc / "cxx14" / "sub" / "c.hpp", "")
    headers = platform_guard.iter_headers(str(inc))
    assert [rel for rel, _path in headers] == [
        "cxx14/b.hpp", "cxx14/sub/c.hpp"]
    assert platform_guard.iter_headers(str(tmp_path / "none")) == []


def test_read_text(tmp_path):
    path = _write(tmp_path / "a.hpp", "héllo\n")
    assert platform_guard.read_text(path) == "héllo\n"
    bad = tmp_path / "bad.hpp"
    bad.write_bytes(b"\xff\xfeabc")
    assert "\ufffd" in platform_guard.read_text(str(bad))


def test_scan_by_rule_examples_capped():
    violations = [{"file": "x", "rule": "raw_macro", "line": i,
                   "token": "t", "snippet": "s"} for i in range(6)]
    scan = platform_guard.Scan([], violations)
    assert scan.unallowed is violations
    stats = scan.by_rule()
    assert sorted(stats) == sorted(platform_guard.RULES)
    assert stats["raw_macro"]["total"] == 6
    assert stats["raw_macro"]["unallowed"] == 6
    assert len(stats["raw_macro"]["examples"]) == 5
    assert stats["system_header"] == {"total": 0, "unallowed": 0,
                                      "examples": []}


def test_resolve_scan_root_layouts(tmp_path):
    new = tmp_path / "new"
    (new / "include" / "cxx14").mkdir(parents=True)
    (new / "cmake").mkdir()
    src, inc = platform_guard.resolve_scan_root(str(new))
    assert src == str(new)
    assert inc == str(new / "include")

    old = tmp_path / "old"
    (old / "src" / "include" / "cxx14").mkdir(parents=True)
    src, inc = platform_guard.resolve_scan_root(str(old))
    assert src == str(old / "src")
    assert inc == str(old / "src" / "include")

    with pytest.raises(SystemExit):
        platform_guard.resolve_scan_root(str(tmp_path / "empty"))


def test_report_clean(capsys):
    scan = platform_guard.Scan(["cxx14/a.hpp"], [], [])
    assert platform_guard.report(scan, "/tmp/include") == 0
    out = capsys.readouterr().out
    assert "platform_guard" in out
    assert "违规合计 0 处" in out
    assert "PASS" in out


def test_report_violations_and_suggestions(capsys):
    scan = build_scan()
    assert platform_guard.report(scan, "/tmp/include") == 1
    out = capsys.readouterr().out
    assert "违规（必须改到 detail/platform/ 或登记显式例外表）" in out
    assert "R9 建议（警告级" in out
    assert "平台层分层约束" in out
    assert "FAIL" in out


def test_report_truncates_more_than_40(capsys):
    macros = list(platform_guard.RAW_PLATFORM_MACROS)
    assert len(macros) > 40
    text = "\n".join("int v_%d = %s;" % (i, m)
                     for i, m in enumerate(macros))
    violations = platform_guard.scan_header("cxx14/demo/many.hpp", text)
    assert len(violations) > 40
    assert platform_guard.report(
        platform_guard.Scan(["cxx14/demo/many.hpp"], violations),
        "/tmp/include") == 1
    assert "... 共 %d 处" % len(violations) in capsys.readouterr().out


# ---------------------------------------------------------------------------
# --selftest
# ---------------------------------------------------------------------------
def test_selftest(capsys):
    assert platform_guard.selftest() == 0
    out = capsys.readouterr().out
    assert "自检完成" in out
    assert "FAIL 0 项" in out


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def test_main_selftest(monkeypatch):
    monkeypatch.setattr(platform_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", ["platform_guard.py", "--selftest"])
    assert platform_guard.main() == 0


def test_main_repo_json(monkeypatch, tmp_path):
    repo = build_repo(tmp_path)
    out_json = str(tmp_path / "out.json")
    monkeypatch.setattr(platform_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", [
        "platform_guard.py", "--repo", repo, "--gate",
        "--json", out_json])
    assert platform_guard.main() == 1
    with open(out_json, encoding="utf-8") as fh:
        payload = json.load(fh)
    assert payload["tool"] == "platform_guard"
    assert payload["status"] == "FAIL"
    assert payload["violations"] > 0
    assert payload["include_root"].endswith(os.path.join("repo", "include"))
    assert {row["rule"] for row in payload["rows"]} == \
        set(platform_guard.RULES)
    assert payload["r9_suggestions"]


def test_main_clean_repo_without_json(monkeypatch, tmp_path, capsys):
    repo = tmp_path / "clean"
    _write(repo / "include" / "cxx14" / "demo" / "demo.hpp", "#include <x>\n")
    monkeypatch.setattr(platform_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv",
                        ["platform_guard.py", "--repo", str(repo)])
    assert platform_guard.main() == 0
    assert "PASS" in capsys.readouterr().out


def test_main_default_repo(monkeypatch, tmp_path):
    import gate.layout

    repo = tmp_path / "clean"
    _write(repo / "include" / "cxx14" / "demo" / "demo.hpp", "")
    monkeypatch.setattr(platform_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(gate.layout, "default_repo", lambda: str(repo))
    monkeypatch.setattr(sys, "argv", ["platform_guard.py"])
    assert platform_guard.main() == 0


def test_main_resolve_failure(monkeypatch, tmp_path):
    monkeypatch.setattr(platform_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", [
        "platform_guard.py", "--repo", str(tmp_path / "empty")])
    with pytest.raises(SystemExit):
        platform_guard.main()


def test_main_module_entrypoint(monkeypatch, capsys):
    """``python3 tools/platform_guard.py --selftest`` 的 __main__ 分支。"""
    import gate.console

    tools_dir = os.path.dirname(os.path.abspath(platform_guard.__file__))
    saved_path = list(sys.path)
    monkeypatch.setattr(gate.console, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", ["platform_guard.py", "--selftest"])
    sys.path[:] = [p for p in sys.path
                   if os.path.abspath(p or ".") != tools_dir]
    try:
        with pytest.raises(SystemExit) as exc:
            runpy.run_path(platform_guard.__file__, run_name="__main__")
        assert exc.value.code == 0
    finally:
        sys.path[:] = saved_path
    assert "自检完成" in capsys.readouterr().out
