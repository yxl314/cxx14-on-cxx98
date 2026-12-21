# -*- coding: utf-8 -*-
"""tools/test_purity.py 单元测试：R1–R15 规则、扫描范围、报告与 CLI 入口。

覆盖口径：直接导入 ``tools/test_purity.py``，逐规则构造合成源码文本/合成
测试树（``tmp_path``），断言 R1–R15 的 PASS/FAIL 路径、``--module`` 过滤、
``report`` 的 gate/verbose/json 路径、``--selftest`` 与 ``__main__`` 入口。
"""

from __future__ import print_function

import json
import os
import sys
from support import run_script_as_main as _run_script_as_main
from support import write_text as _write

import test_purity as tp

UNIT_DIR = tp.UNIT_DIR
REGRESSION_DIR = tp.REGRESSION_DIR
NEGATIVE_DIR = tp.NEGATIVE_DIR
STD14_DIR = tp.STD14_DIR
CMAKE_FILE = tp.CMAKE_FILE
PROFILE_FILE = tp.PROFILE_FILE


# ---------------------------------------------------------------------------
# 合成仓库 / 执行辅助
# ---------------------------------------------------------------------------
def _clean(tmp_path, name="clean"):
    root = os.path.join(str(tmp_path), name)
    _write(os.path.join(root, "include", tp.PKG, "cxx14.hpp"), "// umbrella\n")
    os.makedirs(os.path.join(root, "cmake"), exist_ok=True)
    tp._build_clean_tree(root)
    return root


def _bad(tmp_path, name="bad"):
    root = os.path.join(str(tmp_path), name)
    _write(os.path.join(root, "include", tp.PKG, "cxx14.hpp"), "// umbrella\n")
    os.makedirs(os.path.join(root, "cmake"), exist_ok=True)
    tp._build_bad_tree(root)
    return root


def _run_main(monkeypatch, argv):
    monkeypatch.setattr(sys, "argv", ["test_purity.py"] + list(argv))
    return tp.main()


def _dispatch_rule(res, rule, raw, stripped, rel):
    if rule == "R1" or rule == "R3" or rule == "R4":
        tp.check_includes(res, rel, raw)
    elif rule == "R2":
        tp.check_platform_branch(res, rel, stripped)
    elif rule == "R7":
        tp.check_negative(res, rel, raw)
    elif rule == "R8":
        tp.check_deleted_assets(res, rel, raw)
    elif rule == "R9":
        tp.check_weakening(res, rel, stripped,
                          tp.check_gtest(res, rel, raw, stripped))
    elif rule == "R10" or rule == "R11" or rule == "R12":
        tp.check_std_oracle(res, rel, raw, stripped,
                            rel.startswith(STD14_DIR + "/"))
    elif rule == "R14":
        tp.check_internal_refs(res, rel, stripped)


def _violations(src, rule, name="x_test.cpp", rel=None):
    res = tp.ScanResult()
    raw = src
    stripped = tp.strip_code(raw)
    rel = rel or ("tests/unit/move/" + name)
    _dispatch_rule(res, rule, raw, stripped, rel)
    return res.violations[rule]


# ---------------------------------------------------------------------------
# 基础对象
# ---------------------------------------------------------------------------
def test_scan_result_and_registry():
    assert tp.RULE_IDS == tuple("R%d" % i for i in range(1, 17))
    assert [rid for rid, _t in tp.RULES] == list(tp.RULE_IDS)
    res = tp.ScanResult()
    assert res.total() == 0 and res.files_checked() == 0
    assert res.headers_checked() == 0
    res.add("R1", "a_test.cpp", 3, "原因")
    res.add("R6", "b_test.cpp", None, "空测试")
    assert res.violations["R1"] == ["a_test.cpp:3: 原因"]
    assert res.violations["R6"] == ["b_test.cpp: 空测试"]
    assert res.total() == 2
    res.gtest.append("b_test.cpp")
    res.aux.append("aux.cpp")
    res.negative.append("neg.cpp")
    res.headers.append("h.hpp")
    assert res.files_checked() == 3
    assert res.headers_checked() == 1


