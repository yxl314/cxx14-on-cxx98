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

static_assert(!std::is_polymorphic<cxx14::input_iterator_tag>::value,
              "input_iterator_tag 必须是空值类型");
static_assert(!std::is_polymorphic<cxx14::output_iterator_tag>::value,
              "output_iterator_tag 必须是空值类型");
static_assert(!std::is_polymorphic<cxx14::forward_iterator_tag>::value,
              "forward_iterator_tag 必须是空值类型");
static_assert(!std::is_polymorphic<cxx14::bidirectional_iterator_tag>::value,
              "bidirectional_iterator_tag 必须是空值类型");
static_assert(!std::is_polymorphic<cxx14::random_access_iterator_tag>::value,
              "random_access_iterator_tag 必须是空值类型");
static_assert(!std::is_final<cxx14::input_iterator_tag>::value,
              "input_iterator_tag 不得标 final（GCC 6.4 无 final）");
static_assert(!std::is_final<cxx14::output_iterator_tag>::value,
              "output_iterator_tag 不得标 final（GCC 6.4 无 final）");
static_assert(!std::is_final<cxx14::forward_iterator_tag>::value,
              "forward_iterator_tag 不得标 final（GCC 6.4 无 final）");
static_assert(!std::is_final<cxx14::bidirectional_iterator_tag>::value,
              "bidirectional_iterator_tag 不得标 final（GCC 6.4 无 final）");
static_assert(!std::is_final<cxx14::random_access_iterator_tag>::value,
              "random_access_iterator_tag 不得标 final（GCC 6.4 无 final）");

static_assert(std::is_base_of<cxx14::input_iterator_tag,
                               cxx14::forward_iterator_tag>::value,
              "forward 派生自 input");
static_assert(std::is_base_of<cxx14::forward_iterator_tag,
                               cxx14::bidirectional_iterator_tag>::value,
              "bidirectional 派生自 forward");
static_assert(std::is_base_of<cxx14::bidirectional_iterator_tag,
                               cxx14::random_access_iterator_tag>::value,
              "random_access 派生自 bidirectional");
static_assert(!std::is_base_of<cxx14::input_iterator_tag,
                               cxx14::output_iterator_tag>::value,
              "output 独立于 input 层次");
static_assert(!std::is_base_of<cxx14::output_iterator_tag,
                               cxx14::input_iterator_tag>::value,
              "input 不派生自 output");

static_assert(!std::is_polymorphic<cxx14::reverse_iterator<int*> >::value,
              "reverse_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::move_iterator<int*> >::value,
              "move_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::back_insert_iterator<FinalIntSink> >::value,
              "back_insert_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::front_insert_iterator<FinalIntSink> >::value,
              "front_insert_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::insert_iterator<FinalIntSink> >::value,
              "insert_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::istream_iterator<int> >::value,
              "istream_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::ostream_iterator<int> >::value,
              "ostream_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::istreambuf_iterator<char> >::value,
              "istreambuf_iterator 值语义，无虚函数");
static_assert(!std::is_polymorphic<cxx14::ostreambuf_iterator<char> >::value,
              "ostreambuf_iterator 值语义，无虚函数");
static_assert(!std::has_virtual_destructor<cxx14::reverse_iterator<int*> >::value,
              "reverse_iterator 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::move_iterator<int*> >::value,
              "move_iterator 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::istream_iterator<int> >::value,
              "istream_iterator 无虚析构");
static_assert(!std::has_virtual_destructor<cxx14::istreambuf_iterator<char> >::value,
              "istreambuf_iterator 无虚析构");
static_assert(!std::is_final<cxx14::reverse_iterator<int*> >::value,
              "reverse_iterator 不得标 final（GCC 6.4 无 final，允许派生访问）");
static_assert(!std::is_final<cxx14::move_iterator<int*> >::value,
              "move_iterator 不得标 final（GCC 6.4 无 final，允许派生访问）");
static_assert(!std::is_final<cxx14::back_insert_iterator<FinalIntSink> >::value,
              "back_insert_iterator 不得标 final");
static_assert(!std::is_final<cxx14::front_insert_iterator<FinalIntSink> >::value,
              "front_insert_iterator 不得标 final");
