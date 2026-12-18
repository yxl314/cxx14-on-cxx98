// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：const / volatile 属性与 const_iterator、const 对象可用性
// （1.1.1 const-volatile-mutable 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.1/iterator.md）：
//   * const 对象调用 const 成员（reverse_iterator / move_iterator / 流迭代器）；
//   * const 类引用在 move_iterator 中的 const 传播（1.1.1 P0 修复：const_iterator
//     与 const 类指针可解引用，消费端按 move() 的 const 降级入口走拷贝）；
//   * volatile 类引用的 move_iterator 返回形态（表达式可形成，不静默搬空）；
//   * 代理引用（reference 为非引用值类型）在 move_iterator / reverse_iterator 中的
//     const 传播与写穿透；
//   * iterator_traits 的 const / volatile / const volatile 指针偏特化与
//     const_iterator 五件套转发。
//
// 契约行：iterator #7/#8（指针 / const 指针偏特化）、#12–#16（reverse_iterator
// const 方向）、#21/#22（move_iterator reference 载体）。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <sstream>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

// CONTRACT: iterator:12
// CONTRACT: iterator:21
TEST(ConstQualifier, ConstObjectConstMembers)
{
  int values[3] = {10, 20, 30};

  // const reverse_iterator 对象：const 成员（*、->、[]、base）全部可用；
  // operator* 返回底层引用，const 对象不把元素解成 const（C++14 同语义）。
  const cxx14::reverse_iterator<int*> reverse_first(values + 3);
  EXPECT_EQ(30, *reverse_first);
  EXPECT_TRUE(reverse_first.operator->() == values + 2);
  EXPECT_EQ(20, reverse_first[1]);
  EXPECT_TRUE(reverse_first.base() == values + 3);

  // const move_iterator 对象：const 成员可用；类元素仍可经 tag<T> 被搬空。
  const cxx14::move_iterator<int*> move_first(values);
  EXPECT_EQ(10, *move_first);
  EXPECT_TRUE(move_first.operator->() == values);
  EXPECT_EQ(30, move_first[2]);
  EXPECT_TRUE(move_first.base() == values);

  // const 对象的 operator* 仍返回非 const 引用（C++14 同语义，写穿透保持）。
  *reverse_first = 42;
  EXPECT_EQ(42, values[2]);

  iterator_test_support::movable class_values[2];
  class_values[0].value = 4;
  const cxx14::move_iterator<iterator_test_support::movable*> class_first(
    class_values);
  iterator_test_support::movable consumed(*class_first);
  EXPECT_EQ(4, consumed.value);
  EXPECT_EQ(-1, class_values[0].value);

  // 流迭代器 const 对象：解引用 / 相等比较 / 失败状态都是 const 成员。
  std::istringstream input("42 43");
  const cxx14::istream_iterator<int> input_first(input);
  EXPECT_EQ(42, *input_first);
  cxx14::istream_iterator<int> input_advanced(input_first);
  ++input_advanced;
  const cxx14::istream_iterator<int> input_second(input_advanced);
  EXPECT_EQ(43, *input_second);

  std::istringstream input_buffer("Z");
  const cxx14::istreambuf_iterator<char> buffer_first(input_buffer);
  EXPECT_EQ('Z', *buffer_first);
  EXPECT_TRUE(buffer_first.equal(buffer_first));

  std::ostringstream output;
  const cxx14::ostreambuf_iterator<char> output_first(output);
  EXPECT_FALSE(output_first.failed());
}

// CONTRACT: iterator:22
TEST(ConstQualifier, MoveIteratorConstClassReferences)
{
  // 1.1.1 P0 回归：const 类指针的 reference 保留 const（C++14 对应 const T&&），
  // 可解引用 / 下标；消费端走拷贝，源对象不被搬空。
  iterator_test_support::movable values[2];
  values[0].value = 7;
  values[1].value = 8;
  const iterator_test_support::movable* const_base = values;

  typedef cxx14::move_iterator<const iterator_test_support::movable*> const_move;
  EXPECT_TRUE((cxx14::is_same<const_move::reference,
                              const iterator_test_support::movable&>::value));
  const_move first(const_base);
  EXPECT_EQ(7, (*first).value);
  EXPECT_EQ(8, first[1].value);
  iterator_test_support::movable copied(*first);
  EXPECT_EQ(7, copied.value);
  EXPECT_EQ(7, values[0].value);   // 拷贝消费，不搬空 const 源

  // const_iterator（宿主 std::vector 的 const_iterator）：reference = const T&。
  std::vector<iterator_test_support::movable> container(2);
  container[0].value = 9;
  container[1].value = 10;
  typedef cxx14::move_iterator<std::vector<iterator_test_support::movable>::
                                 const_iterator> const_iterator_move;
  EXPECT_TRUE((cxx14::is_same<const_iterator_move::reference,
                              const iterator_test_support::movable&>::value));
  const_iterator_move container_first(container.begin());
  EXPECT_EQ(9, (*container_first).value);
  EXPECT_EQ(10, container_first[1].value);
  iterator_test_support::movable container_copy(*container_first);
  EXPECT_EQ(9, container_copy.value);
  EXPECT_EQ(9, container[0].value);

  // volatile 类指针：C++14 reference = volatile T&&，表达式可形成；C++98 保留
  // volatile T&（不可被普通拷贝消费，与 C++14 一致），不得静默搬空。
  volatile iterator_test_support::movable volatile_value;
  volatile iterator_test_support::movable* volatile_base = &volatile_value;
  typedef cxx14::move_iterator<volatile iterator_test_support::movable*>
    volatile_move;
  EXPECT_TRUE((cxx14::is_same<volatile_move::reference,
                              volatile iterator_test_support::movable&>::value));
  volatile_move volatile_first(volatile_base);
  volatile iterator_test_support::movable* deref_address = &*volatile_first;
  EXPECT_TRUE(deref_address == volatile_base);
  volatile iterator_test_support::movable* subscript_address =
    &volatile_first[0];
  EXPECT_TRUE(subscript_address == volatile_base);

  // 非 const 类引用仍走 tag<T> 移动载体（不受本次修复影响）。
  typedef cxx14::move_iterator<iterator_test_support::movable*> mutable_move;
  EXPECT_TRUE((cxx14::is_same<mutable_move::reference,
                              cxx14::tag<iterator_test_support::movable> >::value));
}

