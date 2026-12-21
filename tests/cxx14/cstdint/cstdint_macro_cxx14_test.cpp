// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [1.1.5 构建参数公平迁移] 自 tests/unit/cxx14/cstdint_{const,conv,ref,test}.cpp
// 迁出的 64 位/最大宽度常量构造宏与极限宏 C++14 语义测试：LLP64（Windows）下
// INT64_C/UINT64_C/INTMAX_C/UINTMAX_C 等展开为 long long 字面量，C++98 严格档
// -Wlong-long 不可消除；本文件在 C++14 标准模式下验证这些宏的标准语义。
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include <cxx14/cstdint.hpp>
#include <cxx14/cstddef.hpp>

// 左值性探针：左值可绑定 T& -> 1 字节；右值落到省略号 -> 2 字节。
// 声明在全局命名空间，避免 Clang 将仅用于 sizeof 的探针判为未用内部声明。
template <typename T>
char probe_lvalue(T &);

char (&probe_lvalue(...))[2];

// 非 const 左值引用可绑定性探针：右值不可绑定 T&。
template <typename T>
char probe_lref(T &);

char (&probe_lref(...))[2];

namespace
{

template <typename T>
bool type_is_signed(T)
{
  return ::std::is_signed<T>::value;
}

} // namespace

#define CSTDINT_IS_LVALUE(expr) (sizeof(probe_lvalue(expr)) == 1)
#define CSTDINT_BINDS_LREF(expr) (sizeof(probe_lref(expr)) == 1)

TEST(CstdintMacroCxx14, ConstantMacroTypesAndValues)
{
  EXPECT_EQ(1, static_cast<int>(INT8_C(1)));
  EXPECT_EQ(1, static_cast<int>(INT16_C(1)));
  EXPECT_EQ(1, static_cast<int>(INT32_C(1)));
  EXPECT_EQ(1, static_cast<cxx14::int64_t>(INT64_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT8_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT16_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT32_C(1)));
  EXPECT_EQ(cxx14::uint64_t(1), static_cast<cxx14::uint64_t>(UINT64_C(1)));
  EXPECT_EQ(1, static_cast<cxx14::int64_t>(INTMAX_C(1)));
  EXPECT_EQ(cxx14::uint64_t(1), static_cast<cxx14::uint64_t>(UINTMAX_C(1)));

  EXPECT_TRUE(sizeof(INT8_C(1)) >= sizeof(cxx14::int_least8_t));
  EXPECT_TRUE(sizeof(INT16_C(1)) >= sizeof(cxx14::int_least16_t));
  EXPECT_TRUE(sizeof(UINT8_C(1)) >= sizeof(cxx14::uint_least8_t));
  EXPECT_TRUE(sizeof(UINT16_C(1)) >= sizeof(cxx14::uint_least16_t));
  EXPECT_EQ(sizeof(cxx14::int_least32_t), sizeof(INT32_C(1)));
  EXPECT_EQ(sizeof(cxx14::uint_least32_t), sizeof(UINT32_C(1)));
  EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(INT64_C(0)));
  EXPECT_EQ(sizeof(cxx14::uint64_t), sizeof(UINT64_C(0)));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(INTMAX_C(0)));
  EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(UINTMAX_C(0)));
  EXPECT_EQ(sizeof(cxx14::int_least64_t), sizeof(INT64_C(1)));
  EXPECT_EQ(sizeof(cxx14::uint_least64_t), sizeof(UINT64_C(1)));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(INTMAX_C(1)));
  EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(UINTMAX_C(1)));

  EXPECT_TRUE(type_is_signed(INT32_C(1)));
  EXPECT_FALSE(type_is_signed(UINT32_C(1)));
  EXPECT_TRUE(type_is_signed(INT64_C(1)));
  EXPECT_FALSE(type_is_signed(UINT64_C(1)));
  EXPECT_TRUE(type_is_signed(INTMAX_C(1)));
  EXPECT_FALSE(type_is_signed(UINTMAX_C(1)));
  EXPECT_TRUE(type_is_signed(INTMAX_MAX));
  EXPECT_FALSE(type_is_signed(UINTMAX_MAX));
  EXPECT_TRUE(type_is_signed(INTPTR_MAX));
  EXPECT_FALSE(type_is_signed(UINTPTR_MAX));
  EXPECT_TRUE(type_is_signed(PTRDIFF_MAX));
  EXPECT_FALSE(type_is_signed(SIZE_MAX));
}