def test_header_classifiers():
    for h in ("windows.h", "pthread.h", "sys/types.h", "unistd.h",
              "cxx14/detail/platform/compiler/compiler.hpp",
              "cxx14/detail/platform/abi/eh.hpp"):
        assert tp._is_platform_header(h), h
    assert not tp._is_platform_header("cxx14/move/move.hpp")
    assert tp._is_public_header(tp.UMBRELLA)
    assert tp._is_public_header("cxx14/version.hpp")
    assert tp._is_public_header("cxx14/move/move.hpp")
    assert not tp._is_public_header("cxx14/move/detail/impl.hpp")
    # 大小写/反斜杠归一化
    assert tp._is_platform_header("Windows.H")
    assert tp._is_platform_header("cxx14\\detail\\platform\\abi\\eh.hpp")


# ---------------------------------------------------------------------------
# R1 / R3 / R4 include 规则
# ---------------------------------------------------------------------------
def test_check_includes_clean():
    src = (
        "#include <cxx14/cxx14.hpp>\n"
        "#include <cxx14/move/move.hpp>\n"
        "#include <cxx14/version.hpp>\n"
        "#include <string>\n"
        "#include <gtest/gtest.h>\n"
        "#include <gtest/gtest-param-test.h>\n"
        '#include "support/timing_handshake.hpp"\n'
        '#include "unit/move/support_move_types.hpp"\n'
    )
    assert _violations(src, "R1") == []
    assert _violations(src, "R3") == []
    assert _violations(src, "R4") == []


def test_check_includes_r1_violations():
    src = (
        "#include <cxx14/move/detail/impl.hpp>\n"
        "#include <cxx14/move/move_impl.hpp>\n"
        '#include "support/not_whitelisted.hpp"\n'
        '#include "unit/move/probe.cpp"\n'
        "#include <not_a_std_header>\n"
        "#include <cxx14/error/detail/exception_impl.hpp>\n"
        '#include "unit/move/detail/x.hpp"\n'
    )
    bad = _violations(src, "R1")
    assert len(bad) == 7
    assert any("support/not_whitelisted.hpp" in b for b in bad)
    assert any("probe.cpp" in b for b in bad)
    assert any("<not_a_std_header>" in b for b in bad)


def test_check_includes_r3_platform_headers():
    src = (
        "#include <windows.h>\n"
        "#include <pthread.h>\n"
        "#include <cxx14/detail/platform/abi/eh.hpp>\n"
        '#include "sys/types.h"\n'
    )
    bad = _violations(src, "R3")
    assert len(bad) == 4
    assert all("禁止系统/平台头" in b for b in bad)


def test_check_includes_r4_relative_and_absolute():
    src = (
        '#include "../outside.hpp"\n'
        '#include "/abs/path.hpp"\n'
        '#include "~/home.hpp"\n'
        '#include "C:/win/path.hpp"\n'
        '#include "unit/../x.hpp"\n'
    )
    bad = _violations(src, "R4")
    assert len(bad) == 5
    assert all("相对/绝对路径" in b for b in bad)


def test_check_includes_line_continuation_and_quoted_system():
    src = (
        "#include \\\n"
        "  <windows.h>\n"
        '#include "unit/move/x.hpp"\n'
    )
    assert _violations(src, "R3") != []
    assert _violations(src, "R1") == []


# ---------------------------------------------------------------------------
# R2 条件分支 / pragma / 探测标识符
# ---------------------------------------------------------------------------
_GUARD_OK = (
    "#ifndef CXX14_TESTS_DEMO_X_HPP\n"
    "#define CXX14_TESTS_DEMO_X_HPP\n"
    "int demo_x = 0;\n"
    "#endif\n"
)


