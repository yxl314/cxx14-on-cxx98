// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 1.1.10 类型属性审计：标签/适配器的类型属性与数据成员属性。
//
// 契约行：#5（iterator tag 为空、trivial、standard-layout、literal 类型，
//          无 final/多态/虚析构）、#45（成员-only range 返回类型精确化）、
//          #2（iterator 适配器保持值语义与 standard-layout）。
// 只使用公开接口与宿主标准库；无平台/编译器/标准宏与条件编译。
//
// 数据成员属性（`istreambuf_iterator` 的 `mutable streambuf_type* _M_sbuf;`
// 与 `mutable int_type _M_c;`，契约 #13 B9 边界）通过 const 迭代器解引用与
// 比较的缓存行为锁定：const 成员函数 `operator*() const` / `equal() const`
// 经 `_M_get() const` 修改缓存，只有 mutable 成员才能在 const 对象上工作。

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

}  // namespace

// CONTRACT: iterator:46
TEST(IteratorCxx14TypeAttributes, TagsAreEmptyTrivialStandardLayoutLiteral)
{
  expect_empty_literal_tag<cxx14::input_iterator_tag>();
  expect_empty_literal_tag<cxx14::output_iterator_tag>();
  expect_empty_literal_tag<cxx14::forward_iterator_tag>();
  expect_empty_literal_tag<cxx14::bidirectional_iterator_tag>();
  expect_empty_literal_tag<cxx14::random_access_iterator_tag>();
}

// CONTRACT: iterator:46
// CONTRACT: iterator:37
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

  // 单成员适配器：大小与对齐等于所存迭代器。
  static_assert(sizeof(cxx14::reverse_iterator<int*>) == sizeof(int*),
                "reverse_iterator 只保存底层迭代器");
  static_assert(alignof(cxx14::reverse_iterator<int*>) == alignof(int*),
                "reverse_iterator 对齐等于所存迭代器");
  static_assert(sizeof(cxx14::move_iterator<int*>) == sizeof(int*),
                "move_iterator 只保存底层迭代器");
  static_assert(alignof(cxx14::move_iterator<int*>) == alignof(int*),
                "move_iterator 对齐等于所存迭代器");

  // 含指针成员的流适配器：对齐不超过指针自然对齐（不引入 over-aligned）。
  EXPECT_EQ(alignof(int*), alignof(cxx14::istream_iterator<int>));
  EXPECT_EQ(alignof(int*), alignof(cxx14::ostream_iterator<int>));
  EXPECT_EQ(alignof(void*), alignof(cxx14::insert_iterator<std::vector<int> >));
  EXPECT_EQ(alignof(char*), alignof(cxx14::istreambuf_iterator<char>));
  EXPECT_EQ(alignof(char*), alignof(cxx14::ostreambuf_iterator<char>));

  // 标签级 iterator_traits 特化同样保持空类型属性（#5）。
  expect_empty_literal_tag<cxx14::iterator_traits<int*> >();
  expect_empty_literal_tag<cxx14::iterator_traits<const int*> >();
}

// CONTRACT: iterator:46
// CONTRACT: iterator:26
TEST(IteratorCxx14TypeAttributes, MutableCacheMembersKeepConstStreambufIteratorUsable)
{
  std::istringstream input("AB");
  const cxx14::istreambuf_iterator<char> first(input);
  const cxx14::istreambuf_iterator<char> last;

  // const 对象上的 operator* / equal 通过 mutable 缓存成员修改状态。
  EXPECT_EQ('A', *first);
  EXPECT_EQ('A', *first);
  EXPECT_FALSE(first.equal(last));
  EXPECT_TRUE(last.equal(last));

  const cxx14::istreambuf_iterator<char> first_copy(first);
  EXPECT_TRUE(first_copy.equal(first));
  EXPECT_FALSE(first_copy.equal(last));

  // 非 const 对象经历扫描与状态更新后与 const 对象一致比较。
  cxx14::istreambuf_iterator<char> scan(input);
  EXPECT_EQ('A', *scan);
  ++scan;
  EXPECT_EQ('B', *scan);
  EXPECT_FALSE(scan.equal(last));
  EXPECT_EQ('B', *scan);

  const cxx14::istreambuf_iterator<char> scan_copy(scan);
  EXPECT_TRUE(scan_copy.equal(scan));
}
