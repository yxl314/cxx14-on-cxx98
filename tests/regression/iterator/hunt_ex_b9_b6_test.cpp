// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <iterator>
#include <list>
#include <vector>

namespace hunt_ex_iterator
{

struct member_only_range
{
  int data[3];
  member_only_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
};

struct member_only_const_range
{
  int data[3];
  member_only_const_range()
  {
    data[0] = 4;
    data[1] = 5;
    data[2] = 6;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
  const int* begin() const { return data; }
  const int* end() const { return data + 3; }
};

struct member_only_custom_iterator
{
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef int value_type;
  typedef cxx14::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;

  int* p;

  member_only_custom_iterator() : p(0) {}
  explicit member_only_custom_iterator(int* q) : p(q) {}

  reference operator*() const { return *p; }
  pointer operator->() const { return p; }
  reference operator[](difference_type n) const { return p[n]; }

  member_only_custom_iterator& operator++()
  {
    ++p;
    return *this;
  }
  member_only_custom_iterator operator++(int)
  {
    member_only_custom_iterator old(*this);
    ++p;
    return old;
  }
  member_only_custom_iterator& operator--()
  {
    --p;
    return *this;
  }
  member_only_custom_iterator operator--(int)
  {
    member_only_custom_iterator old(*this);
    --p;
    return old;
  }
  member_only_custom_iterator& operator+=(difference_type n)
  {
    p += n;
    return *this;
  }
  member_only_custom_iterator operator+(difference_type n) const
  {
    return member_only_custom_iterator(p + n);
  }
  member_only_custom_iterator operator-(difference_type n) const
  {
    return member_only_custom_iterator(p - n);
  }
  difference_type operator-(const member_only_custom_iterator& rhs) const
  {
    return p - rhs.p;
  }
  bool operator==(const member_only_custom_iterator& rhs) const
  {
    return p == rhs.p;
  }
  bool operator!=(const member_only_custom_iterator& rhs) const
  {
    return p != rhs.p;
  }
  bool operator<(const member_only_custom_iterator& rhs) const
  {
    return p < rhs.p;
  }
};

struct member_only_custom_range
{
  int data[3];
  member_only_custom_range()
  {
    data[0] = 7;
    data[1] = 8;
    data[2] = 9;
  }
  member_only_custom_iterator begin()
  {
    return member_only_custom_iterator(data);
  }
  member_only_custom_iterator end()
  {
    return member_only_custom_iterator(data + 3);
  }
  member_only_custom_iterator begin() const
  {
    return member_only_custom_iterator(const_cast<int*>(data));
  }
  member_only_custom_iterator end() const
  {
    return member_only_custom_iterator(const_cast<int*>(data) + 3);
  }
};

struct member_only_reverse_range
{
  int data[3];
  member_only_reverse_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  cxx14::reverse_iterator<int*> rbegin()
  {
    return cxx14::reverse_iterator<int*>(data + 3);
  }
  cxx14::reverse_iterator<int*> rend()
  {
    return cxx14::reverse_iterator<int*>(data);
  }
  cxx14::reverse_iterator<const int*> rbegin() const
  {
    return cxx14::reverse_iterator<const int*>(data + 3);
  }
  cxx14::reverse_iterator<const int*> rend() const
  {
    return cxx14::reverse_iterator<const int*>(data);
  }
};

struct derived_host_category : public ::std::random_access_iterator_tag
{
};
struct derived_cxx_category : public cxx14::random_access_iterator_tag
{
};

template <typename Tag>
struct tag_carrier_iterator
{
  typedef Tag iterator_category;
  typedef int value_type;
  typedef cxx14::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;

  int* p;

  tag_carrier_iterator() : p(0) {}
  explicit tag_carrier_iterator(int* q) : p(q) {}

