// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归：HUNT-EX-B13 —— 定宽整型 / 尺寸·对齐类型必须有公开头。
//
// 缺陷原貌（B 类：公开面缺口，非运行期功能损坏）：
//   `uint32_t/int32_t/uint8_t/max_align_t` 等只存在于 `cxx14::detail`
//   （detail/platform/compiler/stdint.hpp 头注释明示「内部 detail，不新增公开头」），
//   公开面只有 atomic/chrono 顺手 `using` 的少数别名（int_least*_t /
//   int_fast*_t / intptr_t / int64_t / intmax_t / size_t / ptrdiff_t 可用，
//   exact-width 的 int8_t/int32_t/uint32_t 与 max_align_t 无公开路径）。
//   消费方（ConcurrentQueue 等）被迫整组保留宿主 <cstdint>/<cstddef>。
//
// 收口方式：新增公开头 <cxx14/cstdint.hpp> / <cxx14/cstddef.hpp>，由伞头聚合。
// 本用例锁定：
//   1) 只 include 伞头即可使用全部定宽整型 / 尺寸·对齐类型（不再需要宿主头）；
//   2) 与宿主 <stdint.h>/<stddef.h> 的类型同一与取值一致（**含 fast 族**：
//      B13-AUDIT-01 修正后类型与宏统一取宿主 <stdint.h>，clang 上不再出现
//      int_fast16/32_t 与 std 不同型）；
//   3) MIN/MAX/常量构造宏在伞头下可用（B13-AUDIT-02：旧 glibc C++98 的
//      __STDC_LIMIT_MACROS/__STDC_CONSTANT_MACROS 门控由 detail 头补齐；
//      本 TU 断言 include 后两个 STDC 宏**恢复 include 前基线状态**——契约是
//      「恢复用户原状态」而非「最终未定义」：libc++（macOS）的 <stdint.h> 在
//      C++ 模式无条件把两宏定义为空宏（gtest 经 <limits>→<cstdint> 已带入），
//      libstdc++（Linux）则不定义；基线快照对比在两种平台都等价「未被本库改写」）；
//   4) 回退路径不泄漏内部宏（B13-AUDIT-05：CXX14_DETAIL_STDINT_EXT 已移除）。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/标准版本分支。

#include <gtest/gtest.h>

// 宏字符串化（未定义时回拼写，定义时回展开文本）。必须定义在基线快照之前。
#define CXX14_REGRESSION_STRINGIZE_RAW(x) #x
#define CXX14_REGRESSION_STRINGIZE(x) CXX14_REGRESSION_STRINGIZE_RAW(x)

// B13-AUDIT-02 基线快照：include 本库头**之前**记录两个 STDC 门控宏的用户原始
// 状态（跨平台差异由基线吸收，不在库端无条件 #undef）：
//   * libc++（macOS）：<stdint.h> 在 C++ 模式无条件 `#define __STDC_LIMIT_MACROS`
//     / `__STDC_CONSTANT_MACROS`（空宏；gtest 经 <limits>→<cstdint> 已带入）
//     → 快照 = 空串 ""；
//   * libstdc++（Linux）：不定义 → 快照 = 拼写本身 "__STDC_LIMIT_MACROS"。
// include 本库头后必须回到**同一状态**（本库只在自身 include 前临时定义、之后
// 恢复，不改写用户既有定义）。
namespace
{

const char *const stdc_limit_macros_baseline =
    CXX14_REGRESSION_STRINGIZE(__STDC_LIMIT_MACROS);
const char *const stdc_constant_macros_baseline =
    CXX14_REGRESSION_STRINGIZE(__STDC_CONSTANT_MACROS);

} // namespace

#include <cxx14/cxx14.hpp>

#include <stddef.h>
#include <stdint.h>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