def test_check_platform_branch_clean_and_guard_forms():
    assert _violations("#include <string>\n", "R2") == []
    assert _violations(_GUARD_OK, "R2", rel="tests/support/x.hpp") == []
    # 空行/注释不影响 guard 识别
    guard2 = ("\n// head\n#ifndef X_HPP\n\n#define X_HPP\n"
              "int x;\n\n#endif // X_HPP\n")
    assert _violations(guard2, "R2", rel="tests/support/x.hpp") == []
    # 已注释掉的分支不算
    assert _violations("// #if 0\n/* #ifdef _MSC_VER */\n", "R2") == []


def test_check_platform_branch_guard_violations():
    no_define = "#ifndef X_HPP\n#endif\n"
    assert _violations(no_define, "R2", rel="tests/support/x.hpp") != []
    wrong_define = "#ifndef X_HPP\n#define Y_HPP\n#endif\n"
    assert _violations(wrong_define, "R2", rel="tests/support/x.hpp") != []
    trailing = _GUARD_OK + "int after = 1;\n"
    assert _violations(trailing, "R2", rel="tests/support/x.hpp") != []
    extra_branch = _GUARD_OK.replace("#endif\n", "#ifdef A\n#endif\n#endif\n")
    assert _violations(extra_branch, "R2", rel="tests/support/x.hpp") != []
    bad_ifndef = "#ifndef\n#endif\n"
    assert _violations(bad_ifndef, "R2", rel="tests/support/x.hpp") != []
    ifdef_guard = "#ifdef X_HPP\n#define X_HPP\n#endif\n"
    assert _violations(ifdef_guard, "R2", rel="tests/support/x.hpp") != []
    define_last = "#ifndef X_HPP\nint x;\n#define X_HPP\n#endif\n"
    assert _violations(define_last, "R2", rel="tests/support/x.hpp") != []


def test_check_platform_branch_directives():
    for src in ("#if 1\n#endif\n", "#ifdef _MSC_VER\n#endif\n",
                "#ifndef X\n#endif\n", "#elif 1\n", "#else\n"):
        assert _violations(src, "R2") != [], src
    # 独立 #endif 也属非法条件指令（无配对 include guard）
    assert _violations("#endif\n", "R2") != []


def test_check_platform_branch_pragma_and_identifiers():
    for src in ("#pragma once\n", "#pragma GCC diagnostic ignored\n",
                "#pragma warning(disable: 4290)\n"):
        bad = _violations(src, "R2")
        assert any("#pragma" in b for b in bad), src
    for tok in ("__cplusplus", "_MSVC_LANG", "_MSC_VER", "__GNUC__",
                "__GNUC_MINOR__", "__clang__", "__clang_major__",
                "__GLIBCXX__", "_LIBCPP_VERSION", "_WIN32", "__linux__",
                "__APPLE__", "__unix__", "__x86_64__", "__aarch64__",
                "__SIZEOF_POINTER__", "__has_builtin", "__has_include",
                "__has_feature"):
        src = "int x = (int)(%s);\n" % tok
        bad = _violations(src, "R2")
        assert any(tok in b for b in bad), tok


# ---------------------------------------------------------------------------
# R9 测试侧宏 / 弱化（+ R5/R6 gtest）
# ---------------------------------------------------------------------------
def test_check_weakening_banned_macros():
    for tok in ("CXX14_TEST_STD_LEVEL", "CXX14_TEST_TT_A3_EXACT",
                "CXX14_TT_TRAIT_EXACT", "CXX14_TT_CXX11", "CXX14_TT_EXACT_OR",
                "CXX14_EXPECT_TRAIT_TRUE", "CXX14_STD14_A3_EXACT",
                "CXX14_STD14_VALUE_EQ_IF", "CXX14_STD14_VALUE_EQ",
                "CXX14_CHRONO_HAS_STEADY_CLOCK", "CXX14_HAS_ITANIUM_EH",
                "CXX14_PLATFORM_WINDOWS", "CXX14_COMPILER_MSVC",
                "CXX14_ARCH_X86", "CXX14_GTHREAD_POSIX"):
        src = "int x = %s;\n" % tok
        bad = _violations(src, "R9")
        assert any(tok in b for b in bad), tok


