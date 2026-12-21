// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：explicit 构造、safe-bool、隐式转换与 move-only 边界
// （1.1.4 explicit/safe-bool/隐式转换/move-only 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.4/iterator.md）：
//   * explicit 构造：reverse_iterator/move_iterator/back_insert_iterator/
//     front_insert_iterator 的容器/迭代器构造为 explicit（不可隐式转换，
//     可显式构造）；insert_iterator 两参构造与四种流迭代器构造为非 explicit
//     （C++14 同日可用隐式转换）；
//   * 隐式转换：跨 const 转换构造/赋值（reverse/move）、可转换值写入插入器与
//     流迭代器、流迭代器解引用到算术类型、迭代器偏移/下标/混合比较的算术
//     隐式转换、next/advance 的差值隐式转换；
//   * safe-bool：迭代器/适配器均无 operator bool / operator int / 指针转换
//     （is_convertible 全假）；布尔语义只经显式接口（==/!=/_M_equal/equal/
//     failed()）表达；tag 载体同样无 bool 转换；
//   * move-only：适配器均可拷贝（非 move-only）；move_iterator 类元素解引用
//     返回 tag<T> 载体（直接初始化搬空源、契约 #21 B）；move-only 元素经
//     move_iterator 解引用 / back/front/insert 插入器的 tag 赋值路径可用；
//   * 代理引用：move_iterator 对非引用代理原样保留（写穿透），不因 1.1.4
//     转换/载体改动退化为值类型。
//
// 契约行：iterator #12（reverse 构造）、#18/#19/#20（插入迭代器及 tag 载体）、
// #21（move_iterator 类型/构造/reference 载体）、#24/#25（流迭代器构造/解引用/
// 写入）、#26/#27（streambuf 迭代器）、#37（适配器 traits）。
// 仅使用公开聚合头 <cxx14/iterator/iterator.hpp>、<cxx14/move/move.hpp>、
// <cxx14/type_traits/type_traits.hpp> 与宿主 C++98 标准库；无平台/标准分支。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <list>
#include <sstream>
#include <string>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{

// 宿主流类型仅作输入数据/别名；断言行不出现 std:: 记号。
typedef ::std::istream& host_istream_ref;
typedef ::std::ostream& host_ostream_ref;
typedef ::std::streambuf* host_streambuf_ptr;

// 隐式差值载体：验证迭代器算术/next/advance 对可隐式转换为 difference_type
// 的实参开放（替代 double 实参，避免 MSVC /W4 对浮点→整型标准转换报 C4244；
// double→difference_type 的标准可转换性另由 is_convertible 断言覆盖）。
class implicit_distance
{
public:
  explicit implicit_distance(double v) : value_(v) {}
  operator cxx14::ptrdiff_t() const
  {
    return static_cast<cxx14::ptrdiff_t>(value_);
  }

private:
  double value_;
};

// 隐式整型载体：验证流迭代器写入接受可隐式转换为 value_type 的实参
// （替代 double 实参以避开 MSVC /W4 的 C4244；double→int 可转换性由断言覆盖）。
class implicit_int
{
public:
  explicit implicit_int(double v) : value_(v) {}
  operator int() const
  {
    return static_cast<int>(value_);
  }

private:
  double value_;
};

// 严格 move-only 元素：拷贝被私有化封闭，只能经 tag<T> 载体移动
// （C++14 中对应已删除拷贝 + 移动构造的 move-only 类型）。
class move_only_elem
{
public:
  move_only_elem() : value(0) {}
  explicit move_only_elem(int v) : value(v) {}

  move_only_elem(const cxx14::tag<move_only_elem>& other)
    : value(other.get().value)
  {
    other.get().value = -1;
  }

  move_only_elem &operator=(const cxx14::tag<move_only_elem>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }

  int value;

private:
  move_only_elem(const move_only_elem &);
  move_only_elem &operator=(const move_only_elem &);
};

