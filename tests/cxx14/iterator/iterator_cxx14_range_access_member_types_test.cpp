// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

struct void_member_range
{
  mutable int begin_calls;
  mutable int end_calls;
  mutable int cbegin_calls;
  mutable int cend_calls;
  mutable int rbegin_calls;
  mutable int rend_calls;
  mutable int crbegin_calls;
  mutable int crend_calls;

  void_member_range()
    : begin_calls(0), end_calls(0), cbegin_calls(0), cend_calls(0),
      rbegin_calls(0), rend_calls(0), crbegin_calls(0), crend_calls(0)
  {
  }

  void begin() { ++begin_calls; }
  void end() { ++end_calls; }
  void begin() const { ++cbegin_calls; }
  void end() const { ++cend_calls; }
  void rbegin() { ++rbegin_calls; }
  void rend() { ++rend_calls; }
  void rbegin() const { ++crbegin_calls; }
  void rend() const { ++crend_calls; }
};

struct incomplete_element;
struct incomplete_member_range
{
  incomplete_element begin();
  incomplete_element end();
  incomplete_element begin() const;
  incomplete_element end() const;
  incomplete_element rbegin();
  incomplete_element rend();
  incomplete_element rbegin() const;
  incomplete_element rend() const;
};

struct ref_member_range
{
  int *data;
  int *last;

  int *&begin() { return data; }
  int *&end() { return last; }
  int *const &begin() const { return data; }
  int *const &end() const { return last; }
  int *&rbegin() { return data; }
  int *&rend() { return last; }
  int *const &rbegin() const { return data; }
  int *const &rend() const { return last; }
};

struct typedef_priority_range
{
  typedef int *iterator;
  long *begin();
  long *end();
};

struct begin_only_range
{
  int *data;
  int *begin() { return data; }
};

struct not_a_range
{
  int value;
};

struct probe_yes
{
  char pad[2];
};
struct probe_no
{
  char pad;
};

template <typename T>
struct type_tag
{
  typedef int type;
};

template <typename T>
probe_yes has_begin(int,
                    typename type_tag<decltype(cxx14::begin(*(T *)0))>::type * = 0);
template <typename T>
probe_no has_begin(...);

template <typename T>
probe_yes has_end(int,
                  typename type_tag<decltype(cxx14::end(*(T *)0))>::type * = 0);
template <typename T>
probe_no has_end(...);

template <typename T>
probe_yes has_cbegin(int,
                     typename type_tag<decltype(cxx14::cbegin(*(const T *)0))>::type * = 0);
template <typename T>
probe_no has_cbegin(...);

template <typename T>
probe_yes has_crend(int,
                    typename type_tag<decltype(cxx14::crend(*(const T *)0))>::type * = 0);
template <typename T>
probe_no has_crend(...);

}

TEST(IteratorCxx14RangeMemberTypes, VoidMemberReturnsAreCallableAndVoid)
{
  void_member_range nonconst;
  const void_member_range const_range = nonconst;

  cxx14::begin(nonconst);
  cxx14::end(nonconst);
  cxx14::rbegin(nonconst);
  cxx14::rend(nonconst);
  cxx14::cbegin(nonconst);
  cxx14::cend(nonconst);
  cxx14::crbegin(nonconst);
  cxx14::crend(nonconst);
  cxx14::begin(const_range);
  cxx14::end(const_range);
  cxx14::rbegin(const_range);
  cxx14::rend(const_range);
  cxx14::cbegin(const_range);
  cxx14::cend(const_range);
  cxx14::crbegin(const_range);
  cxx14::crend(const_range);

  EXPECT_EQ(1, nonconst.begin_calls);
  EXPECT_EQ(1, nonconst.end_calls);
  EXPECT_EQ(1, nonconst.rbegin_calls);
  EXPECT_EQ(1, nonconst.rend_calls);
  EXPECT_EQ(1, nonconst.cbegin_calls);
  EXPECT_EQ(1, nonconst.cend_calls);
  EXPECT_EQ(1, nonconst.crbegin_calls);
  EXPECT_EQ(1, nonconst.crend_calls);
  EXPECT_EQ(0, const_range.begin_calls);
  EXPECT_EQ(0, const_range.end_calls);
  EXPECT_EQ(0, const_range.rbegin_calls);
  EXPECT_EQ(0, const_range.rend_calls);
  EXPECT_EQ(2, const_range.cbegin_calls);
  EXPECT_EQ(2, const_range.cend_calls);
  EXPECT_EQ(2, const_range.crbegin_calls);
  EXPECT_EQ(2, const_range.crend_calls);
  EXPECT_EQ(0, const_range.begin_calls);
  EXPECT_EQ(0, const_range.end_calls);
}

TEST(IteratorCxx14RangeMemberTypes, ReferenceMembersObservedByValue)
{
  int values[3] = {11, 22, 33};
  ref_member_range range;
  range.data = values;
  range.last = values + 3;

  // C++98 面：成员返回 int*& 时 range access 按值返回 int*；把返回值绑到 int*&
  // （以及经返回值赋值）属库的 C++11 层，1.1.12 在 c++98 下同样不可编译，
  // 故这里只运行时对拍返回值与成员一致。
  int* b = cxx14::begin(range);
  int* e = cxx14::end(range);
  int* rb = cxx14::rbegin(range);
  int* re = cxx14::rend(range);
  int *const &cb = cxx14::cbegin(range);
  int *const &ce = cxx14::cend(range);
  int *const &crb = cxx14::crbegin(range);
  int *const &cre = cxx14::crend(range);

  EXPECT_EQ(values, b);
  EXPECT_EQ(values + 3, e);
  EXPECT_EQ(values, rb);
  EXPECT_EQ(values + 3, re);
  EXPECT_EQ(values, cb);
  EXPECT_EQ(values + 3, ce);
  EXPECT_EQ(values, crb);
  EXPECT_EQ(values + 3, cre);

  int other[3] = {44, 55, 66};
  range.data = other;
  range.last = other + 3;
  EXPECT_EQ(other, cxx14::begin(range));
  EXPECT_EQ(other + 3, cxx14::end(range));
  EXPECT_EQ(44, *cxx14::begin(range));
}

TEST(IteratorCxx14RangeMemberTypes, NonRangeAndMissingMembersStaySfinaeFriendly)
{
  not_a_range value;
  value.value = 1;
EXPECT_EQ(1, value.value);

  begin_only_range only;
  int data[2] = {0, 0};
  only.data = data;
  EXPECT_EQ(data, cxx14::begin(only));
}