def test_check_weakening_const_if_weak_bool_empty_assert():
    src = (
        "int banned_probe = CXX14_TEST_TT_A3_EXACT;\n"
        "#define CXX14_ASSERT_IMPL(x) EXPECT_TRUE(x)\n"
        "#define CXX14_NOOP() do { } while (0)\n"
        "int f(int x) {\n"
        "  if (false) { x = 1; }\n"
        "  if (0) { x = 2; }\n"
        "  if (true) { x = 3; }\n"
        "  while (false) { x = 0; }\n"
        "  bool k = cond || true;\n"
        "  bool m = cond && false;\n"
        "  bool n = cond && true;\n"
        "  bool p = !(x) || x;\n"
        "  EXPECT_TRUE();\n"
        "  ASSERT_FALSE();\n"
        "  return x;\n"
        "}\n"
    )
    bad = _violations(src, "R9")
    text = "\n".join(bad)
    assert "测试侧分档/能力/配置宏" in text
    assert "常量条件" in text
    assert "弱化布尔式" in text
    assert "空断言" in text
    assert "空宏/无操作宏" in text


def test_check_weakening_hidden_assert_and_return():
    src = (
        "#define WRAP(x) do { if (false) { EXPECT_EQ(x, 1); } } while (0)\n"
        "#define MULTI(a) \\\n"
        "  ASSERT_TRUE(a)\n"
        "void f() { }\n"
        "TEST(Demo, Early) {\n"
        "  if (x) { return; }\n"
        "  EXPECT_EQ(1, 1);\n"
        "}\n"
    )
    bad = _violations(src, "R9")
    text = "\n".join(bad)
    assert "宏藏条件/弱化断言" in text
    assert "TEST 内禁止提前 return" in text


def test_check_gtest_clean_and_violations():
    clean = ("TEST(Demo, Ok) {\n  EXPECT_EQ(2, 1 + 1);\n}\n")
    res = tp.ScanResult()
    tp.check_gtest(res, "tests/unit/move/x_test.cpp", clean,
                   tp.strip_code(clean))
    assert res.total() == 0
    empty = "int f() { return 0; }\n"
    res = tp.ScanResult()
    tp.check_gtest(res, "tests/unit/move/x_test.cpp", empty, empty)
    assert any("没有任何 TEST" in b for b in res.violations["R6"])
    noassert = "TEST(Demo, NoAssert) {\n  int x = 1;\n}\n"
    res = tp.ScanResult()
    tp.check_gtest(res, "tests/unit/move/x_test.cpp", noassert, noassert)
    assert any("没有任何断言" in b for b in res.violations["R6"])
    main_src = "int main() { return 0; }\nTEST(D, A) { EXPECT_TRUE(1); }\n"
    res = tp.ScanResult()
    tp.check_gtest(res, "tests/unit/move/x_test.cpp", main_src, main_src)
    assert any("自带 main()" in b for b in res.violations["R5"])
    skip = ("TEST(D, A) {\n  GTEST_SKIP();\n  EXPECT_TRUE(1);\n}\n"
            "TEST(DISABLED_A, B) { EXPECT_TRUE(1); }\n")
    res = tp.ScanResult()
    tp.check_gtest(res, "tests/unit/move/x_test.cpp", skip, skip)
    assert len(res.violations["R5"]) >= 3
    assert any("DISABLED_" in b for b in res.violations["R5"])
    taut = (
        "TEST(D, A) {\n"
        "  EXPECT_TRUE(true);\n  EXPECT_TRUE(1);\n  EXPECT_TRUE(!0);\n"
        "  EXPECT_FALSE(false);\n  EXPECT_FALSE(0);\n  EXPECT_FALSE(!1);\n"
        "  EXPECT_EQ(1, 1);\n  EXPECT_TRUE(x == x);\n"
        "  bool k = a || true;\n  bool m = a && true;\n"
        "  assert(true);\n  static_assert(true, \"x\");\n"
        "}\n"
    )
    res = tp.ScanResult()
    tp.check_gtest(res, "tests/unit/move/x_test.cpp", taut, taut)
    assert len(res.violations["R5"]) >= 9


