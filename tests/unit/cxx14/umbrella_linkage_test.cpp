// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

  const version_fn_type __main_fn = &::cxx14::cxx14_module_version;
  EXPECT_TRUE(__main_fn == platform_only_version_function());
  EXPECT_TRUE(__main_fn == error_tu_version_function());

  const ::std::string __expected =
    ::std::string("cxx14 ") + CXX14_VERSION_STRING
    + " (pure C++98, ported from GCC 6.4 libstdc++)";
  EXPECT_EQ(__expected, ::std::string(::cxx14::cxx14_module_version()));
  // 1.x 历史名必须恒转发新名（同一字符串，兼容承诺）。
  EXPECT_STREQ(::std::string(::cxx14::cxx14_module_version()).c_str(),
               ::std::string(::cxx14::smart_ptr_module_version()).c_str());
  EXPECT_EQ(::std::string(CXX14_VERSION_STRING),
	    ::std::string(platform_only_version_string()));

  EXPECT_EQ(321, platform_only_reverse_first());
}

TEST(UmbrellaLinkage, PlaceholdersAndExceptionPtrAreConsistentAcrossTUs)
{
  using namespace cxx14_test_umbrella_linkage;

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

  EXPECT_TRUE(platform_only_version_function() != 0);
  EXPECT_TRUE(platform_only_version_function() == error_tu_version_function());
  EXPECT_EQ(321, platform_only_reverse_first());

  const ::cxx14::exception_ptr __captured = error_tu_current_capture(77);
  EXPECT_FALSE(!__captured);
  EXPECT_EQ(77, error_tu_rethrow_code(__captured));

  const ::cxx14::exception_ptr __main_made =
    ::cxx14::make_exception_ptr(55);
  EXPECT_EQ(55, error_tu_rethrow_code(__main_made));

  int __values[4] = { 4, 3, 2, 1 };
  ::cxx14::reverse(__values, __values + 4);
  EXPECT_EQ(1, __values[0]);
  EXPECT_EQ(4, __values[3]);
}
