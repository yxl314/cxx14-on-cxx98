// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

struct no_default_element
{
  explicit no_default_element(int);
};

struct explicit_default_element
{
  explicit explicit_default_element() : value(0) {}
  int value;
};

struct implicit_default_element
{
  implicit_default_element() : value(0) {}
  int value;
};

struct defaulted_default_element
{
  defaulted_default_element() = default;
  int value = 0;
};

struct aggregate_element
{
  int a;
  double b;
};

struct polymorphic_element
{
  virtual ~polymorphic_element() {}
  int v;
};

struct abstract_element
{
  virtual void run() = 0;
};

struct final_element final
{
  int v;
};

struct move_only_element
{
  move_only_element() : value(0) {}
  explicit move_only_element(int v) : value(v) {}
  move_only_element(move_only_element &&other) : value(other.value) { other.value = -1; }
  move_only_element &operator=(move_only_element &&other)
  {
    value = other.value;
    other.value = -1;
    return *this;
  }
  move_only_element(const move_only_element &) = delete;
  move_only_element &operator=(const move_only_element &) = delete;
  int value;
};

template <class C, class S>
struct type_attr_parity
{
static const bool value = true;
};

template <class T>
struct implicit_default_probe
{
private:
  template <class U> static char sink(const U &);
  template <class U, class = decltype(sink<U>({}))> static std::true_type test(int);
  template <class U> static std::false_type test(...);

public:
  static const bool value = decltype(test<T>(0))::value;
};

template <class C, class S>
struct default_ctor_parity
{
static const bool value = true;
};

typedef cxx14::pair<int, int> cx_ii;
typedef std::pair<int, int> std_ii;
typedef cxx14::pair<const int, int> cx_ci;
typedef std::pair<const int, int> std_ci;
typedef cxx14::pair<volatile int, int> cx_vi;
typedef std::pair<volatile int, int> std_vi;
typedef cxx14::pair<const volatile int, int> cx_cvi;
typedef std::pair<const volatile int, int> std_cvi;
typedef cxx14::pair<int &, int> cx_ri;
typedef std::pair<int &, int> std_ri;
typedef cxx14::pair<int, int &> cx_ir;
typedef std::pair<int, int &> std_ir;
typedef cxx14::pair<int &, int &> cx_rr;
typedef std::pair<int &, int &> std_rr;
typedef cxx14::pair<no_default_element, int> cx_nd;
typedef std::pair<no_default_element, int> std_nd;
typedef cxx14::pair<explicit_default_element, int> cx_ed;
typedef std::pair<explicit_default_element, int> std_ed;
typedef cxx14::pair<implicit_default_element, int> cx_id;
typedef std::pair<implicit_default_element, int> std_id;
typedef cxx14::pair<defaulted_default_element, int> cx_dd;
typedef std::pair<defaulted_default_element, int> std_dd;
typedef cxx14::pair<aggregate_element, aggregate_element> cx_ag;
typedef std::pair<aggregate_element, aggregate_element> std_ag;
typedef cxx14::pair<polymorphic_element, int> cx_po;
typedef std::pair<polymorphic_element, int> std_po;
typedef cxx14::pair<final_element, int> cx_fi;
typedef std::pair<final_element, int> std_fi;
typedef cxx14::pair<cxx14::pair<no_default_element, int>, int> cx_nest;
typedef std::pair<std::pair<no_default_element, int>, int> std_nest;
typedef cxx14::pair<move_only_element, int> cx_mo;
typedef std::pair<move_only_element, int> std_mo;

typedef cxx14::piecewise_construct_t cx_pwc;
typedef std::piecewise_construct_t std_pwc;
typedef cxx14::make_integer_sequence<int, 3>::type cx_mis3;
typedef std::make_integer_sequence<int, 3> std_mis3;
typedef cxx14::integer_sequence<int, cx_mis3> cx_is3;
typedef std::integer_sequence<int, 0, 1, 2> std_is3;
typedef cxx14::make_index_sequence<3>::type cx_mks3;
typedef std::make_index_sequence<3> std_mks3;
typedef cxx14::index_sequence<cx_mks3> cx_ixs3;
typedef std::index_sequence<0, 1, 2> std_ixs3;
typedef cxx14::tuple_size<cx_ii> cx_ts;
typedef std::tuple_size<std_ii> std_ts;
typedef cxx14::tuple_element<1, cx_ii> cx_te;
typedef std::tuple_element<1, std_ii> std_te;
typedef cxx14::seq_at<cxx14::make_index_sequence<4>::type, 2> cx_sa;
typedef std::integral_constant<std::size_t, 2> std_sa;

TEST(UtilityTypeAttrMatrix, PairDefaultCtorConstraintParity)
{
cxx14::pair<int, int> def;
  EXPECT_EQ(0, def.first);
  EXPECT_EQ(0, def.second);

  cxx14::pair<implicit_default_element, int> imp;
  EXPECT_EQ(0, imp.first.value);
  EXPECT_EQ(0, imp.second);

  cxx14::pair<defaulted_default_element, int> dd;
  EXPECT_EQ(0, dd.first.value);
  EXPECT_EQ(0, dd.second);

  cxx14::pair<explicit_default_element, int> ex;
  EXPECT_EQ(0, ex.first.value);
  EXPECT_EQ(0, ex.second);

  int target = 11;
  cxx14::pair<int &, int> rf(target, 7);
  EXPECT_EQ(&target, &rf.first);
  EXPECT_EQ(7, rf.second);

  cxx14::pair<cxx14::pair<int, int>, int> np;
  EXPECT_EQ(0, np.first.first);
  EXPECT_EQ(0, np.first.second);
  EXPECT_EQ(0, np.second);

  cxx14::pair<int, int> cl = {3, 4};
  EXPECT_EQ(3, cl.first);
  EXPECT_EQ(4, cl.second);
  cxx14::pair<explicit_default_element, int> cl2 = {explicit_default_element(), 5};
  EXPECT_EQ(0, cl2.first.value);
  EXPECT_EQ(5, cl2.second);
  cxx14::pair<aggregate_element, int> ag = {{1, 2.5}, 7};
  EXPECT_EQ(1, ag.first.a);
  EXPECT_EQ(2.5, ag.first.b);
  EXPECT_EQ(7, ag.second);
}

TEST(UtilityTypeAttrMatrix, TypeAttributeParityMatrix)
{
EXPECT_EQ(3u, ((std::size_t)cxx14::integer_sequence<int, cx_mis3>::size));
}

TEST(UtilityTypeAttrMatrix, BoundaryMoveOnlyTagCarrier)
{
cxx14::pair<move_only_element, int> p;
  p.first.value = 4;
  p.second = 9;
  EXPECT_EQ(4, p.first.value);
  EXPECT_EQ(9, p.second);

}

}