# ---------------------------------------------------------------------------
# R10 / R11 / R12 std oracle
# ---------------------------------------------------------------------------
def test_std_oracle_r10_allow_and_ban():
    allowed = ("TEST(D, A) {\n"
               "  std::string s(\"x\");\n"
               "  std::size_t n = s.size();\n"
               "  EXPECT_THROW(throw std::runtime_error(\"e\"), "
               "std::runtime_error);\n"
               "  EXPECT_TRUE(std::string(\"a\").size() == 1);\n"
               "}\n")
    assert _violations(allowed, "R10") == []
    banned = ("TEST(D, A) {\n"
              "  EXPECT_TRUE(std::is_same<int, int>::value);\n"
              "  EXPECT_TRUE((std::is_same<int, int>::value));\n"
              "  EXPECT_EQ(std::move(x), 1);\n"
              "}\n")
    bad = _violations(banned, "R10")
    # 同一行同一 oracle 标识符只报一次；续行由平衡括号切出
    assert len(bad) == 3
    assert any("std::is_same" in b for b in bad)
    assert any("std::move" in b for b in bad)


def test_std_oracle_r11_oracle_headers():
    src = ("#include <algorithm>\n#include <functional>\n"
           "#include <type_traits>\n#include <memory>\n"
           "#include <chrono>\n#include <thread>\n#include <mutex>\n"
           "#include <atomic>\n#include <future>\n"
           "#include <condition_variable>\n#include <shared_mutex>\n"
           "#include <tuple>\n#include <bitset>\n#include <numeric>\n")
    bad = _violations(src, "R11")
    assert len(bad) == 14
    assert all("oracle 标准头" in b for b in bad)
    assert _violations("#include <string>\n#include <vector>\n",
                       "R11") == []


def test_std_oracle_r12_using_std_and_namespace():
    assert _violations("using namespace std;\n", "R12") != []
    assert _violations("using std::swap;\n", "R12") != []
    assert _violations("using std::declval;\n", "R12") != []
    assert _violations("using std::string;\n", "R12") == []
    clean14 = ("#include <cxx14/cxx14.hpp>\n#include <utility>\n"
               "using std::swap;\nusing std::declval;\n")
    assert _violations(clean14, "R12",
                       rel="tests/cxx14/type_traits/x_test.cpp") == []
    assert _violations(clean14, "R10",
                       rel="tests/cxx14/type_traits/x_test.cpp") == []
    # C++14 目录仍禁 using namespace std
    assert _violations("using namespace std;\n", "R12",
                       rel="tests/cxx14/type_traits/x_test.cpp") != []


# ---------------------------------------------------------------------------
# R14 / R8 / R7
# ---------------------------------------------------------------------------
def test_internal_refs_and_deleted_assets():
    src = ("int a = CXX14_DETAIL_NOEXCEPT;\n"
           "int b = CXX14_DETAIL_PLATFORM_ID;\n"
           "void f() { cxx14::detail::x(); }\n"
           "namespace d = cxx14::detail;\n")
    bad = _violations(src, "R14")
    assert len(bad) == 4
    assert sum("内部实现宏" in b for b in bad) == 2
    assert sum("内部命名空间" in b for b in bad) == 2
    old_assets = ("int a = api_probe;\n"
                  "// oracle/dual.hpp\n"
                  "// foo_stdref.cpp\n"
                  "// _stdref.cpp\n"
                  "#include \"support/cxx14_trait_exact.hpp\"\n"
                  "#include \"support/cxx14_std14_checks.hpp\"\n")
    bad8 = _violations(old_assets, "R8")
    assert len(bad8) >= 5


