// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/utility/utility_cxx14_virtual_final_test.cpp
//
// utility · C++14 标准模式测试（1.1.7 virtual / override / final 接口属性审查）
//
// 1.1.7 审计结论（证据见 docs/验证/1.1.7/utility.md）：
//   * utility 公开头（utility.hpp 319 行、index_sequence.hpp 201 行）0 处
//     virtual / override / final 关键字、0 个虚函数 / 虚析构 / 纯虚函数；pair 实体
//     detail/container/pair.hpp 无基类、无用户类型继承、成员函数全非虚。
//   * 类层次边仅两条且均为 public 非虚继承：
//       `tuple_size<pair<T1,T2>> : public integral_constant<size_t,2>`；
//       `index_sequence<TL> : integer_sequence<size_t,TL>`。
//   * `is_final` 维持 C 类不提供（契约 C25 同族）；T0 宏
//     CXX14_DETAIL_OVERRIDE / FINAL / IS_FINAL 在 utility 头 0 引用；pair /
//     piecewise_construct_t / integer_sequence / index_sequence / tuple_size<pair>
//     均非多态、非抽象、无虚析构、非 final（用户可派生，与 GCC 6.4 一致）。
//   * final 互操作：final 元素类型与派生自 poly_base 的 final 多态类型可正常作
//     pair / tuple 元素，make_pair、get、swap、exchange、std::pair 互操作均可用；
//     tuple 1.1.7 P0 修复（__empty_not_final）后 final 空类型可作 tuple 元素。
//   * 负向证据：pair::swap 非虚（override 硬错）；pair（含 final 多态元素）、
//     piecewise_construct_t、integer_sequence、index_sequence、tuple_size<pair>
//     非多态（dynamic_cast 源类型须多态），见 tests/negative/utility/neg_utility_*。
//
// 对拍口径：is_polymorphic / has_virtual_destructor / is_abstract / is_empty /
// is_standard_layout / std::is_final 与 std 对应类型逐值对拍；非 final / 可派生与
// 公开继承边属本库实现选择断言（与 GCC 6.4 对齐）；不锁宿主实现定义布局字节数。
//
// 编译标准：-std=c++14（tests/cxx14/README.md）；不写 #if 分支，不引用内部名。

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;

// ---- 夹具：final / 非 final 多态类型、final 值类型、final 空类型 ----

struct poly_base
{
  virtual ~poly_base() {}
  virtual int id() const { return 1; }
};

struct mid_poly : poly_base
{
  int id() const override { return 3; }
};

struct final_poly final : poly_base
{
  int id() const override { return 7; }
};

struct final_value final
{
  int value;
  explicit final_value(int v) : value(v) {}
};

struct final_empty final {};

// ---- 被测类型与 std 对应类型 ----

typedef cx::pair<int, long> int_pair;
typedef std::pair<int, long> std_int_pair;
typedef cx::pair<final_value, final_poly> final_pair;
typedef std::pair<final_value, final_poly> std_final_pair;
typedef cx::pair<final_value, final_value> final_value_pair;
typedef std::pair<final_value, final_value> std_final_value_pair;
typedef cx::pair<final_value, int> final_int_pair;
typedef std::pair<final_value, int> std_final_int_pair;

typedef cx::piecewise_construct_t pwc;
typedef std::piecewise_construct_t std_pwc;

typedef cx::make_integer_sequence<int, 3>::type int_encoding;
typedef cx::integer_sequence<int, int_encoding> int_seq;
typedef std::integer_sequence<int, 0, 1, 2> std_int_seq;
typedef cx::make_index_sequence<3>::type index_encoding;
typedef cx::index_sequence<index_encoding> index_seq;
typedef std::index_sequence<0, 1, 2> std_index_seq;

typedef cx::tuple_size<int_pair> ts_pair;
typedef std::tuple_size<std_int_pair> std_ts_pair;

typedef cx::typelist<
    final_value,
    cx::typelist<final_poly,
                 cx::typelist<final_empty, cx::null_type> > > final_type_list;
