// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（六）：1.1.9 声明/链接/ODR —— 主翻译单元。
//
// 与两个辅助 TU 由 tests/CMakeLists.txt 的 `<stem>_test_*.cpp` 自动链接为
// 同一测试可执行文件（不改 CMake、不新增链接库）：
//   * umbrella_linkage_test_platform_only.cpp：只含 version.hpp + algorithm
//     聚合头（平台层专用，不引入异常后端）；
//   * umbrella_linkage_test_error_tu.cpp：含 error + functional（异常后端）。
// 本文件只包含公开聚合头/顶层公开头、标准头、gtest 与本地声明头；不引用
// detail/ 与内部宏（R14），不写平台/编译器/标准宏，断言不对拍标准算法。
//
// 契约行：docs/test-contract/cxx14.md 的 §1 #26（1.1.9 声明/链接/ODR）与
// #16（多 TU 一致性）；负向锁定见 tests/negative/cxx14/
// neg_umbrella_abi_primitive_not_exported.cpp 与
// neg_umbrella_placeholder_not_toplevel.cpp。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
#include <cxx14/version.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include "unit/cxx14/umbrella_linkage_test_shared.hpp"

#include <string>

TEST(UmbrellaLinkage, VersionFunctionHasSingleExternalAddressAcrossTUs)
{
  using namespace cxx14_test_umbrella_linkage;

  // CONTRACT: cxx14:26 —— 运行期版本函数在所有 TU 中取址唯一（单一外部实体），
  // 平台层专用 TU 与异常后端 TU 看到同一函数、同一版本串。
  const version_fn_type __main_fn = &::cxx14::smart_ptr_module_version;
  EXPECT_TRUE(__main_fn == platform_only_version_function());
  EXPECT_TRUE(__main_fn == error_tu_version_function());

  const ::std::string __expected =
    ::std::string("cxx14::smart_ptr ") + CXX14_VERSION_STRING
    + " (pure C++98, ported from GCC 6.4 libstdc++)";
  EXPECT_EQ(__expected, ::std::string(::cxx14::smart_ptr_module_version()));
  // 平台层专用 TU 只含 version.hpp：编译期版本串与主 TU/运行期版本一致。
  EXPECT_EQ(::std::string(CXX14_VERSION_STRING),
	    ::std::string(platform_only_version_string()));

  // 只含 version.hpp + algorithm 聚合头的平台层专用 TU 中算法正常工作。
  EXPECT_EQ(321, platform_only_reverse_first());
}

TEST(UmbrellaLinkage, PlaceholdersAndExceptionPtrAreConsistentAcrossTUs)
{
  using namespace cxx14_test_umbrella_linkage;

  // CONTRACT: cxx14:26 —— 占位符实体外部链接、跨 TU 唯一；异常对象跨 TU
  // 构造/重抛/比较语义一致（存储与引用计数由异常 ABI 分发承载）。
  const void *__p1 = static_cast<const void *>(&::cxx14::placeholders::_1);
  const void *__p29 = static_cast<const void *>(&::cxx14::placeholders::_29);
  EXPECT_TRUE(__p1 != 0);
  EXPECT_TRUE(__p29 != 0);
  EXPECT_TRUE(__p1 != __p29);
  EXPECT_TRUE(__p1 == error_tu_placeholder_1_addr());
  EXPECT_TRUE(__p29 == error_tu_placeholder_29_addr());

  const ::cxx14::exception_ptr __p = error_tu_make_exception_ptr(42);
  EXPECT_FALSE(!__p);
  EXPECT_TRUE(__p != 0);
  const ::cxx14::exception_ptr __copy(__p);
  EXPECT_TRUE(__p == __copy);
  EXPECT_EQ(42, error_tu_rethrow_code(__p));
  EXPECT_EQ(42, error_tu_rethrow_code(__copy));

  try
    {
      ::cxx14::rethrow_exception(__copy);
      FAIL() << "expected int exception";
    }
  catch (int __code)
    {
      EXPECT_EQ(42, __code);
    }
  catch (...)
    {
      FAIL() << "wrong exception type from cross-TU exception_ptr";
    }

  const ::cxx14::exception_ptr __other = error_tu_make_exception_ptr(7);
  EXPECT_FALSE(__p == __other);
  EXPECT_TRUE(__p != __other);
}

TEST(UmbrellaLinkage, PlatformOnlyAndBackendTranslationUnitsLinkTogether)
{
  using namespace cxx14_test_umbrella_linkage;

  // CONTRACT: cxx14:26 —— 平台层专用 TU（无异常后端）与异常后端 TU 混合
  // 链接后可互相配合：异常对象在两端构造、在另一端重抛。
  EXPECT_TRUE(platform_only_version_function() != 0);
  EXPECT_TRUE(platform_only_version_function() == error_tu_version_function());
  EXPECT_EQ(321, platform_only_reverse_first());

  // 后端 TU 内 throw 并用 current_exception() 捕获 -> 主 TU 重抛还原。
  const ::cxx14::exception_ptr __captured = error_tu_current_capture(77);
  EXPECT_FALSE(!__captured);
  EXPECT_EQ(77, error_tu_rethrow_code(__captured));

  // 主 TU 构造的异常对象 -> 后端 TU 重抛还原。
  const ::cxx14::exception_ptr __main_made =
    ::cxx14::make_exception_ptr(55);
  EXPECT_EQ(55, error_tu_rethrow_code(__main_made));

  // 算法在两端各自工作：主 TU 用同一聚合头做逆序，结果与平台层专用 TU 一致。
  int __values[4] = { 4, 3, 2, 1 };
  ::cxx14::reverse(__values, __values + 4);
  EXPECT_EQ(1, __values[0]);
  EXPECT_EQ(4, __values[3]);
}
