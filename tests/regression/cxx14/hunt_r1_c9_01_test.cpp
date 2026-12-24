// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归：HUNT-R1-C9-01（宏纪律收口）—— 伞头 include 后公开便利宏可用、
// 用户宏原样保留、重复 include 幂等。
//
// 历史缺陷：伞头曾泄漏大量未登记内部实现宏（详见 docs/验证/1.1.5/
// umbrella-version.md 与契约 §7 B-8）。本回归在铁面测试规范下只锁可由标准
// 语言规则直接判定的公开面：
//   1) 伞头前定义的普通用户宏在 include 后逐字保留且语义可编译；
//   2) 公开便利宏（CXX14_STATIC_ASSERT/TYPELIST/PP_NARG/版本宏）可用；
//   3) 伞头重复 include 幂等（guard 生效，公开接口仍可用）。
// 库宏残留面的内部白名单改为静态工具检查（-dM 快照），测试侧不引用任何内部
// 实现宏、平台/能力选择宏，也不做任何 #if 探测。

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

} // namespace

#include <cxx14/cxx14.hpp>

// 重复 include：guard 必须使第二次展开为空且不破坏已定义宏/接口。
#include <cxx14/cxx14.hpp>

namespace
{

const char *const user_after = HUNT_C9_STRINGIZE(HUNT_C9_USER_OBJECT);
const char *const user_fn_after = HUNT_C9_STRINGIZE(HUNT_C9_USER_FUNCTION(3));

} // namespace

// REGRESSION: HUNT-R1-C9-01
TEST(Cxx14Regression, HuntR1C901PublicMacrosAndUmbrellaIdempotent)
{
  // 用户宏在伞头前后逐字保留、语义可用（重复 include 后仍成立）。
  EXPECT_STREQ(user_before, user_after);
  EXPECT_STREQ(user_fn_before, user_fn_after);
  EXPECT_STREQ("0x2A", user_after);
  EXPECT_STREQ("((3) + 7)", user_fn_after);
  EXPECT_EQ(0x2A, HUNT_C9_USER_OBJECT);
  EXPECT_EQ(10, HUNT_C9_USER_FUNCTION(3));
  EXPECT_EQ(0x2A, HUNT_C9_USER_TWO_LEVEL);
}

// REGRESSION: HUNT-R1-C9-01
TEST(Cxx14Regression, HuntR1C901DocumentedPublicMacrosRemainUsable)
{
  // 公开便利宏在伞头（含重复 include）后可用。
  CXX14_STATIC_ASSERT(sizeof(char) == 1, hunt_c9_static_assert_probe);
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, int>::value));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(1, CXX14_VERSION_MAJOR);
  EXPECT_EQ(1, CXX14_VERSION_MINOR);
  EXPECT_EQ(10, CXX14_VERSION_PATCH);
  // 旧公开宏 CXX14_NOEXCEPT 保持未定义（未定义时字符串化回拼写本身）。
  EXPECT_STREQ("CXX14_NOEXCEPT", HUNT_C9_STRINGIZE(CXX14_NOEXCEPT));
}
