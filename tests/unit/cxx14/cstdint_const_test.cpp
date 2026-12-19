// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstdint 单元测试 · 类型属性 / const 限定 / 定宽整型同一性（1.1.1 属性轮）
//
// 契约行：cxx14:18（`<cxx14/cstdint.hpp>` 定宽整型公开面）。
//
// 覆盖维度（接口属性审查范围 §2.1 / §2.11）：
//   1. 28 个定宽别名与宿主 <stdint.h> typedef **同一**（非平行类型），
//      const/volatile/const volatile 形态同样同一（cv 不引入新类型）；
//   2. 类别/符号/宽度属性：is_integral、is_signed/is_unsigned、精确宽度
//      sizeof、least/fast 最小宽度、intptr_t 指针宽度、intmax_t 最大宽度；
//   3. const / volatile 对象可用性：可定义、可拷贝、可传参、可比较、可取址
//      （地址类型为对应 cv 限定指针），标量类型的 cv 组合不改变量级；
//   4. MIN/MAX 宏与类型宽度一致；常量构造宏展开值宽度与目标类型一致；
//   5. 与 cstddef 模块 size_t/ptrdiff_t 的跨模块同一性（SIZE_MAX/PTRDIFF_MAX）。
//
// 本测试同时包含 <cxx14/cstdint.hpp> 与 <cxx14/type_traits/type_traits.hpp>
// （后者仅供属性断言；cstdint 单头自足性由 unit/cxx14/cstdint_test.cpp 承担）。
// 纯 C++98：无标准版本分支；C++98 无 decltype/static_assert，用 same_type 探针 +
// EXPECT_TRUE 表达编译期结论。

#include <gtest/gtest.h>

#include <cstddef>
#include <stdint.h>

#include <cxx14/cstdint.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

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

cxx14::int64_t int64_echo(cxx14::int64_t __v) { return __v; }

} // namespace

// CONTRACT: cxx14:18
TEST(CstdintConst, AllAliasesAreHostTypesWithCvIdentity)
{
  // 28 个别名与宿主 C99 <stdint.h> typedef 同一：1:1 替换、可与宿主宏混用。
  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, ::int16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, ::int32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int64_t, ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, ::uint8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint16_t, ::uint16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint32_t, ::uint32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint64_t, ::uint64_t>::value));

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

  // cv 限定不引入新类型：const/volatile/const volatile 形态仍与宿主同一。
  EXPECT_TRUE((bool)(same_type<const cxx14::int8_t, const ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::int64_t, volatile ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<const volatile cxx14::uint_fast16_t,
                               const volatile ::uint_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<const cxx14::intmax_t, const ::intmax_t>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::uintmax_t,
                               volatile ::uintmax_t>::value));

  // 别名本身不是 cv 限定类型。
  EXPECT_FALSE((bool)(cxx14::is_const<cxx14::int64_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<cxx14::int64_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_const<cxx14::uint_fast16_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<cxx14::uint_fast16_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_const<cxx14::intptr_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<cxx14::intmax_t>::value));

  // remove_cv 还原到别名本身（同一性在 cv 变换下保持）。
  EXPECT_TRUE((bool)(same_type<cxx14::remove_cv<const volatile cxx14::int64_t>::type,
                               cxx14::int64_t>::value));
}

