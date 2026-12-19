// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：move_iterator / make_move_iterator（契约驱动，从
// docs/test-contract/iterator.md 的 A/B 契约行出发）。
//
// 契约行：#21（类型/base/构造/算术/比较 + B 类 reference 载体）、
//          #22（const 类引用保留 const；1.1.1 由“tag<T> 去 cv”修复）、
//          #23（make_move_iterator）。
// 只使用公开接口：<cxx14/iterator/iterator.hpp>、<cxx14/move/move.hpp>、
// <cxx14/type_traits/type_traits.hpp>。
// 无平台/编译器分支：引用形态用 cxx14::is_same 断言，移动语义用 tag<T> 载体
// （C++14 T&& 的 C++98 替换形态）在运行期验证。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/iterator/support_iterator_fixtures.hpp"

// CONTRACT: iterator:21
TEST(MoveIterator, TypedefsAndConstruction)
{
  // 普通类类型迭代器：reference = tag<T>（B 类载体），pointer = 底层迭代器。
  typedef cxx14::move_iterator<iterator_test_support::movable*> move_type;
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_type,
                              iterator_test_support::movable*>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::value_type,
                              iterator_test_support::movable>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::pointer,
                              iterator_test_support::movable*>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::reference,
                              cxx14::tag<iterator_test_support::movable> >::value));

  // 非类类型：reference = value_type（C++14 T&& 对非类类型即 T）。
  typedef cxx14::move_iterator<int*> int_move_type;
  EXPECT_TRUE((cxx14::is_same<int_move_type::reference, int>::value));
  EXPECT_TRUE((cxx14::is_same<int_move_type::value_type, int>::value));

  iterator_test_support::movable values[3];
  values[0].value = 1;
  values[1].value = 2;
  values[2].value = 3;

  // 默认构造：底层迭代器值初始化。
  move_type default_constructed;
  EXPECT_TRUE(default_constructed.base() == 0);

  // 显式构造 + base()。
  move_type first(values);
  EXPECT_TRUE(first.base() == values);

  // 模板跨类型构造（底层指针可隐式转换）。
  cxx14::move_iterator<const iterator_test_support::movable*> const_first(first);
  EXPECT_TRUE(const_first.base() == values);
  cxx14::move_iterator<int*> int_first(0);
  cxx14::move_iterator<const int*> const_int_first(int_first);
  EXPECT_TRUE(const_int_first.base() == 0);
}

// CONTRACT: iterator:21
TEST(MoveIterator, TagMoveSemantics)
{
  iterator_test_support::movable values[3];
  values[0].value = 1;
  values[1].value = 2;
  values[2].value = 3;

  // 类类型解引用返回 tag<T>：可用 C++98 的 tag 移动构造消费，源被搬空。
  cxx14::move_iterator<iterator_test_support::movable*> first(values);
  EXPECT_EQ(values, first.base());
  EXPECT_TRUE(first.operator->() == values);
  iterator_test_support::movable consumed(*first);
  EXPECT_EQ(1, consumed.value);
  EXPECT_EQ(-1, values[0].value);

  // 非类类型解引用返回 T（按值）。数组留出两侧余量，避免越界指针算术。
  int numbers[4] = {10, 20, 30, 40};
  cxx14::move_iterator<int*> number_first(numbers + 1);
  EXPECT_EQ(20, *number_first);
  EXPECT_TRUE(number_first.operator->() == numbers + 1);

  // ++ / ++(int) / -- / --(int)。
  cxx14::move_iterator<int*> steps(numbers + 1);
  EXPECT_TRUE((++steps).base() == numbers + 2);
  cxx14::move_iterator<int*> post_increment = steps++;
  EXPECT_TRUE(post_increment.base() == numbers + 2);
  EXPECT_TRUE(steps.base() == numbers + 3);
  cxx14::move_iterator<int*> post_decrement = steps--;
  EXPECT_TRUE(post_decrement.base() == numbers + 3);
  EXPECT_TRUE(steps.base() == numbers + 2);
  EXPECT_TRUE((--steps).base() == numbers + 1);

  // + / += / - / -= / []（方向与底层迭代器一致）。
  EXPECT_TRUE((number_first + 2).base() == numbers + 3);
  EXPECT_TRUE((number_first - 1).base() == numbers);
  cxx14::move_iterator<int*> compound(numbers + 1);
  compound += 2;
  EXPECT_TRUE(compound.base() == numbers + 3);
  compound -= 1;
  EXPECT_TRUE(compound.base() == numbers + 2);
  EXPECT_EQ(30, number_first[1]);
  EXPECT_EQ(40, number_first[2]);
}

