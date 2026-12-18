// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（四）：宏纪律（用户宏保留 / 宿主宏环境不变 / 库宏残留面）。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #4 用户预定义宏在伞头 include 后原样保留（push_macro/pop_macro 窗口恢复）；
//   #6 宿主宏环境不改变（不得改写/删除宿主宏）；
//   #7 库宏残留面白名单（HUNT-R1-C9-01 按实测登记为 4 类 + B13 新增第 5 类：`CXX14_DETAIL_*` /
//      非 detail include guard / 公开能力·平台选择宏 / 已登记内部实现宏；
//      本 TU 锁「白名单宏在伞头 include 后仍存在/可用」，完整名单快照见
//      tests/regression/cxx14/hunt_r1_c9_01_test.cpp）。
//
// 观测手段：字符串化快照（#x）——宏未定义时字符串化为其拼写，已定义时字符串化
// 为展开结果，因此「被删除 / 被改写 / 泄漏」都可观察，且不需要任何 #if 探测。
//
// 平台边界（本 TU 只锁可移植子集）：
//   * #4 的「关键字宏」形态（`#define noexcept throw()` / `#define constexpr const`
//     等）在 MSVC 为 D 类：MSVC 标准头 <xkeycheck.h> 直接 #error 拒绝宏化关键字；
//     该形态还依赖「宿主 STL 头先于宏 include」的包含顺序，libstdc++/libc++ 头
//     集合不同 → 跨编译器不可移植。本 TU 改为正向可移植子集：只锁「用户宏在
//     include 前后逐字保留、字符串化稳定、语义仍可用」的通用 push/pop 纪律。
//   * #6 的 `_GLIBCXX_*` / `__GTHREAD_*` / `__glibcxx_*` 是 libstdc++ 宿主专有宏，
//     libc++/MSVC STL 上不存在（快照两边都是拼写 = 空验证）→ 本 TU 只锁可移植
//     形态：include 前已展开的宿主 C 标准宏快照逐字不变。
//   * 历史 shim 内部宏恢复面（契约 #5）随兼容层整体删除改为 C 类不提供，
//     本 TU 不再快照/断言任何 shim 宏残留。

#include <gtest/gtest.h>

// 旧 glibc（CentOS 6 / glibc 2.12）C++98 兼容（centos6 预验收）：本 TU 在伞头
// 之前包含若干宿主 C++ 头（<climits>/<cstdlib>/<cstring>/<string>/<vector>），
// 旧 glibc 的 <stdint.h> 把 55 个 limits/常量宏门控在
// __STDC_LIMIT_MACROS / __STDC_CONSTANT_MACROS 之后；若宿主头先包含 <stdint.h>
// 而这两个宏未定义，随后本库头因 include guard 无法再暴露宏。测试侧前置定义与
// 库 fallback 同源（不影响 #4/#6 的用户/宿主宏快照语义，也不改变 #7 断言强度）。
/* 空宏（非 1）：与 libc++（macOS）<stdint.h> 的无条件空宏定义逐字符相同 →
 * 相同重定义无告警；旧 glibc 只看 defined 与否，空宏同样放行 55 宏。 */
#define __STDC_LIMIT_MACROS
#define __STDC_CONSTANT_MACROS

#include <climits>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#define CXX14_TEST_STRINGIZE_RAW(x) #x
#define CXX14_TEST_STRINGIZE(x) CXX14_TEST_STRINGIZE_RAW(x)

// 契约 #7：白名单宏在伞头 include 后仍定义——展开后的字符串化结果不等于未展开
// 拼写（未定义时两者相等）。展开含顶层逗号的对象式宏用 `(MACRO)` 传入。
#define CXX14_TEST_EXPECT_MACRO_DEFINED(expr) \
  EXPECT_STRNE(#expr, CXX14_TEST_STRINGIZE(expr))

// ---- 契约 #4：用户宏在伞头之前定义（模拟用户 TU；普通名字，不宏化关键字） ----
#define CXX14_TEST_USER_OBJECT 0x2A
#define CXX14_TEST_USER_FUNCTION(x) ((x) + 1)
#define CXX14_TEST_USER_TWO_LEVEL CXX14_TEST_USER_OBJECT

namespace
{

// include 之前的用户宏快照（含字符串化稳定性探针）。
const char *const user_before_object =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_OBJECT);
const char *const user_before_function =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_FUNCTION(2));
const char *const user_before_two_level =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_TWO_LEVEL);