// CONTRACT: cxx14:18
TEST(CstdintConst, IntegralCategorySignAndWidthAttributes)
{
  // 全部 28 个别名都是整型。
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::int8_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::uint64_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::int_least16_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::uint_fast64_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::intptr_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::uintmax_t>::value));

  // 符号属性：int* 有符号、uint* 无符号。
  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::int8_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::int64_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::intmax_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::intptr_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_signed<cxx14::uint8_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_unsigned<cxx14::int_least32_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_unsigned<cxx14::uint_fast32_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_unsigned<cxx14::uintmax_t>::value));

  // 精确宽度：sizeof 必须精确等于 N/8。
  EXPECT_EQ(static_cast<cxx14::size_t>(1), sizeof(cxx14::int8_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(2), sizeof(cxx14::int16_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(4), sizeof(cxx14::int32_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(8), sizeof(cxx14::int64_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(1), sizeof(cxx14::uint8_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(2), sizeof(cxx14::uint16_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(4), sizeof(cxx14::uint32_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(8), sizeof(cxx14::uint64_t));

  // least/fast：宽度不小于 N 位（实现可更宽）。
  EXPECT_GE(sizeof(cxx14::int_least8_t) * 8, static_cast<cxx14::size_t>(8));
  EXPECT_GE(sizeof(cxx14::int_least16_t) * 8, static_cast<cxx14::size_t>(16));
  EXPECT_GE(sizeof(cxx14::int_least32_t) * 8, static_cast<cxx14::size_t>(32));
  EXPECT_GE(sizeof(cxx14::int_least64_t) * 8, static_cast<cxx14::size_t>(64));
  EXPECT_GE(sizeof(cxx14::uint_fast8_t) * 8, static_cast<cxx14::size_t>(8));
  EXPECT_GE(sizeof(cxx14::uint_fast16_t) * 8, static_cast<cxx14::size_t>(16));
  EXPECT_GE(sizeof(cxx14::uint_fast32_t) * 8, static_cast<cxx14::size_t>(32));
  EXPECT_GE(sizeof(cxx14::uint_fast64_t) * 8, static_cast<cxx14::size_t>(64));

  // 指针宽度：intptr_t/uintptr_t 与 void* 同宽；
  // 最大宽度：intmax_t 不小于任何整型别名的宽度。
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::uintptr_t));
  EXPECT_GE(sizeof(cxx14::intmax_t), sizeof(cxx14::int64_t));
  EXPECT_GE(sizeof(cxx14::intmax_t), sizeof(cxx14::int_fast64_t));
  EXPECT_GE(sizeof(cxx14::uintmax_t), sizeof(cxx14::uint_least64_t));

  // 与宿主类型同一 ⇒ 类型变换结果也与宿主一致（make_unsigned/make_signed）。
  EXPECT_TRUE((bool)(same_type<cxx14::make_unsigned<cxx14::int64_t>::type,
                               ::uint64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::make_signed<cxx14::uint32_t>::type,
                               ::int32_t>::value));
}

// CONTRACT: cxx14:18
TEST(CstdintConst, ConstAndVolatileObjectsAreUsable)
{
  // const / volatile / const volatile 标量对象：可定义、可拷贝、可比较、可传参。
  const cxx14::int64_t ci = INT64_MAX;
  cxx14::int64_t copy_of_ci = ci;
  EXPECT_TRUE(copy_of_ci == ci);
  EXPECT_EQ(INT64_MAX, int64_echo(ci));
  EXPECT_TRUE(ci > 0);

  volatile cxx14::uint32_t vu = UINT32_MAX;
  cxx14::uint32_t copy_of_vu = vu;
  EXPECT_EQ(UINT32_MAX, copy_of_vu);
  vu = static_cast<cxx14::uint32_t>(0);
  EXPECT_EQ(static_cast<cxx14::uint32_t>(0), vu);

  const volatile cxx14::intptr_t cvi = INTPTR_MIN;
  EXPECT_EQ(INTPTR_MIN, static_cast<cxx14::intptr_t>(cvi));

  // 取址：地址类型携带对象的 cv 限定（编译期即验证）。
  const cxx14::int64_t *pci = &ci;
  volatile cxx14::uint32_t *pvu = &vu;
  const volatile cxx14::intptr_t *pcvi = &cvi;
  EXPECT_TRUE(pci == &ci);
  EXPECT_TRUE(pvu == &vu);
  EXPECT_TRUE(pcvi == &cvi);

  // 指针目标类型同一性：去掉 cv 后仍指向宿主同型对象。
  EXPECT_TRUE((bool)(same_type<const cxx14::int64_t *, const ::int64_t *>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::uint32_t *,
                               volatile ::uint32_t *>::value));
}

// CONTRACT: cxx14:18
TEST(CstdintConst, LimitsMacrosMatchWidthsAndConstantTypes)
{
  // 边界值关系（与宽度一致，不依赖具体实现宽度）。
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
  EXPECT_TRUE(SIZE_MAX == (cxx14::size_t)-1);
  EXPECT_TRUE(PTRDIFF_MIN == -PTRDIFF_MAX - 1);

  // least/fast 宏至少覆盖 N 位范围。
  EXPECT_GE(INT_LEAST8_MAX, 127);
  EXPECT_GE(INT_LEAST16_MAX, 32767);
  EXPECT_GE(INT_LEAST32_MAX, 2147483647L);
  EXPECT_GE(UINT_LEAST16_MAX, 65535UL);
  EXPECT_GE(UINT_LEAST32_MAX, 4294967295UL);
  EXPECT_GE(INT_FAST8_MAX, 127);
  EXPECT_GE(INT_FAST16_MAX, 32767);
  EXPECT_GE(INT_FAST32_MAX, 2147483647L);
  EXPECT_GE(UINT_FAST8_MAX, 255U);
  EXPECT_GE(UINT_FAST16_MAX, 65535UL);
  EXPECT_GE(UINT_FAST32_MAX, 4294967295UL);

  // 常量构造宏展开出的整型常量宽度与目标类型一致（LP64/ILP32/LLP64 均成立）。
  EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(INT64_C(0)));
  EXPECT_EQ(sizeof(cxx14::uint64_t), sizeof(UINT64_C(0)));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(INTMAX_C(0)));
  EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(UINTMAX_C(0)));
}

// CONTRACT: cxx14:18
TEST(CstdintConst, CrossModuleSizeTypesMatchCstddef)
{
  // cxx14::size_t / ptrdiff_t（cstddef 模块）与宿主类型同一；
  // cstdint 的 SIZE_MAX / PTRDIFF_* 与之数值一致。
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(same_type<const cxx14::size_t, const ::size_t>::value));
  EXPECT_TRUE(SIZE_MAX == (cxx14::size_t)-1);
  EXPECT_TRUE((cxx14::size_t)PTRDIFF_MAX == (((cxx14::size_t)-1) >> 1));
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(SIZE_MAX));
  EXPECT_EQ(sizeof(cxx14::ptrdiff_t), sizeof(PTRDIFF_MAX));
}