// 只接受 tag 移动插入的极简容器（模拟 cxx14 容器对 move-only 元素的 tag 重载）。
class move_only_buffer
{
public:
  typedef move_only_elem value_type;
  typedef int iterator;
  enum { capacity = 4 };

  move_only_buffer() : count(0)
  {
    for (int i = 0; i < capacity; ++i)
      slots[i] = 0;
  }

  ~move_only_buffer()
  {
    for (int i = 0; i < capacity; ++i)
      delete slots[i];
  }

  iterator begin_index() const { return 0; }

  void push_back(const cxx14::tag<move_only_elem>& value)
  {
    insert_at(count, value);
  }

  void push_front(const cxx14::tag<move_only_elem>& value)
  {
    insert_at(0, value);
  }

  iterator insert(iterator position, const cxx14::tag<move_only_elem>& value)
  {
    insert_at(position, value);
    return position;
  }

  const move_only_elem& at(int index) const { return *slots[index]; }

  int count;

private:
  void insert_at(int position, const cxx14::tag<move_only_elem>& value)
  {
    for (int i = count; i > position; --i)
      slots[i] = slots[i - 1];
    slots[position] = new move_only_elem(value);
    ++count;
  }

  move_only_elem *slots[capacity];

  move_only_buffer(const move_only_buffer &);
  move_only_buffer &operator=(const move_only_buffer &);
};

} // namespace

// CONTRACT: iterator:12
// CONTRACT: iterator:18
// CONTRACT: iterator:19
// CONTRACT: iterator:20
// CONTRACT: iterator:21
TEST(IteratorConversions, ExplicitConstructorsAndImplicitStreamConstruction)
{
  typedef ::std::vector<int> vector_type;
  typedef ::std::list<int> list_type;

  // explicit：reverse/move/back/front 的迭代器/容器构造不可隐式转换。
  // is_constructible 的类类型 trait 精确断言已迁入
  // tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp。
  EXPECT_FALSE(
    (cxx14::is_convertible<int*, cxx14::reverse_iterator<int *> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int*, cxx14::move_iterator<int *> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<vector_type&,
                           cxx14::back_insert_iterator<vector_type> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<list_type&,
                           cxx14::front_insert_iterator<list_type> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<vector_type&,
                           cxx14::insert_iterator<vector_type> >::value));

  // 非 explicit：流迭代器可由流/缓冲隐式构造（C++14 同日）。
  EXPECT_TRUE((cxx14::is_convertible<
                 host_istream_ref, cxx14::istream_iterator<int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
                 host_ostream_ref, cxx14::ostream_iterator<int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
                 host_istream_ref, cxx14::istreambuf_iterator<char> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
                 host_streambuf_ptr, cxx14::istreambuf_iterator<char> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
                 host_ostream_ref, cxx14::ostreambuf_iterator<char> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
                 host_streambuf_ptr, cxx14::ostreambuf_iterator<char> >::value));
  // 非空指针常量/整数不隐式转为流迭代器。
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::istream_iterator<int> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::istreambuf_iterator<char> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::ostream_iterator<int> >::value));

  // 运行期：显式直接构造 + 流迭代器隐式拷贝初始化。
  int values[3] = {1, 2, 3};
  cxx14::reverse_iterator<int *> reverse(values + 3);
  cxx14::move_iterator<int *> move(values);
  ::std::vector<long> back_container;
  cxx14::back_insert_iterator< ::std::vector<long> > back(back_container);
  ::std::list<int> front_container;
  cxx14::front_insert_iterator< ::std::list<int> > front(front_container);
  ::std::vector<long> insert_container;
  cxx14::insert_iterator< ::std::vector<long> > insert(insert_container,
                                                       insert_container.begin());
  EXPECT_EQ(3, *reverse);
  EXPECT_EQ(1, *move);
  *back = 5;
  *front = 6;
  *insert = 7;
  EXPECT_EQ(7L, insert_container[0]);
  EXPECT_EQ(5L, back_container[0]);
  EXPECT_EQ(6, front_container.front());

  ::std::istringstream input("42");
  cxx14::istream_iterator<int> input_iterator = input;
  EXPECT_EQ(42, *input_iterator);
  ::std::istringstream buffer_input("4");
  cxx14::istreambuf_iterator<char> buffer_iterator = buffer_input;
  EXPECT_EQ('4', *buffer_iterator);
  ::std::istringstream input2("Z");
  cxx14::istreambuf_iterator<char> buffer_pointer = input2.rdbuf();
  EXPECT_EQ('Z', *buffer_pointer);
  cxx14::istreambuf_iterator<char> null_from_zero = 0;
  EXPECT_TRUE(null_from_zero.equal(cxx14::istreambuf_iterator<char>()));

  ::std::ostringstream output;
  cxx14::ostream_iterator<int> output_iterator = output;
  *output_iterator = 9;
  EXPECT_EQ("9", output.str());
  ::std::ostringstream output2;
  cxx14::ostreambuf_iterator<char> buffer_output = output2;
  *buffer_output = 'Q';
  EXPECT_EQ("Q", output2.str());
  cxx14::ostreambuf_iterator<char> null_output_from_zero = 0;
  EXPECT_TRUE(null_output_from_zero.failed());
}