TEST(CstdintMacroCxx14, LimitsAndPointerSizeMacros)
{
  EXPECT_EQ(-INT8_MAX - 1, INT8_MIN);
  EXPECT_EQ(-INT64_MAX - 1, INT64_MIN);
  EXPECT_EQ(127, INT8_MAX);
  EXPECT_EQ(255, UINT8_MAX);
  EXPECT_TRUE(UINT64_MAX == (cxx14::uint64_t)-1);
  EXPECT_TRUE(INT64_MAX == (cxx14::int64_t)(((cxx14::uint64_t)-1) >> 1));
  EXPECT_TRUE(UINTMAX_MAX == (cxx14::uintmax_t)-1);
  EXPECT_TRUE(INTMAX_MAX == (cxx14::intmax_t)(((cxx14::uintmax_t)-1) >> 1));
  EXPECT_TRUE(UINTPTR_MAX == (cxx14::uintptr_t)-1);
  EXPECT_TRUE(INTPTR_MAX == (cxx14::intptr_t)(((cxx14::uintptr_t)-1) >> 1));
  EXPECT_TRUE(INTPTR_MIN ==
              (cxx14::intptr_t)(((cxx14::uintptr_t)-1) / 2 + 1));
  EXPECT_TRUE(SIZE_MAX == (cxx14::size_t)-1);
  EXPECT_TRUE(PTRDIFF_MAX > 0);
  EXPECT_TRUE((cxx14::size_t)PTRDIFF_MAX == (((cxx14::size_t)-1) >> 1));
  EXPECT_TRUE(PTRDIFF_MIN == -PTRDIFF_MAX - 1);
  EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(INT64_C(0)));
  EXPECT_EQ(sizeof(cxx14::uint64_t), sizeof(UINT64_C(0)));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(INTMAX_C(0)));
  EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(UINTMAX_C(0)));
  EXPECT_EQ(sizeof(cxx14::intptr_t), sizeof(INT64_MAX) > 0
                                        ? sizeof(cxx14::intptr_t)
                                        : sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(cxx14::intptr_t), sizeof(INTPTR_MAX));
  EXPECT_EQ(sizeof(cxx14::uintptr_t), sizeof(UINTPTR_MAX));
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(SIZE_MAX));
  EXPECT_EQ(sizeof(cxx14::ptrdiff_t), sizeof(PTRDIFF_MAX));
}

TEST(CstdintMacroCxx14, MacroExpansionsArePrvalues)
{
  cxx14::int64_t lvalue_variable = 1;
  const cxx14::int64_t const_lvalue_variable = 2;
  EXPECT_TRUE(CSTDINT_IS_LVALUE(lvalue_variable));
  EXPECT_TRUE(CSTDINT_IS_LVALUE(const_lvalue_variable));
  EXPECT_TRUE(CSTDINT_BINDS_LREF(lvalue_variable));

  EXPECT_FALSE(CSTDINT_IS_LVALUE(INT8_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(INT16_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(INT32_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(INT64_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT8_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT16_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT32_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT64_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(INTMAX_C(1)));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(UINTMAX_C(1)));

  EXPECT_FALSE(CSTDINT_IS_LVALUE(INT64_MAX));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT64_MAX));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(INTMAX_MAX));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(UINTMAX_MAX));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(PTRDIFF_MAX));
  EXPECT_FALSE(CSTDINT_IS_LVALUE(SIZE_MAX));

  EXPECT_FALSE(CSTDINT_BINDS_LREF(INT64_C(1)));
  EXPECT_FALSE(CSTDINT_BINDS_LREF(INTMAX_MAX));
  EXPECT_FALSE(CSTDINT_BINDS_LREF(SIZE_MAX));

  const cxx14::int64_t &r1 = INT64_C(1);
  const cxx14::intmax_t &r2 = INTMAX_MAX;
  const cxx14::uintmax_t &r3 = UINTMAX_MAX;
  const cxx14::size_t &r4 = SIZE_MAX;
  EXPECT_EQ(1, r1);
  EXPECT_TRUE(r2 == INTMAX_MAX);
  EXPECT_TRUE(r3 == UINTMAX_MAX);
  EXPECT_TRUE(r4 == SIZE_MAX);

  EXPECT_TRUE((cxx14::int64_t)INT64_C(1) == 1);
  EXPECT_TRUE((cxx14::uint64_t)UINT64_C(1) == 1u);
  EXPECT_TRUE((cxx14::intmax_t)INTMAX_C(1) == 1);
  EXPECT_TRUE((cxx14::uintmax_t)UINTMAX_C(1) == 1u);
  const cxx14::uint64_t u = UINT64_C(18446744073709551615);
  EXPECT_TRUE(u == (cxx14::uint64_t)-1);
  const cxx14::intmax_t m = INTMAX_C(42);
  EXPECT_TRUE(m == 42);
}

#undef CSTDINT_IS_LVALUE
#undef CSTDINT_BINDS_LREF
