// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#define HUNT_C9_STRINGIZE_RAW(x) #x
#define HUNT_C9_STRINGIZE(x) HUNT_C9_STRINGIZE_RAW(x)

#define HUNT_C9_USER_OBJECT 0x2A
#define HUNT_C9_USER_FUNCTION(x) ((x) + 7)
#define HUNT_C9_USER_TWO_LEVEL HUNT_C9_USER_OBJECT

namespace
{

const char *const user_before = HUNT_C9_STRINGIZE(HUNT_C9_USER_OBJECT);
const char *const user_fn_before = HUNT_C9_STRINGIZE(HUNT_C9_USER_FUNCTION(3));

}

#include <cxx14/cxx14.hpp>

#include <cxx14/cxx14.hpp>

namespace
{

const char *const user_after = HUNT_C9_STRINGIZE(HUNT_C9_USER_OBJECT);
const char *const user_fn_after = HUNT_C9_STRINGIZE(HUNT_C9_USER_FUNCTION(3));

}

TEST(Cxx14Regression, HuntR1C901PublicMacrosAndUmbrellaIdempotent)
{
  EXPECT_STREQ(user_before, user_after);
  EXPECT_STREQ(user_fn_before, user_fn_after);
  EXPECT_STREQ("0x2A", user_after);
  EXPECT_STREQ("((3) + 7)", user_fn_after);
  EXPECT_EQ(0x2A, HUNT_C9_USER_OBJECT);
  EXPECT_EQ(10, HUNT_C9_USER_FUNCTION(3));
  EXPECT_EQ(0x2A, HUNT_C9_USER_TWO_LEVEL);
}

TEST(Cxx14Regression, HuntR1C901DocumentedPublicMacrosRemainUsable)
{
  CXX14_STATIC_ASSERT(sizeof(char) == 1, hunt_c9_static_assert_probe);
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, int>::value));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(1, CXX14_VERSION_MAJOR);
  EXPECT_EQ(1, CXX14_VERSION_MINOR);
  EXPECT_EQ(12, CXX14_VERSION_PATCH);
  EXPECT_STREQ("CXX14_NOEXCEPT", HUNT_C9_STRINGIZE(CXX14_NOEXCEPT));
}