// ---- 契约 #6：宿主宏基线快照（都在 <climits>/<cstdlib> 中保证定义；
//      include 伞头后必须逐字一致——库头不得改写/删除宿主宏） ----
const char *const host_before_char_bit = CXX14_TEST_STRINGIZE(CHAR_BIT);
const char *const host_before_int_max = CXX14_TEST_STRINGIZE(INT_MAX);
const char *const host_before_rand_max = CXX14_TEST_STRINGIZE(RAND_MAX);
const char *const host_before_exit_success =
  CXX14_TEST_STRINGIZE(EXIT_SUCCESS);

} // namespace

#include <cxx14/cxx14.hpp>

// ---- 契约 #4/#6：include 伞头之后的快照 ----
namespace
{

const char *const user_after_object =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_OBJECT);
const char *const user_after_function =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_FUNCTION(2));
const char *const user_after_two_level =
  CXX14_TEST_STRINGIZE(CXX14_TEST_USER_TWO_LEVEL);

const char *const host_after_char_bit = CXX14_TEST_STRINGIZE(CHAR_BIT);
const char *const host_after_int_max = CXX14_TEST_STRINGIZE(INT_MAX);
const char *const host_after_rand_max = CXX14_TEST_STRINGIZE(RAND_MAX);
const char *const host_after_exit_success =
  CXX14_TEST_STRINGIZE(EXIT_SUCCESS);

} // namespace

// CONTRACT: cxx14:4 —— 用户宏在伞头 include 后逐字保留（快照 + 字符串化稳定）
TEST(UmbrellaMacro, UserMacrosPreservedAcrossUmbrella)
{
  EXPECT_STREQ(user_before_object, user_after_object);
  EXPECT_STREQ(user_before_function, user_after_function);
  EXPECT_STREQ(user_before_two_level, user_after_two_level);

  // 防真空：快照必须是宏展开结果，而不是宏名拼写本身。
  EXPECT_STRNE("CXX14_TEST_USER_OBJECT", user_after_object);
  EXPECT_STRNE("CXX14_TEST_USER_FUNCTION(2)", user_after_function);
  EXPECT_STREQ("0x2A", user_after_object);
  EXPECT_STREQ("0x2A", user_after_two_level);
}

// CONTRACT: cxx14:4 —— 用户宏在伞头之后仍按用户语义参与编译
TEST(UmbrellaMacro, UserMacroSemanticsStillCompile)
{
  int argument = 2;
  EXPECT_EQ(0x2A, CXX14_TEST_USER_OBJECT);
  EXPECT_EQ(3, CXX14_TEST_USER_FUNCTION(argument));
  EXPECT_EQ(0x2A, CXX14_TEST_USER_TWO_LEVEL);

  // 宏展开后仍是合法的 C++98 表达式（函数宏参与重载决议/运算）。
  EXPECT_EQ(42, CXX14_TEST_USER_FUNCTION(41));
}

// CONTRACT: cxx14:6 —— 宿主宏环境不改变（include 前已展开的宿主宏快照不变）
TEST(UmbrellaMacro, HostMacroEnvironmentUnchanged)
{
  EXPECT_STREQ(host_before_char_bit, host_after_char_bit);
  EXPECT_STREQ(host_before_int_max, host_after_int_max);
  EXPECT_STREQ(host_before_rand_max, host_after_rand_max);
  EXPECT_STREQ(host_before_exit_success, host_after_exit_success);

  // 防真空：CHAR_BIT/INT_MAX 必须是已展开的数值（未定义时字符串化回拼写）。
  EXPECT_STRNE("CHAR_BIT", host_after_char_bit);
  EXPECT_STRNE("INT_MAX", host_after_int_max);
}

