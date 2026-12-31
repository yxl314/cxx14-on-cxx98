// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <iterator>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace
{

class FinalElem final
{
public:
  explicit FinalElem(int v = 0) : _M_value(v) {}
  FinalElem(const FinalElem& o) : _M_value(o._M_value) {}
  FinalElem& operator=(const FinalElem& o)
  {
    _M_value = o._M_value;
    return *this;
  }
  int value() const { return _M_value; }

private:
  int _M_value;
};

class FinalBase final
{
public:
  FinalBase() : _M_marker(1) {}
  int marker() const { return _M_marker; }

private:
  int _M_marker;
};

class NonFinalBase
{
public:
  NonFinalBase() : _M_marker(7) {}
  int marker() const { return _M_marker; }

private:
  int _M_marker;
};

class DerivedFromNonFinal final : public NonFinalBase
{
public:
  DerivedFromNonFinal() : NonFinalBase() {}
};

class FinalHostTag final : public std::random_access_iterator_tag
{
};

class FinalCxxTag final : public cxx14::random_access_iterator_tag
{
};

template <typename _Category>
class BasicFinalIterator final
{
public:
  typedef _Category          iterator_category;
  typedef int                value_type;
  typedef std::ptrdiff_t     difference_type;
  typedef int*               pointer;
  typedef int&               reference;

  BasicFinalIterator() : _M_ptr(0) {}
  explicit BasicFinalIterator(int* p) : _M_ptr(p) {}

  reference operator*() const { return *_M_ptr; }
  pointer operator->() const { return _M_ptr; }
  reference operator[](difference_type n) const { return _M_ptr[n]; }

  BasicFinalIterator& operator++()
  {
    ++_M_ptr;
    return *this;
  }
  BasicFinalIterator operator++(int)
  {
    BasicFinalIterator old(*this);
    ++_M_ptr;
    return old;
  }
  BasicFinalIterator& operator--()
  {
    --_M_ptr;
    return *this;
  }
  BasicFinalIterator operator--(int)
  {
    BasicFinalIterator old(*this);
    --_M_ptr;
    return old;
  }
  BasicFinalIterator& operator+=(difference_type n)
  {
    _M_ptr += n;
    return *this;
  }
  BasicFinalIterator& operator-=(difference_type n)
  {
    _M_ptr -= n;
    return *this;
  }
  BasicFinalIterator operator+(difference_type n) const
  {
    return BasicFinalIterator(_M_ptr + n);
  }
  BasicFinalIterator operator-(difference_type n) const
  {
    return BasicFinalIterator(_M_ptr - n);
  }
  difference_type operator-(const BasicFinalIterator& o) const
  {
    return _M_ptr - o._M_ptr;
  }

  bool operator==(const BasicFinalIterator& o) const { return _M_ptr == o._M_ptr; }
  bool operator!=(const BasicFinalIterator& o) const { return _M_ptr != o._M_ptr; }
  bool operator<(const BasicFinalIterator& o) const { return _M_ptr < o._M_ptr; }
  bool operator>(const BasicFinalIterator& o) const { return _M_ptr > o._M_ptr; }
  bool operator<=(const BasicFinalIterator& o) const { return _M_ptr <= o._M_ptr; }
  bool operator>=(const BasicFinalIterator& o) const { return _M_ptr >= o._M_ptr; }

private:
  int* _M_ptr;
};

typedef BasicFinalIterator<cxx14::random_access_iterator_tag> FinalArrayIterator;
typedef BasicFinalIterator<FinalHostTag>                     FinalHostIterator;
typedef BasicFinalIterator<FinalCxxTag>                      FinalCxxIterator;

class FinalIntSink final
{
public:
  typedef int                                      value_type;
  typedef int*                                     iterator;
  typedef const int*                               const_iterator;
  typedef cxx14::reverse_iterator<int*>            reverse_iterator;
  typedef cxx14::reverse_iterator<const int*>      const_reverse_iterator;

  FinalIntSink() : _M_size(0) {}

  void push_back(const int& v)
  {
    _M_elems[_M_size] = v;
    ++_M_size;
  }
  void push_back(const cxx14::tag<int>& v)
  {
    _M_elems[_M_size] = v.get();
    ++_M_size;
  }
  void push_front(const int& v)
  {
    for (int i = _M_size; i > 0; --i)
      _M_elems[i] = _M_elems[i - 1];
    _M_elems[0] = v;
    ++_M_size;
  }
  void push_front(const cxx14::tag<int>& v)
  {
    for (int i = _M_size; i > 0; --i)
      _M_elems[i] = _M_elems[i - 1];
    _M_elems[0] = v.get();
    ++_M_size;
  }
  iterator insert(iterator pos, const int& v)
  {
    const int idx = static_cast<int>(pos - _M_elems);
    for (int i = _M_size; i > idx; --i)
      _M_elems[i] = _M_elems[i - 1];
    _M_elems[idx] = v;
    ++_M_size;
    return _M_elems + idx;
  }
  iterator insert(iterator pos, const cxx14::tag<int>& v)
  {
    const int idx = static_cast<int>(pos - _M_elems);
    for (int i = _M_size; i > idx; --i)
      _M_elems[i] = _M_elems[i - 1];
    _M_elems[idx] = v.get();
    ++_M_size;
    return _M_elems + idx;
  }

  iterator begin() { return _M_elems; }
  iterator end() { return _M_elems + _M_size; }
  const_iterator begin() const { return _M_elems; }
  const_iterator end() const { return _M_elems + _M_size; }
  reverse_iterator rbegin() { return reverse_iterator(_M_elems + _M_size); }
  reverse_iterator rend() { return reverse_iterator(_M_elems); }
  const_reverse_iterator rbegin() const
  {
    return const_reverse_iterator(_M_elems + _M_size);
  }
  const_reverse_iterator rend() const
  {
    return const_reverse_iterator(_M_elems);
  }

  int size() const { return _M_size; }
  int at(int i) const { return _M_elems[i]; }

private:
  int _M_elems[16];
  int _M_size;
};

class FinalMemberRange final
{
public:
  FinalMemberRange()
  {
    _M_elems[0] = 1;
    _M_elems[1] = 2;
    _M_elems[2] = 3;
    _M_elems[3] = 4;
  }

  int* begin() { return _M_elems; }
  int* end() { return _M_elems + 4; }
  const int* begin() const { return _M_elems; }
  const int* end() const { return _M_elems + 4; }
  cxx14::reverse_iterator<int*> rbegin()
  {
    return cxx14::reverse_iterator<int*>(_M_elems + 4);
  }
  cxx14::reverse_iterator<int*> rend()
  {
    return cxx14::reverse_iterator<int*>(_M_elems);
  }
  cxx14::reverse_iterator<const int*> rbegin() const
  {
    return cxx14::reverse_iterator<const int*>(_M_elems + 4);
  }
  cxx14::reverse_iterator<const int*> rend() const
  {
    return cxx14::reverse_iterator<const int*>(_M_elems);
  }

private:
  int _M_elems[4];
};

class FinalReverseAccess final : public cxx14::reverse_iterator<int*>
{
public:
  explicit FinalReverseAccess(int* p) : cxx14::reverse_iterator<int*>(p) {}
  int* current_value() const { return this->current; }
  void rebase(int* p) { this->current = p; }
};

class FinalMoveAccess final : public cxx14::move_iterator<int*>
{
public:
  explicit FinalMoveAccess(int* p) : cxx14::move_iterator<int*>(p) {}
  int* current_value() const { return this->_M_current; }
  void rebase(int* p) { this->_M_current = p; }
};

class FinalBackInsertAccess final
    : public cxx14::back_insert_iterator<FinalIntSink>
{
public:
  explicit FinalBackInsertAccess(FinalIntSink& c)
      : cxx14::back_insert_iterator<FinalIntSink>(c)
  {
  }
  using cxx14::back_insert_iterator<FinalIntSink>::operator=;
  FinalIntSink* container_address() const { return this->container; }
};

class FinalFrontInsertAccess final
    : public cxx14::front_insert_iterator<FinalIntSink>
{
public:
  explicit FinalFrontInsertAccess(FinalIntSink& c)
      : cxx14::front_insert_iterator<FinalIntSink>(c)
  {
  }
  using cxx14::front_insert_iterator<FinalIntSink>::operator=;
  FinalIntSink* container_address() const { return this->container; }
};

class FinalInsertAccess final : public cxx14::insert_iterator<FinalIntSink>
{
public:
  FinalInsertAccess(FinalIntSink& c, FinalIntSink::iterator pos)
      : cxx14::insert_iterator<FinalIntSink>(c, pos)
  {
  }
  using cxx14::insert_iterator<FinalIntSink>::operator=;
  FinalIntSink* container_address() const { return this->container; }
  FinalIntSink::iterator position() const { return this->iter; }
};

class FinalDerivedStream final : public cxx14::istream_iterator<int>
{
public:
  explicit FinalDerivedStream(std::istream& s) : cxx14::istream_iterator<int>(s) {}
};

TEST(IteratorCxx14VirtualFinal, FinalUserTypesParticipateInNormalizationAndDispatch)
{
  int values[5] = {10, 20, 30, 40, 50};

  FinalArrayIterator first(values);
  FinalArrayIterator last(values + 5);
  EXPECT_EQ(5, cxx14::distance(first, last));
  FinalArrayIterator cursor = first;
  cxx14::advance(cursor, 2);
  EXPECT_EQ(30, *cursor);
  EXPECT_EQ(40, *cxx14::next(cursor));
  EXPECT_EQ(20, *cxx14::prev(cursor));
  EXPECT_EQ(3, cxx14::distance(cursor, last));

  FinalHostIterator host_first(values);
  FinalHostIterator host_last(values + 5);
  EXPECT_EQ(5, cxx14::distance(host_first, host_last));
  FinalHostIterator host_cursor = host_first;
  cxx14::advance(host_cursor, 3);
  EXPECT_EQ(40, *host_cursor);
  EXPECT_EQ(50, *cxx14::next(host_cursor));
  EXPECT_EQ(30, *cxx14::prev(host_cursor));
  EXPECT_EQ(2, cxx14::distance(host_cursor, host_last));
FinalCxxIterator cxx_first(values);
  FinalCxxIterator cxx_last(values + 5);
  EXPECT_EQ(5, cxx14::distance(cxx_first, cxx_last));
  FinalCxxIterator cxx_cursor = cxx_first;
  cxx14::advance(cxx_cursor, 1);
  EXPECT_EQ(20, *cxx_cursor);
cxx14::reverse_iterator<FinalArrayIterator> rev_first(last);
  cxx14::reverse_iterator<FinalArrayIterator> rev_last(first);
  EXPECT_EQ(50, *rev_first);
  EXPECT_EQ(40, *(rev_first + 1));
  EXPECT_EQ(30, rev_first[2]);
  EXPECT_EQ(5, cxx14::distance(rev_first, rev_last));
  EXPECT_EQ(50, *cxx14::make_reverse_iterator(last));
  cxx14::reverse_iterator<FinalArrayIterator> rev_cursor =
      cxx14::make_reverse_iterator(last - 1);
  EXPECT_EQ(40, *rev_cursor);
  EXPECT_EQ(30, *cxx14::next(rev_cursor));
  EXPECT_EQ(50, *cxx14::prev(rev_cursor));
  EXPECT_TRUE(rev_cursor.base() == last - 1);

  cxx14::move_iterator<FinalArrayIterator> move_first =
      cxx14::make_move_iterator(first);
  EXPECT_EQ(10, *move_first);
  ++move_first;
  EXPECT_EQ(20, *move_first);
  move_first++;
  EXPECT_EQ(30, *move_first);
  EXPECT_EQ(50, *(move_first + 2));
  EXPECT_EQ(20, move_first[-1]);
  EXPECT_TRUE(move_first.base() == first + 2);

  FinalElem elems[2] = {FinalElem(11), FinalElem(22)};
  cxx14::move_iterator<FinalElem*> melems = cxx14::make_move_iterator(elems);
  EXPECT_EQ(11, (*melems).get().value());
  EXPECT_EQ(22, (*++melems).get().value());
  const FinalElem* const_elems = elems;
  cxx14::move_iterator<const FinalElem*> mconst =
      cxx14::make_move_iterator(const_elems);
  EXPECT_TRUE(&(*mconst) == &elems[0]);

  DerivedFromNonFinal derived;
  EXPECT_EQ(7, derived.marker());
FinalBase final_obj;
  EXPECT_EQ(1, final_obj.marker());
}

TEST(IteratorCxx14VirtualFinal, FinalContainersRangesAndInsertersAcceptFinalTypes)
{
  FinalIntSink sink;
  cxx14::back_inserter(sink) = 1;
  cxx14::back_inserter(sink) = 2;
  int moved_back = 3;
  cxx14::back_inserter(sink) = cxx14::tag<int>(moved_back);
  EXPECT_EQ(3, sink.size());
  EXPECT_EQ(1, sink.at(0));
  EXPECT_EQ(2, sink.at(1));
  EXPECT_EQ(3, sink.at(2));

  cxx14::front_inserter(sink) = 0;
  int moved_front = 9;
  cxx14::front_inserter(sink) = cxx14::tag<int>(moved_front);
  EXPECT_EQ(5, sink.size());
  EXPECT_EQ(9, sink.at(0));
  EXPECT_EQ(0, sink.at(1));
  EXPECT_EQ(1, sink.at(2));
  EXPECT_EQ(2, sink.at(3));
  EXPECT_EQ(3, sink.at(4));

  {
    cxx14::insert_iterator<FinalIntSink> ins(sink, sink.begin() + 2);
    ins = 7;
    int moved_insert = 8;
    ins = cxx14::tag<int>(moved_insert);
  }
  EXPECT_EQ(7, sink.size());
  EXPECT_EQ(9, sink.at(0));
  EXPECT_EQ(0, sink.at(1));
  EXPECT_EQ(7, sink.at(2));
  EXPECT_EQ(8, sink.at(3));
  EXPECT_EQ(1, sink.at(4));
  EXPECT_EQ(2, sink.at(5));
  EXPECT_EQ(3, sink.at(6));

  EXPECT_TRUE(cxx14::begin(sink) == sink.begin());
  EXPECT_TRUE(cxx14::end(sink) == sink.end());
  EXPECT_EQ(9, *cxx14::begin(sink));
  EXPECT_EQ(3, *(cxx14::end(sink) - 1));
  EXPECT_EQ(9, *cxx14::cbegin(sink));
  EXPECT_EQ(3, *cxx14::crbegin(sink));
  EXPECT_EQ(3, *cxx14::rbegin(sink));
  EXPECT_TRUE(cxx14::rend(sink).base() == sink.begin());
  EXPECT_TRUE(cxx14::crend(sink).base() == sink.begin());

  const FinalIntSink& const_sink = sink;
  EXPECT_TRUE(cxx14::cbegin(const_sink) == sink.begin());
  EXPECT_TRUE(cxx14::cend(const_sink) == sink.end());
  EXPECT_EQ(9, *cxx14::begin(const_sink));

  FinalMemberRange members;
  EXPECT_TRUE(cxx14::begin(members) == members.begin());
  EXPECT_TRUE(cxx14::end(members) == members.end());
  EXPECT_EQ(1, *cxx14::begin(members));
  EXPECT_EQ(4, *(cxx14::end(members) - 1));
  EXPECT_EQ(1, *cxx14::cbegin(members));
  EXPECT_EQ(4, *cxx14::crbegin(members));
  EXPECT_EQ(4, *cxx14::rbegin(members));
  EXPECT_EQ(3, *(cxx14::rbegin(members) + 1));
  EXPECT_TRUE(cxx14::rend(members).base() == members.begin());
  EXPECT_TRUE(cxx14::crend(members).base() == members.begin());

  int arr[3] = {5, 6, 7};
  EXPECT_TRUE(cxx14::begin(arr) == arr);
  EXPECT_TRUE(cxx14::end(arr) == arr + 3);
  EXPECT_EQ(7, *cxx14::rbegin(arr));
  EXPECT_EQ(7, *cxx14::crbegin(arr));
  EXPECT_EQ(5, *cxx14::cbegin(arr));
}

TEST(IteratorCxx14VirtualFinal, DerivedAdaptersReuseProtectedStateAndStreamsStayUsable)
{
  int values[4] = {1, 2, 3, 4};

  FinalReverseAccess rev(values + 4);
  EXPECT_TRUE(rev.current_value() == values + 4);
  EXPECT_EQ(4, *rev);
  rev.rebase(values + 2);
  EXPECT_EQ(2, *rev);

  FinalMoveAccess mv(values + 1);
  EXPECT_TRUE(mv.current_value() == values + 1);
  EXPECT_EQ(2, *mv);
  mv.rebase(values + 3);
  EXPECT_EQ(4, *mv);

  FinalIntSink sink;
  FinalBackInsertAccess back(sink);
  EXPECT_TRUE(back.container_address() == &sink);
  back = 10;
  EXPECT_EQ(1, sink.size());
  EXPECT_EQ(10, sink.at(0));

  FinalFrontInsertAccess front(sink);
  EXPECT_TRUE(front.container_address() == &sink);
  front = 20;
  EXPECT_EQ(2, sink.size());
  EXPECT_EQ(20, sink.at(0));
  EXPECT_EQ(10, sink.at(1));

  FinalInsertAccess ins(sink, sink.begin());
  EXPECT_TRUE(ins.container_address() == &sink);
  EXPECT_TRUE(ins.position() == sink.begin());
  ins = 30;
  EXPECT_EQ(3, sink.size());
  EXPECT_EQ(30, sink.at(0));
  EXPECT_TRUE(ins.position() == sink.begin() + 1);

  std::istringstream input("7 8 9");
  cxx14::istream_iterator<int> first(input), last;
  EXPECT_TRUE(first != last);
  EXPECT_EQ(7, *first);
  EXPECT_TRUE(first.operator->() == &(*first));
  ++first;
  EXPECT_EQ(8, *first);
  first++;
  EXPECT_EQ(9, *first);
  ++first;
  EXPECT_TRUE(first == last);

  std::istringstream derived_input("42");
  FinalDerivedStream derived_first(derived_input);
  cxx14::istream_iterator<int> derived_last;
  EXPECT_TRUE(derived_first != derived_last);
  EXPECT_EQ(42, *derived_first);
  ++derived_first;
  EXPECT_TRUE(derived_first == derived_last);

  std::istringstream buf_input("abc");
  cxx14::istreambuf_iterator<char> sb_first(buf_input), sb_last;
  EXPECT_TRUE(sb_first != sb_last);
  EXPECT_EQ('a', *sb_first);
  ++sb_first;
  EXPECT_EQ('b', *sb_first);
  sb_first++;
  EXPECT_EQ('c', *sb_first);
  ++sb_first;
  EXPECT_TRUE(sb_first == sb_last);

  std::ostringstream output;
  cxx14::ostream_iterator<int> out(output, " ");
  *out = 1;
  ++out;
  *out = 2;
  ++out;
  EXPECT_EQ("1 2 ", output.str());

  std::ostringstream buf_output;
  cxx14::ostreambuf_iterator<char> out_buf(buf_output.rdbuf());
  *out_buf = 'x';
  ++out_buf;
  EXPECT_FALSE(out_buf.failed());
  EXPECT_EQ("x", buf_output.str());
}

}
