// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：迭代器/代理的左值右值解引用与引用边界
// （1.1.2 ref 限定轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.2/iterator.md）：
//   * move_iterator 的数组引用：C++14 reference = T(&&)[N]；C++98 保留 T(&)[N]，
//     operator*/operator[] 可实例化且可写穿（1.1.2 P0 回归：修前按值映射为数组类型
//     → 「函数返回数组」硬错误）；
//   * move_iterator 的 const/volatile 数组引用：cv 保留、可解引用；
//   * move_iterator 的函数引用：C++14 reference = R(&&)(Args)，C++98 保留 R(&)(Args)；
//   * reverse_iterator<move_iterator<row*>> 组合：reference = row&，operator* /
//     operator-> 可用（修前同样因数组返回类型硬错误）；
//   * 左值/右值解引用边界：普通/反向迭代器解引用为左值引用；move_iterator 非类元素
//     为值（C++14 T&& 的 C++98 拷贝降级载体）；代理引用为代理值类型且写穿透保持；
//   * ref-qualified 成员边界：C++14 迭代器类成员无 `&`/`&&` 限定，临时（右值）对象
//     可调用 const/非 const 成员（cxx14 同样无 ref 限定）。
//
// 契约行：iterator #12/#13/#15/#16（reverse_iterator）、#17/#18（get 无关，占位不标）、
// #21（move_iterator reference 载体）、#22（const 类引用边界）、#37（适配器五件套）。
// 仅使用公开聚合头 <cxx14/iterator/iterator.hpp>、<cxx14/move/move.hpp>、
// <cxx14/type_traits/type_traits.hpp> 与宿主 C++98 标准库；无平台/编译器/标准分支。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <sstream>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{

// 数组引用边界：iterator 元素类型是「长度为 3 的 int 数组」。
typedef int ref_boundary_row[3];

// 函数引用边界：迭代器的 reference 是函数引用（C++14 move_iterator 返回
// R(&&)(Args)，C++98 保留 R(&)(Args)）。
void ref_boundary_function() {}

class function_reference_iterator
{
public:
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef void value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef void (*pointer)();
  typedef void (&reference)();

  function_reference_iterator() {}

  reference operator*() const { return ref_boundary_function; }
  pointer operator->() const { return &ref_boundary_function; }

  function_reference_iterator &operator++() { return *this; }
  function_reference_iterator operator++(int) { return *this; }
  function_reference_iterator &operator--() { return *this; }
  function_reference_iterator operator--(int) { return *this; }
  bool operator==(const function_reference_iterator &) const { return true; }
  bool operator!=(const function_reference_iterator &) const { return false; }
};

} // namespace

// CONTRACT: iterator:21
TEST(RefBoundary, MoveIteratorArrayReference)
{
  ref_boundary_row rows[2] = {{1, 2, 3}, {4, 5, 6}};

  typedef cxx14::move_iterator<ref_boundary_row *> move_row;
  // 1.1.2 P0 回归：reference 必须是有意义的引用类型（C++14 为 row&&；C++98 载体
  // 为 row&），而不是裸数组类型 row[3]（修前 operator*/operator[] 硬错误）。
  EXPECT_TRUE((cxx14::is_same<move_row::reference, ref_boundary_row &>::value));

  move_row first(rows);
  ref_boundary_row &row0 = *first;
  EXPECT_TRUE(&row0 == rows);
  EXPECT_EQ(1, row0[0]);
  EXPECT_EQ(3, row0[2]);

  // 解引用写穿到底层数组元素。
  (*first)[1] = 20;
  EXPECT_EQ(20, rows[0][1]);

  // operator[] 返回第 n 个元素的数组引用。
  ref_boundary_row &row1 = first[1];
  EXPECT_TRUE(&row1 == rows + 1);
  EXPECT_EQ(6, row1[2]);

  // base() / operator->()：pointer = 底层迭代器（DR 680）。
  EXPECT_TRUE(first.base() == rows);
  EXPECT_TRUE(first.operator->() == rows);
}

// CONTRACT: iterator:21
// CONTRACT: iterator:22
TEST(RefBoundary, MoveIteratorCvArrayReference)
{
  ref_boundary_row rows[2] = {{1, 2, 3}, {4, 5, 6}};

  // const 数组引用：cv 保留（C++14 reference = const row&&）。
  const ref_boundary_row *const_rows = rows;
  typedef cxx14::move_iterator<const ref_boundary_row *> const_move_row;
  EXPECT_TRUE(
    (cxx14::is_same<const_move_row::reference,
                    const ref_boundary_row &>::value));
  const_move_row cfirst(const_rows);
  const ref_boundary_row &const_row0 = *cfirst;
  EXPECT_TRUE(&const_row0 == const_rows);
  EXPECT_EQ(1, const_row0[0]);
  const ref_boundary_row &const_row1 = cfirst[1];
  EXPECT_TRUE(&const_row1 == const_rows + 1);

  // volatile 数组引用：表达式可形成（不可被普通拷贝消费，与 C++14 volatile 右值
  // 引用「只能形成、搬不动」的边界一致）。
  volatile ref_boundary_row volatile_row;
  volatile_row[0] = 7;
  typedef cxx14::move_iterator<volatile ref_boundary_row *> volatile_move_row;
  EXPECT_TRUE(
    (cxx14::is_same<volatile_move_row::reference,
                    volatile ref_boundary_row &>::value));
  volatile_move_row vfirst(&volatile_row);
  volatile ref_boundary_row &volatile_ref = *vfirst;
  EXPECT_TRUE(&volatile_ref == &volatile_row);
}

