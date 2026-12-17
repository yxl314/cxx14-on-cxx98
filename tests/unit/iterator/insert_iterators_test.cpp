// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：插入迭代器（契约驱动，从 docs/test-contract/iterator.md 的
// A/B 契约行出发）。
//
// 契约行：#18（back_insert_iterator/back_inserter）、#19（front_insert_iterator/
//          front_inserter）、#20（insert_iterator/inserter）。
// 只使用公开接口：<cxx14/iterator/iterator.hpp>、<cxx14/move/move.hpp>。
// 容器走“重载了 operator&”的 tag-aware 测试容器：插入迭代器必须绕过用户重载的
// operator& 取真实地址；B 类边界（C++14 T&& 的 C++98 载体）用 tag<T> 载体验证。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/iterator/support_iterator_fixtures.hpp"

// CONTRACT: iterator:18
TEST(InsertIterators, BackInserterWrites)
{
  iterator_test_support::tag_sequence sequence;

  // 前提：容器 operator& 被重载成 0 指针；构造/写入仍必须成功。
  EXPECT_TRUE(sequence.operator&() == 0);

  // 输出迭代器五件套（value_type/difference_type/pointer/reference = void，
  // category = output）。
  typedef cxx14::back_insert_iterator<iterator_test_support::tag_sequence>
    back_type;
  EXPECT_TRUE((cxx14::is_same<back_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::pointer, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::reference, void>::value));

  back_type iterator(sequence);
  *iterator = iterator_test_support::movable(1);   // operator= 调 push_back
  iterator = iterator_test_support::movable(2);
  ASSERT_EQ(2u, sequence.items().size());
  EXPECT_EQ(1, sequence.items()[0].value);
  EXPECT_EQ(2, sequence.items()[1].value);

  // * 与 ++ 返回自身（可链式 `*out++ = v`）。
  EXPECT_TRUE(&*iterator == &iterator);
  EXPECT_TRUE(&(++iterator) == &iterator);
  back_type previous = iterator++;
  *previous = iterator_test_support::movable(3);
  ASSERT_EQ(3u, sequence.items().size());
  EXPECT_EQ(3, sequence.items()[2].value);

  // B 类载体：tag<T> 移动赋值（C++14 T&& 的 C++98 替换形态）。
  iterator_test_support::movable source(7);
  *iterator = cxx14::move(source);
  EXPECT_EQ(7, sequence.items().back().value);
  EXPECT_EQ(-1, source.value);              // 源对象已被搬空
  EXPECT_EQ(1, sequence.tag_back_calls);

  // 工厂函数：back_inserter(cont)。
  back_type made = cxx14::back_inserter(sequence);
  *made = iterator_test_support::movable(8);
  EXPECT_EQ(8, sequence.items().back().value);
}

// CONTRACT: iterator:19
TEST(InsertIterators, FrontInserterWrites)
{
  iterator_test_support::tag_sequence sequence;
  EXPECT_TRUE(sequence.operator&() == 0);

  typedef cxx14::front_insert_iterator<iterator_test_support::tag_sequence>
    front_type;
  EXPECT_TRUE((cxx14::is_same<front_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<front_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<front_type::container_type,
                              iterator_test_support::tag_sequence>::value));

  front_type iterator(sequence);
  *iterator = iterator_test_support::movable(1);
  iterator = iterator_test_support::movable(2);
  *iterator = iterator_test_support::movable(3);
  // push_front 语义：写入顺序与容器顺序相反。
  ASSERT_EQ(3u, sequence.items().size());
  EXPECT_EQ(3, sequence.items()[0].value);
  EXPECT_EQ(2, sequence.items()[1].value);
  EXPECT_EQ(1, sequence.items()[2].value);

  EXPECT_TRUE(&*iterator == &iterator);
  EXPECT_TRUE(&(++iterator) == &iterator);
  front_type previous = iterator++;
  *previous = iterator_test_support::movable(4);
  EXPECT_EQ(4, sequence.items()[0].value);

  // B 类载体：tag<T> 移动赋值。
  iterator_test_support::movable source(9);
  *iterator = cxx14::move(source);
  EXPECT_EQ(9, sequence.items()[0].value);
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(1, sequence.tag_front_calls);

  // 工厂函数：front_inserter(cont)。
  front_type made = cxx14::front_inserter(sequence);
  *made = iterator_test_support::movable(5);
  EXPECT_EQ(5, sequence.items()[0].value);
}

// CONTRACT: iterator:20
TEST(InsertIterators, InsertInserterWrites)
{
  iterator_test_support::tag_sequence sequence;
  EXPECT_TRUE(sequence.operator&() == 0);
  sequence.push_back(iterator_test_support::movable(1));
  sequence.push_back(iterator_test_support::movable(9));

  typedef cxx14::insert_iterator<iterator_test_support::tag_sequence> insert_type;
  EXPECT_TRUE((cxx14::is_same<insert_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::container_type,
                              iterator_test_support::tag_sequence>::value));

  // 固定位置连续插入：每次 operator= 插入后内部迭代器前进，保持写入顺序。
  insert_type iterator(sequence, sequence.items().begin() + 1);
  *iterator = iterator_test_support::movable(2);
  ++iterator;
  *iterator = iterator_test_support::movable(3);
  ASSERT_EQ(4u, sequence.items().size());
  EXPECT_EQ(1, sequence.items()[0].value);
  EXPECT_EQ(2, sequence.items()[1].value);
  EXPECT_EQ(3, sequence.items()[2].value);
  EXPECT_EQ(9, sequence.items()[3].value);

  // * / ++ / ++(int) 均返回自身。
  EXPECT_TRUE(&*iterator == &iterator);
  EXPECT_TRUE(&(++iterator) == &iterator);
  EXPECT_TRUE(&(iterator++) == &iterator);

  // B 类载体：tag<T> 移动赋值在固定位置插入。
  iterator_test_support::movable source(4);
  insert_type tail(sequence, sequence.items().end());
  tail = cxx14::move(source);
  EXPECT_EQ(4, sequence.items().back().value);
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(1, sequence.tag_insert_calls);

  // 工厂函数：inserter(cont, it)。
  insert_type made =
    cxx14::inserter(sequence, sequence.items().begin());
  *made = iterator_test_support::movable(0);
  EXPECT_EQ(0, sequence.items()[0].value);
}
