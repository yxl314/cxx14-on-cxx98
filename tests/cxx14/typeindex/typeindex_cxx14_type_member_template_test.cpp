// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
}

typedef ::cxx14::type_index cxx14_ti;
typedef ::cxx14::hash<cxx14_ti> cxx14_ti_hash;
typedef ::std::type_index std_ti;
typedef ::std::hash<std_ti> std_ti_hash;

struct ti_plain {
  int value;
};
struct ti_final final {
  int value;
};
struct ti_poly {
  virtual ~ti_poly() { }
};
template <int N>
struct ti_template {
  int value;
};

template <typename...>
struct ti_void {
  typedef void type;
};
template <typename... Ts>
using ti_void_t = typename ti_void<Ts...>::type;

template <typename T, typename = void>
struct ti_has_two_arg_ctor_expr : std::false_type { };
template <typename T>
struct ti_has_two_arg_ctor_expr<
    T, ti_void_t<decltype(T(std::declval<const ::std::type_info&>(),
                            std::declval<int>()))>> : std::true_type { };

template <typename L, typename R, typename = void>
struct ti_eq_expr : std::false_type { };
template <typename L, typename R>
struct ti_eq_expr<L, R,
                  ti_void_t<decltype(std::declval<L>() == std::declval<R>())>>
    : std::true_type { };

template <typename L, typename R, typename = void>
struct ti_lt_expr : std::false_type { };
template <typename L, typename R>
struct ti_lt_expr<L, R,
                  ti_void_t<decltype(std::declval<L>() < std::declval<R>())>>
    : std::true_type { };

template <typename L, typename R, typename = void>
struct ti_assign_expr : std::false_type { };
template <typename L, typename R>
struct ti_assign_expr<L, R,
                      ti_void_t<decltype(std::declval<L>() =
                                         std::declval<R>())>> : std::true_type { };

template <typename H, typename Arg, typename = void>
struct ti_hash_callable : std::false_type { };
template <typename H, typename Arg>
struct ti_hash_callable<H, Arg,
                        ti_void_t<decltype(std::declval<const H&>()(
                            std::declval<Arg>()))>> : std::true_type { };

typedef const char* (cxx14_ti::*cxx14_name_pmf)() const;
typedef std::size_t (cxx14_ti::*cxx14_hashcode_pmf)() const;
typedef bool (cxx14_ti::*cxx14_eq_pmf)(const cxx14_ti&) const;
typedef const char* (std_ti::*std_name_pmf)() const;
typedef std::size_t (std_ti::*std_hashcode_pmf)() const;
typedef std::size_t (cxx14_ti_hash::*cxx14_call_pmf)(const cxx14_ti&) const;

struct rtti_case {
  const ::std::type_info* info;
  cxx14_ti ours;
  std_ti host;
};

rtti_case make_case(const ::std::type_info& info) {
  return rtti_case{&info, cxx14_ti(info), std_ti(info)};
}

TEST(TypeIndexCxx14TypeMemberTemplate, TypeIndexTraitsAndLayoutMatchGcc64Baseline) {
const cxx14_ti value(typeid(int));
  EXPECT_STREQ(value.name(), typeid(int).name());
  EXPECT_EQ(value, cxx14_ti(typeid(int)));
  EXPECT_EQ(value.hash_code(), cxx14_ti(typeid(int)).hash_code());
}

TEST(TypeIndexCxx14TypeMemberTemplate, HashFunctorTraitsAndLayoutMatchGcc64Baseline) {
cxx14_ti_hash hasher;
  const cxx14_ti index(typeid(long));
  EXPECT_EQ(hasher(index), index.hash_code());
  EXPECT_EQ(hasher(index), cxx14_ti_hash()(index));
  EXPECT_EQ(cxx14_ti_hash(hasher)(index), hasher(index));
}

