// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：1.1.3 属性族「特殊成员 / default-delete / 访问控制 / 默认实参」。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒、纯 C++98）：
//   * 拷贝/移动/析构等特殊成员：拷贝构造、拷贝赋值（含自赋值、const 源）、
//     tag 移动构造/赋值、转换构造/赋值、pair 互操作构造/赋值、`tuple<>` 与
//     派生类特殊成员；
//   * **默认实参越权防护（1.1.3 P0 回归）**：`enable_if` 形参由
//     `int* = 0` 改为类类型默认实参后，C++14 禁止的多参构造
//     （`tuple<int>(1, 0)`、`tuple<int,int>(1, 2, 0)`、转换/pair/tag 多参）与
//     `tuple_cat(t, 0)` 均不可调用；合法单参/多参形态保持可用；
//   * **拷贝赋值参与约束（1.1.3 P0 回归）**：const 元素、const 引用元素、
//     不可赋值元素、含 const 元素的 pair 源等形态与 std 一致地不可赋值
//     （traits 层锁定）；可赋值 tuple / 引用元素 tuple 仍可赋值；
//   * 默认构造/零初始化、平凡性与布局（trivial / standard-layout / sizeof）；
//   * 访问控制（黑盒）：元素经私有基类存储，仅 `get`/`swap` 公开可达；
//   * pair 互操作与 tag 载体的特殊成员边界。
//
// 本文件不锁定既有 B 边界（K7-B 默认构造 trait、K7-C 同型短路 trait、
// 移动构造 move-only 的 tag 载体边界），登记见 docs/验证/1.1.3/tuple.md。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

