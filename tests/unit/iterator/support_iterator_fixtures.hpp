// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试共享夹具（辅助头，不是 *_test.cpp，不单独注册 CTest）。
//
// 只使用公开接口：<cxx14/iterator/iterator.hpp>、<cxx14/move/move.hpp>、
// <cxx14/type_traits/type_traits.hpp>。全部定义在测试命名空间内、类内联或 inline
// 函数，可安全被多个测试 TU 包含（无跨 TU 可变全局状态）。
//
// 夹具分工：
//   * counting 迭代器族：四类 cxx14 tag（input/forward/bidirectional/random_access），
//     记录 ++ / -- / / - / += 次数，用于锁定 distance/advance 的类别最优路径；
//   * 宿主 std tag 迭代器：std::input / std::forward 派生 tag，用于锁定归一互操作；
//   * movable + tag_sequence：C++98 tag<T> 移动载体与插入迭代器的容器地址绕过；
//   * proxy_reference/proxy_iterator：代理引用迭代器（reference 非引用类型）；
//   * 三种 operator& 劫持元素：reverse_iterator / istream_iterator 的 DR 2188 回归；
//   * streambuf 夹具：单字符、区间、写失败——流迭代器的缓存/失败边界。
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

// ---------------------------------------------------------------------------
// 操作计次：distance/advance 的“类别最优路径”可观察量。
// ---------------------------------------------------------------------------
struct counters
{
  int increments;
  int decrements;
  int subtractions;   // random access distance 用 operator-
  int advances;       // random access advance 用 operator+=
  counters() : increments(0), decrements(0), subtractions(0), advances(0) {}
  void reset()
  {
    increments = 0;
    decrements = 0;
    subtractions = 0;
    advances = 0;
  }
};

// input 类别：只支持单遍 ++/*/==/!=。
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

// forward 类别：派生自 input，用于验证 distance/advance 走 input 路径。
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

// bidirectional 类别：正负 advance、distance 的线性回退路径。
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

// random_access 类别：distance 用一次 operator-，advance 用一次 operator+=。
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

// 宿主 std tag 迭代器：类别 typedef 是 ::std::*_iterator_tag（不是 cxx14 tag）。
// 宿主 input tag 与宿主 forward tag（派生自 input）用于锁定 tag 归一互操作。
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

// ---------------------------------------------------------------------------
// C++98 移动语义载体：类类型由 tag<T> 表达“可被搬空”，供 move_iterator 与
// 插入迭代器的 B 类边界（C++14 T&& 的 C++98 载体）使用。
// ---------------------------------------------------------------------------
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

// 支持 push_back / push_front / insert 且**重载 operator&** 的容器：
// 插入迭代器必须绕过 operator& 取容器真实地址（取到 0 指针即崩/失败）。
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

// ---------------------------------------------------------------------------
// 代理引用迭代器：iterator_traits<It>::reference 是**非引用**的值类型（代理）。
// move_iterator 必须原样保留代理（C++14 conditional 语义），写穿透仍可用。
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// operator& 劫持元素（DR 2188 / LWG 1052 / BUG-ITERATOR-002/003 回归）：
// 取真实地址必须用 addressof 语义，裸 & 会得到代理地址 / 空指针 / const 指针。
// 真实地址一律由数组指针算术给出（不经过 operator&）。
// ---------------------------------------------------------------------------
inline int* hijack_sentinel_address()
{
  static int sentinel = 20141210;
  return &sentinel;
}

// 形态一：operator& 返回“代理地址”（既非空也非元素真实地址）。
class address_hijack_proxy
{
public:
  address_hijack_proxy* operator&()
  { return reinterpret_cast<address_hijack_proxy*>(hijack_sentinel_address()); }
  int value;
};

// 形态二：operator& 返回空指针。
class address_hijack_null
{
public:
  address_hijack_null* operator&() { return 0; }
  int value;
};

// 形态三：只有 const 限定 operator&（裸 & 会得到 const 指针）。
class address_hijack_const_only
{
public:
  const address_hijack_const_only* operator&() const
  { return reinterpret_cast<const address_hijack_const_only*>(hijack_sentinel_address()); }
  int value;
};

// istream_iterator<T> 的元素类型：读入后 operator-> 必须给真实地址。
class stream_read_trap
{
public:
  stream_read_trap() : value(0) {}
  stream_read_trap* operator&() { return 0; }
  int value;
};

inline ::std::istream& operator>>(::std::istream& in, stream_read_trap& trap)
{ return in >> trap.value; }

// ---------------------------------------------------------------------------
// streambuf 夹具。
// ---------------------------------------------------------------------------

// 单字符输入缓冲：读一个字符后 sbumpc/underflow 返回 eof。
class one_char_streambuf : public ::std::streambuf
{
public:
  explicit one_char_streambuf(char ch) : _ch(ch)
  { this->setg(&_ch, &_ch, &_ch + 1); }

private:
  char _ch;
};

// 区间输入缓冲：由调用方提供可写 char 数组 [begin, end)。
class range_streambuf : public ::std::streambuf
{
public:
  range_streambuf(char* begin, char* end) { this->setg(begin, begin, end); }
};

// 写出失败缓冲：无可用 put 区，overflow 恒返回 eof → sputc 失败。
class failing_write_streambuf : public ::std::streambuf
{
protected:
  virtual int_type overflow(int_type)
  { return traits_type::eof(); }
};

} // namespace iterator_test_support

#endif
