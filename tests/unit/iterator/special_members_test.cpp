// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：迭代器/适配器特殊成员、delete/default 边界与访问控制
// （1.1.3 特殊成员-delete-default-访问控制轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.3/iterator.md）：
//   * 适配器特殊成员：默认构造（可默认构造者）/拷贝构造/拷贝赋值/析构，及跨
//     const 类型转换构造（reverse_iterator/move_iterator）；
//   * 特殊成员边界：C++14 迭代器适配器全部可拷贝、无 move-only / deleted 拷贝
//     （1.1.3 审计结论：与 C++14 参考语义的 delete/default 面一致，无 P0）；
//   * 访问控制：protected 数据成员（reverse_iterator::current、
//     move_iterator::_M_current、插入迭代器 container/iter）可由派生类访问；
//     公开实现成员（istream_iterator::_M_equal、istreambuf_iterator::equal、
//     ostreambuf_iterator::failed/_M_put）可外部调用；
//   * iterator_traits / 迭代器标签的特殊成员：可拷贝/赋值、空类型、标签层级
//     派生→基类转换；
//   * 临时对象/拷贝语义：流迭代器拷贝构造/赋值保留读/写状态。
//
// 契约行：iterator #12（reverse 类型/构造）、#21（move_iterator 类型/构造）、
// #24/#25（stream_iterator）、#26/#27（streambuf_iterator）、#37（适配器五件套）。
// 仅使用公开聚合头 <cxx14/iterator/iterator.hpp>、<cxx14/type_traits/type_traits.hpp>
// 与宿主 C++98 标准库；无平台/编译器/标准分支。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <list>
#include <sstream>
#include <vector>

namespace
{

typedef ::std::vector<int> host_int_vector;

// 访问控制探针：派生类访问各适配器的 protected 数据成员（C++14 同访问级）。
class derived_reverse_access : public cxx14::reverse_iterator<int *>
{
public:
  typedef cxx14::reverse_iterator<int *> base_type;

  explicit derived_reverse_access(int *position) : base_type(position) {}

  int *current_address() const { return this->current; }
  void rebase(int *position) { this->current = position; }
};

class derived_move_access : public cxx14::move_iterator<int *>
{
public:
  typedef cxx14::move_iterator<int *> base_type;

  explicit derived_move_access(int *position) : base_type(position) {}

  int *current_address() const { return this->_M_current; }
  void rebase(int *position) { this->_M_current = position; }
};

class derived_back_insert_access
  : public cxx14::back_insert_iterator< host_int_vector >
{
public:
  typedef host_int_vector container_type;
  typedef cxx14::back_insert_iterator<container_type> base_type;

  explicit derived_back_insert_access(container_type &container)
    : base_type(container)
  {
  }

  container_type *container_address() const { return this->container; }
};

class derived_front_insert_access
  : public cxx14::front_insert_iterator< ::std::list<int> >
{
public:
  typedef ::std::list<int> container_type;
  typedef cxx14::front_insert_iterator<container_type> base_type;

  explicit derived_front_insert_access(container_type &container)
    : base_type(container)
  {
  }

  container_type *container_address() const { return this->container; }
};

class derived_insert_access : public cxx14::insert_iterator< host_int_vector >
{
public:
  typedef host_int_vector container_type;
  typedef cxx14::insert_iterator<container_type> base_type;

  typedef container_type::iterator iterator_type;

  derived_insert_access(container_type &container, iterator_type position)
    : base_type(container, position)
  {
  }

  container_type *container_address() const { return this->container; }
  iterator_type position() const { return this->iter; }
};

// 迭代器标签派生→基类转换探针（重载决议精确匹配）。
int tag_kind(const cxx14::input_iterator_tag &) { return 1; }
int tag_kind(const cxx14::output_iterator_tag &) { return 2; }

} // namespace