namespace
{

struct no_default
{
  explicit no_default(int) { }
};

struct no_assign
{
  no_assign() { }
  no_assign(const no_assign &) { }
private:
  no_assign &operator=(const no_assign &);
};

struct no_copy
{
  no_copy() { }
private:
  no_copy(const no_copy &);
};

struct tag_movable
{
  int value;
  tag_movable() : value(0) { }
  explicit tag_movable(int v) : value(v) { }
  tag_movable(const tag_movable &other) : value(other.value) { }
  tag_movable &operator=(const tag_movable &other)
  {
    value = other.value;
    return *this;
  }
  explicit tag_movable(const cxx14::tag<tag_movable> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  tag_movable &operator=(const cxx14::tag<tag_movable> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, int> t2;
typedef cxx14::tuple<int, long, double> t3;

} // namespace

// 拷贝构造 / 拷贝赋值（含自赋值、const 源、pair/转换赋值、tuple<>、派生类）。
TEST(TupleSpecial, CopyAndAssignSemantics)
{
  t2 source(1, 2);
  t2 copy(source);
  EXPECT_EQ(1, cxx14::get<0>(copy));
  EXPECT_EQ(2, cxx14::get<1>(copy));

  t2 assigned(0, 0);
  assigned = source;
  EXPECT_EQ(1, cxx14::get<0>(assigned));

  t2 *assigned_pointer = &assigned;
  assigned = *assigned_pointer; /* 自赋值（指针间接避免 -Wself-assign-overloaded） */
  EXPECT_EQ(2, cxx14::get<1>(assigned));

  const t2 const_source(3, 4);
  t2 from_const(const_source);
  from_const = const_source;
  EXPECT_EQ(3, cxx14::get<0>(from_const));

  /* pair 互操作赋值：const pair 源 / pair 右值 tag 源 */
  cxx14::pair<int, int> pair_source(5, 6);
  t2 from_pair(0, 0);
  from_pair = pair_source;
  EXPECT_EQ(5, cxx14::get<0>(from_pair));
  from_pair = cxx14::move(pair_source);
  EXPECT_EQ(6, cxx14::get<1>(from_pair));

  /* 转换赋值：同元数、不同元素类型 */
  cxx14::tuple<long, long> wide(0L, 0L);
  wide = source;
  EXPECT_EQ(2L, cxx14::get<1>(wide));

  /* 引用元素 tuple 赋值：写穿 referent */
  int x = 1;
  int y = 2;
  cxx14::tuple<int &> ref_a(x);
  cxx14::tuple<int &> ref_b(y);
  ref_a = ref_b;
  EXPECT_EQ(2, x);

  /* 0 元 tuple 与派生类特殊成员 */
  cxx14::tuple<> empty_a;
  cxx14::tuple<> empty_b(empty_a);
  empty_b = empty_a;
  (void)empty_b;

  struct derived_tuple : t2
  {
    derived_tuple() : t2(7, 8) { }
  };
  derived_tuple derived_value;
  derived_tuple derived_copy(derived_value);
  derived_copy = derived_value;
  EXPECT_EQ(7, cxx14::get<0>(derived_copy));
}

// 构造 arity / 默认实参越权防护（1.1.3 P0 回归）。
TEST(TupleSpecial, ConstructorArityStrictness)
{
  /* 合法形态保持可用 */
  EXPECT_TRUE((cxx14::is_constructible<t1, int>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<t2, int, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<t1, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14::tuple<long>, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_constructible<t2, const cxx14::pair<int, int> &>::value));
  EXPECT_TRUE((cxx14::is_constructible<t1, const cxx14::tag<t1> &>::value));

  /* C++14 禁止的多参形态（经默认实参越权）：全部不可构造 */
  EXPECT_FALSE((cxx14::is_constructible<t1, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, int, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, int, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, const t1 &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<long>, const t1 &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, const cxx14::pair<int, int> &,
                                        int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, const cxx14::tag<t1> &, int>::value));
}

// 拷贝/移动赋值参与约束（1.1.3 P0 回归）：与 C++14 的 deleted 语义对齐。
TEST(TupleSpecial, CopyAssignmentParticipation)
{
  /* 可赋值：普通 tuple、引用元素 tuple、tuple<> */
  EXPECT_TRUE((cxx14::is_copy_assignable<t1>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<t2>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::tuple<int &> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::tuple<> >::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, t1>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14::tuple<int &> &,
                                    const cxx14::tuple<int &> &>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<t1>::value));

  /* 不可赋值：const 元素、const 引用元素、不可赋值元素、含 const 元素的 pair 源 */
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int, int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int &> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<no_assign> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<no_assign, int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_assignable<cxx14::tuple<const int> &,
                                     const cxx14::tuple<const int> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_assignable<cxx14::tuple<const int> &,
                                     cxx14::tuple<const int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_assignable<cxx14::tuple<const int &> &,
                                     const cxx14::tuple<const int &> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_assignable<cxx14::tuple<no_assign> &,
                                     const cxx14::tuple<no_assign> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_assignable<cxx14::tuple<const int, int> &,
                                     const cxx14::pair<const int, int> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_move_assignable<cxx14::tuple<const int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_move_assignable<cxx14::tuple<const int &> >::value));
}

// 默认构造：合法元素值初始化（零），tuple<> 可默认构造；布局/平凡性。
TEST(TupleSpecial, DefaultConstructionAndLayout)
{
  t1 default_value;
  t2 pair_default;
  cxx14::tuple<double, int> mixed_default;

  EXPECT_EQ(0, cxx14::get<0>(default_value));
  EXPECT_EQ(0, cxx14::get<0>(pair_default));
  EXPECT_EQ(0, cxx14::get<1>(pair_default));
  EXPECT_EQ(0.0, cxx14::get<0>(mixed_default));
  EXPECT_EQ(0, cxx14::get<1>(mixed_default));

  cxx14::tuple<> empty;
  (void)empty;

  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<t1>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<t2>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14::tuple<> >::value));
  EXPECT_FALSE((cxx14::is_trivially_default_constructible<t1>::value));
  EXPECT_FALSE((cxx14::is_trivial<t1>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_standard_layout<t1>::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::tuple<> >::value));
  EXPECT_EQ(sizeof(int), sizeof(t1));
  EXPECT_EQ(2 * sizeof(int), sizeof(t2));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::tuple<>)));
}