typedef cx::index_sequence_for<final_type_list>::type final_index_encoding;
typedef cx::index_sequence<final_index_encoding> final_index_seq;
typedef cx::tuple_size<final_index_encoding> final_ts;

typedef cx::tuple<final_poly, final_value> final_tuple;
typedef std::tuple<final_poly, final_value> std_final_tuple;

// ---- A. 非多态 / 非抽象 / 无虚析构 / 非 final：本库与 std 对拍 ----

static_assert(!cx::is_polymorphic<int_pair>::value, "pair<int,long> 非多态");
static_assert(!cx::is_polymorphic<int_pair>::value
                  == !std::is_polymorphic<std_int_pair>::value,
              "pair is_polymorphic 与 std 对拍");
static_assert(!cx::has_virtual_destructor<int_pair>::value, "pair 无虚析构");
static_assert(!cx::has_virtual_destructor<int_pair>::value
                  == !std::has_virtual_destructor<std_int_pair>::value,
              "pair has_virtual_destructor 与 std 对拍");
static_assert(!cx::is_abstract<int_pair>::value, "pair 非抽象");
static_assert(!cx::is_abstract<int_pair>::value == !std::is_abstract<std_int_pair>::value,
              "pair is_abstract 与 std 对拍");
static_assert(!std::is_final<int_pair>::value, "pair 非 final（用户可派生）");
static_assert(!std::is_final<int_pair>::value == !std::is_final<std_int_pair>::value,
              "pair is_final 与 std 对拍");

// final 元素不改变外层 pair 的类属性：pair 本身仍非多态、非 final。
static_assert(!cx::is_polymorphic<final_pair>::value,
              "含 final 多态元素的 pair 本身仍非多态");
static_assert(!cx::is_polymorphic<final_pair>::value
                  == !std::is_polymorphic<std_final_pair>::value,
              "final_pair is_polymorphic 与 std 对拍");
static_assert(!cx::has_virtual_destructor<final_pair>::value, "final_pair 无虚析构");
static_assert(!cx::is_abstract<final_pair>::value, "final_pair 非抽象");
static_assert(!std::is_final<final_pair>::value, "final_pair 非 final");
static_assert(!std::is_final<final_pair>::value == !std::is_final<std_final_pair>::value,
              "final_pair is_final 与 std 对拍");
static_assert(!std::is_standard_layout<final_pair>::value,
              "多态元素使 pair 非标准布局（与 std 同）");
static_assert(!std::is_standard_layout<final_pair>::value
                  == !std::is_standard_layout<std_final_pair>::value,
              "final_pair 标准布局与 std 对拍");

// 非多态 final 元素：pair 保持标准布局、非空。
static_assert(cx::is_standard_layout<final_value_pair>::value,
              "final 值元素 pair 保持标准布局");
static_assert(cx::is_standard_layout<final_value_pair>::value
                  == std::is_standard_layout<std_final_value_pair>::value,
              "final_value_pair 标准布局与 std 对拍");
static_assert(!cx::is_empty<final_value_pair>::value, "final_value_pair 非空");
static_assert(!cx::is_empty<final_value_pair>::value
                  == !std::is_empty<std_final_value_pair>::value,
              "final_value_pair is_empty 与 std 对拍");

// piecewise_construct_t：空、标准布局、非多态、非抽象、非 final。
static_assert(!cx::is_polymorphic<pwc>::value, "piecewise_construct_t 非多态");
static_assert(!cx::is_polymorphic<pwc>::value == !std::is_polymorphic<std_pwc>::value,
              "piecewise_construct_t is_polymorphic 与 std 对拍");
static_assert(!cx::has_virtual_destructor<pwc>::value, "piecewise_construct_t 无虚析构");
static_assert(!cx::is_abstract<pwc>::value, "piecewise_construct_t 非抽象");
static_assert(!std::is_final<pwc>::value, "piecewise_construct_t 非 final");
static_assert(!std::is_final<pwc>::value == !std::is_final<std_pwc>::value,
              "piecewise_construct_t is_final 与 std 对拍");