// CONTRACT: cxx14:7 —— 库宏残留面：白名单内的公开能力宏可用
TEST(UmbrellaMacro, DocumentedResidualMacrosRemainUsable)
{
  // 公开能力宏：CXX14_STATIC_ASSERT 与 CXX14_TYPELIST_* 在伞头下直接可用。
  CXX14_STATIC_ASSERT(sizeof(int) >= sizeof(char), umbrella_residual_probe);
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, char>::value));

  // #7 五类白名单逐族代表（合并后实测 486 的族口径（Hunt-R2 复测；clang 21.1.8 为 487）：基线 398 + B13 定宽整型族
  // 59 + 类型萃取标准版本/内建能力族 25；完整快照见回归用例）：
  // ① CXX14_DETAIL_*（内部实现/适配宏 + detail guard）
  CXX14_TEST_EXPECT_MACRO_DEFINED(CXX14_DETAIL_PP_CAT(a, b));
  // ② 非 detail include guard
  CXX14_TEST_EXPECT_MACRO_DEFINED(CXX14_CXX14_HPP);
  CXX14_TEST_EXPECT_MACRO_DEFINED(CXX14_MOVE_H);
  // ③ 公开能力/平台选择宏（版本/能力/架构/原子/PP 计数）
  EXPECT_EQ(1, CXX14_VERSION_MAJOR);
  EXPECT_EQ(1, CXX14_VERSION_MINOR);
  EXPECT_EQ(3, CXX14_VERSION_PATCH);
  EXPECT_EQ(
      1, CXX14_ARCH_X86 + CXX14_ARCH_X86_64 + CXX14_ARCH_ARM + CXX14_ARCH_ARM64);
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_HAS_RTTI));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_COMPILER_KNOWN));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_ATOMIC_BACKEND_ID));
  CXX14_TEST_EXPECT_MACRO_DEFINED((ATOMIC_BOOL_LOCK_FREE));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_PLATFORM_ID));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  // ④ 已登记内部实现宏（原 85 个未登记；代表）
  CXX14_TEST_EXPECT_MACRO_DEFINED(CXX14_ALIGNAS(8));
  CXX14_TEST_EXPECT_MACRO_DEFINED(CXX14_ALIGNOF(int));
  CXX14_TEST_EXPECT_MACRO_DEFINED(CXX14_TYPEOF(0));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_NORETURN));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_FORCE_INLINE));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_FUNCTIONAL_TEMPLATE_PARAMS_1));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_FUNCTIONAL_ARG_NAMES_2));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_TT_CLASSIC));
  // 标准版本分支探测（C++98 档 0/空）与类别内建能力宏（A1/A2/A3/A4/B5）：
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_TT_CXX11));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_TT_CXX11_CONSTEXPR));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_TT_CXX11_EXPR_PROBE));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_TT_BUILTIN_IS_POINTER));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_TT_BUILTIN_IS_CONST));
  CXX14_TEST_EXPECT_MACRO_DEFINED((CXX14_DIAGNOSTIC_PUSH_MSVC()));

  // ⑤ B13 定宽整型 limits/常量宏族（<cxx14/cstdint.hpp> 转发；伞头 include 后可用）
  CXX14_TEST_EXPECT_MACRO_DEFINED((INT8_MIN));
  CXX14_TEST_EXPECT_MACRO_DEFINED((UINT32_MAX));
  CXX14_TEST_EXPECT_MACRO_DEFINED((INT64_MAX));
  CXX14_TEST_EXPECT_MACRO_DEFINED((UINT64_MAX));
  CXX14_TEST_EXPECT_MACRO_DEFINED((INTMAX_MAX));
  CXX14_TEST_EXPECT_MACRO_DEFINED((UINTMAX_MAX));
  CXX14_TEST_EXPECT_MACRO_DEFINED((SIZE_MAX));
  CXX14_TEST_EXPECT_MACRO_DEFINED(INT64_C(1));
  CXX14_TEST_EXPECT_MACRO_DEFINED(UINT64_C(1));
}