// 宏是否已定义：未定义时字符串化回拼写本身。
#define CXX14_REGRESSION_EXPECT_MACRO_DEFINED(expr) \
  EXPECT_STRNE(#expr, CXX14_REGRESSION_STRINGIZE(expr))
// 宏未定义：字符串化仍是拼写本身（用于断言内部宏不泄漏）。
#define CXX14_REGRESSION_EXPECT_UNDEFINED(name) \
  EXPECT_STREQ(#name, CXX14_REGRESSION_STRINGIZE(name))

} // namespace

// REGRESSION: HUNT-EX-B13
TEST(Cxx14Regression, HuntExB13FixedWidthTypesArePublic)
{
  // 精确宽度整型（原缺陷：只有 detail 路径，公开面缺失）。
  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, ::int16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, ::int32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int64_t, ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, ::uint8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint16_t, ::uint16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint32_t, ::uint32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint64_t, ::uint64_t>::value));

  // 最小/最快宽度族与指针/最大宽度族：全族与宿主同一。
  EXPECT_TRUE((bool)(same_type<cxx14::int_least8_t, ::int_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least16_t, ::int_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least32_t, ::int_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least64_t, ::int_least64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least8_t, ::uint_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least16_t, ::uint_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least32_t, ::uint_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least64_t, ::uint_least64_t>::value));
  // B13-AUDIT-01 回归：clang 的 __INT_FAST16/32_TYPE__ 与 glibc fast16/32 不同型
  // （short/int vs long/long）；统一取宿主 typedef 后必须全同型。
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast8_t, ::int_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast16_t, ::int_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast32_t, ::int_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast64_t, ::int_fast64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast8_t, ::uint_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast32_t, ::uint_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast64_t, ::uint_fast64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intptr_t, ::intptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintptr_t, ::uintptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intmax_t, ::intmax_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintmax_t, ::uintmax_t>::value));
}

// REGRESSION: HUNT-EX-B13（B13-AUDIT-02/05）—— 宏面来源与临时宏恢复
TEST(Cxx14Regression, HuntExB13MacroSourceAndTempMacroRestore)
{
  // B13-AUDIT-02：detail 头在 include 宿主 <stdint.h> 前临时定义
  // __STDC_LIMIT_MACROS/__STDC_CONSTANT_MACROS（旧 glibc C++98 门控），
  // include 后必须**恢复 include 前基线状态**（不把实现细节留给消费方）。
  // 跨平台语义：libstdc++ 基线=未定义（include 后仍未定义）；libc++ 基线=已定义
  // 空宏（include 后仍为空宏）。两种平台都等价「未被本库改写」。
  EXPECT_STREQ(stdc_limit_macros_baseline,
               CXX14_REGRESSION_STRINGIZE(__STDC_LIMIT_MACROS));
  EXPECT_STREQ(stdc_constant_macros_baseline,
               CXX14_REGRESSION_STRINGIZE(__STDC_CONSTANT_MACROS));

  // B13-AUDIT-05：回退路径内部宏 CXX14_DETAIL_STDINT_EXT 已移除，不得残留。
  CXX14_REGRESSION_EXPECT_UNDEFINED(CXX14_DETAIL_STDINT_EXT);

  // 55 个定宽 limits/常量宏必须全部可用（类型与宏同源宿主，fast 族宏不再跨族）。
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT8_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINT64_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT_LEAST8_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINT_LEAST64_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT_FAST8_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT_FAST16_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINT_FAST16_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INTPTR_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINTPTR_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INTMAX_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINTMAX_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((PTRDIFF_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((PTRDIFF_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((SIZE_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(INT8_C(1));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(INT64_C(1));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(UINT64_C(1));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(INTMAX_C(1));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(UINTMAX_C(1));
}

// REGRESSION: HUNT-EX-B13
TEST(Cxx14Regression, HuntExB13SizeAndAlignTypesArePublic)
{
  // 尺寸/差值类型与宿主同型（原缺陷：只有 detail 路径）。
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));

  // max_align_t（原缺陷：无任何公开路径，也没有任何别名）。
  struct probe
  {
    char prefix;
    cxx14::max_align_t value;
  };
  struct double_probe
  {
    char prefix;
    long double value;
  };
  EXPECT_GE(offsetof(probe, value), offsetof(double_probe, value));
  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));
}

// REGRESSION: HUNT-EX-B13
TEST(Cxx14Regression, HuntExB13MinMaxMacrosUsableUnderUmbrella)
{
  // MIN/MAX（伞头 include 后即可用；与宿主同值）。
  EXPECT_EQ(INT8_MIN, -128);
  EXPECT_EQ(INT16_MIN, -32768);
  EXPECT_EQ(INT32_MAX, 2147483647);
  EXPECT_EQ(UINT32_MAX, 4294967295u);
  EXPECT_EQ(static_cast<cxx14::size_t>(SIZE_MAX),
            static_cast<cxx14::size_t>(-1));

  // 64 位/最大宽度族：只锁已定义（展开 64 位字面量在 ILP32 + C++98 -pedantic
  // 下与宿主 <stdint.h> 同源地产生 -Wlong-long，本 TU 保持严格档 0 告警）。
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT64_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT64_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINT64_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INTMAX_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INTMAX_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINTMAX_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(INT64_C(7));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(UINT64_C(7));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(INTMAX_C(7));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(UINTMAX_C(7));
}