// CONTRACT: iterator:12
// CONTRACT: iterator:21
TEST(SpecialMembers, AdapterCopyDefaultAssignment)
{
  int values[4] = {1, 2, 3, 4};

  // reverse_iterator：默认构造（底层值初始化）/拷贝构造/拷贝赋值。
  cxx14::reverse_iterator<int *> default_reverse;
  EXPECT_TRUE(default_reverse.base() == 0);
  cxx14::reverse_iterator<int *> reverse_first(values + 4);
  cxx14::reverse_iterator<int *> reverse_copy(reverse_first);
  EXPECT_TRUE(reverse_copy.base() == values + 4);
  EXPECT_EQ(4, *reverse_copy);
  default_reverse = reverse_copy;
  EXPECT_TRUE(default_reverse.base() == values + 4);
  EXPECT_EQ(4, *default_reverse);

  // move_iterator：默认构造/拷贝构造/拷贝赋值。
  cxx14::move_iterator<int *> default_move;
  EXPECT_TRUE(default_move.base() == 0);
  cxx14::move_iterator<int *> move_first(values);
  cxx14::move_iterator<int *> move_copy(move_first);
  EXPECT_TRUE(move_copy.base() == values);
  EXPECT_EQ(1, *move_copy);
  default_move = move_copy;
  EXPECT_TRUE(default_move.base() == values);

  // 插入迭代器：拷贝构造/拷贝赋值保留容器（写穿原容器）。
  host_int_vector container;
  cxx14::back_insert_iterator< host_int_vector > back_first(container);
  cxx14::back_insert_iterator< host_int_vector > back_copy(back_first);
  *back_copy = 7;
  EXPECT_EQ(static_cast< cxx14::size_t>(1), container.size());
  EXPECT_EQ(7, container[0]);
  cxx14::back_insert_iterator< host_int_vector > back_assigned(container);
  back_assigned = back_first;
  *back_assigned = 8;
  EXPECT_EQ(8, container[1]);

  ::std::list<int> front_container;
  cxx14::front_insert_iterator< ::std::list<int> > front_first(front_container);
  cxx14::front_insert_iterator< ::std::list<int> > front_copy(front_first);
  *front_copy = 9;
  EXPECT_EQ(9, front_container.front());

  cxx14::insert_iterator< host_int_vector > insert_first(container,
                                                            container.begin());
  cxx14::insert_iterator< host_int_vector > insert_copy(insert_first);
  cxx14::insert_iterator< host_int_vector > insert_assigned(container,
                                                               container.begin());
  insert_assigned = insert_first;
  insert_copy = 10;
  EXPECT_EQ(10, container[0]);
}

// CONTRACT: iterator:24
// CONTRACT: iterator:25
// CONTRACT: iterator:26
// CONTRACT: iterator:27
TEST(SpecialMembers, StreamIteratorCopySemantics)
{
  // istream_iterator：拷贝构造/赋值共享读取位置状态语义（拷贝后各自可读）。
  ::std::istringstream input("42 43");
  cxx14::istream_iterator<int> input_first(input);
  cxx14::istream_iterator<int> input_copy(input_first);
  EXPECT_EQ(42, *input_first);
  EXPECT_EQ(42, *input_copy);
  cxx14::istream_iterator<int> input_assigned;
  input_assigned = input_copy;
  EXPECT_EQ(42, *input_assigned);

  // ostream_iterator：拷贝构造后写穿同一 ostream。
  ::std::ostringstream output;
  cxx14::ostream_iterator<int> output_first(output);
  cxx14::ostream_iterator<int> output_copy(output_first);
  *output_copy = 5;
  EXPECT_EQ("5", output.str());

  // 1.1.9：ostream_iterator 同型拷贝赋值（C++98 隐式逐成员赋值；C++14 档由
  // 头文件显式默认化，二者语义一致）——分隔符与流指针随源对象复制。
  cxx14::ostream_iterator<int> output_delimited(output, ",");
  output_first = output_delimited;
  *output_first = 6;
  EXPECT_EQ("56,", output.str());

  // istreambuf_iterator：拷贝构造/赋值可用，相等语义保持。
  ::std::istringstream buffer_input("Z");
  cxx14::istreambuf_iterator<char> buffer_first(buffer_input);
  cxx14::istreambuf_iterator<char> buffer_copy(buffer_first);
  EXPECT_EQ('Z', *buffer_copy);
  cxx14::istreambuf_iterator<char> buffer_assigned;
  buffer_assigned = buffer_copy;
  EXPECT_TRUE(buffer_assigned.equal(buffer_copy));

  // ostreambuf_iterator：拷贝构造可用，失败状态独立保持。
  ::std::ostringstream buffer_output;
  cxx14::ostreambuf_iterator<char> buffer_out_first(buffer_output);
  cxx14::ostreambuf_iterator<char> buffer_out_copy(buffer_out_first);
  EXPECT_FALSE(buffer_out_copy.failed());
}

// CONTRACT: iterator:12
// CONTRACT: iterator:21
TEST(SpecialMembers, ProtectedDataAccessibleToDerived)
{
  // protected 数据成员访问级与 C++14 参考语义一致：派生类可读写。
  int values[3] = {10, 20, 30};
  derived_reverse_access reverse_probe(values + 3);
  EXPECT_TRUE(reverse_probe.current_address() == values + 3);
  reverse_probe.rebase(values + 2);
  EXPECT_TRUE(reverse_probe.base() == values + 2);

  derived_move_access move_probe(values);
  EXPECT_TRUE(move_probe.current_address() == values);
  move_probe.rebase(values + 1);
  EXPECT_TRUE(move_probe.base() == values + 1);

  host_int_vector container;
  derived_back_insert_access back_probe(container);
  EXPECT_TRUE(back_probe.container_address() == &container);
  ::std::list<int> list_container;
  derived_front_insert_access front_probe(list_container);
  EXPECT_TRUE(front_probe.container_address() == &list_container);
  derived_insert_access insert_probe(container, container.begin());
  EXPECT_TRUE(insert_probe.container_address() == &container);
  EXPECT_TRUE(insert_probe.position() == container.begin());
}