static_assert(cx::is_empty<pwc>::value, "piecewise_construct_t 空类");
static_assert(cx::is_empty<pwc>::value == std::is_empty<std_pwc>::value,
              "piecewise_construct_t is_empty 与 std 对拍");
static_assert(cx::is_standard_layout<pwc>::value, "piecewise_construct_t 标准布局");

// integer_sequence：空（仅静态成员/typedef）、标准布局、非多态、非 final。
static_assert(!cx::is_polymorphic<int_seq>::value, "integer_sequence 非多态");
static_assert(!cx::is_polymorphic<int_seq>::value
                  == !std::is_polymorphic<std_int_seq>::value,
              "integer_sequence is_polymorphic 与 std 对拍");
static_assert(!cx::has_virtual_destructor<int_seq>::value, "integer_sequence 无虚析构");
static_assert(!cx::has_virtual_destructor<int_seq>::value
                  == !std::has_virtual_destructor<std_int_seq>::value,
              "integer_sequence has_virtual_destructor 与 std 对拍");
static_assert(!cx::is_abstract<int_seq>::value, "integer_sequence 非抽象");
static_assert(!std::is_final<int_seq>::value, "integer_sequence 非 final");
static_assert(!std::is_final<int_seq>::value == !std::is_final<std_int_seq>::value,
              "integer_sequence is_final 与 std 对拍");
static_assert(cx::is_empty<int_seq>::value, "integer_sequence 空类");
static_assert(cx::is_empty<int_seq>::value == std::is_empty<std_int_seq>::value,
              "integer_sequence is_empty 与 std 对拍");
static_assert(cx::is_standard_layout<int_seq>::value, "integer_sequence 标准布局");
static_assert(cx::is_standard_layout<int_seq>::value
                  == std::is_standard_layout<std_int_seq>::value,
              "integer_sequence 标准布局与 std 对拍");

// index_sequence：空、标准布局、非多态、非 final（继承 integer_sequence 不引入虚）。
static_assert(!cx::is_polymorphic<index_seq>::value, "index_sequence 非多态");
static_assert(!cx::is_polymorphic<index_seq>::value
                  == !std::is_polymorphic<std_index_seq>::value,
              "index_sequence is_polymorphic 与 std 对拍");
static_assert(!cx::has_virtual_destructor<index_seq>::value, "index_sequence 无虚析构");
static_assert(!cx::is_abstract<index_seq>::value, "index_sequence 非抽象");
static_assert(!std::is_final<index_seq>::value, "index_sequence 非 final");
static_assert(!std::is_final<index_seq>::value == !std::is_final<std_index_seq>::value,
              "index_sequence is_final 与 std 对拍");
static_assert(cx::is_empty<index_seq>::value, "index_sequence 空类");
static_assert(cx::is_empty<index_seq>::value == std::is_empty<std_index_seq>::value,
              "index_sequence is_empty 与 std 对拍");
static_assert(cx::is_standard_layout<index_seq>::value, "index_sequence 标准布局");
static_assert(cx::is_standard_layout<index_seq>::value
                  == std::is_standard_layout<std_index_seq>::value,
              "index_sequence 标准布局与 std 对拍");

// tuple_size<pair>：空、标准布局、非多态、非 final。
static_assert(!cx::is_polymorphic<ts_pair>::value, "tuple_size<pair> 非多态");
static_assert(!cx::is_polymorphic<ts_pair>::value
                  == !std::is_polymorphic<std_ts_pair>::value,
              "tuple_size<pair> is_polymorphic 与 std 对拍");
static_assert(!cx::has_virtual_destructor<ts_pair>::value, "tuple_size<pair> 无虚析构");
static_assert(!cx::has_virtual_destructor<ts_pair>::value
                  == !std::has_virtual_destructor<std_ts_pair>::value,
              "tuple_size<pair> has_virtual_destructor 与 std 对拍");
