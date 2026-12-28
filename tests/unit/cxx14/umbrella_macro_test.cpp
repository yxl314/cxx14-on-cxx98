// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <climits>
#include <cstdlib>
#include <cstring>

#define UMBRELLA_STRINGIZE_RAW(x) #x
#define UMBRELLA_STRINGIZE(x) UMBRELLA_STRINGIZE_RAW(x)

#define UMBRELLA_USER_OBJECT 0x2A
#define UMBRELLA_USER_FUNCTION(x) ((x) + 1)
#define UMBRELLA_USER_TWO_LEVEL UMBRELLA_USER_OBJECT

namespace
{

const char *const user_before_object = UMBRELLA_STRINGIZE(UMBRELLA_USER_OBJECT);
const char *const user_before_function =
    UMBRELLA_STRINGIZE(UMBRELLA_USER_FUNCTION(2));
const char *const user_before_two_level =
    UMBRELLA_STRINGIZE(UMBRELLA_USER_TWO_LEVEL);

const char *const host_before_char_bit = UMBRELLA_STRINGIZE(CHAR_BIT);
const char *const host_before_int_max = UMBRELLA_STRINGIZE(INT_MAX);
const char *const host_before_rand_max = UMBRELLA_STRINGIZE(RAND_MAX);
const char *const host_before_exit_success = UMBRELLA_STRINGIZE(EXIT_SUCCESS);

}

#include <cxx14/cxx14.hpp>

namespace
{

const char *const user_after_object = UMBRELLA_STRINGIZE(UMBRELLA_USER_OBJECT);
const char *const user_after_function =
    UMBRELLA_STRINGIZE(UMBRELLA_USER_FUNCTION(2));
const char *const user_after_two_level =
    UMBRELLA_STRINGIZE(UMBRELLA_USER_TWO_LEVEL);

const char *const host_after_char_bit = UMBRELLA_STRINGIZE(CHAR_BIT);
const char *const host_after_int_max = UMBRELLA_STRINGIZE(INT_MAX);
const char *const host_after_rand_max = UMBRELLA_STRINGIZE(RAND_MAX);
const char *const host_after_exit_success = UMBRELLA_STRINGIZE(EXIT_SUCCESS);

}

TEST(UmbrellaMacro, UserMacrosPreservedAcrossUmbrella)
{
  EXPECT_STREQ(user_before_object, user_after_object);
  EXPECT_STREQ(user_before_function, user_after_function);
  EXPECT_STREQ(user_before_two_level, user_after_two_level);

  EXPECT_STRNE("UMBRELLA_USER_OBJECT", user_after_object);
  EXPECT_STRNE("UMBRELLA_USER_FUNCTION(2)", user_after_function);
  EXPECT_STREQ("0x2A", user_after_object);
  EXPECT_STREQ("0x2A", user_after_two_level);
}

TEST(UmbrellaMacro, UserMacroSemanticsStillCompile)
{
  int argument = 2;
  EXPECT_EQ(0x2A, UMBRELLA_USER_OBJECT);
  EXPECT_EQ(3, UMBRELLA_USER_FUNCTION(argument));
  EXPECT_EQ(0x2A, UMBRELLA_USER_TWO_LEVEL);
  EXPECT_EQ(42, UMBRELLA_USER_FUNCTION(41));
}

TEST(UmbrellaMacro, HostMacroEnvironmentUnchanged)
{
  EXPECT_STREQ(host_before_char_bit, host_after_char_bit);
  EXPECT_STREQ(host_before_int_max, host_after_int_max);
  EXPECT_STREQ(host_before_rand_max, host_after_rand_max);
  EXPECT_STREQ(host_before_exit_success, host_after_exit_success);

  EXPECT_STRNE("CHAR_BIT", host_after_char_bit);
  EXPECT_STRNE("INT_MAX", host_after_int_max);
  EXPECT_STRNE("RAND_MAX", host_after_rand_max);
}

TEST(UmbrellaMacro, DocumentedPublicMacrosRemainUsable)
{
  CXX14_STATIC_ASSERT(sizeof(int) >= sizeof(char), umbrella_public_probe);
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, char>::value));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(1, CXX14_VERSION_MAJOR);
  EXPECT_EQ(1, CXX14_VERSION_MINOR);
  EXPECT_EQ(12, CXX14_VERSION_PATCH);
}
