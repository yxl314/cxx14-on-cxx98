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
  static_assert(cxx14::is_empty<C>::value == std::is_empty<S>::value, "is_empty 与 std 对拍失败");
  static_assert(cxx14::is_polymorphic<C>::value == std::is_polymorphic<S>::value,
                "is_polymorphic 与 std 对拍失败");
  static_assert(cxx14::is_abstract<C>::value == std::is_abstract<S>::value,
                "is_abstract 与 std 对拍失败");
  static_assert(cxx14::has_virtual_destructor<C>::value == std::has_virtual_destructor<S>::value,
                "has_virtual_destructor 与 std 对拍失败");
  static_assert(cxx14::is_standard_layout<C>::value == std::is_standard_layout<S>::value,
                "is_standard_layout 与 std 对拍失败");
  static_assert(cxx14::is_trivial<C>::value == std::is_trivial<S>::value, "is_trivial 与 std 对拍失败");
  static_assert(!cxx14::is_trivially_copyable<C>::value
                    || std::is_trivially_copyable<S>::value,
                "is_trivially_copyable: cxx14 true implies std true (MSVC std::pair quirk)");
  static_assert(cxx14::is_destructible<C>::value == std::is_destructible<S>::value,
                "is_destructible 与 std 对拍失败");
  static_assert(cxx14::is_trivially_destructible<C>::value
                    == std::is_trivially_destructible<S>::value,
                "is_trivially_destructible 与 std 对拍失败");
  static_assert(cxx14::is_nothrow_destructible<C>::value == std::is_nothrow_destructible<S>::value,
                "is_nothrow_destructible 与 std 对拍失败");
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
  static_assert(cxx14::is_default_constructible<C>::value
                    == std::is_default_constructible<S>::value,
                "is_default_constructible 与 std 对拍失败");
  static_assert(!cxx14::is_nothrow_default_constructible<C>::value,
                "GCC 6.4 pair() 无 noexcept：is_nothrow_default_constructible 须为 false");
  static_assert(cxx14::is_trivially_default_constructible<C>::value
                    == std::is_trivially_default_constructible<S>::value,
                "is_trivially_default_constructible 与 std 对拍失败");
  static_assert(cxx14::is_constructible<C>::value == std::is_constructible<S>::value,
                "0 参 is_constructible 与 std 对拍失败");
  static_assert(cxx14::is_copy_constructible<C>::value == std::is_copy_constructible<S>::value,
                "is_copy_constructible 与 std 对拍失败");
  static_assert(cxx14::is_copy_assignable<C>::value == std::is_copy_assignable<S>::value,
                "is_copy_assignable 与 std 对拍失败");
  static_assert(implicit_default_probe<C>::value == implicit_default_probe<S>::value,
                "隐式默认可构造 与 std 对拍失败");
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