static_assert(!cx::is_abstract<ts_pair>::value, "tuple_size<pair> 非抽象");
static_assert(!std::is_final<ts_pair>::value, "tuple_size<pair> 非 final");
static_assert(!std::is_final<ts_pair>::value == !std::is_final<std_ts_pair>::value,
              "tuple_size<pair> is_final 与 std 对拍");
static_assert(cx::is_empty<ts_pair>::value, "tuple_size<pair> 空类");
static_assert(cx::is_empty<ts_pair>::value == std::is_empty<std_ts_pair>::value,
              "tuple_size<pair> is_empty 与 std 对拍");
static_assert(cx::is_standard_layout<ts_pair>::value, "tuple_size<pair> 标准布局");
static_assert(cx::is_standard_layout<ts_pair>::value
                  == std::is_standard_layout<std_ts_pair>::value,
              "tuple_size<pair> 标准布局与 std 对拍");

// 携带 final 类型参数的 index_sequence_for 结果：非多态、非 final、空、标准布局。
static_assert(!cx::is_polymorphic<final_index_seq>::value,
              "携带 final 类型表的 index_sequence 非多态");
static_assert(!cx::has_virtual_destructor<final_index_seq>::value,
              "携带 final 类型表的 index_sequence 无虚析构");
static_assert(!std::is_final<final_index_seq>::value,
              "携带 final 类型表的 index_sequence 非 final");
static_assert(cx::is_empty<final_index_seq>::value,
              "携带 final 类型表的 index_sequence 空类");
static_assert(cx::is_standard_layout<final_index_seq>::value,
              "携带 final 类型表的 index_sequence 标准布局");
static_assert(!cx::is_polymorphic<final_ts>::value, "tuple_size<final 编码> 非多态");
static_assert(!std::is_final<final_ts>::value, "tuple_size<final 编码> 非 final");
static_assert(cx::is_empty<final_ts>::value, "tuple_size<final 编码> 空类");

// tuple 元素含 final 多态类型：tuple 自身仍非多态、非 final、无虚析构。
static_assert(!cx::is_polymorphic<final_tuple>::value,
              "含 final 多态元素的 tuple 本身仍非多态");
static_assert(!cx::is_polymorphic<final_tuple>::value
                  == !std::is_polymorphic<std_final_tuple>::value,
              "final_tuple is_polymorphic 与 std 对拍");
static_assert(!cx::has_virtual_destructor<final_tuple>::value, "final_tuple 无虚析构");
static_assert(!std::is_final<final_tuple>::value, "final_tuple 非 final");
static_assert(!std::is_final<final_tuple>::value == !std::is_final<std_final_tuple>::value,
              "final_tuple is_final 与 std 对拍");

// ---- B. 公开继承边（public 非虚，可转换性佐证） ----

static_assert(cx::is_base_of<cx::integral_constant<std::size_t, 2>, ts_pair>::value,
              "tuple_size<pair> 公开继承 integral_constant<size_t,2>");
static_assert(cx::is_convertible<ts_pair *, cx::integral_constant<std::size_t, 2> *>::value,
              "tuple_size<pair>* 可转换为 integral_constant*（public 继承）");
static_assert(std::is_base_of<std::integral_constant<std::size_t, 2>, std_ts_pair>::value
                  == cx::is_base_of<cx::integral_constant<std::size_t, 2>, ts_pair>::value,
              "tuple_size<pair> 继承边与 std 同构");
static_assert(cx::is_base_of<cx::integer_sequence<std::size_t, index_encoding>,
                             index_seq>::value,
              "index_sequence 公开继承 integer_sequence<size_t,TL>");
static_assert(cx::is_convertible<index_seq *,
                                 cx::integer_sequence<std::size_t, index_encoding> *>::value,
              "index_sequence* 可转换为 integer_sequence*（public 继承）");
