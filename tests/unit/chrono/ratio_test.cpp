// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono/ratio 单元测试：契约 docs/test-contract/chrono.md 的 A/B 行 #1–#9。
//
// 只包含公开聚合头 <cxx14/chrono/chrono.hpp> 与 <cxx14/type_traits/type_traits.hpp>；
// 契约 #2 的跨 TU ODR 证据由同目录辅助 TU ratio_test_odr_tu.cpp 提供。
// 大整数边界用常量表达式构造（不写超出 long 的超长字面量，跨数据模型语义一致）。
// 注意：ratio<...>/is_same<...> 实参含逗号，比较一律写成带外层括号的 EXPECT_TRUE，
// 避免宏实参被逗号分割。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/chrono/support_chrono_shared.hpp"

namespace
{

const cxx14::intmax_t intmax_max_value =
  cxx14_test_chrono::intmax_max_value;

const cxx14::intmax_t intmax_half_max_value =
  cxx14_test_chrono::intmax_half_max_value;

// SI 前缀的期望值（10^-18 … 10^18），逐项与标准表一致。
struct si_expectation
{
  const char *name;
  cxx14::intmax_t num;
  cxx14::intmax_t den;
};

const si_expectation si_table[] =
{
  { "atto",  1, cxx14::intmax_t(1000000000) * 1000000000 },
  { "femto", 1, cxx14::intmax_t(1000000) * 1000000000 },
  { "pico",  1, cxx14::intmax_t(1000000) * 1000000 },
  { "nano",  1, cxx14::intmax_t(1000000000) },
  { "micro", 1, cxx14::intmax_t(1000000) },
  { "milli", 1, cxx14::intmax_t(1000) },
  { "centi", 1, cxx14::intmax_t(100) },
  { "deci",  1, cxx14::intmax_t(10) },
  { "deca",  cxx14::intmax_t(10), 1 },
  { "hecto", cxx14::intmax_t(100), 1 },
  { "kilo",  cxx14::intmax_t(1000), 1 },
  { "mega",  cxx14::intmax_t(1000000), 1 },
  { "giga",  cxx14::intmax_t(1000000000), 1 },
  { "tera",  cxx14::intmax_t(1000000) * 1000000, 1 },
  { "peta",  cxx14::intmax_t(1000000) * 1000000000, 1 },
  { "exa",   cxx14::intmax_t(1000000000) * 1000000000, 1 }
};

struct si_actual
{
  cxx14::intmax_t num;
  cxx14::intmax_t den;
};

const si_actual si_actuals[] =
{
  { cxx14::atto::num,  cxx14::atto::den },
  { cxx14::femto::num, cxx14::femto::den },
  { cxx14::pico::num,  cxx14::pico::den },
  { cxx14::nano::num,  cxx14::nano::den },
  { cxx14::micro::num, cxx14::micro::den },
  { cxx14::milli::num, cxx14::milli::den },
  { cxx14::centi::num, cxx14::centi::den },
  { cxx14::deci::num,  cxx14::deci::den },
  { cxx14::deca::num,  cxx14::deca::den },
  { cxx14::hecto::num, cxx14::hecto::den },
  { cxx14::kilo::num,  cxx14::kilo::den },
  { cxx14::mega::num,  cxx14::mega::den },
  { cxx14::giga::num,  cxx14::giga::den },
  { cxx14::tera::num,  cxx14::tera::den },
  { cxx14::peta::num,  cxx14::peta::den },
  { cxx14::exa::num,   cxx14::exa::den }
};

} // namespace

// CONTRACT: chrono:1 —— ratio 归一化：num/den 既约、den>0、符号在 num、type 是归一化自身
TEST(ChronoRatio, NormalizationSignAndType)
{
  EXPECT_TRUE((cxx14::intmax_t(3) == cxx14::ratio<6, 4>::num));
  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio<6, 4>::den));

  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio<7, -21>::num));
  EXPECT_TRUE((cxx14::intmax_t(3) == cxx14::ratio<7, -21>::den));

  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio<-7, 21>::num));
  EXPECT_TRUE((cxx14::intmax_t(3) == cxx14::ratio<-7, 21>::den));

  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<-7, -21>::num));
  EXPECT_TRUE((cxx14::intmax_t(3) == cxx14::ratio<-7, -21>::den));

  // 零分子归一化为 0/1；默认分母为 1。
  EXPECT_TRUE((cxx14::intmax_t(0) == cxx14::ratio<0, 5>::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<0, 5>::den));
  EXPECT_TRUE((cxx14::intmax_t(0) == cxx14::ratio<0, -5>::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<0, -5>::den));
  EXPECT_TRUE((cxx14::intmax_t(5) == cxx14::ratio<5>::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<5>::den));

  // type 成员 = 归一化后的自身。
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<6, 4>::type,
                              cxx14::ratio<3, 2> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<7, -21>::type,
                              cxx14::ratio<-1, 3> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<5>::type,
                              cxx14::ratio<5, 1> >::value));
  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio<7, -21>::type::num));
  EXPECT_TRUE((cxx14::intmax_t(3) == cxx14::ratio<7, -21>::type::den));
}

