// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（四）：宏纪律（用户宏保留 / 宿主宏环境不变 / 公开便利宏）。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #4 用户预定义宏在伞头 include 后原样保留；
//   #6 宿主宏环境不改变（不得改写/删除宿主宏）；
//   #7 公开便利宏（CXX14_STATIC_ASSERT、CXX14_TYPELIST_*、CXX14_PP_NARG*、
//      版本宏）include 伞头后可用。
//
// 铁面测试规范：本 TU 只锁可移植公开子集——不引用任何内部实现宏、平台/编译器/
// 能力选择宏或宿主私有大写前缀宏；库宏残留面的内部白名单属静态工具检查
// （-dM 快照），不在测试中做宏探测。宿主宏快照只取 C 标准公开宏（CHAR_BIT/
// INT_MAX/RAND_MAX/EXIT_SUCCESS），在 <climits>/<cstdlib> 后与伞头 include 后
// 逐字一致。
//
// 观测手段：字符串化快照（#x）——用户宏未定义时字符串化为拼写，已定义时展开
// 结果，因此「被删除/改写/泄漏」可观察，不需要任何 #if 探测。

#include <gtest/gtest.h>

#include <climits>
#include <cstdlib>
#include <cstring>

// 本地字符串化助手（测试自有，避免任何库前缀）。
#define UMBRELLA_STRINGIZE_RAW(x) #x
#define UMBRELLA_STRINGIZE(x) UMBRELLA_STRINGIZE_RAW(x)

// ---- 契约 #4：用户宏在伞头之前定义（普通名字，不宏化关键字） ----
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

} // namespace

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

} // namespace

// CONTRACT: cxx14:4 —— 用户宏在伞头 include 后逐字保留（快照 + 字符串化稳定）
TEST(UmbrellaMacro, UserMacrosPreservedAcrossUmbrella)
{
  EXPECT_STREQ(user_before_object, user_after_object);
  EXPECT_STREQ(user_before_function, user_after_function);
  EXPECT_STREQ(user_before_two_level, user_after_two_level);

  // 防真空：快照必须是宏展开结果，而不是宏名拼写本身。
  EXPECT_STRNE("UMBRELLA_USER_OBJECT", user_after_object);
  EXPECT_STRNE("UMBRELLA_USER_FUNCTION(2)", user_after_function);
  EXPECT_STREQ("0x2A", user_after_object);
  EXPECT_STREQ("0x2A", user_after_two_level);
}

// CONTRACT: cxx14:4 —— 用户宏在伞头之后仍按用户语义参与编译
TEST(UmbrellaMacro, UserMacroSemanticsStillCompile)
{
  int argument = 2;
  EXPECT_EQ(0x2A, UMBRELLA_USER_OBJECT);
  EXPECT_EQ(3, UMBRELLA_USER_FUNCTION(argument));
  EXPECT_EQ(0x2A, UMBRELLA_USER_TWO_LEVEL);
  EXPECT_EQ(42, UMBRELLA_USER_FUNCTION(41));
}

// CONTRACT: cxx14:6 —— 宿主宏环境不改变（include 前已展开的宿主 C 标准宏不变）
TEST(UmbrellaMacro, HostMacroEnvironmentUnchanged)
{
  EXPECT_STREQ(host_before_char_bit, host_after_char_bit);
  EXPECT_STREQ(host_before_int_max, host_after_int_max);
  EXPECT_STREQ(host_before_rand_max, host_after_rand_max);
  EXPECT_STREQ(host_before_exit_success, host_after_exit_success);

  // 防真空：必须是已展开的数值（未定义时字符串化回拼写）。
  EXPECT_STRNE("CHAR_BIT", host_after_char_bit);
  EXPECT_STRNE("INT_MAX", host_after_int_max);
  EXPECT_STRNE("RAND_MAX", host_after_rand_max);
}

// CONTRACT: cxx14:7 —— 公开便利宏在伞头 include 后可用
TEST(UmbrellaMacro, DocumentedPublicMacrosRemainUsable)
{
  // 编译期断言宏与 typelist 便利宏（公开文档化接口）。
  CXX14_STATIC_ASSERT(sizeof(int) >= sizeof(char), umbrella_public_probe);
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, char>::value));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(1, CXX14_VERSION_MAJOR);
  EXPECT_EQ(1, CXX14_VERSION_MINOR);
  EXPECT_EQ(11, CXX14_VERSION_PATCH);
}