static_assert(cx::is_base_of<cx::integer_sequence<std::size_t, final_index_encoding>,
                             final_index_seq>::value,
              "携带 final 类型表的 index_sequence 继承边保持 public");
static_assert(cx::is_base_of<cx::integral_constant<std::size_t, 3>, final_ts>::value,
              "tuple_size<final 编码> 继承 integral_constant<size_t,3>");

// ---- C. 用户可派生锁（非 final 实现选择；与 GCC 6.4 一致） ----

struct derived_pair : int_pair
{
  derived_pair() : int_pair(4, 5L), extra(9) {}
  virtual ~derived_pair() {}
  virtual int kind() const { return 1; }
  int extra;
};

struct final_derived_pair final : derived_pair
{
  int kind() const override { return 2; }
  int tag() const { return extra; }
};

struct derived_pwc : pwc {};
struct derived_int_seq : int_seq {};
struct derived_index_seq : index_seq {};
struct derived_ts_pair : ts_pair {};

static_assert(cx::is_base_of<int_pair, derived_pair>::value, "pair 可派生");
static_assert(cx::is_convertible<derived_pair *, int_pair *>::value,
              "derived_pair* 可转换为 pair*（public 继承）");
static_assert(cx::is_base_of<derived_pair, final_derived_pair>::value,
              "用户 final 类可派生自 derived_pair");
static_assert(std::is_final<final_derived_pair>::value, "用户 final 派生类生效");
static_assert(cx::is_polymorphic<final_derived_pair>::value,
              "用户 final 派生类可保持多态");
static_assert(!cx::is_polymorphic<int_pair>::value && !cx::is_polymorphic<ts_pair>::value
                  && !cx::is_polymorphic<pwc>::value,
              "派生用户类不使库基类变成多态");

static_assert(cx::is_base_of<pwc, derived_pwc>::value, "piecewise_construct_t 可派生");
static_assert(cx::is_base_of<int_seq, derived_int_seq>::value, "integer_sequence 可派生");
static_assert(cx::is_base_of<index_seq, derived_index_seq>::value,
              "index_sequence 可派生");
static_assert(cx::is_base_of<ts_pair, derived_ts_pair>::value, "tuple_size<pair> 可派生");
static_assert(!std::is_final<derived_pwc>::value && !std::is_final<derived_int_seq>::value
                  && !std::is_final<derived_index_seq>::value
                  && !std::is_final<derived_ts_pair>::value,
              "库公开类型均非 final");
static_assert(!std::is_polymorphic<derived_pwc>::value
                  && !std::is_polymorphic<derived_int_seq>::value
                  && !std::is_polymorphic<derived_index_seq>::value
                  && !std::is_polymorphic<derived_ts_pair>::value,
              "派生类不继承任何虚函数");
static_assert(!cx::has_virtual_destructor<derived_pwc>::value
                  && !cx::has_virtual_destructor<derived_int_seq>::value
                  && !cx::has_virtual_destructor<derived_index_seq>::value
                  && !cx::has_virtual_destructor<derived_ts_pair>::value,
              "派生类无虚析构");

// ---- 运行期对拍 ----