def test_negative_spec_r7():
    ok = ("// NEG-EXPECT: no matching function\n// NEG-LINE\n"
          "#include <cxx14/move/move.hpp>\nint main() { return 0; }\n")
    assert _violations(ok, "R7",
                       rel="tests/negative/move/neg_x.cpp") == []
    none = "#include <cxx14/move/move.hpp>\nint main() { return 0; }\n"
    bad = _violations(none, "R7", rel="tests/negative/move/neg_x.cpp")
    assert len(bad) == 2
    assert any("NEG-EXPECT 必须恰有 1 条" in b for b in bad)
    assert any("缺少 NEG-LINE" in b for b in bad)
    two = ("// NEG-EXPECT: a\n// NEG-EXPECT: b\n// NEG-LINE\n")
    bad = _violations(two, "R7", rel="tests/negative/move/neg_x.cpp")
    assert any("实际 2 条" in b for b in bad)
    wording = ("// NEG-EXPECT: error: no matching function; note: gcc\n"
               "// NEG-LINE\n")
    bad = _violations(wording, "R7", rel="tests/negative/move/neg_x.cpp")
    assert any("绑定编译器/诊断文案" in b for b in bad)


# ---------------------------------------------------------------------------
# R13 README / R15 CMake+profile
# ---------------------------------------------------------------------------
def test_docs_rule_r13(tmp_path):
    root = str(tmp_path / "repo")
    os.makedirs(root)
    res = tp.ScanResult()
    tp.check_docs(res, root)
    assert sum("测试规则文档缺失" in b for b in res.violations["R13"]) == 2
    _write(os.path.join(root, "tests/README.md"), "旧规则：边界与分档。\n")
    _write(os.path.join(root, "tests/cxx14/README.md"),
           "旧 CXX14_TEST_STD_LEVEL 注入。\n")
    res = tp.ScanResult()
    tp.check_docs(res, root)
    bad = res.violations["R13"]
    assert any("边界" in b for b in bad)
    assert any("分档" in b for b in bad)
    assert any("CXX14_TEST_" in b for b in bad)


def test_cmake_profile_rule_r15(tmp_path):
    root = str(tmp_path / "repo")
    os.makedirs(root)
    res = tp.ScanResult()
    tp.check_cmake_profile(res, root)
    assert any("测试 CMake 文件缺失" in b for b in res.violations["R15"])
    assert any("项目档案缺失" in b for b in res.violations["R15"])
    _write(os.path.join(root, CMAKE_FILE), "add_executable(x y.cpp)\n")
    _write(os.path.join(root, PROFILE_FILE), "{bad json")
    res = tp.ScanResult()
    tp.check_cmake_profile(res, root)
    assert any("不是合法 JSON" in b for b in res.violations["R15"])
    _write(os.path.join(root, PROFILE_FILE), json.dumps({"test": {
        "purity_capability_guards": ["A"]}}))
    res = tp.ScanResult()
    tp.check_cmake_profile(res, root)
    bad = "\n".join(res.violations["R15"])
    assert "残留旧键 purity_capability_guards" in bad
    assert "缺少铁面规则键" in bad