TEST(TypeIndexCxx14TypeMemberTemplate, MemberAccessLayoutAndCvBinding) {
  const cxx14_ti cvalue(typeid(int));
  cxx14_ti mvalue(typeid(long));

  EXPECT_STREQ(cvalue.name(), typeid(int).name());
  EXPECT_STREQ(mvalue.name(), typeid(long).name());
  EXPECT_STREQ(cxx14_ti(typeid(int)).name(), typeid(int).name());
  EXPECT_EQ(cvalue.hash_code(), cxx14_ti(typeid(int)).hash_code());
  EXPECT_EQ(mvalue.hash_code(), cxx14_ti(typeid(long)).hash_code());
  EXPECT_NE(cvalue.hash_code(), mvalue.hash_code());

  EXPECT_FALSE(cvalue == mvalue);
  EXPECT_TRUE(cvalue != mvalue);
  EXPECT_EQ(cvalue < mvalue, cxx14_ti(typeid(int)) < cxx14_ti(typeid(long)));
  EXPECT_EQ(cvalue <= mvalue, !(mvalue < cvalue));
  EXPECT_EQ(cvalue > mvalue, mvalue < cvalue);
  EXPECT_EQ(cvalue >= mvalue, !(cvalue < mvalue));

  cxx14_name_pmf pm_name = &cxx14_ti::name;
  cxx14_hashcode_pmf pm_hash = &cxx14_ti::hash_code;
  cxx14_eq_pmf pm_eq = &cxx14_ti::operator==;
  cxx14_call_pmf pm_call = &cxx14_ti_hash::operator();

  EXPECT_STREQ((cvalue.*pm_name)(), cvalue.name());
  EXPECT_STREQ((cxx14_ti(typeid(int)).*pm_name)(), typeid(int).name());
  EXPECT_EQ((cvalue.*pm_hash)(), cvalue.hash_code());
  EXPECT_EQ((cxx14_ti(typeid(long)).*pm_hash)(), mvalue.hash_code());
  EXPECT_TRUE((cvalue.*pm_eq)(cxx14_ti(typeid(int))));
  EXPECT_FALSE((cvalue.*pm_eq)(mvalue));

  // 2.0.0 v30（u16 clang 3.8 一手，v22 typeindex ×4 的 typedef 别名漏网——
  // 当年只扫 cxx14::hash 直书形态；`= {}` 全标准合法零语义漂移）
  const cxx14_ti_hash hasher = {};
  EXPECT_EQ((hasher.*pm_call)(cvalue), cvalue.hash_code());
  EXPECT_EQ((cxx14_ti_hash().*pm_call)(cxx14_ti(typeid(int))), cvalue.hash_code());

  EXPECT_EQ(pm_name, &cxx14_ti::name);
  EXPECT_EQ(pm_hash, &cxx14_ti::hash_code);
  EXPECT_EQ(pm_eq, &cxx14_ti::operator==);
  EXPECT_EQ(pm_call, &cxx14_ti_hash::operator());
}

TEST(TypeIndexCxx14TypeMemberTemplate, TemplateSpecializationAndSfinaeBoundaries) {
  cxx14_ti implicit = typeid(int);
  cxx14_ti direct(typeid(int));
  std_ti host(typeid(int));
  EXPECT_EQ(implicit, direct);
  EXPECT_STREQ(implicit.name(), host.name());

  const cxx14_ti int_ti(typeid(int));
  const cxx14_ti long_ti(typeid(long));
  EXPECT_TRUE(int_ti == typeid(int));
  EXPECT_FALSE(int_ti != typeid(int));
  EXPECT_FALSE(int_ti < typeid(int));
  EXPECT_EQ(int_ti < typeid(long), std_ti(typeid(int)) < typeid(long));
  EXPECT_EQ(int_ti <= typeid(long), std_ti(typeid(int)) <= typeid(long));
  EXPECT_EQ(int_ti > typeid(long), std_ti(typeid(int)) > typeid(long));
  EXPECT_EQ(int_ti >= typeid(long), std_ti(typeid(int)) >= typeid(long));

  cxx14_ti assigned(typeid(int));
  assigned = typeid(long);
  EXPECT_EQ(assigned, long_ti);

  cxx14_ti_hash hasher;
  EXPECT_EQ(hasher(typeid(int)), int_ti.hash_code());
  EXPECT_EQ(hasher(typeid(int)), hasher(int_ti));
  EXPECT_EQ(hasher(typeid(int)), cxx14_ti_hash()(typeid(int)));

  cxx14_ti copied(assigned);
  cxx14_ti moved(std::move(copied));
  EXPECT_EQ(copied, long_ti);
  EXPECT_EQ(moved, long_ti);
  EXPECT_STREQ(moved.name(), long_ti.name());
  EXPECT_EQ(moved.hash_code(), long_ti.hash_code());

  const cxx14_ti from_brace = {typeid(int)};
  EXPECT_EQ(from_brace, int_ti);
  (void)sizeof(cxx14_ti);
}