// CONTRACT: iterator:12
// CONTRACT: iterator:13
TEST(ConstQualifier, ReverseIteratorConstIterator)
{
  std::vector<iterator_test_support::movable> values(2);
  values[0].value = 1;
  values[1].value = 2;

  typedef cxx14::reverse_iterator<std::vector<iterator_test_support::movable>::
                                    const_iterator> const_reverse;
  EXPECT_TRUE((cxx14::is_same<const_reverse::reference,
                              const iterator_test_support::movable&>::value));
  EXPECT_TRUE((cxx14::is_same<const_reverse::pointer,
                              const iterator_test_support::movable*>::value));
  const const_reverse first(values.end());
  EXPECT_EQ(2, first->value);
  EXPECT_EQ(1, first[1].value);
  const iterator_test_support::movable& element = *first;
  EXPECT_EQ(2, element.value);

  // 跨 const 转换：iterator -> const_iterator 方向可隐式构造。
  cxx14::reverse_iterator<std::vector<iterator_test_support::movable>::iterator>
    mutable_first(values.end());
  const_reverse converted(mutable_first);
  EXPECT_EQ(2, converted->value);

  // const 对象上的比较 / 差也是 const 成员。
  const const_reverse last(values.begin());
  EXPECT_TRUE(first != last);
  EXPECT_EQ(2, last - first);
}

// CONTRACT: iterator:14
// CONTRACT: iterator:21
TEST(ConstQualifier, ProxyReferenceConstPropagation)
{
  int numbers[2] = {1, 2};

  // move_iterator：reference 非引用（代理）时原样保留，不退化成 value_type，
  // 写穿透保持（C++14 conditional 的非引用分支）。
  typedef cxx14::move_iterator<iterator_test_support::proxy_iterator> move_proxy;
  EXPECT_TRUE((cxx14::is_same<move_proxy::reference,
                              iterator_test_support::proxy_reference>::value));
  EXPECT_FALSE((cxx14::is_reference<move_proxy::reference>::value));
  iterator_test_support::proxy_iterator proxy_first(numbers);
  move_proxy move_first(proxy_first);
  *move_first = 5;
  EXPECT_EQ(5, numbers[0]);
  move_first[1] = 6;
  EXPECT_EQ(6, numbers[1]);

  // reverse_iterator：reference 代理同样原样保留，operator* 代理写穿透。
  typedef cxx14::reverse_iterator<iterator_test_support::proxy_iterator>
    reverse_proxy;
  EXPECT_TRUE((cxx14::is_same<reverse_proxy::reference,
                              iterator_test_support::proxy_reference>::value));
  reverse_proxy reverse_first(iterator_test_support::proxy_iterator(numbers + 2));
  *reverse_first = 9;
  EXPECT_EQ(9, numbers[1]);
}

// CONTRACT: iterator:7
// CONTRACT: iterator:8
TEST(ConstQualifier, IteratorTraitsConstVolatile)
{
  // const 指针偏特化：value_type 去 const，pointer / reference 保留 const。
  typedef cxx14::iterator_traits<const int*> const_pointer_traits;
  EXPECT_TRUE((cxx14::is_same<const_pointer_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<const_pointer_traits::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<const_pointer_traits::reference,
                              const int&>::value));

  // volatile 指针：走非 const 的 _Tp* 偏特化（_Tp = volatile int），cv 保留。
  typedef cxx14::iterator_traits<volatile int*> volatile_pointer_traits;
  EXPECT_TRUE((cxx14::is_same<volatile_pointer_traits::value_type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<volatile_pointer_traits::pointer,
                              volatile int*>::value));
  EXPECT_TRUE((cxx14::is_same<volatile_pointer_traits::reference,
                              volatile int&>::value));

  // const volatile 指针：const _Tp* 偏特化（_Tp = volatile int）。
  typedef cxx14::iterator_traits<const volatile int*> cv_pointer_traits;
  EXPECT_TRUE((cxx14::is_same<cv_pointer_traits::value_type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cv_pointer_traits::pointer,
                              const volatile int*>::value));
  EXPECT_TRUE((cxx14::is_same<cv_pointer_traits::reference,
                              const volatile int&>::value));

  // const_iterator 转发：五件套原样保留 const 属性。
  std::vector<iterator_test_support::movable> values(1);
  typedef cxx14::iterator_traits<std::vector<iterator_test_support::movable>::
                                   const_iterator> const_iterator_traits;
  EXPECT_TRUE((cxx14::is_same<const_iterator_traits::value_type,
                              iterator_test_support::movable>::value));
  EXPECT_TRUE((cxx14::is_same<const_iterator_traits::reference,
                              const iterator_test_support::movable&>::value));
  EXPECT_TRUE((cxx14::is_same<const_iterator_traits::pointer,
                              const iterator_test_support::movable*>::value));
}
