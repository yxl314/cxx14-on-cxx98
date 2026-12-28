// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

typedef ::std::istream& host_istream_ref;
typedef ::std::ostream& host_ostream_ref;
typedef ::std::streambuf* host_streambuf_ptr;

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

}

TEST(IteratorConversions, ExplicitConstructorsAndImplicitStreamConstruction)
{
  typedef ::std::vector<int> vector_type;
  typedef ::std::list<int> list_type;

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
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::istream_iterator<int> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::istreambuf_iterator<char> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::ostream_iterator<int> >::value));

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

TEST(IteratorConversions, ImplicitConversionsInExpressions)
{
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
  *int_writer = value_to_write;
  EXPECT_EQ("5", int_output.str());

  ::std::ostringstream char_output;
  cxx14::ostreambuf_iterator<char> char_writer(char_output);
  *char_writer = 65;
  EXPECT_EQ("A", char_output.str());

  ::std::istringstream number_input("7");
  cxx14::istream_iterator<int> number_reader(number_input);
  long read_long = *number_reader;
  EXPECT_EQ(7L, read_long);

  ::std::istringstream char_input("A");
  cxx14::istreambuf_iterator<char> char_reader(char_input);
  int read_code = *char_reader;
  EXPECT_EQ(65, read_code);

  int values[4] = {10, 20, 30, 40};
  cxx14::reverse_iterator<const int *> const_reverse = cxx14::reverse_iterator<int *>(values + 4);
  EXPECT_EQ(40, *const_reverse);
  const_reverse = cxx14::reverse_iterator<int *>(values + 3);
  EXPECT_EQ(30, *const_reverse);
  cxx14::move_iterator<const int *> const_move = cxx14::move_iterator<int *>(values);
  EXPECT_EQ(10, *const_move);
  const_move = cxx14::move_iterator<int *>(values + 1);
  EXPECT_EQ(20, *const_move);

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

  cxx14::reverse_iterator<const int *> const_reverse2(values + 2);
  EXPECT_EQ(-2, reverse - const_reverse2);
  cxx14::move_iterator<const int *> const_move2(values + 2);
  EXPECT_EQ(-2, move - const_move2);
  EXPECT_TRUE(reverse != const_reverse2);
  EXPECT_TRUE(reverse < const_reverse2);
  EXPECT_TRUE(move < const_move2);
  EXPECT_FALSE(move == const_move2);

  int *position = values;
  const implicit_distance next_step(2.5);
  position = cxx14::next(position, next_step);
  EXPECT_TRUE(position == values + 2);
  const implicit_distance advance_step(1.5);
  cxx14::advance(position, advance_step);
  EXPECT_TRUE(position == values + 3);
}

TEST(IteratorConversions, NoImplicitBoolOrIntegralConversions)
{
  typedef ::std::vector<int> vector_type;
  typedef ::std::list<int> list_type;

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

  EXPECT_FALSE(
    (cxx14::is_convertible<iterator_test_support::movable&,
                           cxx14::tag<iterator_test_support::movable> >::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::tag<int>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::tag<iterator_test_support::movable>,
                           bool>::value));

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

TEST(IteratorConversions, MoveIteratorReferenceMappingAndTagConsumption)
{
  typedef iterator_test_support::movable movable_type;
  typedef iterator_test_support::proxy_iterator proxy_iterator_type;
  typedef iterator_test_support::proxy_reference proxy_reference_type;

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

  movable_type elements[2];
  elements[0].value = 10;
  elements[1].value = 20;
  cxx14::move_iterator<movable_type *> array_iterator(elements);
  movable_type selected(array_iterator[1]);
  EXPECT_EQ(20, selected.value);
  EXPECT_EQ(-1, elements[1].value);
  EXPECT_EQ(10, elements[0].value);
}

TEST(IteratorConversions, MoveOnlyElementsThroughAdapters)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::move_iterator<move_only_elem *> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::back_insert_iterator<move_only_buffer> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::insert_iterator<move_only_buffer> >::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::move_iterator<move_only_elem *>::reference,
                 cxx14::tag<move_only_elem> >::value));

  move_only_elem first_element;
  first_element.value = 11;
  cxx14::move_iterator<move_only_elem *> iterator(&first_element);
  move_only_elem moved(*iterator);
  EXPECT_EQ(11, moved.value);
  EXPECT_EQ(-1, first_element.value);

  move_only_elem elements[2];
  elements[0].value = 21;
  elements[1].value = 22;
  cxx14::move_iterator<move_only_elem *> array_iterator(elements);
  move_only_elem selected(array_iterator[1]);
  EXPECT_EQ(22, selected.value);
  EXPECT_EQ(-1, elements[1].value);
  EXPECT_EQ(21, elements[0].value);

  move_only_buffer buffer;
  move_only_elem back_element;
  back_element.value = 31;
  *cxx14::back_inserter(buffer) = cxx14::move(back_element);
  EXPECT_EQ(1, buffer.count);
  EXPECT_EQ(31, buffer.at(0).value);
  EXPECT_EQ(-1, back_element.value);

  move_only_elem front_element;
  front_element.value = 30;
  *cxx14::front_inserter(buffer) = cxx14::move(front_element);
  EXPECT_EQ(2, buffer.count);
  EXPECT_EQ(30, buffer.at(0).value);
  EXPECT_EQ(31, buffer.at(1).value);
  EXPECT_EQ(-1, front_element.value);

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

TEST(IteratorConversions, AdaptersCopyableAndNotMoveOnlySealed)
{
  typedef ::std::vector<int> vector_type;
  typedef ::std::list<int> list_type;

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

TEST(IteratorConversions, ProxyReferencePreservedUnderMoveIterator)
{
  int raw[3] = {1, 2, 3};
  iterator_test_support::proxy_iterator proxy(raw);
  cxx14::move_iterator<iterator_test_support::proxy_iterator> move(proxy);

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