// CONTRACT: iterator:12
// CONTRACT: iterator:21
// CONTRACT: iterator:24
// CONTRACT: iterator:25
// CONTRACT: iterator:26
// CONTRACT: iterator:27
TEST(IteratorConversions, ImplicitConversionsInExpressions)
{
  // 插入器/流迭代器接受可转换值（经标准转换后写入）。
  ::std::vector<long> long_container;
  *cxx14::back_inserter(long_container) = 5;
  EXPECT_EQ(5L, long_container[0]);
  cxx14::insert_iterator< ::std::vector<long> > long_insert(
    long_container, long_container.begin());
  *long_insert = 6;
  EXPECT_EQ(6L, long_container[0]);

  ::std::ostringstream int_output;
  cxx14::ostream_iterator<int> int_writer(int_output);
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  const implicit_int value_to_write(5.7);
  *int_writer = value_to_write;  // 可隐式转换为 int 的值经转换后写出
  EXPECT_EQ("5", int_output.str());

  ::std::ostringstream char_output;
  cxx14::ostreambuf_iterator<char> char_writer(char_output);
  *char_writer = 65;  // int -> char
  EXPECT_EQ("A", char_output.str());

  ::std::istringstream number_input("7");
  cxx14::istream_iterator<int> number_reader(number_input);
  long read_long = *number_reader;  // const int& -> long
  EXPECT_EQ(7L, read_long);

  ::std::istringstream char_input("A");
  cxx14::istreambuf_iterator<char> char_reader(char_input);
  int read_code = *char_reader;  // char -> int
  EXPECT_EQ(65, read_code);

  // 跨 const 转换构造/赋值（隐式，与 C++14 同）。
  int values[4] = {10, 20, 30, 40};
  cxx14::reverse_iterator<const int *> const_reverse = cxx14::reverse_iterator<int *>(values + 4);
  EXPECT_EQ(40, *const_reverse);
  const_reverse = cxx14::reverse_iterator<int *>(values + 3);
  EXPECT_EQ(30, *const_reverse);
  cxx14::move_iterator<const int *> const_move = cxx14::move_iterator<int *>(values);
  EXPECT_EQ(10, *const_move);
  const_move = cxx14::move_iterator<int *>(values + 1);
  EXPECT_EQ(20, *const_move);

  // 迭代器算术/下标/混合比较的隐式转换（可转换类型 -> difference_type）。
  typedef cxx14::iterator_traits<int *>::difference_type diff_t;
  EXPECT_TRUE((cxx14::is_convertible<double, diff_t>::value));
  cxx14::reverse_iterator<int *> reverse(values + 4);
  const implicit_distance offset(2.5);
  cxx14::reverse_iterator<int *> from_offset = reverse + offset;
  EXPECT_TRUE(from_offset.base() == values + 2);
  cxx14::reverse_iterator<int *> from_left = offset + reverse;
  EXPECT_TRUE(from_left.base() == values + 2);
  EXPECT_EQ(20, reverse[offset]);
  cxx14::move_iterator<int *> move(values);
  cxx14::move_iterator<int *> move_offset = move + offset;
  EXPECT_TRUE(move_offset.base() == values + 2);
  cxx14::move_iterator<int *> move_left = offset + move;
  EXPECT_TRUE(move_left.base() == values + 2);
  EXPECT_EQ(30, move[offset]);

  // 混合类型差值与比较（int* 与 const int* 适配器）。
  cxx14::reverse_iterator<const int *> const_reverse2(values + 2);
  EXPECT_EQ(-2, reverse - const_reverse2);
  cxx14::move_iterator<const int *> const_move2(values + 2);
  EXPECT_EQ(-2, move - const_move2);
  EXPECT_TRUE(reverse != const_reverse2);
  EXPECT_TRUE(reverse < const_reverse2);
  EXPECT_TRUE(move < const_move2);
  EXPECT_FALSE(move == const_move2);

  // next/advance 差值形参的隐式转换。
  int *position = values;
  const implicit_distance next_step(2.5);
  position = cxx14::next(position, next_step);
  EXPECT_TRUE(position == values + 2);
  const implicit_distance advance_step(1.5);
  cxx14::advance(position, advance_step);
  EXPECT_TRUE(position == values + 3);
}