// CONTRACT: iterator:24
// CONTRACT: iterator:26
// CONTRACT: iterator:27
TEST(SpecialMembers, PublicImplementationSurface)
{
  // 公开实现成员：istream_iterator::_M_equal / istreambuf_iterator::equal /
  // ostreambuf_iterator::failed / _M_put 均为 public（与 C++14 参考实现一致）。
  ::std::istringstream input("1");
  cxx14::istream_iterator<int> first(input);
  cxx14::istream_iterator<int> end;
  EXPECT_FALSE(first._M_equal(end));
  EXPECT_TRUE(end._M_equal(end));

  cxx14::istreambuf_iterator<char> buffer_end;
  EXPECT_TRUE(buffer_end.equal(buffer_end));

  ::std::ostringstream output;
  cxx14::ostreambuf_iterator<char> buffer_output(output);
  EXPECT_FALSE(buffer_output.failed());
  const char text[2] = {'a', 'b'};
  buffer_output._M_put(text, 2);
  EXPECT_EQ("ab", output.str());
}

// CONTRACT: iterator:37
TEST(SpecialMembers, TraitsAndTagsSpecialMembers)
{
  // iterator_traits：可默认构造/拷贝构造/拷贝赋值（空类型）。
  typedef cxx14::iterator_traits<int *> int_pointer_traits;
  int_pointer_traits default_traits;
  int_pointer_traits copied_traits(default_traits);
  default_traits = copied_traits;
  EXPECT_TRUE((cxx14::is_same<int_pointer_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<int_pointer_traits::reference, int &>::value));

  // 迭代器标签：空类型、可拷贝/赋值、派生→基类可转换。
  EXPECT_TRUE((cxx14::is_empty<cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::forward_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::random_access_iterator_tag>::value));

  cxx14::random_access_iterator_tag random_tag;
  cxx14::bidirectional_iterator_tag bidirectional_from_derived(random_tag);
  cxx14::input_iterator_tag input_root;
  input_root = cxx14::forward_iterator_tag();
  (void)bidirectional_from_derived;
  (void)input_root;

  cxx14::forward_iterator_tag forward_tag;
  cxx14::input_iterator_tag &input_reference = forward_tag;
  EXPECT_EQ(1, tag_kind(input_reference));
  EXPECT_EQ(1, tag_kind(cxx14::random_access_iterator_tag()));
  EXPECT_EQ(2, tag_kind(cxx14::output_iterator_tag()));
}

// CONTRACT: iterator:12
// CONTRACT: iterator:21
// CONTRACT: iterator:37
TEST(SpecialMembers, CopyableNoDeletedMembers)
{
  // 1.1.3 审计：C++14 迭代器适配器全部可拷贝，无 deleted 拷贝 / move-only。
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::reverse_iterator<int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::move_iterator<int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<
        cxx14::back_insert_iterator< host_int_vector > >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<
        cxx14::front_insert_iterator< host_int_vector > >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<
        cxx14::insert_iterator< host_int_vector > >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::istream_iterator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::ostream_iterator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::istreambuf_iterator<char> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::ostreambuf_iterator<char> >::value));

  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::reverse_iterator<int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::move_iterator<int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<
        cxx14::back_insert_iterator< host_int_vector > >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<
        cxx14::front_insert_iterator< host_int_vector > >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<
        cxx14::insert_iterator< host_int_vector > >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::istream_iterator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::ostream_iterator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::istreambuf_iterator<char> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::ostreambuf_iterator<char> >::value));
}

// CONTRACT: iterator:12
// CONTRACT: iterator:21
TEST(SpecialMembers, CrossConstConversionConstructors)
{
  // 跨 const 转换构造（隐式，非 explicit）：reverse_iterator / move_iterator。
  int values[2] = {1, 2};
  cxx14::reverse_iterator<int *> reverse_first(values + 2);
  cxx14::reverse_iterator<const int *> const_reverse(reverse_first);
  EXPECT_TRUE(const_reverse.base() == values + 2);
  EXPECT_EQ(2, *const_reverse);

  cxx14::move_iterator<int *> move_first(values);
  cxx14::move_iterator<const int *> const_move(move_first);
  EXPECT_TRUE(const_move.base() == values);
  EXPECT_EQ(1, *const_move);

  // 插入迭代器拷贝构造也接受 const 源（拷贝构造形参为 const&）。
  host_int_vector container;
  const cxx14::back_insert_iterator< host_int_vector > const_back(container);
  cxx14::back_insert_iterator< host_int_vector > back_from_const(const_back);
  *back_from_const = 13;
  EXPECT_EQ(13, container[0]);
}