static_assert(!std::is_final<cxx14::insert_iterator<FinalIntSink> >::value,
              "insert_iterator 不得标 final");
static_assert(!std::is_final<cxx14::istream_iterator<int> >::value,
              "istream_iterator 不得标 final");
static_assert(!std::is_final<cxx14::ostream_iterator<int> >::value,
              "ostream_iterator 不得标 final");
static_assert(!std::is_final<cxx14::istreambuf_iterator<char> >::value,
              "istreambuf_iterator 不得标 final");
static_assert(!std::is_final<cxx14::ostreambuf_iterator<char> >::value,
              "ostreambuf_iterator 不得标 final");

static_assert(std::is_same<cxx14::iterator_traits<int*>::iterator_category,
                           cxx14::random_access_iterator_tag>::value,
              "int* 类别为 random_access");
static_assert(std::is_same<cxx14::iterator_traits<int*>::value_type, int>::value,
              "int* value_type");
static_assert(std::is_same<cxx14::iterator_traits<int*>::pointer, int*>::value,
              "int* pointer");
static_assert(std::is_same<cxx14::iterator_traits<int*>::reference, int&>::value,
              "int* reference");
static_assert(std::is_same<cxx14::iterator_traits<const int*>::value_type,
                           int>::value,
              "const int* value_type 去 const");
static_assert(std::is_same<cxx14::iterator_traits<const int*>::pointer,
                           const int*>::value,
              "const int* pointer");
static_assert(std::is_same<cxx14::iterator_traits<const int*>::reference,
                           const int&>::value,
              "const int* reference");
static_assert(std::is_same<cxx14::iterator_traits<FinalArrayIterator>::iterator_category,
                           cxx14::random_access_iterator_tag>::value,
              "final 迭代器走通用 traits 转发");
static_assert(std::is_same<cxx14::iterator_traits<FinalArrayIterator>::value_type,
                           int>::value,
              "final 迭代器 value_type 转发");
static_assert(std::is_same<cxx14::iterator_traits<FinalArrayIterator>::pointer,
                           int*>::value,
              "final 迭代器 pointer 转发");

static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::reverse_iterator<int*> >::iterator_category,
                           cxx14::random_access_iterator_tag>::value,
              "reverse_iterator 转发底层类别");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::reverse_iterator<int*> >::reference,
                           int&>::value,
              "reverse_iterator 转发底层 reference");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::move_iterator<int*> >::value_type,
                           int>::value,
              "move_iterator 转发 value_type");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::move_iterator<int*> >::reference,
                           int>::value,
              "move_iterator 非类类型 reference 为 T");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::back_insert_iterator<FinalIntSink> >::
                               iterator_category,
                           cxx14::output_iterator_tag>::value,
              "back_insert_iterator 为 output 迭代器");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::back_insert_iterator<FinalIntSink> >::
                               value_type,
                           void>::value,
              "back_insert_iterator value_type 为 void");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::istream_iterator<int> >::iterator_category,
                           cxx14::input_iterator_tag>::value,
              "istream_iterator 为 input 迭代器");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::istream_iterator<int> >::reference,
                           const int&>::value,
              "istream_iterator reference 为 const T&");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::istreambuf_iterator<char> >::reference,
                           char>::value,
              "istreambuf_iterator reference 保留 LWG 445 口径 char");
static_assert(std::is_same<cxx14::iterator_traits<
                               cxx14::ostreambuf_iterator<char> >::iterator_category,
                           cxx14::output_iterator_tag>::value,
              "ostreambuf_iterator 为 output 迭代器");

static_assert(!std::is_abstract<cxx14::reverse_iterator<int*> >::value,
              "reverse_iterator 具体类型");
static_assert(!std::is_abstract<cxx14::move_iterator<int*> >::value,
              "move_iterator 具体类型");
static_assert(!std::is_abstract<cxx14::istream_iterator<int> >::value,
              "istream_iterator 具体类型");