// CONTRACT: iterator:21
TEST(MoveIterator, ProxyReferencePreserved)
{
  // 代理引用迭代器（reference 是值类型）：move_iterator 原样保留代理，不退化成
  // value_type（BUG-ITERATOR-004 回归），写穿透仍可用。
  typedef cxx14::move_iterator<iterator_test_support::proxy_iterator> move_type;
  EXPECT_TRUE((cxx14::is_same<move_type::reference,
                              iterator_test_support::proxy_reference>::value));
  EXPECT_FALSE((cxx14::is_reference<move_type::reference>::value));

  int numbers[3] = {1, 2, 3};
  const iterator_test_support::proxy_iterator proxy_first(numbers);
  move_type first(proxy_first);
  *first = 5;                                  // 经代理写穿透
  EXPECT_EQ(5, numbers[0]);
  first[1] = 6;                                // 代理 operator[] 写穿透
  EXPECT_EQ(6, numbers[1]);

  iterator_test_support::proxy_reference reference = *first;
  reference = 7;
  EXPECT_EQ(7, numbers[0]);
  EXPECT_EQ(7, first[0].get());
}

// CONTRACT: iterator:21
TEST(MoveIterator, ComparisonsSameAndCrossType)
{
  int numbers[5] = {0, 1, 2, 3, 4};

  cxx14::move_iterator<int*> low(numbers + 2);
  cxx14::move_iterator<int*> high(numbers + 4);
  // 同类型重载全套比较 + 差。
  cxx14::move_iterator<int*> low_copy(numbers + 2);
  EXPECT_TRUE(low == low_copy);
  EXPECT_FALSE(low == high);
  EXPECT_TRUE(low != high);
  EXPECT_TRUE(low < high);
  EXPECT_TRUE(high > low);
  EXPECT_TRUE(low <= high);
  EXPECT_TRUE(high >= low);
  EXPECT_TRUE(low <= low_copy);
  EXPECT_TRUE(low >= low_copy);
  EXPECT_EQ(2, high - low);
  EXPECT_EQ(-2, low - high);

  // 跨类型（const）比较 + 差：走双类型重载。
  cxx14::move_iterator<const int*> const_low(low);
  cxx14::move_iterator<const int*> const_high(high);
  EXPECT_TRUE(const_low == low);
  EXPECT_TRUE(low == const_low);
  EXPECT_FALSE(const_low == high);
  EXPECT_TRUE(const_low != high);
  EXPECT_TRUE(const_low < high);
  EXPECT_TRUE(high > const_low);
  EXPECT_TRUE(const_low <= high);
  EXPECT_TRUE(high >= const_low);
  EXPECT_EQ(2, const_high - low);
  EXPECT_EQ(-2, const_low - high);

  // 混合类型 operator+ 左侧消费（n + r）。
  EXPECT_EQ(numbers + 3, (1 + low).base());
  EXPECT_EQ(numbers + 1, (-1 + low).base());
}

// CONTRACT: iterator:22
// CONTRACT: iterator:23
TEST(MoveIterator, MakeMoveIteratorAndKnownBoundary)
{
  int numbers[3] = {10, 20, 30};
  cxx14::move_iterator<int*> made = cxx14::make_move_iterator(numbers + 1);
  EXPECT_TRUE(made.base() == numbers + 1);
  EXPECT_EQ(20, *made);

  iterator_test_support::movable values[2];
  values[0].value = 4;
  values[1].value = 5;
  cxx14::move_iterator<iterator_test_support::movable*> made_movable =
    cxx14::make_move_iterator(values);
  EXPECT_TRUE(made_movable.base() == values);
  iterator_test_support::movable consumed(*made_movable);
  EXPECT_EQ(4, consumed.value);
  EXPECT_EQ(-1, values[0].value);

  // #22（1.1.1 修复）：const 限定的类引用保留原 cv 引用形态，reference 是
  // const T&（C++14 对应 const T&&），因此 const_iterator / const 类指针可正常
  // 解引用；消费端按 move() 的 const 降级入口走拷贝（源对象不被搬空）。
  typedef cxx14::move_iterator<const iterator_test_support::movable*>
    const_move_type;
  EXPECT_TRUE((cxx14::is_same<const_move_type::value_type,
                              iterator_test_support::movable>::value));
  EXPECT_TRUE((cxx14::is_same<const_move_type::reference,
                              const iterator_test_support::movable&>::value));

  // const 非类类型则映射回非 const 的 value_type。
  typedef cxx14::move_iterator<const int*> const_int_move_type;
  EXPECT_TRUE((cxx14::is_same<const_int_move_type::reference, int>::value));
}
