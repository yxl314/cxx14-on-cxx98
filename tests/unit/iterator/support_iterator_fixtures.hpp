// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_ITERATOR_SUPPORT_ITERATOR_FIXTURES_HPP
#define CXX14_TESTS_UNIT_ITERATOR_SUPPORT_ITERATOR_FIXTURES_HPP 1

#include <cstddef>
#include <iterator>
#include <streambuf>
#include <vector>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace iterator_test_support
{

struct counters
{
  int increments;
  int decrements;
  int subtractions;
  int advances;
  counters() : increments(0), decrements(0), subtractions(0), advances(0) {}
  void reset()
  {
    increments = 0;
    decrements = 0;
    subtractions = 0;
    advances = 0;
  }
};

class input_counting_iterator
{
public:
  typedef cxx14::input_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;

  input_counting_iterator() : _p(0), _counter(0) {}
  input_counting_iterator(const int* p, counters* c) : _p(p), _counter(c) {}

  reference operator*() const { return *_p; }
  pointer operator->() const { return _p; }

  input_counting_iterator& operator++()
  {
    ++_p;
    if (_counter) ++_counter->increments;
    return *this;
  }
  input_counting_iterator operator++(int)
  {
    input_counting_iterator old(*this);
    ++(*this);
    return old;
  }
  bool operator==(const input_counting_iterator& rhs) const { return _p == rhs._p; }
  bool operator!=(const input_counting_iterator& rhs) const { return _p != rhs._p; }

private:
  const int* _p;
  counters* _counter;
};

class forward_counting_iterator
{
public:
  typedef cxx14::forward_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;

  forward_counting_iterator() : _p(0), _counter(0) {}
  forward_counting_iterator(const int* p, counters* c) : _p(p), _counter(c) {}

  reference operator*() const { return *_p; }
  pointer operator->() const { return _p; }

  forward_counting_iterator& operator++()
  {
    ++_p;
    if (_counter) ++_counter->increments;
    return *this;
  }
  forward_counting_iterator operator++(int)
  {
    forward_counting_iterator old(*this);
    ++(*this);
    return old;
  }
  bool operator==(const forward_counting_iterator& rhs) const { return _p == rhs._p; }
  bool operator!=(const forward_counting_iterator& rhs) const { return _p != rhs._p; }

private:
  const int* _p;
  counters* _counter;
};

class bidirectional_counting_iterator
{
public:
  typedef cxx14::bidirectional_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;

  bidirectional_counting_iterator() : _p(0), _counter(0) {}
  bidirectional_counting_iterator(const int* p, counters* c) : _p(p), _counter(c) {}

  reference operator*() const { return *_p; }
  pointer operator->() const { return _p; }

  bidirectional_counting_iterator& operator++()
  {
    ++_p;
    if (_counter) ++_counter->increments;
    return *this;
  }
  bidirectional_counting_iterator operator++(int)
  {
    bidirectional_counting_iterator old(*this);
    ++(*this);
    return old;
  }
  bidirectional_counting_iterator& operator--()
  {
    --_p;
    if (_counter) ++_counter->decrements;
    return *this;
  }
  bidirectional_counting_iterator operator--(int)
  {
    bidirectional_counting_iterator old(*this);
    --(*this);
    return old;
  }
  bool operator==(const bidirectional_counting_iterator& rhs) const
  { return _p == rhs._p; }
  bool operator!=(const bidirectional_counting_iterator& rhs) const
  { return _p != rhs._p; }

private:
  const int* _p;
  counters* _counter;
};

class random_counting_iterator
{
public:
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;

  random_counting_iterator() : _p(0), _counter(0) {}
  random_counting_iterator(const int* p, counters* c) : _p(p), _counter(c) {}

  reference operator*() const { return *_p; }
  pointer operator->() const { return _p; }
  reference operator[](difference_type n) const { return _p[n]; }

  random_counting_iterator& operator++()
  {
    ++_p;
    if (_counter) ++_counter->increments;
    return *this;
  }
  random_counting_iterator operator++(int)
  {
    random_counting_iterator old(*this);
    ++(*this);
    return old;
  }
  random_counting_iterator& operator--()
  {
    --_p;
    if (_counter) ++_counter->decrements;
    return *this;
  }
  random_counting_iterator operator--(int)
  {
    random_counting_iterator old(*this);
    --(*this);
    return old;
  }
  random_counting_iterator& operator+=(difference_type n)
  {
    _p += n;
    if (_counter) ++_counter->advances;
    return *this;
  }
  random_counting_iterator& operator-=(difference_type n)
  {
    _p -= n;
    if (_counter) ++_counter->decrements;
    return *this;
  }
  random_counting_iterator operator+(difference_type n) const
  { return random_counting_iterator(_p + n, _counter); }
  random_counting_iterator operator-(difference_type n) const
  { return random_counting_iterator(_p - n, _counter); }
  difference_type operator-(const random_counting_iterator& rhs) const
  {
    if (_counter) ++_counter->subtractions;
    return _p - rhs._p;
  }
  bool operator==(const random_counting_iterator& rhs) const
  { return _p == rhs._p; }
  bool operator!=(const random_counting_iterator& rhs) const
  { return _p != rhs._p; }
  bool operator<(const random_counting_iterator& rhs) const
  { return _p < rhs._p; }
  bool operator>(const random_counting_iterator& rhs) const
  { return _p > rhs._p; }
  bool operator<=(const random_counting_iterator& rhs) const
  { return _p <= rhs._p; }
  bool operator>=(const random_counting_iterator& rhs) const
  { return _p >= rhs._p; }

private:
  const int* _p;
  counters* _counter;
};

class host_input_counting_iterator
{
public:
  typedef ::std::input_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;

  host_input_counting_iterator() : _p(0), _counter(0) {}
  host_input_counting_iterator(const int* p, counters* c) : _p(p), _counter(c) {}

  reference operator*() const { return *_p; }
  pointer operator->() const { return _p; }

  host_input_counting_iterator& operator++()
  {
    ++_p;
    if (_counter) ++_counter->increments;
    return *this;
  }
  host_input_counting_iterator operator++(int)
  {
    host_input_counting_iterator old(*this);
    ++(*this);
    return old;
  }
  bool operator==(const host_input_counting_iterator& rhs) const
  { return _p == rhs._p; }
  bool operator!=(const host_input_counting_iterator& rhs) const
  { return _p != rhs._p; }

private:
  const int* _p;
  counters* _counter;
};

class host_forward_counting_iterator
{
public:
  typedef ::std::forward_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;

  host_forward_counting_iterator() : _p(0), _counter(0) {}
  host_forward_counting_iterator(const int* p, counters* c) : _p(p), _counter(c) {}

  reference operator*() const { return *_p; }
  pointer operator->() const { return _p; }

  host_forward_counting_iterator& operator++()
  {
    ++_p;
    if (_counter) ++_counter->increments;
    return *this;
  }
  host_forward_counting_iterator operator++(int)
  {
    host_forward_counting_iterator old(*this);
    ++(*this);
    return old;
  }
  bool operator==(const host_forward_counting_iterator& rhs) const
  { return _p == rhs._p; }
  bool operator!=(const host_forward_counting_iterator& rhs) const
  { return _p != rhs._p; }

private:
  const int* _p;
  counters* _counter;
};

class movable
{
public:
  movable() : value(0) {}
  explicit movable(int v) : value(v) {}
  movable(const movable& other) : value(other.value) {}
  movable(const cxx14::tag<movable>& other) : value(other.get().value)
  {
    other.get().value = -1;
  }
  movable& operator=(const movable& other)
  {
    value = other.value;
    return *this;
  }
  movable& operator=(const cxx14::tag<movable>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
  int value;
};

class tag_sequence
{
public:
  typedef movable value_type;
  typedef ::std::vector<movable>::iterator iterator;

  tag_sequence() : tag_back_calls(0), tag_front_calls(0), tag_insert_calls(0) {}

  tag_sequence* operator&() { return 0; }
  const tag_sequence* operator&() const { return 0; }

  void push_back(const movable& value) { _items.push_back(value); }
  void push_back(const cxx14::tag<movable>& value)
  {
    ++tag_back_calls;
    movable stolen(value);
    _items.push_back(stolen);
  }
  void push_front(const movable& value) { _items.insert(_items.begin(), value); }
  void push_front(const cxx14::tag<movable>& value)
  {
    ++tag_front_calls;
    movable stolen(value);
    _items.insert(_items.begin(), stolen);
  }
  iterator insert(iterator pos, const movable& value)
  { return _items.insert(pos, value); }
  iterator insert(iterator pos, const cxx14::tag<movable>& value)
  {
    ++tag_insert_calls;
    movable stolen(value);
    return _items.insert(pos, stolen);
  }

  ::std::vector<movable>& items() { return _items; }

  int tag_back_calls;
  int tag_front_calls;
  int tag_insert_calls;

private:
  ::std::vector<movable> _items;
};

class proxy_reference
{
public:
  explicit proxy_reference(int* p) : _p(p) {}
  proxy_reference(const proxy_reference& other) : _p(other._p) {}
  proxy_reference& operator=(int v)
  {
    *_p = v;
    return *this;
  }
  proxy_reference& operator=(const proxy_reference& other)
  {
    *_p = *other._p;
    return *this;
  }
  int get() const { return *_p; }

private:
  int* _p;
};

class proxy_iterator
{
public:
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef proxy_reference reference;

  proxy_iterator() : _p(0) {}
  explicit proxy_iterator(int* p) : _p(p) {}

  reference operator*() const { return proxy_reference(_p); }
  pointer operator->() const { return _p; }
  reference operator[](difference_type n) const { return proxy_reference(_p + n); }

  proxy_iterator& operator++()
  {
    ++_p;
    return *this;
  }
  proxy_iterator operator++(int)
  {
    proxy_iterator old(*this);
    ++(*this);
    return old;
  }
  proxy_iterator& operator--()
  {
    --_p;
    return *this;
  }
  proxy_iterator operator--(int)
  {
    proxy_iterator old(*this);
    --(*this);
    return old;
  }
  proxy_iterator& operator+=(difference_type n)
  {
    _p += n;
    return *this;
  }
  proxy_iterator operator+(difference_type n) const { return proxy_iterator(_p + n); }
  proxy_iterator operator-(difference_type n) const { return proxy_iterator(_p - n); }
  difference_type operator-(const proxy_iterator& rhs) const { return _p - rhs._p; }
  bool operator==(const proxy_iterator& rhs) const { return _p == rhs._p; }
  bool operator!=(const proxy_iterator& rhs) const { return _p != rhs._p; }
  bool operator<(const proxy_iterator& rhs) const { return _p < rhs._p; }
  bool operator>(const proxy_iterator& rhs) const { return _p > rhs._p; }
  bool operator<=(const proxy_iterator& rhs) const { return _p <= rhs._p; }
  bool operator>=(const proxy_iterator& rhs) const { return _p >= rhs._p; }

private:
  int* _p;
};

inline int* hijack_sentinel_address()
{
  static int sentinel = 20141210;
  return &sentinel;
}

class address_hijack_proxy
{
public:
  address_hijack_proxy* operator&()
  { return reinterpret_cast<address_hijack_proxy*>(hijack_sentinel_address()); }
  int value;
};

class address_hijack_null
{
public:
  address_hijack_null* operator&() { return 0; }
  int value;
};

class address_hijack_const_only
{
public:
  const address_hijack_const_only* operator&() const
  { return reinterpret_cast<const address_hijack_const_only*>(hijack_sentinel_address()); }
  int value;
};

class stream_read_trap
{
public:
  stream_read_trap() : value(0) {}
  stream_read_trap* operator&() { return 0; }
  int value;
};

inline ::std::istream& operator>>(::std::istream& in, stream_read_trap& trap)
{ return in >> trap.value; }

class one_char_streambuf : public ::std::streambuf
{
public:
  explicit one_char_streambuf(char ch) : _ch(ch)
  { this->setg(&_ch, &_ch, &_ch + 1); }

private:
  char _ch;
};

class range_streambuf : public ::std::streambuf
{
public:
  range_streambuf(char* begin, char* end) { this->setg(begin, begin, end); }
};

class failing_write_streambuf : public ::std::streambuf
{
protected:
  virtual int_type overflow(int_type)
  { return traits_type::eof(); }
};

}

#endif