def test_cmake_profile_forbidden_cmake_and_profile_terms(tmp_path):
    root = str(tmp_path / "repo")
    os.makedirs(root)
    lines = [
        "if(MSVC)", "elseif(CMAKE_CXX_COMPILER_ID STREQUAL \"Clang\")",
        "if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 16)",
        "target_compile_options(t PRIVATE /wd4290)",
        "target_compile_options(t PRIVATE -Wno-c++11-long-long)",
        "target_compile_options(t PRIVATE -fno-strict-aliasing)",
        "target_compile_options(t PRIVATE -m32)",
        "target_compile_definitions(t PRIVATE CXX14_TEST_STD_LEVEL=1)",
        "target_compile_definitions(t PRIVATE CXX14_STD14_A3_EXACT=1)",
        "target_compile_definitions(t PRIVATE CXX14_TEST_TT_A4_MOVE_EXACT=1)",
        "target_compile_definitions(t PRIVATE CXX14_TT_EXACT_OR=1)",
        "set(CMAKE_REQUIRED_FLAGS -std=c++14)",
        "check_cxx_source_compiles(CODE VAR)",
        "add_test(NAME x COMMAND y)",
    ]
    _write(os.path.join(root, CMAKE_FILE), "\n".join(lines) + "\n")
    prof = ("{\"name\":\"cxx14\",\"package\":\"cxx14\",\"test\":{"
            "\"support_allowed_headers\":[\"support/timing_handshake.hpp\"],"
            "\"oracle_headers\":[\"chrono\"],"
            "\"std_oracle_allowlist\":[\"size_t\"],"
            "\"stale_doc_tokens\":[\"边界\"],"
            "\"note\":\"cxx14_trait_exact.hpp\"}}")
    _write(os.path.join(root, PROFILE_FILE), prof)
    res = tp.ScanResult()
    tp.check_cmake_profile(res, root)
    bad = "\n".join(res.violations["R15"])
    assert "禁 MSVC 平台分支" in bad
    assert "禁编译器身份/版本条件" in bad
    assert "禁测试侧能力探测" in bad
    assert "禁测试专用 -Wno-* 旗标" in bad
    assert "禁测试专用 -fno-* 旗标" in bad
    assert "禁 /wd* 诊断抑制旗标" in bad
    assert "禁 -m32/-m64 目标位宽旗标" in bad
    assert "禁注入 CXX14_TEST_* 测试宏" in bad
    assert "禁注入 CXX14_STD14_* 分档宏" in bad
    assert "禁注入 CXX14_TT_* 测试宏" in bad
    assert "引用已删支持头" in bad
    assert not any("add_test" in b for b in res.violations["R15"])


# ---------------------------------------------------------------------------
# 扫描范围 / 报告 / 自检
# ---------------------------------------------------------------------------
def test_scan_clean_and_module_filter(tmp_path):
    root = _clean(tmp_path)
    res = tp.scan(root, None)
    assert res.total() == 0
    assert len(res.gtest) == 4 and len(res.aux) == 1
    assert len(res.negative) == 1 and len(res.headers) == 2
    assert len(res.regression) == 1 and len(res.std14) == 1
    assert res.files_checked() == 6
    mod = tp.scan(root, ["move"])
    assert mod.total() == 0
    assert len(mod.gtest) == 2 and len(mod.aux) == 1
    assert len(mod.negative) == 1 and len(mod.std14) == 0
    mod2 = tp.scan(root, ["type_traits"])
    assert len(mod2.std14) == 1 and len(mod2.negative) == 0
    assert mod2.total() == 0


def test_scan_bad_tree_hits_every_rule(tmp_path):
    res = tp.scan(_bad(tmp_path), None)
    for rid in tp.RULE_IDS:
        assert res.violations[rid], rid
    assert res.total() >= 60


def test_scan_std14_scope_and_deleted_support(tmp_path):
    root = _clean(tmp_path, "std14bad")
    _write(os.path.join(root, STD14_DIR,
                        "type_traits/type_traits_cxx14_branch_test.cpp"),
           "#if __cplusplus >= 201402L\nint x = 0;\n#endif\n")
    _write(os.path.join(root, STD14_DIR, "type_traits/detail_include_test.cpp"),
           "#include <cxx14/type_traits/detail/impl.hpp>\n")
    res = tp.scan(root, None)
    assert any("type_traits_cxx14_branch" in b for b in res.violations["R2"])
    assert any("detail_include" in b for b in res.violations["R1"])
    # 已删支持头重新出现 → R8
    root2 = _clean(tmp_path, "deleted")
    _write(os.path.join(root2, "tests/support/cxx14_trait_exact.hpp"), "")
    res2 = tp.scan(root2, None)
    assert any("重新出现" in b for b in res2.violations["R8"])