static_assert(type_attr_parity<cx_ii, std_ii>::value, "pair<int,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ci, std_ci>::value, "pair<const int,int> 属性对拍失败");
static_assert(type_attr_parity<cx_vi, std_vi>::value, "pair<volatile int,int> 属性对拍失败");
static_assert(type_attr_parity<cx_cvi, std_cvi>::value, "pair<const volatile int,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ri, std_ri>::value, "pair<int&,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ir, std_ir>::value, "pair<int,int&> 属性对拍失败");
static_assert(type_attr_parity<cx_rr, std_rr>::value, "pair<int&,int&> 属性对拍失败");
static_assert(type_attr_parity<cx_nd, std_nd>::value, "pair<no_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ed, std_ed>::value, "pair<explicit_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_id, std_id>::value, "pair<implicit_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_dd, std_dd>::value, "pair<defaulted_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ag, std_ag>::value, "pair<aggregate,aggregate> 属性对拍失败");
static_assert(type_attr_parity<cx_po, std_po>::value, "pair<polymorphic,int> 属性对拍失败");
static_assert(type_attr_parity<cx_fi, std_fi>::value, "pair<final,int> 属性对拍失败");
static_assert(type_attr_parity<cx_nest, std_nest>::value, "pair<pair<no_default,int>,int> 属性对拍失败");

static_assert(type_attr_parity<abstract_element, abstract_element>::value, "abstract_element 属性对拍失败");
static_assert(type_attr_parity<polymorphic_element, polymorphic_element>::value,
              "polymorphic_element 属性对拍失败");
static_assert(type_attr_parity<final_element, final_element>::value, "final_element 属性对拍失败");
static_assert(type_attr_parity<aggregate_element, aggregate_element>::value,
              "aggregate_element 属性对拍失败");
static_assert(type_attr_parity<move_only_element, move_only_element>::value,
              "move_only_element 属性对拍失败");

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

static_assert(type_attr_parity<cx_pwc, std_pwc>::value, "piecewise_construct_t 属性对拍失败");
static_assert(type_attr_parity<cx_mis3, std_mis3>::value, "make_integer_sequence 属性对拍失败");
static_assert(type_attr_parity<cx_is3, std_is3>::value, "integer_sequence 属性对拍失败");
static_assert(type_attr_parity<cx_mks3, std_mks3>::value, "make_index_sequence 属性对拍失败");
static_assert(type_attr_parity<cx_ixs3, std_ixs3>::value, "index_sequence 属性对拍失败");
static_assert(type_attr_parity<cx_ts, std_ts>::value, "tuple_size<pair> 属性对拍失败");
static_assert(type_attr_parity<cx_te, std_te>::value, "tuple_element<pair> 属性对拍失败");
static_assert(type_attr_parity<cx_sa, std_sa>::value, "seq_at 属性对拍失败");
static_assert(type_attr_parity<decltype(cxx14::make_pair(1, 2.0)), decltype(std::make_pair(1, 2.0))>::value,
              "make_pair 返回类型属性对拍失败");

static_assert(default_ctor_parity<cx_ii, std_ii>::value, "pair<int,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_ci, std_ci>::value, "pair<const int,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_vi, std_vi>::value, "pair<volatile int,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_ri, std_ri>::value, "pair<int&,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_rr, std_rr>::value, "pair<int&,int&> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_nd, std_nd>::value, "pair<no_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_ed, std_ed>::value, "pair<explicit_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_id, std_id>::value, "pair<implicit_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_dd, std_dd>::value, "pair<defaulted_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_ag, std_ag>::value, "pair<aggregate,aggregate> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_fi, std_fi>::value, "pair<final,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_nest, std_nest>::value, "pair<嵌套 no_default> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_mo, std_mo>::value, "pair<move_only,int> 默认构造对拍失败");

static_assert(!cxx14::is_move_constructible<cx_mo>::value, "B5: 本库 pair<move_only,int> 不可移动构造");
static_assert(!cxx14::is_move_assignable<cx_mo>::value, "B5: 本库 pair<move_only,int> 不可移动赋值");
static_assert(std::is_move_constructible<std_mo>::value, "std::pair<move_only,int> 可移动构造（对拍值）");
static_assert(std::is_move_assignable<std_mo>::value, "std::pair<move_only,int> 可移动赋值（对拍值）");
static_assert(!std::is_trivially_copyable<std_mo>::value, "std/GCC 6.4：pair<move_only,int> 非 trivially copyable");

TEST(UtilityTypeAttrMatrix, PairDefaultCtorConstraintParity)
{
  EXPECT_TRUE(cxx14::is_default_constructible<cx_ii>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<cx_nd>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<cx_ed>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<cx_id>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<cx_dd>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<cx_ri>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<cx_rr>::value);
  EXPECT_FALSE(cxx14::is_constructible<cx_nd>::value);

  EXPECT_TRUE(implicit_default_probe<cx_ii>::value);
  EXPECT_TRUE(implicit_default_probe<cx_id>::value);
  EXPECT_TRUE(implicit_default_probe<cx_dd>::value);
  EXPECT_FALSE(implicit_default_probe<cx_ed>::value);
  EXPECT_FALSE(implicit_default_probe<cx_nd>::value);
  EXPECT_FALSE(implicit_default_probe<cx_ri>::value);
  EXPECT_TRUE(implicit_default_probe<cx_ed>::value == implicit_default_probe<std_ed>::value);
  EXPECT_TRUE(implicit_default_probe<cx_nd>::value == implicit_default_probe<std_nd>::value);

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
  EXPECT_TRUE((type_attr_parity<cx_ii, std_ii>::value));
  EXPECT_TRUE((type_attr_parity<cx_ri, std_ri>::value));
  EXPECT_TRUE((type_attr_parity<cx_po, std_po>::value));
  EXPECT_TRUE((type_attr_parity<cx_fi, std_fi>::value));
  EXPECT_TRUE((type_attr_parity<cx_pwc, std_pwc>::value));
  EXPECT_TRUE((type_attr_parity<cx_ixs3, std_ixs3>::value));
  EXPECT_TRUE((type_attr_parity<cx_ts, std_ts>::value));

  EXPECT_EQ((bool)cxx14::is_empty<cx_mo>::value, (bool)std::is_empty<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_standard_layout<cx_mo>::value,
            (bool)std::is_standard_layout<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_trivial<cx_mo>::value, (bool)std::is_trivial<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_destructible<cx_mo>::value,
            (bool)std::is_destructible<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_trivially_destructible<cx_mo>::value,
            (bool)std::is_trivially_destructible<std_mo>::value);

  EXPECT_FALSE(cxx14::is_trivially_copyable<cx_ii>::value);
  EXPECT_EQ((bool)cxx14::is_trivial<cx_ii>::value, (bool)std::is_trivial<std_ii>::value);
  EXPECT_EQ((bool)cxx14::is_standard_layout<cx_ri>::value,
            (bool)std::is_standard_layout<std_ri>::value);
  EXPECT_EQ((bool)cxx14::is_empty<cx_pwc>::value, (bool)std::is_empty<std_pwc>::value);
  EXPECT_EQ((bool)cxx14::is_abstract<abstract_element>::value,
            (bool)std::is_abstract<abstract_element>::value);
  EXPECT_EQ((bool)cxx14::is_polymorphic<polymorphic_element>::value,
            (bool)std::is_polymorphic<polymorphic_element>::value);
  EXPECT_EQ((bool)cxx14::has_virtual_destructor<polymorphic_element>::value,
            (bool)std::has_virtual_destructor<polymorphic_element>::value);
  EXPECT_FALSE(cxx14::is_polymorphic<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_destructible<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_standard_layout<cx_ii>::value);

  EXPECT_EQ(3u, ((std::size_t)cxx14::integer_sequence<int, cx_mis3>::size));
  EXPECT_EQ(3u, (std::size_t)cxx14::tuple_size<cx_mis3>::value);
  EXPECT_EQ(2u, (std::size_t)cxx14::tuple_size<cx_ii>::value);
  EXPECT_EQ(3u, (std::size_t)cxx14::tuple_size<cx_mks3>::value);
  EXPECT_EQ(2u, ((std::size_t)cxx14::seq_at<cxx14::make_index_sequence<4>::type, 2>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<0, cx_ii>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<1, cx_ii>::type, int>::value));
}

TEST(UtilityTypeAttrMatrix, BoundaryMoveOnlyTagCarrier)
{
  EXPECT_FALSE(cxx14::is_move_constructible<cx_mo>::value);
  EXPECT_FALSE(cxx14::is_move_assignable<cx_mo>::value);
  EXPECT_TRUE(std::is_move_constructible<std_mo>::value);
  EXPECT_TRUE(std::is_move_assignable<std_mo>::value);
  EXPECT_FALSE(std::is_trivially_copyable<std_mo>::value);

  EXPECT_TRUE(cxx14::is_default_constructible<cx_mo>::value);
  cxx14::pair<move_only_element, int> p;
  p.first.value = 4;
  p.second = 9;
  EXPECT_EQ(4, p.first.value);
  EXPECT_EQ(9, p.second);

  EXPECT_FALSE(std::is_trivially_copyable<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_trivially_copyable<move_only_element>::value,
            (bool)std::is_trivially_copyable<move_only_element>::value);
}

}