// CONTRACT: iterator:21
TEST(RefBoundary, MoveIteratorFunctionReference)
{
  typedef cxx14::move_iterator<function_reference_iterator> move_function;
  // C++14 reference = void(&&)()；C++98 保留函数左值引用 void(&)()。
  EXPECT_TRUE((cxx14::is_same<move_function::reference,
                              void (&)()>::value));

  move_function first;
  void (&function_ref)() = *first;
  EXPECT_TRUE(&function_ref == &ref_boundary_function);

  // 函数引用经 move_iterator 解引用可正常调用。
  function_ref();
  EXPECT_TRUE((*first, true));
}

// CONTRACT: iterator:12
// CONTRACT: iterator:13
// CONTRACT: iterator:15
TEST(RefBoundary, ReverseIteratorOverArrayAndMoveIterator)
{
  ref_boundary_row rows[4] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {9, 10, 11}};

  // reverse_iterator<row*>：底层 reference 本来就是 row&，原本可用（回归锁定）。
  cxx14::reverse_iterator<ref_boundary_row *> reverse(rows + 4);
  ref_boundary_row &last_row = *reverse;
  EXPECT_TRUE(&last_row == rows + 3);
  EXPECT_EQ(9, last_row[0]);
  EXPECT_TRUE(reverse.operator->() == rows + 3);
  ref_boundary_row &previous_row = reverse[1];
  EXPECT_TRUE(&previous_row == rows + 2);

  // reverse_iterator<move_iterator<row*>>：1.1.2 修复后可组合（reference = row&，
  // 解引用/箭头均可用；修前 move_iterator reference 为数组类型 → 硬错误）。
  typedef cxx14::reverse_iterator<cxx14::move_iterator<ref_boundary_row *> >
    composed_reverse;
  EXPECT_TRUE((cxx14::is_same<composed_reverse::reference,
                              ref_boundary_row &>::value));
  composed_reverse reverse_move(cxx14::move_iterator<ref_boundary_row *>(rows + 4));
  ref_boundary_row &composed_last = *reverse_move;
  EXPECT_TRUE(&composed_last == rows + 3);
  EXPECT_EQ(9, composed_last[0]);
  EXPECT_TRUE(reverse_move.operator->() == rows + 3);
}

// CONTRACT: iterator:12
// CONTRACT: iterator:21
TEST(RefBoundary, DereferenceValueCategoryBoundary)
{
  int values[4] = {1, 2, 3, 4};

  // 普通指针 / reverse_iterator：解引用是左值引用，可绑定非 const 引用。
  int *pointer = values;
  int &plain_lvalue = *pointer;
  EXPECT_EQ(1, plain_lvalue);

  cxx14::reverse_iterator<int *> reverse(values + 4);
  int &reverse_lvalue = *reverse;
  EXPECT_EQ(4, reverse_lvalue);
  int &reverse_subscript_lvalue = reverse[1];
  EXPECT_EQ(3, reverse_subscript_lvalue);

  // move_iterator 非类元素：解引用为值（C++14 T&& 的 C++98「移动即拷贝」载体），
  // 可读、可绑定 const 引用，不要求可变左值。
  cxx14::move_iterator<int *> move_first(values);
  int moved_value = *move_first;
  const int &moved_const_ref = *move_first;
  EXPECT_EQ(1, moved_value);
  EXPECT_EQ(1, moved_const_ref);
  int moved_subscript = move_first[2];
  EXPECT_EQ(3, moved_subscript);

  // 代理引用：解引用为代理值类型（prvalue），写穿透与读回均保持。
  int proxy_values[2] = {10, 20};
  iterator_test_support::proxy_iterator proxy_first(proxy_values);
  cxx14::move_iterator<iterator_test_support::proxy_iterator> proxy_move(
    proxy_first);
  *proxy_move = 11;
  EXPECT_EQ(11, proxy_values[0]);
  iterator_test_support::proxy_reference proxy_copy = *proxy_move;
  EXPECT_EQ(11, proxy_copy.get());

  iterator_test_support::proxy_iterator proxy_last(proxy_values + 2);
  cxx14::reverse_iterator<iterator_test_support::proxy_iterator> proxy_reverse(
    proxy_last);
  *proxy_reverse = 21;
  EXPECT_EQ(21, proxy_values[1]);
}

// CONTRACT: iterator:21
// CONTRACT: iterator:37
TEST(RefBoundary, RefQualifiedMemberBoundary)
{
  int values[4] = {1, 2, 3, 4};

  // C++14 迭代器类的成员函数没有 `&` / `&&` ref 限定：临时（右值）对象同样可调用
  // const 成员。若误加 `&` 限定，下面的临时对象调用会编译失败。
  EXPECT_TRUE(cxx14::reverse_iterator<int *>(values + 4).base() == values + 4);
  EXPECT_EQ(4, *cxx14::reverse_iterator<int *>(values + 4));
  EXPECT_TRUE(cxx14::move_iterator<int *>(values).base() == values);
  EXPECT_EQ(1, *cxx14::move_iterator<int *>(values));
  EXPECT_TRUE(cxx14::move_iterator<int *>(values).operator->() == values);

  // 插入/流迭代器的非 const 成员在临时对象上同样可调用（无 ref 限定）。
  std::vector<int> container;
  *cxx14::back_inserter(container) = 5;
  EXPECT_EQ(static_cast<cxx14::size_t>(1), container.size());
  EXPECT_EQ(5, container[0]);

  std::ostringstream output;
  EXPECT_FALSE(cxx14::ostreambuf_iterator<char>(output).failed());

  std::istringstream input("7");
  const char stream_char = *cxx14::istreambuf_iterator<char>(input);
  EXPECT_EQ('7', stream_char);
}