// CONTRACT: iterator:12
// CONTRACT: iterator:18
// CONTRACT: iterator:21
// CONTRACT: iterator:24
// CONTRACT: iterator:26
// CONTRACT: iterator:27
TEST(IteratorConversions, NoImplicitBoolOrIntegralConversions)
{
  typedef ::std::vector<int> vector_type;
  typedef ::std::list<int> list_type;

  // safe-bool：无 operator bool / operator int / 指针转换（契约：全部拒绝）。
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::reverse_iterator<int *>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::move_iterator<int *>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::back_insert_iterator<vector_type>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::front_insert_iterator<list_type>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::insert_iterator<vector_type>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::istream_iterator<int>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::ostream_iterator<int>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::istreambuf_iterator<char>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::ostreambuf_iterator<char>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::reverse_iterator<int *>, int>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::move_iterator<int *>, int>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::istreambuf_iterator<char>, int>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::reverse_iterator<int *>, int *>::value));

  // 移动载体同样无 bool 转换（不因 tag 借用而旁路布尔语义）。
  EXPECT_FALSE(
    (cxx14::is_convertible<iterator_test_support::movable&,
                           cxx14::tag<iterator_test_support::movable> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::tag<int>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::tag<iterator_test_support::movable>,
                           bool>::value));

  // 布尔语义仅经显式接口表达。
  ::std::istringstream input("5");
  cxx14::istream_iterator<int> first(input);
  cxx14::istream_iterator<int> last;
  cxx14::istream_iterator<int> last_copy(last);
  EXPECT_FALSE(first._M_equal(last));
  EXPECT_TRUE(first != last);
  EXPECT_FALSE(first == last);
  EXPECT_TRUE(last == last_copy);

  cxx14::istreambuf_iterator<char> buffer_end;
  cxx14::istreambuf_iterator<char> buffer_end_copy;
  EXPECT_TRUE(buffer_end.equal(buffer_end_copy));
  ::std::istringstream buffer_input("x");
  cxx14::istreambuf_iterator<char> buffer_first(buffer_input);
  EXPECT_FALSE(buffer_first.equal(buffer_end));

  ::std::ostringstream output;
  cxx14::ostreambuf_iterator<char> buffer_output(output);
  bool failed = buffer_output.failed();
  EXPECT_FALSE(failed);
}