// CONTRACT: utility:1
// CONTRACT: utility:22
// CONTRACT: utility:32
// CONTRACT: utility:34
TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)
{
  // 夹具本身：final 多态类与 override 正常；非 final 多态类可继承。
  poly_base base;
  mid_poly mid;
  final_poly fin;
  EXPECT_EQ(1, base.id());
  EXPECT_EQ(3, dynamic_cast<mid_poly *>(&mid)->id());
  EXPECT_EQ(7, dynamic_cast<final_poly *>(&fin)->id());
  EXPECT_TRUE(std::is_final<final_poly>::value);
  EXPECT_TRUE(std::is_final<final_empty>::value);
  EXPECT_TRUE((std::is_polymorphic<final_poly>::value));
  EXPECT_FALSE(std::is_final<mid_poly>::value);

  // 库类型的 trait 运行期复查（与上方 static_assert 同口径）。
  EXPECT_FALSE((cx::is_polymorphic<int_pair>::value));
  EXPECT_FALSE((std::is_polymorphic<std_int_pair>::value));
  EXPECT_FALSE((cx::has_virtual_destructor<int_pair>::value));
  EXPECT_FALSE((cx::is_abstract<int_pair>::value));
  EXPECT_FALSE(std::is_final<int_pair>::value);
  EXPECT_FALSE((cx::is_polymorphic<final_pair>::value));
  EXPECT_FALSE((cx::has_virtual_destructor<final_pair>::value));
  EXPECT_FALSE(std::is_final<final_pair>::value);
  EXPECT_FALSE((cx::is_polymorphic<pwc>::value));
  EXPECT_TRUE((cx::is_empty<pwc>::value));
  EXPECT_TRUE((cx::is_standard_layout<pwc>::value));
  EXPECT_FALSE(std::is_final<pwc>::value);
  EXPECT_TRUE((cx::is_empty<int_seq>::value));
  EXPECT_TRUE((cx::is_standard_layout<int_seq>::value));
  EXPECT_FALSE((cx::has_virtual_destructor<int_seq>::value));
  EXPECT_TRUE((cx::is_empty<index_seq>::value));
  EXPECT_FALSE((cx::has_virtual_destructor<index_seq>::value));
  EXPECT_FALSE(std::is_final<index_seq>::value);
  EXPECT_TRUE((cx::is_empty<ts_pair>::value));
  EXPECT_FALSE((cx::is_polymorphic<ts_pair>::value));
  EXPECT_EQ(2u, (cx::tuple_size<int_pair>::value));
}

// CONTRACT: utility:13
// CONTRACT: utility:21
// CONTRACT: utility:41
TEST(UtilityCxx14VirtualFinal, PairWithFinalTypesInterop)
{
  final_pair fp(final_value(1), final_poly());
  EXPECT_EQ(1, cx::get<0>(fp).value);
  EXPECT_EQ(7, cx::get<1>(fp).id());
  EXPECT_TRUE((std::is_same<decltype(cx::get<0>(fp)), final_value &>::value));
  EXPECT_TRUE((std::is_same<decltype(cx::get<1>(fp)), final_poly &>::value));

  const final_pair &cfp = fp;
  EXPECT_EQ(1, cx::get<0>(cfp).value);
  EXPECT_EQ(7, cx::get<1>(cfp).id());
  EXPECT_TRUE((std::is_same<decltype(cx::get<0>(cfp)), const final_value &>::value));
  EXPECT_TRUE((std::is_same<decltype(cx::get<1>(cfp)), const final_poly &>::value));
  EXPECT_EQ(1, cx::get<final_value>(cfp).value);
  EXPECT_EQ(7, cx::get<final_poly>(cfp).id());

  // 写穿；final 元素可复制/赋值（final 不限制拷贝赋值）。
  cx::get<0>(fp).value = 2;
  EXPECT_EQ(2, cx::get<0>(fp).value);

  final_pair copy(fp);
  EXPECT_EQ(2, cx::get<0>(copy).value);
  EXPECT_EQ(7, cx::get<1>(copy).id());

  final_pair moved(cx::move(fp));
  EXPECT_EQ(2, cx::get<0>(moved).value);
  EXPECT_EQ(7, cx::get<1>(moved).id());

  // pair::swap 与非成员 swap 对 final 元素可用。
  final_pair other(final_value(10), final_poly());
  moved.swap(other);
  EXPECT_EQ(10, cx::get<0>(moved).value);
  EXPECT_EQ(2, cx::get<0>(other).value);
  cx::swap(moved, other);
  EXPECT_EQ(2, cx::get<0>(moved).value);
  EXPECT_EQ(10, cx::get<0>(other).value);

  // make_pair / std::pair 互操作保留 final 元素值与类型。
  final_int_pair made = cx::make_pair(final_value(5), 6);
  EXPECT_EQ(5, cx::get<0>(made).value);
  EXPECT_EQ(6, cx::get<1>(made));
  EXPECT_TRUE((std::is_same<decltype(made), final_int_pair>::value));

  std_final_int_pair host(final_value(8), 9);
  final_int_pair converted(host);
  EXPECT_EQ(8, cx::get<0>(converted).value);
  EXPECT_EQ(9, cx::get<1>(converted));

  // 经 pair 元素做虚派发（final 多态类仍可被基类引用指向）。
  poly_base &base_ref = cx::get<1>(moved);
  EXPECT_EQ(7, base_ref.id());
  EXPECT_EQ(7, dynamic_cast<final_poly *>(&base_ref)->id());

  // exchange 对 final 值类型可用。
  final_value a(20);
  final_value b(21);
  final_value old = cx::exchange(a, b);
  EXPECT_EQ(20, old.value);
  EXPECT_EQ(21, a.value);
}

