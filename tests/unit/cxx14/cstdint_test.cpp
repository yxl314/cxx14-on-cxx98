// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 定宽整型公开面（B13 / HUNT-EX-B13）单元测试。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #18 `cxx14/cstdint.hpp`：定宽整型（exact/least/fast/ptr/max 宽度）与
//        MIN/MAX/常量构造宏的公开面；单头自足、与宿主 <stdint.h> 双向共存。
//
// 只包含公开头 <cxx14/cstdint.hpp>（不自带伞头）——本 TU 编译成功即证明该头
// 单头自足；include 顺序兼容性由同目录辅助 TU（cstdint_test_{host,lib}_first.cpp）
// 各自以不同宿主头顺序编译承担。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/标准版本分支。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/cstdint.hpp>

#include "unit/cxx14/support_cstdint.hpp"

namespace
{

// 类型同一性判定（不依赖 type_traits 模块，保证本 TU 只包含 cstdint.hpp）。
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
#define CSTDINT_TEST_STRINGIZE_RAW(x) #x
#define CSTDINT_TEST_STRINGIZE(x) CSTDINT_TEST_STRINGIZE_RAW(x)

} // namespace

// CONTRACT: cxx14:18 —— 定宽整型公开别名：exact-width 八种
TEST(Cstdint, ExactWidthTypesArePublicAndCorrectSize)
{
  EXPECT_EQ(1u, (unsigned)sizeof(cxx14::int8_t));
  EXPECT_EQ(2u, (unsigned)sizeof(cxx14::int16_t));
  EXPECT_EQ(4u, (unsigned)sizeof(cxx14::int32_t));
  EXPECT_EQ(8u, (unsigned)sizeof(cxx14::int64_t));
  EXPECT_EQ(1u, (unsigned)sizeof(cxx14::uint8_t));
  EXPECT_EQ(2u, (unsigned)sizeof(cxx14::uint16_t));
  EXPECT_EQ(4u, (unsigned)sizeof(cxx14::uint32_t));
  EXPECT_EQ(8u, (unsigned)sizeof(cxx14::uint64_t));

  // 有/无符号语义（sizeof 之外的可观察面）。
  EXPECT_TRUE(static_cast<cxx14::int8_t>(-1) < 0);
  EXPECT_TRUE(static_cast<cxx14::int64_t>(-1) < 0);
  EXPECT_TRUE(static_cast<cxx14::uint8_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::uint64_t>(-1) > 0);

  // 精确宽度类型与 C++98 基础整型同型（不是平行类型）。
  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, signed char>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, unsigned char>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, short>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, int>::value));
}

// CONTRACT: cxx14:18 —— least/fast/ptr/max 宽度族
TEST(Cstdint, LeastFastPointerAndMaxWidthFamilies)
{
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least8_t) >= 1u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least16_t) >= 2u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least32_t) >= 4u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_least64_t) >= 8u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::uint_least64_t) >= 8u);

  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast8_t) >= 1u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast16_t) >= 2u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast32_t) >= 4u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::int_fast64_t) >= 8u);
  EXPECT_TRUE((unsigned)sizeof(cxx14::uint_fast64_t) >= 8u);

  // 指针宽度族与最大宽度族：宽度等于指针/最大整型，语义为二进制补码无符号面。
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::uintptr_t));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(cxx14::uintmax_t));
  EXPECT_TRUE((unsigned)sizeof(cxx14::intmax_t) >= 8u);
  EXPECT_TRUE(static_cast<cxx14::intptr_t>(-1) < 0);
  EXPECT_TRUE(static_cast<cxx14::uintptr_t>(-1) > 0);

  // B13-AUDIT-01 回归：28 类型必须与宿主 <stdint.h> 同一（fast 族由实现定义，
  // 编译器内建 __INT_FAST16/32_TYPE__ 与 C 库的 int_fast16/32_t 不保证同型
  // （clang Linux：内建 short/int vs glibc long/long）；公开面承诺 1:1 替换，
  // 故类型统一取宿主 typedef。混用宿主 fast 宏才不会常量转换/变值。
  EXPECT_TRUE((bool)(same_type<cxx14::int_least8_t, ::int_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least16_t, ::int_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least32_t, ::int_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least64_t, ::int_least64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least8_t, ::uint_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least16_t, ::uint_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least32_t, ::uint_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least64_t, ::uint_least64_t>::value));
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