// CONTRACT: iterator:21
// CONTRACT: iterator:22
// CONTRACT: iterator:37
TEST(IteratorConversions, MoveIteratorReferenceMappingAndTagConsumption)
{
  typedef iterator_test_support::movable movable_type;
  typedef iterator_test_support::proxy_iterator proxy_iterator_type;
  typedef iterator_test_support::proxy_reference proxy_reference_type;

  // reference 映射（C++14 conditional 语义）：类引用 -> tag<T>；cv 类引用保留
  // const/volatile 引用；非类 -> 值（move 即拷贝）；代理原样保留。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<movable_type *>::reference,
                 cxx14::tag<movable_type> >::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<const movable_type *>::reference,
                 const movable_type &>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<int *>::reference, int>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<const int *>::reference, int>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<proxy_iterator_type>::reference,
                 proxy_reference_type>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<movable_type *>::pointer,
                 movable_type *>::value));

  // 直接初始化从 tag<T> 搬空源对象；可拷贝类型也可 copy-init（C++98 拷贝构造
  // 可访问时，经 tag 构造 + 拷贝省略/拷贝）。
  movable_type source;
  source.value = 7;
  cxx14::move_iterator<movable_type *> iterator(&source);
  movable_type moved(*iterator);
  EXPECT_EQ(7, moved.value);
  EXPECT_EQ(-1, source.value);

  movable_type second_source;
  second_source.value = 8;
  cxx14::move_iterator<movable_type *> second_iterator(&second_source);
  movable_type copied = *second_iterator;
  EXPECT_EQ(8, copied.value);
  EXPECT_EQ(-1, second_source.value);

  // operator[] 返回 reference = tag<T>，消费时搬空对应元素。
  movable_type elements[2];
  elements[0].value = 10;
  elements[1].value = 20;
  cxx14::move_iterator<movable_type *> array_iterator(elements);
  movable_type selected(array_iterator[1]);
  EXPECT_EQ(20, selected.value);
  EXPECT_EQ(-1, elements[1].value);
  EXPECT_EQ(10, elements[0].value);
}

// CONTRACT: iterator:18
// CONTRACT: iterator:19
// CONTRACT: iterator:20
// CONTRACT: iterator:21
TEST(IteratorConversions, MoveOnlyElementsThroughAdapters)
{
  // move-only 元素：拷贝特殊成员不可用（精确 trait 断言见 cxx14 精确档 TU）；
  // 适配器本身仍可拷贝；解引用为 tag 载体。
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::move_iterator<move_only_elem *> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::back_insert_iterator<move_only_buffer> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::insert_iterator<move_only_buffer> >::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<move_only_elem *>::reference,
                 cxx14::tag<move_only_elem> >::value));

  // move_iterator：直接初始化消费 tag 载体（源被搬空）。
  move_only_elem first_element;
  first_element.value = 11;
  cxx14::move_iterator<move_only_elem *> iterator(&first_element);
  move_only_elem moved(*iterator);
  EXPECT_EQ(11, moved.value);
  EXPECT_EQ(-1, first_element.value);

  // operator[] 同样走 tag 载体。
  move_only_elem elements[2];
  elements[0].value = 21;
  elements[1].value = 22;
  cxx14::move_iterator<move_only_elem *> array_iterator(elements);
  move_only_elem selected(array_iterator[1]);
  EXPECT_EQ(22, selected.value);
  EXPECT_EQ(-1, elements[1].value);
  EXPECT_EQ(21, elements[0].value);

  // back_insert_iterator：tag 赋值 → 容器 push_back(tag) 移动插入。
  move_only_buffer buffer;
  move_only_elem back_element;
  back_element.value = 31;
  *cxx14::back_inserter(buffer) = cxx14::move(back_element);
  EXPECT_EQ(1, buffer.count);
  EXPECT_EQ(31, buffer.at(0).value);
  EXPECT_EQ(-1, back_element.value);

  // front_insert_iterator：tag 赋值 → push_front(tag)，顺序前插。
  move_only_elem front_element;
  front_element.value = 30;
  *cxx14::front_inserter(buffer) = cxx14::move(front_element);
  EXPECT_EQ(2, buffer.count);
  EXPECT_EQ(30, buffer.at(0).value);
  EXPECT_EQ(31, buffer.at(1).value);
  EXPECT_EQ(-1, front_element.value);

  // insert_iterator：tag 赋值 → insert(pos, tag) 并在插入后推进位置。
  move_only_buffer inserted;
  move_only_elem insert_first;
  insert_first.value = 41;
  move_only_elem insert_second;
  insert_second.value = 42;
  cxx14::insert_iterator<move_only_buffer> inserter(inserted,
                                                   inserted.begin_index());
  *inserter = cxx14::move(insert_first);
  *inserter = cxx14::move(insert_second);
  EXPECT_EQ(2, inserted.count);
  EXPECT_EQ(41, inserted.at(0).value);
  EXPECT_EQ(42, inserted.at(1).value);
  EXPECT_EQ(-1, insert_first.value);
  EXPECT_EQ(-1, insert_second.value);
}

