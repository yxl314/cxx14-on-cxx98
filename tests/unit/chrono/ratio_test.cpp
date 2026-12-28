// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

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

  EXPECT_TRUE((cxx14::intmax_t(0) == cxx14::ratio<0, 5>::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<0, 5>::den));
  EXPECT_TRUE((cxx14::intmax_t(0) == cxx14::ratio<0, -5>::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<0, -5>::den));
  EXPECT_TRUE((cxx14::intmax_t(5) == cxx14::ratio<5>::num));
  EXPECT_TRUE((cxx14::intmax_t(1) == cxx14::ratio<5>::den));

  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<6, 4>::type,
                              cxx14::ratio<3, 2> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<7, -21>::type,
                              cxx14::ratio<-1, 3> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<5>::type,
                              cxx14::ratio<5, 1> >::value));
  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio<7, -21>::type::num));
  EXPECT_TRUE((cxx14::intmax_t(3) == cxx14::ratio<7, -21>::type::den));
}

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

  const cxx14::intmax_t *add_num =
    &cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::num;
  EXPECT_EQ(cxx14::intmax_t(1), *add_num);

  EXPECT_TRUE((num == cxx14_test_chrono::ratio_num_address()));
  EXPECT_TRUE((nano_den == cxx14_test_chrono::ratio_den_address()));
  EXPECT_EQ(cxx14::intmax_t(1), cxx14_test_chrono::ratio_num_value());
}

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

  EXPECT_TRUE((cxx14::is_same<cxx14::nano,
                              cxx14::ratio<1, 1000000000> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::milli,
                              cxx14::ratio<1, 1000> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::kilo,
                              cxx14::ratio<1000, 1> >::value));
}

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

  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio_add<cxx14::ratio<1, 3>,
                                                       cxx14::ratio<-1, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(6) == cxx14::ratio_add<cxx14::ratio<1, 3>,
                                                      cxx14::ratio<-1, 2> >::den));

  EXPECT_TRUE((cxx14::intmax_t(-1) == cxx14::ratio_add<cxx14::ratio<-1, 3>,
                                                       cxx14::ratio<-1, 6> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio_add<cxx14::ratio<-1, 3>,
                                                      cxx14::ratio<-1, 6> >::den));

  EXPECT_TRUE((intmax_max_value ==
               cxx14::ratio_add<cxx14::ratio<intmax_max_value, 1>,
                                cxx14::ratio<-intmax_max_value, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) ==
               cxx14::ratio_add<cxx14::ratio<intmax_max_value, 1>,
                                cxx14::ratio<-intmax_max_value, 2> >::den));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::type,
                 cxx14::ratio<1, 2> >::value));
}

TEST(ChronoRatio, Subtract)
{
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                     cxx14::ratio<1, 3> >::num));
  EXPECT_TRUE((cxx14::intmax_t(6) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                     cxx14::ratio<1, 3> >::den));

  EXPECT_TRUE((cxx14::intmax_t(-1) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 3>,
                                     cxx14::ratio<1, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(6) ==
               cxx14::ratio_subtract<cxx14::ratio<1, 3>,
                                     cxx14::ratio<1, 2> >::den));

  EXPECT_TRUE((intmax_max_value ==
               cxx14::ratio_subtract<cxx14::ratio<intmax_max_value, 1>,
                                     cxx14::ratio<intmax_max_value, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) ==
               cxx14::ratio_subtract<cxx14::ratio<intmax_max_value, 1>,
                                     cxx14::ratio<intmax_max_value, 2> >::den));
}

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

  EXPECT_TRUE((cxx14::intmax_t(-1) ==
               cxx14::ratio_multiply<cxx14::ratio<2, -3>,
                                     cxx14::ratio<3, 4> >::num));
  EXPECT_TRUE((cxx14::intmax_t(2) ==
               cxx14::ratio_multiply<cxx14::ratio<2, -3>,
                                     cxx14::ratio<3, 4> >::den));

  EXPECT_TRUE((intmax_max_value - 1 ==
               cxx14::ratio_multiply<cxx14::ratio<intmax_half_max_value, 1>,
                                     cxx14::ratio<2, 1> >::num));
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_multiply<cxx14::ratio<intmax_half_max_value, 1>,
                                     cxx14::ratio<2, 1> >::den));
}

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

  EXPECT_TRUE((cxx14::intmax_t(-2) ==
               cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                   cxx14::ratio<-3, 4> >::num));
  EXPECT_TRUE((cxx14::intmax_t(3) ==
               cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                   cxx14::ratio<-3, 4> >::den));

  EXPECT_TRUE((intmax_max_value ==
               cxx14::ratio_divide<cxx14::ratio<intmax_max_value, 2>,
                                   cxx14::ratio<1, 2> >::num));
  EXPECT_TRUE((cxx14::intmax_t(1) ==
               cxx14::ratio_divide<cxx14::ratio<intmax_max_value, 2>,
                                   cxx14::ratio<1, 2> >::den));
}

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

  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<-1, 2>,
                                 cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<-1, 2>,
                                 cxx14::ratio<-1, 3> >::value));
  EXPECT_TRUE((cxx14::ratio_greater<cxx14::ratio<0, 1>,
                                    cxx14::ratio<-1, 1000000000> >::value));

  EXPECT_FALSE((cxx14::ratio_less<cxx14::ratio<intmax_max_value, 1>,
                                  cxx14::ratio<intmax_max_value - 1, 1> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<1, intmax_max_value>,
                                 cxx14::ratio<1, intmax_max_value - 1> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<intmax_half_max_value, 1>,
                                 cxx14::ratio<intmax_max_value, 1> >::value));

  EXPECT_TRUE((cxx14::is_base_of<
                 cxx14::integral_constant<bool, true>,
                 cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                    cxx14::ratio<2, 4> > >::value));
}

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

  EXPECT_FALSE((cxx14::is_same<
                cxx14::ratio_add<cxx14::ratio<1, 2>, cxx14::ratio<1, 2> >,
                cxx14::ratio<1, 1> >::value));
  EXPECT_FALSE((cxx14::is_same<
                cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 2> >,
                cxx14::ratio<1, 1> >::value));
}