def test_report_clean_verbose_and_violations(tmp_path, capsys):
    root = _clean(tmp_path)
    res = tp.scan(root, None)
    rc = tp.report(root, res, gate_mode=True, verbose=True)
    out = capsys.readouterr().out
    assert rc == tp.EXIT_OK
    assert "测试纯净度门禁（铁面规则；profile=" in out
    assert "扫描清单：" in out
    assert "[gtest" in out and "[aux" in out and "[header" in out
    assert "规则计数：R1=0" in out
    assert "门禁模式：--gate" in out
    bad_res = tp.scan(_bad(tmp_path), None)
    rc = tp.report(root, bad_res, gate_mode=False, verbose=False)
    out = capsys.readouterr().out
    assert rc == tp.EXIT_FAIL
    assert "违规明细" in out and "[R1]" in out and "[R15]" in out
    assert "手工（同一判定口径）" in out


def test_selftest_passes():
    assert tp.selftest() == 0


# ---------------------------------------------------------------------------
# CLI / __main__
# ---------------------------------------------------------------------------
def test_main_clean_verbose_and_gate(tmp_path, monkeypatch, capsys):
    root = _clean(tmp_path)
    rc = _run_main(monkeypatch, ["--repo", root, "--gate", "--verbose"])
    out = capsys.readouterr().out
    assert rc == 0
    assert "测试纯净度门禁（铁面规则；profile=" in out
    assert "扫描清单：" in out


def test_main_violation_manual_and_json(tmp_path, monkeypatch, capsys):
    root = _bad(tmp_path)
    rc = _run_main(monkeypatch, ["--repo", root])
    out = capsys.readouterr().out
    assert rc == 1
    assert "违规明细" in out and "[R10]" in out
    rc = _run_main(monkeypatch, ["--repo", root, "--json"])
    payload = json.loads(capsys.readouterr().out)
    assert rc == 1
    assert payload["tool"] == "test_purity"
    assert payload["ok"] is False and payload["exit"] == 1
    assert payload["violations"] == payload["violations"]  # int
    assert payload["violations"] > 0
    assert payload["scope"]["std14_files"] == 3
    assert len(payload["rules"]) == 16
    assert any(r["violations"] for r in payload["rules"])


def test_main_module_filter_unknown_and_missing(tmp_path, monkeypatch,
                                                 capsys):
    root = _clean(tmp_path)
    rc = _run_main(monkeypatch, ["--repo", root, "--module", "move",
                                 "--json"])
    payload = json.loads(capsys.readouterr().out)
    assert rc == 0
    assert payload["scope"]["modules"] == ["move"]
    assert payload["scope"]["gtest_tus"] == 2
    rc = _run_main(monkeypatch, ["--repo", root, "--module", "no_such"])
    assert rc == tp.EXIT_USAGE
    assert "未知模块 no_such" in capsys.readouterr().out
    bare = os.path.join(str(tmp_path), "bare")
    _write(os.path.join(bare, "include", tp.PKG, "cxx14.hpp"), "")
    rc = _run_main(monkeypatch, ["--repo", bare])
    assert rc == tp.EXIT_USAGE
    assert "测试目录缺失" in capsys.readouterr().out


def test_main_selftest_flag(monkeypatch, capsys):
    rc = _run_main(monkeypatch, ["--selftest"])
    out = capsys.readouterr().out
    assert rc == 0
    assert "SELFTEST PASS" in out


def test_script_entry_point(tmp_path):
    root = _clean(tmp_path)
    code = _run_script_as_main(os.path.join(tp._HERE, "test_purity.py"),
                               ["--repo", root, "--gate"])
    assert code == 0