TEST(IteratorCxx14VirtualFinal, PublicClassesAreNonPolymorphicAndNotFinal)
{
  EXPECT_FALSE(std::is_final<cxx14::reverse_iterator<int*> >::value);
  EXPECT_FALSE(std::is_final<cxx14::move_iterator<int*> >::value);
  EXPECT_FALSE(std::is_final<cxx14::back_insert_iterator<FinalIntSink> >::value);
  EXPECT_FALSE(std::is_final<cxx14::istream_iterator<int> >::value);
  EXPECT_FALSE(std::is_final<cxx14::istreambuf_iterator<char> >::value);

  EXPECT_FALSE(std::is_polymorphic<cxx14::reverse_iterator<int*> >::value);
  EXPECT_FALSE(std::is_polymorphic<cxx14::istreambuf_iterator<char> >::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::ostream_iterator<int> >::value);

  cxx14::forward_iterator_tag forward_tag;
  cxx14::input_iterator_tag input_tag = forward_tag;
  (void)input_tag;
  cxx14::random_access_iterator_tag random_tag;
  cxx14::bidirectional_iterator_tag bidi_tag = random_tag;
  (void)bidi_tag;
  EXPECT_TRUE((std::is_base_of<cxx14::input_iterator_tag,
                               cxx14::forward_iterator_tag>::value));
}

static_assert(std::is_same<cxx14::normalize_iterator_tag<FinalHostTag>::type,
                           cxx14::random_access_iterator_tag>::value,
              "final 宿主派生 tag 归一为 cxx14 random_access");
static_assert(std::is_same<cxx14::normalize_iterator_tag<FinalCxxTag>::type,
                           FinalCxxTag>::value,
              "final 本库派生 tag 原样保留");
static_assert(std::is_same<cxx14::iterator_category_t<FinalHostIterator>::type,
                           cxx14::random_access_iterator_tag>::value,
              "final 宿主 tag 迭代器 iterator_category_t 归一");
static_assert(std::is_same<cxx14::iterator_category_t<FinalArrayIterator>::type,
                           cxx14::random_access_iterator_tag>::value,
              "final 本库 tag 迭代器 iterator_category_t 保持");
static_assert(std::is_same<cxx14::iterator_category_t<FinalCxxIterator>::type,
                           FinalCxxTag>::value,
              "final 本库派生 tag 迭代器 iterator_category_t 保留");
static_assert(std::is_same<cxx14::iterator_traits<FinalHostIterator>::
                               iterator_category,
                           FinalHostTag>::value,
              "iterator_traits 原样转发 final 宿主 tag");

static_assert(std::is_same<
                  decltype(*std::declval<cxx14::move_iterator<FinalElem*> >()),
                  cxx14::tag<FinalElem> >::value,
              "move_iterator<final 类*> 解引用返回 tag<FinalElem>");
static_assert(std::is_same<
                  decltype(*std::declval<cxx14::move_iterator<const FinalElem*> >()),
                  const FinalElem&>::value,
              "move_iterator<const final 类*> 保留 const 类引用（B 边界）");
static_assert(std::is_same<
                  decltype(*std::declval<cxx14::move_iterator<int*> >()),
                  int>::value,
              "move_iterator<int*> 非类 reference 按值返回 int");

static_assert(std::is_final<FinalBase>::value, "FinalBase 标 final");
static_assert(!std::is_final<NonFinalBase>::value, "NonFinalBase 不得标 final");
static_assert(std::is_final<DerivedFromNonFinal>::value,
              "final 派生类保持 final");
static_assert(std::is_base_of<NonFinalBase, DerivedFromNonFinal>::value,
              "final 派生类仍可完成派生/基类关系判定");
static_assert(!std::is_polymorphic<DerivedFromNonFinal>::value,
              "final 派生类无虚函数");
static_assert(std::is_final<FinalHostTag>::value, "FinalHostTag 标 final");
static_assert(std::is_final<FinalCxxTag>::value, "FinalCxxTag 标 final");
static_assert(std::is_final<FinalArrayIterator>::value,
              "FinalArrayIterator 标 final");