// CONTRACT: utility:15
// CONTRACT: utility:16
TEST(UtilityCxx14VirtualFinal, PairAndTupleFinalInterop)
{
  final_tuple ft(final_poly(), final_value(11));
  EXPECT_EQ(7, cx::get<0>(ft).id());
  EXPECT_EQ(11, cx::get<1>(ft).value);
  EXPECT_TRUE((std::is_same<decltype(cx::get<0>(ft)), final_poly &>::value));
  EXPECT_TRUE((std::is_same<decltype(cx::get<1>(ft)), final_value &>::value));

  // pair 作 tuple 元素、tuple 作 pair 元素：final 类型穿透两层。
  cx::tuple<int_pair, final_value> mixed(int_pair(1, 2L), final_value(12));
  EXPECT_EQ(1, cx::get<0>(mixed).first);
  EXPECT_EQ(2L, cx::get<0>(mixed).second);
  EXPECT_EQ(12, cx::get<1>(mixed).value);
  EXPECT_EQ(2u, (cx::tuple_size<cx::tuple_element<0, decltype(mixed)>::type>::value));

  cx::pair<cx::tuple<final_value>, int> nested(cx::tuple<final_value>(final_value(13)), 14);
  EXPECT_EQ(13, cx::get<0>(cx::get<0>(nested)).value);
  EXPECT_EQ(14, cx::get<1>(nested));

  // final 空类型作 tuple 元素：tuple 1.1.7 P0 修复（final 空类不 EBO）后可构造。
  cx::tuple<final_empty> empty_tuple;
  (void)empty_tuple;
  cx::tuple<final_empty, int_pair> empty_mixed(final_empty(), int_pair(15, 16L));
  EXPECT_EQ(15, cx::get<1>(empty_mixed).first);
  EXPECT_EQ(16L, cx::get<1>(empty_mixed).second);

  // 运行期与 std 值对拍（std 侧用同型夹具）。
  std_final_tuple st(final_poly(), final_value(11));
  EXPECT_EQ(std::get<0>(st).id(), cx::get<0>(ft).id());
  EXPECT_EQ(std::get<1>(st).value, cx::get<1>(ft).value);

  // pair 自身仍非多态，即使元素多态：仅元素可 dynamic_cast。
  poly_base *elem = &cx::get<0>(ft);
  EXPECT_EQ(7, dynamic_cast<final_poly *>(elem)->id());
}