// CONTRACT: chrono:1 —— intmax_t 边界上的归一化仍精确
TEST(ChronoRatio, NormalizationAtIntmaxBoundary)
{
  EXPECT_TRUE((intmax_max_value == cxx14::ratio<intmax_max_value, 1>::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<intmax_max_value, 1>::den));

  EXPECT_TRUE((intmax_max_value == cxx14::ratio<intmax_max_value, 2>::num));
  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio<intmax_max_value, 2>::den));

  EXPECT_TRUE((-intmax_max_value == cxx14::ratio<-intmax_max_value, 2>::num));
  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio<-intmax_max_value, 2>::den));

  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio<2, intmax_max_value>::num));
  EXPECT_TRUE((intmax_max_value == cxx14::ratio<2, intmax_max_value>::den));
}

// CONTRACT: chrono:2 —— static 成员取地址/绑定引用（ODR-use）在多 TU 下链接到同一实体
TEST(ChronoRatio, StaticMemberDefinitionsAreOdrUsable)
{
  const cxx14::intmax_t *num = &cxx14::ratio<1, 2>::num;
  const cxx14::intmax_t *den = &cxx14::ratio<1, 2>::den;
  EXPECT_EQ(cxx14::intmax_t(1), *num);
  EXPECT_EQ(cxx14::intmax_t(2), *den);

  const cxx14::intmax_t &negative_num = cxx14::ratio<7, -21>::num;
  EXPECT_EQ(cxx14::intmax_t(-1), negative_num);

  const cxx14::intmax_t *nano_den = &cxx14::nano::den;
  EXPECT_EQ(cxx14::intmax_t(1000000000), *nano_den);
  // 与本 TU 的 ratio<1,2>::den 区分：den 指针与辅助 TU 的同一 nano::den 比较见下。

  const cxx14::intmax_t *add_num =
    &cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::num;
  EXPECT_EQ(cxx14::intmax_t(1), *add_num);

  // 跨 TU：辅助 TU 对同一 static 成员取地址/取值，链接后必须是同一实体。
  EXPECT_TRUE((num == cxx14_test_chrono::ratio_num_address()));
  EXPECT_TRUE((nano_den == cxx14_test_chrono::ratio_den_address()));
  EXPECT_EQ(cxx14::intmax_t(1), cxx14_test_chrono::ratio_num_value());
}

// CONTRACT: chrono:3 —— 16 个 SI 前缀别名 num/den 与标准表逐项一致
TEST(ChronoRatio, SiPrefixes)
{
  const unsigned count = static_cast<unsigned>(sizeof(si_table) / sizeof(si_table[0]));
  ASSERT_EQ(16u, count);
  ASSERT_EQ(count, static_cast<unsigned>(sizeof(si_actuals) / sizeof(si_actuals[0])));

  for (unsigned i = 0; i < count; ++i)
    {
      SCOPED_TRACE(si_table[i].name);
      EXPECT_EQ(si_table[i].num, si_actuals[i].num);
      EXPECT_EQ(si_table[i].den, si_actuals[i].den);
    }

  // 前缀类型身份：nano = ratio<1,10^9>，milli = ratio<1,1000>，kilo = ratio<1000,1>。
  EXPECT_TRUE((cxx14::is_same<cxx14::nano,
                              cxx14::ratio<1, 1000000000> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::milli,
                              cxx14::ratio<1, 1000> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::kilo,
                              cxx14::ratio<1000, 1> >::value));
}