// CONTRACT: iterator:12
// CONTRACT: iterator:18
// CONTRACT: iterator:21
// CONTRACT: iterator:24
// CONTRACT: iterator:26
// CONTRACT: iterator:27
TEST(IteratorConversions, AdaptersCopyableAndNotMoveOnlySealed)
{
  typedef ::std::vector<int> vector_type;
  typedef ::std::list<int> list_type;

  // 适配器均非 move-only：可拷贝构造/拷贝赋值（C++14 语义）。
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::reverse_iterator<int *> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::reverse_iterator<int *> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::move_iterator<int *> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::move_iterator<int *> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::back_insert_iterator<vector_type> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::back_insert_iterator<vector_type> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::front_insert_iterator<list_type> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::insert_iterator<vector_type> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::insert_iterator<vector_type> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::istream_iterator<int> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::istream_iterator<int> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::ostream_iterator<int> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::istreambuf_iterator<char> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::istreambuf_iterator<char> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::ostreambuf_iterator<char> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::move_iterator<iterator_test_support::movable *> >::value));

  // 运行期拷贝/赋值保留语义。
  int values[3] = {1, 2, 3};
  cxx14::reverse_iterator<int *> reverse(values + 3);
  cxx14::reverse_iterator<int *> reverse_copy(reverse);
  cxx14::reverse_iterator<int *> reverse_assigned;
  reverse_assigned = reverse;
  EXPECT_EQ(3, *reverse_copy);
  EXPECT_EQ(3, *reverse_assigned);

  iterator_test_support::movable source;
  source.value = 5;
  cxx14::move_iterator<iterator_test_support::movable *> move(&source);
  cxx14::move_iterator<iterator_test_support::movable *> move_copy(move);
  cxx14::move_iterator<iterator_test_support::movable *> move_assigned;
  move_assigned = move;
  EXPECT_TRUE(move_copy.base() == &source);
  EXPECT_TRUE(move_assigned.base() == &source);

  ::std::istringstream input("13");
  cxx14::istream_iterator<int> stream_iterator(input);
  cxx14::istream_iterator<int> stream_copy(stream_iterator);
  cxx14::istream_iterator<int> stream_assigned;
  stream_assigned = stream_copy;
  EXPECT_EQ(13, *stream_assigned);
}

// CONTRACT: iterator:21
TEST(IteratorConversions, ProxyReferencePreservedUnderMoveIterator)
{
  int raw[3] = {1, 2, 3};
  iterator_test_support::proxy_iterator proxy(raw);
  cxx14::move_iterator<iterator_test_support::proxy_iterator> move(proxy);

  // 非引用代理原样保留（不映射为 tag/value），可读可写穿透。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<iterator_test_support::proxy_iterator>::reference,
                 iterator_test_support::proxy_reference>::value));
  EXPECT_EQ(1, (*move).get());
  *move = 9;
  EXPECT_EQ(9, raw[0]);

  cxx14::move_iterator<iterator_test_support::proxy_iterator> second(
    iterator_test_support::proxy_iterator(raw + 1));
  iterator_test_support::proxy_reference reference = second[1];
  EXPECT_EQ(3, reference.get());
  reference = 8;
  EXPECT_EQ(8, raw[2]);
}