// CONTRACT: utility:33
// CONTRACT: utility:35
// CONTRACT: utility:36
TEST(UtilityCxx14VirtualFinal, PiecewiseTagAndFinalSequences)
{
  // piecewise_construct_t / piecewise_construct：ODK 常量与值对象可用。
  static_assert((std::is_same<pwc,
                              typename std::remove_const<decltype(cx::piecewise_construct)>::type>::value),
                "piecewise_construct 常量类型为 const piecewise_construct_t");
  pwc tag;
  const pwc &ctag = tag;
  EXPECT_EQ(&tag, &ctag);
  pwc copied(tag);
  EXPECT_EQ(&tag, &ctag);
  (void)copied;

  // 携带 final 类型表的 index_sequence_for：长度 3、第 1 个元素为 1。
  static_assert((cx::tuple_size<final_index_encoding>::value) == 3u,
                "index_sequence_for<final 类型表> 长度 3");
  static_assert((cx::seq_at<final_index_encoding, 1>::value) == 1u,
                "index_sequence_for<final 类型表> 第 1 个元素为 1");
  EXPECT_EQ(3u, (cx::tuple_size<final_index_encoding>::value));
  EXPECT_EQ(1u, (cx::seq_at<final_index_encoding, 1>::value));
  static_assert((std::is_same<final_index_seq::value_type, std::size_t>::value),
                "index_sequence value_type 为 size_t");
  EXPECT_EQ(3u, final_index_seq::size);
  static_assert((std::is_same<cx::tuple_element<2, final_index_encoding>::type,
                              cx::integral_constant<std::size_t, 2> >::value),
                "final 类型表序列第 2 个元素类型为 integral_constant<size_t,2>");
  EXPECT_EQ(2u, (cx::tuple_element<2, final_index_encoding>::type::value));

  // make_integer_sequence / make_index_sequence 与 seq_at 值语义。
  static_assert((std::is_same<int_seq::value_type, int>::value),
                "integer_sequence value_type 为 int");
  EXPECT_EQ(3u, int_seq::size);
  static_assert((cx::seq_at<int_encoding, 2>::value) == 2, "int 序列第 2 个元素为 2");
  EXPECT_EQ(2, (cx::seq_at<int_encoding, 2>::value));
  static_assert((cx::tuple_size<cx::make_index_sequence<0>::type>::value) == 0u,
                "make_index_sequence<0> 空序列");
  static_assert((cx::tuple_size<cx::make_integer_sequence<int, 0>::type>::value) == 0u,
                "make_integer_sequence<int,0> 空序列");
  EXPECT_EQ(0u, (cx::tuple_size<cx::make_index_sequence<0>::type>::value));
  EXPECT_EQ(0u, (cx::tuple_size<cx::make_integer_sequence<int, 0>::type>::value));
}

// CONTRACT: utility:1
// CONTRACT: utility:34
TEST(UtilityCxx14VirtualFinal, DerivationAndOverrideFinalSemantics)
{
  // 用户派生自 pair / piecewise_construct_t / 序列 / tuple_size：非 final 锁生效。
  derived_pair dp;
  int_pair *pair_ptr = &dp;
  EXPECT_EQ(4, cx::get<0>(*pair_ptr));
  EXPECT_EQ(5L, cx::get<1>(*pair_ptr));
  EXPECT_EQ(9, dp.extra);
  EXPECT_EQ(1, dp.kind());

  final_derived_pair fdp;
  derived_pair *dp_base = &fdp;
  EXPECT_EQ(2, dp_base->kind());
  EXPECT_EQ(9, fdp.tag());
  EXPECT_EQ(4, cx::get<0>(fdp));

  derived_pwc dpwc;
  EXPECT_EQ(&dpwc, static_cast<pwc *>(&dpwc));
  derived_int_seq dseq;
  EXPECT_EQ(3u, derived_int_seq::size);
  (void)dseq;
  derived_index_seq didx;
  EXPECT_EQ(3u, derived_index_seq::size);
  (void)didx;
  derived_ts_pair dts;
  EXPECT_EQ(2u, derived_ts_pair::value);
  (void)dts;

  // 派生类仍非多态（无虚函数继承），可继续派生且用户可标 final。
  EXPECT_FALSE((cx::is_polymorphic<derived_int_seq>::value));
  EXPECT_FALSE((cx::is_polymorphic<derived_ts_pair>::value));
  EXPECT_TRUE((cx::is_polymorphic<final_derived_pair>::value));
}

} // namespace