// CONTRACT: cxx14:18 —— MIN/MAX 宏取值（二进制补码定义；不用 64 位字面量，
// 以防 C++98 -pedantic 的 -Wlong-long 在 ILP32 目标上引入宿主同源告警）
TEST(Cstdint, MinMaxMacrosHaveStandardValues)
{
  EXPECT_EQ(127, INT8_MAX);
  EXPECT_EQ(-128, INT8_MIN);
  EXPECT_EQ(32767, INT16_MAX);
  EXPECT_EQ(-32768, INT16_MIN);
  EXPECT_EQ(2147483647, INT32_MAX);
  EXPECT_EQ(255u, (unsigned)UINT8_MAX);
  EXPECT_EQ(65535u, (unsigned)UINT16_MAX);
  EXPECT_EQ(4294967295u, (unsigned)UINT32_MAX);

  // 64 位/最大宽度宏：只锁「已定义」（取值来自宿主 <stdint.h> 宏；展开 64 位
  // 字面量在 ILP32 + C++98 -pedantic 下会引入宿主同源的 -Wlong-long，测试 TU
  // 保持严格档 0 告警）。fast 族宏与类型同源（宿主），不再出现跨族变值。
    EXPECT_STRNE("(INT64_MAX)", CSTDINT_TEST_STRINGIZE((INT64_MAX)));

    EXPECT_STRNE("(INT64_MIN)", CSTDINT_TEST_STRINGIZE((INT64_MIN)));

    EXPECT_STRNE("(UINT64_MAX)", CSTDINT_TEST_STRINGIZE((UINT64_MAX)));

    EXPECT_STRNE("(INTMAX_MAX)", CSTDINT_TEST_STRINGIZE((INTMAX_MAX)));

    EXPECT_STRNE("(INTMAX_MIN)", CSTDINT_TEST_STRINGIZE((INTMAX_MIN)));

    EXPECT_STRNE("(UINTMAX_MAX)", CSTDINT_TEST_STRINGIZE((UINTMAX_MAX)));

    EXPECT_STRNE("(INT_LEAST64_MIN)", CSTDINT_TEST_STRINGIZE((INT_LEAST64_MIN)));

    EXPECT_STRNE("(UINT_LEAST64_MAX)", CSTDINT_TEST_STRINGIZE((UINT_LEAST64_MAX)));

    EXPECT_STRNE("(INT_FAST64_MIN)", CSTDINT_TEST_STRINGIZE((INT_FAST64_MIN)));

    EXPECT_STRNE("(UINT_FAST64_MAX)", CSTDINT_TEST_STRINGIZE((UINT_FAST64_MAX)));


  // least/fast 族的最小宽度语义：least8/fast8 的 MAX 不小于 int8 的 MAX。
  EXPECT_GE(INT_LEAST8_MAX, INT8_MAX);
  EXPECT_GE(INT_FAST8_MAX, INT8_MAX);
  EXPECT_GE(UINT_LEAST8_MAX, UINT8_MAX);
  EXPECT_GE(UINT_FAST8_MAX, UINT8_MAX);
}

// CONTRACT: cxx14:18 —— 指针/尺寸类型宏与常量构造宏
TEST(Cstdint, PointerSizeAndConstantMacros)
{
  // 指针宽度：intptr/uintptr 与指针同宽，MIN/MAX 按补码给出。
  const cxx14::uintptr_t umax = static_cast<cxx14::uintptr_t>(-1);
  EXPECT_EQ(umax, static_cast<cxx14::uintptr_t>(UINTPTR_MAX));
  EXPECT_EQ(umax / 2, static_cast<cxx14::uintptr_t>(INTPTR_MAX));
  EXPECT_EQ(umax / 2 + 1, static_cast<cxx14::uintptr_t>(INTPTR_MIN));

  // 尺寸类型宏（C99 <stdint.h> / C++11 <cstdint> 的 PTRDIFF/SIZE 族）。
  EXPECT_EQ(static_cast< ::size_t>(-1), static_cast< ::size_t>(SIZE_MAX));
  EXPECT_EQ(static_cast<cxx14::intptr_t>(static_cast<cxx14::uintptr_t>(-1) >> 1),
            static_cast<cxx14::intptr_t>(PTRDIFF_MAX));
  EXPECT_EQ(static_cast<cxx14::intptr_t>(static_cast<cxx14::uintptr_t>(-1) / 2
                                         + 1),
            static_cast<cxx14::intptr_t>(PTRDIFF_MIN));

  // 常量构造宏：整型字面量类型与目标宽度一致（值语义可观察）。
  EXPECT_EQ(42, INT8_C(42));
  EXPECT_EQ(42, INT16_C(42));
  EXPECT_EQ(42, INT32_C(42));
  EXPECT_EQ(42u, (unsigned)UINT8_C(42));
  EXPECT_EQ(42u, (unsigned)UINT16_C(42));
  EXPECT_EQ(42u, (unsigned)UINT32_C(42));
  // 64 位/最大宽度常量宏：只锁已定义（同上，避免 ILP32 严格档的 -Wlong-long）。
    EXPECT_STRNE("INT64_C(42)", CSTDINT_TEST_STRINGIZE(INT64_C(42)));

    EXPECT_STRNE("UINT64_C(42)", CSTDINT_TEST_STRINGIZE(UINT64_C(42)));

    EXPECT_STRNE("INTMAX_C(42)", CSTDINT_TEST_STRINGIZE(INTMAX_C(42)));

    EXPECT_STRNE("UINTMAX_C(42)", CSTDINT_TEST_STRINGIZE(UINTMAX_C(42)));

}

// CONTRACT: cxx14:18 —— 与宿主 <stdint.h> 的双向 include 顺序都不冲突
// （辅助 TU 各自以不同顺序编译；本用例链接后调用其 probe 取证）。
TEST(Cstdint, CoexistsWithHostStdintHeaderInBothOrders)
{
  EXPECT_EQ(1, cxx14_test_cstdint::host_header_first_probe());
  EXPECT_EQ(1, cxx14_test_cstdint::lib_header_first_probe());
}