// CONTRACT: chrono:4 —— ratio_add 精确求和并约分（含中间量超宽、最终可表示的大整数路径）
TEST(ChronoRatio, Add)
{
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio_add<cxx14::ratio<1, 3>,
                                                      cxx14::ratio<1, 6> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio_add<cxx14::ratio<1, 3>,
                                                      cxx14::ratio<1, 6> >::den));

  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio_add<cxx14::ratio<1, 2>,
                                                      cxx14::ratio<1, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio_add<cxx14::ratio<1, 2>,
                                                      cxx14::ratio<1, 2> >::den));

  // 负结果：1/3 + (-1/2) = -1/6。
  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio_add<cxx14::ratio<1, 3>,
                                                       cxx14::ratio<-1, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(6) == cxx14::ratio_add<cxx14::ratio<1, 3>,
                                                      cxx14::ratio<-1, 2> >::den));

  // 负 + 负：-1/3 + -1/6 = -1/2。
  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio_add<cxx14::ratio<-1, 3>,
                                                       cxx14::ratio<-1, 6> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio_add<cxx14::ratio<-1, 3>,
                                                      cxx14::ratio<-1, 6> >::den));

  // 中间量超出 intmax_t 但最终结果可表示：max/1 + (-max/2) = max/2。
  EXPECT_TRUE((intmax_max_value ==
               cxx14::ratio_add<cxx14::ratio<intmax_max_value, 1>,
                                cxx14::ratio<-intmax_max_value, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) ==
               cxx14::ratio_add<cxx14::ratio<intmax_max_value, 1>,
                                cxx14::ratio<-intmax_max_value, 2> >::den));

  // ratio_add::type 与 num/den 一致性。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::type,
                 cxx14::ratio<1, 2> >::value));
}

// CONTRACT: chrono:5 —— ratio_subtract 精确求差并约分
TEST(ChronoRatio, Subtract)
{
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                     cxx14::ratio<1, 3> >::num));
  EXPECT_TRUE((cxx14::intmax_t(6) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                     cxx14::ratio<1, 3> >::den));

  // 结果为负：1/3 - 1/2 = -1/6。
  EXPECT_TRUE((cxx14::intmax_t(-1) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 3>,
                                     cxx14::ratio<1, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(6) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 3>,
                                     cxx14::ratio<1, 2> >::den));

  // 大整数路径：max/1 - max/2 = max/2（ratio<max,2>，num 仍是 max）。
  EXPECT_TRUE((intmax_max_value ==
               cxx14::ratio_subtract<cxx14::ratio<intmax_max_value, 1>,
                                     cxx14::ratio<intmax_max_value, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) ==
               cxx14::ratio_subtract<cxx14::ratio<intmax_max_value, 1>,
                                     cxx14::ratio<intmax_max_value, 2> >::den));
}

// CONTRACT: chrono:6 —— ratio_multiply 精确求积并约分
TEST(ChronoRatio, Multiply)
{
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                       cxx14::ratio<3, 4> >::type,
                 cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                     cxx14::ratio<3, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                     cxx14::ratio<3, 2> >::den));

  // 符号：2/-3 * 3/4 = -1/2。
  EXPECT_TRUE((cxx14::intmax_t(-1) ==
               cxx14::ratio_multiply<cxx14::ratio<2, -3>,
                                     cxx14::ratio<3, 4> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) ==
               cxx14::ratio_multiply<cxx14::ratio<2, -3>,
                                     cxx14::ratio<3, 4> >::den));

  // 大整数路径：max/2 * 2 = max-1（|num| 仍可表示）。
  EXPECT_TRUE((intmax_max_value - 1 ==
               cxx14::ratio_multiply<cxx14::ratio<intmax_half_max_value, 1>,
                                     cxx14::ratio<2, 1> >::num));
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_multiply<cxx14::ratio<intmax_half_max_value, 1>,
                                     cxx14::ratio<2, 1> >::den));
}

// CONTRACT: chrono:7 —— ratio_divide 精确求商并约分
TEST(ChronoRatio, Divide)
{
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                     cxx14::ratio<1, 4> >::type,
                 cxx14::ratio<2, 1> >::value));
  EXPECT_TRUE((cxx14::intmax_t(3) ==
               cxx14::ratio_divide<cxx14::ratio<2, 3>,
                                   cxx14::ratio<4, 9> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) ==
               cxx14::ratio_divide<cxx14::ratio<2, 3>,
                                   cxx14::ratio<4, 9> >::den));

  // 符号：1/2 ÷ (-3/4) = -2/3。
  EXPECT_TRUE((cxx14::intmax_t(-2) ==
               cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                   cxx14::ratio<-3, 4> >::num));
  EXPECT_TRUE((cxx14::intmax_t(3) ==
               cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                   cxx14::ratio<-3, 4> >::den));

  // 大整数路径：max/2 ÷ 1/2 = max。
  EXPECT_TRUE((intmax_max_value ==
               cxx14::ratio_divide<cxx14::ratio<intmax_max_value, 2>,
                                   cxx14::ratio<1, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_divide<cxx14::ratio<intmax_max_value, 2>,
                                   cxx14::ratio<1, 2> >::den));
}