TEST(TypeIndexCxx14TypeMemberTemplate, RuntimeComparisonAndHashParity) {
  const rtti_case cases[] = {
      make_case(typeid(int)),
      make_case(typeid(long)),
      make_case(typeid(double)),
      make_case(typeid(const char*)),
      make_case(typeid(void*)),
      make_case(typeid(ti_plain)),
      make_case(typeid(ti_final)),
      make_case(typeid(ti_poly)),
      make_case(typeid(ti_template<1>)),
      make_case(typeid(ti_template<2>)),
  };
  const std::size_t count = sizeof(cases) / sizeof(cases[0]);
  ASSERT_GE(count, 8u);

  cxx14_ti_hash hasher;
  for (std::size_t i = 0; i < count; ++i) {
    EXPECT_STREQ(cases[i].ours.name(), cases[i].info->name()) << "i=" << i;
    EXPECT_STREQ(cases[i].ours.name(), cases[i].host.name()) << "i=" << i;
    EXPECT_EQ(cases[i].ours.hash_code(), cxx14_ti(*cases[i].info).hash_code())
        << "i=" << i;
    EXPECT_EQ(cases[i].ours.hash_code(), hasher(cases[i].ours)) << "i=" << i;
    EXPECT_EQ(cases[i].ours.hash_code(), hasher(*cases[i].info)) << "i=" << i;
    EXPECT_EQ(hasher(cases[i].ours), hasher(cxx14_ti(*cases[i].info)))
        << "i=" << i;
  }

  for (std::size_t i = 0; i < count; ++i) {
    for (std::size_t j = 0; j < count; ++j) {
      const cxx14_ti& a = cases[i].ours;
      const cxx14_ti& b = cases[j].ours;
      const std_ti& ha = cases[i].host;
      const std_ti& hb = cases[j].host;

      EXPECT_EQ(a == b, ha == hb) << i << "," << j;
      EXPECT_EQ(a != b, ha != hb) << i << "," << j;
      EXPECT_EQ(a < b, ha < hb) << i << "," << j;
      EXPECT_EQ(a <= b, ha <= hb) << i << "," << j;
      EXPECT_EQ(a > b, ha > hb) << i << "," << j;
      EXPECT_EQ(a >= b, ha >= hb) << i << "," << j;

      if (ha == hb) {
        EXPECT_EQ(a.hash_code(), b.hash_code()) << i << "," << j;
        EXPECT_EQ(hasher(a), hasher(b)) << i << "," << j;
      }
      EXPECT_EQ(hasher(a), hasher(*cases[i].info)) << i;
    }
  }

  EXPECT_FALSE(cases[0].ours < cases[0].ours);
  EXPECT_NE(cases[0].ours < cases[1].ours, cases[1].ours < cases[0].ours);
  EXPECT_EQ(cases[0].ours < cases[1].ours, cases[0].host < cases[1].host);
  EXPECT_EQ(cases[1].ours < cases[0].ours, cases[1].host < cases[0].host);

  const cxx14_ti key(typeid(ti_plain));
  const cxx14_ti same_key(typeid(ti_plain));
  EXPECT_EQ(key, same_key);
  EXPECT_EQ(hasher(key), hasher(same_key));
  EXPECT_FALSE(key < same_key);
  EXPECT_FALSE(same_key < key);
}

}
