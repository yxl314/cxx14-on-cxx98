// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace {

template <typename Tag>
void expect_empty_literal_tag()
{
  static_assert(std::is_empty<Tag>::value, "tag 必须为空类型");
  static_assert(std::is_trivial<Tag>::value, "tag 必须为 trivial 类型");
  static_assert(std::is_standard_layout<Tag>::value, "tag 必须为 standard-layout");
  static_assert(std::is_literal_type<Tag>::value, "tag 必须为 literal 类型");
  static_assert(!std::is_final<Tag>::value, "tag 不得为 final");
  static_assert(!std::is_polymorphic<Tag>::value, "tag 不得为多态类型");
  static_assert(!std::has_virtual_destructor<Tag>::value, "tag 不得有虚析构");
  EXPECT_EQ(1u, sizeof(Tag));
  EXPECT_EQ(1u, alignof(Tag));
}

template <typename Adapter>
void expect_value_semantics_adapter()
{
  static_assert(std::is_standard_layout<Adapter>::value, "适配器必须为 standard-layout");
  static_assert(std::is_copy_constructible<Adapter>::value, "适配器必须可拷贝构造");
  static_assert(std::is_copy_assignable<Adapter>::value, "适配器必须可拷贝赋值");
  static_assert(!std::is_final<Adapter>::value, "适配器不得为 final");
  static_assert(!std::is_polymorphic<Adapter>::value, "适配器不得为多态类型");
  static_assert(!std::has_virtual_destructor<Adapter>::value, "适配器不得有虚析构");
}

}

TEST(IteratorCxx14TypeAttributes, TagsAreEmptyTrivialStandardLayoutLiteral)
{
  expect_empty_literal_tag<cxx14::input_iterator_tag>();
  expect_empty_literal_tag<cxx14::output_iterator_tag>();
  expect_empty_literal_tag<cxx14::forward_iterator_tag>();
  expect_empty_literal_tag<cxx14::bidirectional_iterator_tag>();
  expect_empty_literal_tag<cxx14::random_access_iterator_tag>();
}

TEST(IteratorCxx14TypeAttributes, AdaptersKeepValueSemanticsTraits)
{
  expect_value_semantics_adapter<cxx14::reverse_iterator<int*> >();
  expect_value_semantics_adapter<cxx14::move_iterator<int*> >();
  expect_value_semantics_adapter<cxx14::back_insert_iterator<std::vector<int> > >();
  expect_value_semantics_adapter<cxx14::front_insert_iterator<std::vector<int> > >();
  expect_value_semantics_adapter<cxx14::insert_iterator<std::vector<int> > >();
  expect_value_semantics_adapter<cxx14::istream_iterator<int> >();
  expect_value_semantics_adapter<cxx14::ostream_iterator<int> >();
  expect_value_semantics_adapter<cxx14::istreambuf_iterator<char> >();
  expect_value_semantics_adapter<cxx14::ostreambuf_iterator<char> >();

  static_assert(sizeof(cxx14::reverse_iterator<int*>) == sizeof(int*),
                "reverse_iterator 只保存底层迭代器");
  static_assert(alignof(cxx14::reverse_iterator<int*>) == alignof(int*),
                "reverse_iterator 对齐等于所存迭代器");
  static_assert(sizeof(cxx14::move_iterator<int*>) == sizeof(int*),
                "move_iterator 只保存底层迭代器");
  static_assert(alignof(cxx14::move_iterator<int*>) == alignof(int*),
                "move_iterator 对齐等于所存迭代器");

  EXPECT_EQ(alignof(int*), alignof(cxx14::istream_iterator<int>));
  EXPECT_EQ(alignof(int*), alignof(cxx14::ostream_iterator<int>));
  EXPECT_EQ(alignof(void*), alignof(cxx14::insert_iterator<std::vector<int> >));
  EXPECT_EQ(alignof(char*), alignof(cxx14::istreambuf_iterator<char>));
  EXPECT_EQ(alignof(char*), alignof(cxx14::ostreambuf_iterator<char>));

  expect_empty_literal_tag<cxx14::iterator_traits<int*> >();
  expect_empty_literal_tag<cxx14::iterator_traits<const int*> >();
}

TEST(IteratorCxx14TypeAttributes, MutableCacheMembersKeepConstStreambufIteratorUsable)
{
  std::istringstream input("AB");
  const cxx14::istreambuf_iterator<char> first(input);
  const cxx14::istreambuf_iterator<char> last;

  EXPECT_EQ('A', *first);
  EXPECT_EQ('A', *first);
  EXPECT_FALSE(first.equal(last));
  EXPECT_TRUE(last.equal(last));

  const cxx14::istreambuf_iterator<char> first_copy(first);
  EXPECT_TRUE(first_copy.equal(first));
  EXPECT_FALSE(first_copy.equal(last));

  cxx14::istreambuf_iterator<char> scan(input);
  EXPECT_EQ('A', *scan);
  ++scan;
  EXPECT_EQ('B', *scan);
  EXPECT_FALSE(scan.equal(last));
  EXPECT_EQ('B', *scan);

  const cxx14::istreambuf_iterator<char> scan_copy(scan);
  EXPECT_TRUE(scan_copy.equal(scan));
}