  reference operator*() const { return *p; }
  tag_carrier_iterator& operator++()
  {
    ++p;
    return *this;
  }
  tag_carrier_iterator operator++(int)
  {
    tag_carrier_iterator old(*this);
    ++p;
    return old;
  }
};

int category_rank(cxx14::random_access_iterator_tag) { return 4; }
int category_rank(cxx14::bidirectional_iterator_tag) { return 3; }
int category_rank(cxx14::forward_iterator_tag) { return 2; }
int category_rank(cxx14::input_iterator_tag) { return 1; }
int category_rank(cxx14::output_iterator_tag) { return 0; }

}

TEST(IteratorRegression, HuntExB9MemberOnlyRangeAccess)
{
  using namespace hunt_ex_iterator;

  member_only_range values;
  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == values.begin());
  EXPECT_TRUE(last == values.end());
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(first, last)));
  EXPECT_EQ(1, *first);
  *first = 10;
  EXPECT_EQ(10, values.data[0]);

  member_only_const_range writeable;
  int* writable_first = cxx14::begin(writeable);
  *writable_first = 40;
  EXPECT_EQ(40, writeable.data[0]);

  const member_only_const_range& read_only = writeable;
  const int* const_first = cxx14::begin(read_only);
  const int* const_last = cxx14::end(read_only);
  EXPECT_TRUE(const_first == writeable.data);
  EXPECT_TRUE(const_last == writeable.data + 3);
  EXPECT_EQ(40, *const_first);

  const int* cfirst = cxx14::cbegin(writeable);
  const int* clast = cxx14::cend(writeable);
  EXPECT_TRUE(cfirst == writeable.data);
  EXPECT_TRUE(clast == writeable.data + 3);

  member_only_custom_range custom;
  member_only_custom_iterator custom_first = cxx14::begin(custom);
  member_only_custom_iterator custom_last = cxx14::end(custom);
  EXPECT_EQ(7, *custom_first);
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(custom_first, custom_last)));
  EXPECT_EQ(8, *cxx14::next(custom_first));

  member_only_reverse_range reversed;
  cxx14::reverse_iterator<int*> rfirst = cxx14::rbegin(reversed);
  cxx14::reverse_iterator<int*> rlast = cxx14::rend(reversed);
  EXPECT_EQ(3, *rfirst);
  EXPECT_TRUE(rlast.base() == reversed.data);
  const member_only_reverse_range& const_reversed = reversed;
  cxx14::reverse_iterator<const int*> crfirst = cxx14::crbegin(const_reversed);
  cxx14::reverse_iterator<const int*> crlast = cxx14::crend(const_reversed);
  EXPECT_EQ(3, *crfirst);
  EXPECT_TRUE(crlast.base() == const_reversed.data);

  int native[3] = {1, 2, 3};
  EXPECT_TRUE(cxx14::begin(native) == native);
  EXPECT_EQ(3, cxx14::end(native) - cxx14::begin(native));
  std::vector<int> host(2);
  EXPECT_TRUE(cxx14::begin(host) == host.begin());
  EXPECT_TRUE(cxx14::end(host) == host.end());
  cxx14::vector<int> own(2);
  EXPECT_TRUE(cxx14::begin(own) == own.begin());
  EXPECT_TRUE(cxx14::end(own) == own.end());
}

TEST(IteratorRegression, HuntExB6ConsumerNormalizedTagDispatch)
{
  using namespace hunt_ex_iterator;

  typedef ::std::vector<int>::iterator host_vector_iterator;
  typedef ::std::list<int>::iterator host_list_iterator;
  typedef ::std::istream_iterator<int> host_istream_iterator;
  typedef ::std::random_access_iterator_tag host_random_access_category;

  EXPECT_TRUE((cxx14::is_same<
               cxx14::iterator_category_t< host_vector_iterator>::type,
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::iterator_category_t< host_list_iterator>::type,
               cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::iterator_category_t< host_istream_iterator >::type,
               cxx14::input_iterator_tag>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 host_random_access_category>::type,
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<derived_host_category>::type,
               cxx14::random_access_iterator_tag>::value));

  std::vector<int> host_vector(3);
  std::list<int> host_list;
  host_list.push_back(1);
  EXPECT_EQ(4, category_rank(
                 cxx14::normalize_iterator_category(host_vector.begin())));
  EXPECT_EQ(3, category_rank(
                 cxx14::normalize_iterator_category(host_list.begin())));
  EXPECT_EQ(4, category_rank(cxx14::normalize_iterator_category(
                 tag_carrier_iterator<derived_host_category>())));
  EXPECT_EQ(4, category_rank(cxx14::normalize_iterator_category(
                 tag_carrier_iterator<derived_cxx_category>())));

  EXPECT_EQ(3, static_cast<int>(
                cxx14::distance(host_vector.begin(), host_vector.end())));

  typedef cxx14::iterator_category_t<cxx14::vector<int>::iterator>::type
    own_category;
  EXPECT_TRUE((cxx14::is_same<own_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<own_category,
                               host_random_access_category>::value));
  cxx14::vector<int> own(2);
  EXPECT_EQ(4, category_rank(
                 cxx14::normalize_iterator_category(own.begin())));
}