static_assert(std::is_final<FinalHostIterator>::value,
              "FinalHostIterator 标 final");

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
  EXPECT_TRUE((std::is_same<
               decltype(cxx14::normalize_iterator_category(host_first)),
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((std::is_same<
               decltype(cxx14::normalize_iterator_category(first)),
               cxx14::random_access_iterator_tag>::value));

  FinalCxxIterator cxx_first(values);
  FinalCxxIterator cxx_last(values + 5);
  EXPECT_EQ(5, cxx14::distance(cxx_first, cxx_last));
  FinalCxxIterator cxx_cursor = cxx_first;
  cxx14::advance(cxx_cursor, 1);
  EXPECT_EQ(20, *cxx_cursor);
  EXPECT_TRUE((std::is_same<
               decltype(cxx14::normalize_iterator_category(cxx_first)),
               FinalCxxTag>::value));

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
  EXPECT_TRUE(std::is_final<DerivedFromNonFinal>::value);
  FinalBase final_obj;
  EXPECT_EQ(1, final_obj.marker());
}

static_assert(std::is_final<FinalIntSink>::value, "FinalIntSink 标 final");
static_assert(std::is_final<FinalMemberRange>::value,
              "FinalMemberRange 标 final");
static_assert(std::is_same<decltype(cxx14::begin(std::declval<FinalIntSink&>())),
                           int*>::value,
              "final 容器 begin 走 iterator typedef");
static_assert(std::is_same<decltype(cxx14::cbegin(std::declval<FinalIntSink&>())),
                           const int*>::value,
              "final 容器 cbegin 走 const_iterator typedef");
static_assert(std::is_same<decltype(cxx14::rbegin(std::declval<FinalIntSink&>())),
                           cxx14::reverse_iterator<int*> >::value,
              "final 容器 rbegin 走 reverse_iterator typedef");
static_assert(std::is_same<decltype(cxx14::crbegin(std::declval<FinalIntSink&>())),
                           cxx14::reverse_iterator<const int*> >::value,
              "final 容器 crbegin 走 const_reverse_iterator typedef");
static_assert(std::is_same<decltype(cxx14::begin(std::declval<FinalMemberRange&>())),
                           int*>::value,
              "final 成员-only range begin 走成员兜底");
static_assert(std::is_same<decltype(cxx14::cbegin(std::declval<FinalMemberRange&>())),
                           const int*>::value,
              "final 成员-only range cbegin 走 const 成员兜底");
static_assert(std::is_same<decltype(cxx14::rbegin(std::declval<FinalMemberRange&>())),
                           cxx14::reverse_iterator<int*> >::value,
              "final 成员-only range rbegin 走成员兜底");
static_assert(std::is_same<decltype(cxx14::crbegin(std::declval<FinalMemberRange&>())),
                           cxx14::reverse_iterator<const int*> >::value,
              "final 成员-only range crbegin 走 const 成员兜底");

static_assert(std::is_same<cxx14::back_insert_iterator<FinalIntSink>::
                               container_type,
                           FinalIntSink>::value,
              "back_insert_iterator container_type 绑定 final 容器");
static_assert(std::is_same<cxx14::insert_iterator<FinalIntSink>::container_type,
                           FinalIntSink>::value,
              "insert_iterator container_type 绑定 final 容器");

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

static_assert(std::is_final<FinalReverseAccess>::value,
              "FinalReverseAccess 标 final");
static_assert(std::is_final<FinalMoveAccess>::value,
              "FinalMoveAccess 标 final");
static_assert(std::is_final<FinalBackInsertAccess>::value,
              "FinalBackInsertAccess 标 final");
static_assert(std::is_final<FinalFrontInsertAccess>::value,
              "FinalFrontInsertAccess 标 final");
static_assert(std::is_final<FinalInsertAccess>::value,
              "FinalInsertAccess 标 final");
static_assert(std::is_base_of<cxx14::reverse_iterator<int*>,
                               FinalReverseAccess>::value,
              "FinalReverseAccess 派生自公开 reverse_iterator");
static_assert(std::is_base_of<cxx14::move_iterator<int*>,
                               FinalMoveAccess>::value,
              "FinalMoveAccess 派生自公开 move_iterator");
static_assert(std::is_base_of<cxx14::back_insert_iterator<FinalIntSink>,
                               FinalBackInsertAccess>::value,
              "FinalBackInsertAccess 派生自公开 back_insert_iterator");
static_assert(!std::is_polymorphic<FinalReverseAccess>::value,
              "派生访问类无虚函数");
static_assert(std::is_base_of<cxx14::istream_iterator<int>,
                               FinalDerivedStream>::value,
              "FinalDerivedStream 派生自公开 istream_iterator");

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