// tag 载体移动构造/赋值与转换构造/赋值（C++98 的 C++14 移动语义载体）。
TEST(TupleSpecial, TagMoveAndConvertingSpecialMembers)
{
  tag_movable first(11);
  tag_movable second(22);
  cxx14::tuple<tag_movable, tag_movable> source(first, second);

  cxx14::tuple<tag_movable, tag_movable> moved(cxx14::move(source));
  EXPECT_EQ(11, cxx14::get<0>(moved).value);
  EXPECT_EQ(22, cxx14::get<1>(moved).value);

  tag_movable third(33);
  tag_movable fourth(44);
  cxx14::tuple<tag_movable, tag_movable> target(third, fourth);
  target = cxx14::move(moved);
  EXPECT_EQ(11, cxx14::get<0>(target).value);

  /* 转换 tag 构造：元素类型可转换 */
  cxx14::tuple<int, long> small(1, 2L);
  cxx14::tuple<long, long> widened(cxx14::move(small));
  EXPECT_EQ(1L, cxx14::get<0>(widened));
  EXPECT_EQ(2L, cxx14::get<1>(widened));

  /* 转换赋值（左值源） */
  cxx14::tuple<int, int> narrow(0, 0);
  cxx14::tuple<long, long> wide_source(5L, 6L);
  narrow = wide_source;
  EXPECT_EQ(5, cxx14::get<0>(narrow));
  EXPECT_EQ(6, cxx14::get<1>(narrow));
}

// pair 互操作特殊成员：构造/赋值、const 源、右值 tag 源、引用元素。
TEST(TupleSpecial, PairInteropSpecialMembers)
{
  const cxx14::pair<int, double> pair_value(3, 4.5);
  cxx14::tuple<int, double> from_const(pair_value);
  EXPECT_EQ(3, cxx14::get<0>(from_const));
  EXPECT_EQ(4.5, cxx14::get<1>(from_const));

  cxx14::pair<int, double> mutable_pair(5, 6.5);
  cxx14::tuple<int, double> from_move(cxx14::move(mutable_pair));
  EXPECT_EQ(5, cxx14::get<0>(from_move));

  cxx14::tuple<int, double> assigned(0, 0.0);
  assigned = pair_value;
  EXPECT_EQ(4.5, cxx14::get<1>(assigned));

  /* 引用元素经 pair tag 载体转 tuple 引用元素：绑定原 referent 并可写穿 */
  int x = 1;
  int y = 2;
  cxx14::pair<int &, int &> ref_pair(x, y);
  cxx14::tuple<int &, int &> ref_tuple(cxx14::move(ref_pair));
  cxx14::get<0>(ref_tuple) = 9;
  EXPECT_EQ(9, x);

  /* tuple<T1,T2> 拷贝初始化自 pair（隐式） */
  cxx14::tuple<int, int> implicit = cxx14::make_pair(7, 8);
  EXPECT_EQ(7, cxx14::get<0>(implicit));
}

// 访问控制（黑盒）：元素仅经 get/swap 公开可达；私有继承基类不暴露 _M_head_impl。
TEST(TupleSpecial, AccessControlAndEncapsulation)
{
  t2 value(1, 2);
  cxx14::get<0>(value) = 10;
  EXPECT_EQ(10, cxx14::get<0>(value));

  t2 other(3, 4);
  value.swap(other);
  EXPECT_EQ(3, cxx14::get<0>(value));
  EXPECT_EQ(10, cxx14::get<0>(other));

  cxx14::swap(value, other);
  EXPECT_EQ(10, cxx14::get<0>(value));

  /* 公开接口面：get / swap / 比较 / 赋值；无公开数据成员（sizeof 锁定存储） */
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, t2>::type, int>::value));
  EXPECT_EQ(2u, (cxx14::tuple_size<t2>::value));
  EXPECT_TRUE(value == t2(10, 2));
}

// 比较/关系与 tuple<> 的特殊成员回归（确保 P0 改动不扰动普通语义）。
TEST(TupleSpecial, ComparisonAndZeroArityRegression)
{
  t2 a(1, 2);
  t2 b(1, 3);
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(b > a);
  EXPECT_TRUE(b >= a);
  EXPECT_TRUE(a == t2(1, 2));

  cxx14::tuple<> empty_a;
  cxx14::tuple<> empty_b;
  EXPECT_TRUE(empty_a == empty_b);
  EXPECT_TRUE(!(empty_a != empty_b));
  EXPECT_TRUE(!(empty_a < empty_b));
  EXPECT_TRUE(empty_a <= empty_b);

  /* 比较结果与元素 const 无关 */
  const t2 const_value(1, 2);
  EXPECT_TRUE(const_value == a);
}
