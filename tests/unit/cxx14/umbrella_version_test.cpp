// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
#include <cxx14/cxx14.hpp>

#include <sstream>
#include <string>

namespace
{

typedef char version_encode_matches_triplet
  [(CXX14_VERSION == CXX14_VERSION_MAJOR * 10000
                         + CXX14_VERSION_MINOR * 100
                         + CXX14_VERSION_PATCH)
       ? 1
       : -1];

typedef char version_at_least_self
  [CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                         CXX14_VERSION_PATCH)
       ? 1
       : -1];
typedef char version_at_least_higher_is_false
  [CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0) ? -1 : 1];

typedef char version_encode_is_monotone
  [((CXX14_VERSION_ENCODE(0, 99, 99) < CXX14_VERSION_ENCODE(1, 0, 0))
    && (CXX14_VERSION_ENCODE(1, 99, 99) < CXX14_VERSION_ENCODE(2, 0, 0))
    && (CXX14_VERSION_ENCODE(7, 99, 99) < CXX14_VERSION_ENCODE(8, 0, 0)))
       ? 1
       : -1];

}

TEST(UmbrellaVersion, CompileTimeVersionMacrosAreConsistent)
{
  std::ostringstream expected;
  expected << CXX14_VERSION_MAJOR << '.' << CXX14_VERSION_MINOR << '.'
           << CXX14_VERSION_PATCH;
  EXPECT_EQ(expected.str(), std::string(CXX14_VERSION_STRING));

  EXPECT_EQ(CXX14_VERSION_MAJOR * 10000 + CXX14_VERSION_MINOR * 100
              + CXX14_VERSION_PATCH,
            CXX14_VERSION);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                    CXX14_VERSION_PATCH));
  EXPECT_FALSE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0));
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(0, 0, 0));
}

TEST(UmbrellaVersion, RuntimeVersionFunctionReflectsCompileTimeVersion)
{
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_TRUE(version[0] != '\0');
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);
}