// CONTRACT: chrono:8 —— 6 个比较 trait：integral_constant<bool,…>，跨符号/大数精确比较
TEST(ChronoRatio, Comparisons)
{
  EXPECT_TRUE((cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                  cxx14::ratio<2, 4> >::value));
  EXPECT_FALSE((cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                   cxx14::ratio<2, 3> >::value));
  EXPECT_FALSE((cxx14::ratio_not_equal<cxx14::ratio<1, 2>,
                                       cxx14::ratio<2, 4> >::value));
  EXPECT_TRUE((cxx14::ratio_not_equal<cxx14::ratio<1, 2>,
                                      cxx14::ratio<2, 3> >::value));

  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<1, 3>,
                                 cxx14::ratio<1, 2> >::value));
  EXPECT_FALSE((cxx14::ratio_less<cxx14::ratio<1, 2>,
                                  cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::ratio_less_equal<cxx14::ratio<1, 2>,
                                       cxx14::ratio<2, 4> >::value));
  EXPECT_TRUE((cxx14::ratio_greater<cxx14::ratio<2, 3>,
                                    cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::ratio_greater_equal<cxx14::ratio<1, 2>,
                                          cxx14::ratio<2, 4> >::value));
  EXPECT_FALSE((cxx14::ratio_greater<cxx14::ratio<1, 2>,
                                     cxx14::ratio<2, 3> >::value));

  // 跨符号与负数比较。
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<-1, 2>,
                                 cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<-1, 2>,
                                 cxx14::ratio<-1, 3> >::value));
  EXPECT_TRUE((cxx14::ratio_greater<cxx14::ratio<0, 1>,
                                    cxx14::ratio<-1, 1000000000> >::value));

  // 大数比较不经 intmax_t 乘法溢出误判。
  EXPECT_FALSE((cxx14::ratio_less<cxx14::ratio<intmax_max_value, 1>,
                                  cxx14::ratio<intmax_max_value - 1, 1> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<1, intmax_max_value>,
                                 cxx14::ratio<1, intmax_max_value - 1> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<intmax_half_max_value, 1>,
                                 cxx14::ratio<intmax_max_value, 1> >::value));

  // 比较 trait 派生自 integral_constant<bool,…>。
  EXPECT_TRUE((cxx14::is_base_of<
                 cxx14::integral_constant<bool, true>,
                 cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                    cxx14::ratio<2, 4> > >::value));
}

// CONTRACT: chrono:9 —— intmax_t/uintmax_t/int64_t/uint64_t 公开别名为 64 位定宽
TEST(ChronoRatio, IntmaxWidths)
{
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(cxx14::intmax_t)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(cxx14::uintmax_t)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(cxx14::int64_t)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(cxx14::uint64_t)));

  EXPECT_TRUE(cxx14::intmax_t(-1) < cxx14::intmax_t(0));
  EXPECT_TRUE(cxx14::uintmax_t(0) < cxx14::uintmax_t(-1));
  EXPECT_TRUE((intmax_max_value == cxx14::intmax_t(cxx14::uintmax_t(-1) >> 1)));
  EXPECT_TRUE((cxx14::uintmax_t(intmax_max_value) ==
               cxx14::uintmax_t(cxx14::uintmax_t(-1) >> 1)));
}

// CONTRACT: chrono:4（runtime.csv `chrono-ratio-alias` 4 行；契约 #4–#7 的 B
// 边界复核）—— C++14 的 `ratio_add/subtract/multiply/divide` 是 **alias
// template**（`ratio_add<A,B>` 的类型身份就是归一化后的 `ratio<...>`）；
// C++98 无 alias template，本库只能是类模板，二者 `::type/num/den` 使用等价，
// 但「直接作类型」的类型身份不可复现：`is_same<ratio_add<...>, ratio<...>>`
// 为 false。该可观察边界在此锁定（值语义由 #4–#7 覆盖）。
TEST(ChronoRatio, AliasTemplateIdentityBoundary)
{
  EXPECT_TRUE((cxx14::is_same<
               cxx14::ratio_add<cxx14::ratio<1, 2>,
                                         cxx14::ratio<1, 2> >::type,
               cxx14::ratio<1, 1> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::ratio_subtract<cxx14::ratio<3, 4>,
                                              cxx14::ratio<1, 4> >::type,
               cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                              cxx14::ratio<3, 2> >::type,
               cxx14::ratio<1, 1> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                            cxx14::ratio<1, 4> >::type,
               cxx14::ratio<2, 1> >::value));

  // 边界：类模板形态不是 alias，类型身份与归一化 ratio 不同。
  EXPECT_FALSE((cxx14::is_same<
                cxx14::ratio_add<cxx14::ratio<1, 2>, cxx14::ratio<1, 2> >,
                cxx14::ratio<1, 1> >::value));
  EXPECT_FALSE((cxx14::is_same<
                cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 2> >,
                cxx14::ratio<1, 1> >::value));
}
