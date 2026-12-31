// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{

int tag_depth(cxx14::input_iterator_tag) { return 1; }
int tag_depth(cxx14::forward_iterator_tag) { return 2; }
int tag_depth(cxx14::bidirectional_iterator_tag) { return 3; }
int tag_depth(cxx14::random_access_iterator_tag) { return 4; }

int output_only(cxx14::output_iterator_tag) { return 10; }

int to_input(cxx14::input_iterator_tag) { return 1; }
int to_output(cxx14::output_iterator_tag) { return 2; }

typedef ::std::random_access_iterator_tag host_random_access_category;
typedef ::std::bidirectional_iterator_tag host_bidirectional_category;
typedef ::std::forward_iterator_tag host_forward_category;
typedef ::std::input_iterator_tag host_input_category;
typedef ::std::output_iterator_tag host_output_category;
typedef ::std::char_traits<char> host_char_traits;
typedef ::std::vector<int>::iterator host_vector_iterator;
typedef ::std::list<int>::iterator host_list_iterator;
typedef ::std::deque<int>::iterator host_deque_iterator;
typedef ::std::istream_iterator<int> host_istream_iterator;

}

TEST(IteratorTraits, TagHierarchyAndOutputIndependence)
{
  EXPECT_EQ(1, tag_depth(cxx14::input_iterator_tag()));
  EXPECT_EQ(2, tag_depth(cxx14::forward_iterator_tag()));
  EXPECT_EQ(3, tag_depth(cxx14::bidirectional_iterator_tag()));
  EXPECT_EQ(4, tag_depth(cxx14::random_access_iterator_tag()));

  EXPECT_TRUE((cxx14::is_base_of<cxx14::input_iterator_tag,
                                  cxx14::forward_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::forward_iterator_tag,
                                  cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::bidirectional_iterator_tag,
                                  cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::input_iterator_tag,
                                  cxx14::random_access_iterator_tag>::value));

  EXPECT_FALSE((cxx14::is_base_of<cxx14::forward_iterator_tag,
                                   cxx14::input_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_base_of<cxx14::bidirectional_iterator_tag,
                                   cxx14::forward_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_base_of<cxx14::random_access_iterator_tag,
                                   cxx14::bidirectional_iterator_tag>::value));

  EXPECT_FALSE((cxx14::is_base_of<cxx14::output_iterator_tag,
                                   cxx14::input_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_base_of<cxx14::input_iterator_tag,
                                   cxx14::output_iterator_tag>::value));
  EXPECT_EQ(10, output_only(cxx14::output_iterator_tag()));

  EXPECT_EQ(1, to_input(cxx14::forward_iterator_tag()));
  EXPECT_EQ(1, to_input(cxx14::bidirectional_iterator_tag()));
  EXPECT_EQ(1, to_input(cxx14::random_access_iterator_tag()));
  EXPECT_EQ(2, to_output(cxx14::output_iterator_tag()));
}

TEST(IteratorTraits, CustomIteratorForwarding)
{
  typedef cxx14::iterator_traits<iterator_test_support::input_counting_iterator>
    traits_type;

  EXPECT_TRUE((cxx14::is_same<traits_type::iterator_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::reference, const int&>::value));

  typedef cxx14::iterator_traits<iterator_test_support::random_counting_iterator>
    random_traits;
  EXPECT_TRUE((cxx14::is_same<random_traits::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<random_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<random_traits::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<random_traits::reference, const int&>::value));
}

TEST(IteratorTraits, PointerSpecialization)
{
  typedef cxx14::iterator_traits<int*> traits_type;

  EXPECT_TRUE((cxx14::is_same<traits_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::reference, int&>::value));
}

TEST(IteratorTraits, ConstPointerSpecialization)
{
  typedef cxx14::iterator_traits<const int*> traits_type;

  EXPECT_TRUE((cxx14::is_same<traits_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::reference, const int&>::value));

  EXPECT_FALSE((cxx14::is_same<cxx14::iterator_traits<int*>::pointer,
                               cxx14::iterator_traits<const int*>::pointer>::value));
}

TEST(IteratorTraits, HostStdIteratorForwarding)
{
  typedef cxx14::iterator_traits< host_vector_iterator> vector_traits;
  EXPECT_TRUE((cxx14::is_same<vector_traits::iterator_category,
                              host_random_access_category>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::reference, int&>::value));

  typedef cxx14::iterator_traits< host_list_iterator> list_traits;
  EXPECT_TRUE((cxx14::is_same<list_traits::iterator_category,
                              host_bidirectional_category>::value));
  EXPECT_TRUE((cxx14::is_same<list_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_traits::reference, int&>::value));

  typedef cxx14::iterator_traits< host_istream_iterator > stream_traits;
  EXPECT_TRUE((cxx14::is_same<stream_traits::iterator_category,
                              host_input_category>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::reference, const int&>::value));

  typedef cxx14::iterator_traits<
    iterator_test_support::host_forward_counting_iterator> custom_traits;
  EXPECT_TRUE((cxx14::is_same<custom_traits::iterator_category,
                              host_forward_category>::value));
  EXPECT_TRUE((cxx14::is_same<custom_traits::value_type, int>::value));
}

TEST(IteratorTraits, AdapterIteratorTraits)
{
  typedef cxx14::reverse_iterator<int*> reverse_type;
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::reference, int&>::value));

  typedef cxx14::move_iterator<iterator_test_support::movable*> move_type;
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_type,
                              iterator_test_support::movable*>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::value_type,
                              iterator_test_support::movable>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::pointer,
                              iterator_test_support::movable*>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::reference,
                              cxx14::tag<iterator_test_support::movable> >::value));

  typedef cxx14::back_insert_iterator<iterator_test_support::tag_sequence> back_type;
  EXPECT_TRUE((cxx14::is_same<back_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::pointer, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::reference, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::container_type,
                              iterator_test_support::tag_sequence>::value));

  typedef cxx14::front_insert_iterator<iterator_test_support::tag_sequence>
    front_type;
  EXPECT_TRUE((cxx14::is_same<front_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<front_type::value_type, void>::value));

  typedef cxx14::insert_iterator<iterator_test_support::tag_sequence> insert_type;
  EXPECT_TRUE((cxx14::is_same<insert_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::reference, void>::value));

  typedef cxx14::istream_iterator<int> istream_type;
  EXPECT_TRUE((cxx14::is_same<istream_type::iterator_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::char_type, char>::value));

  typedef cxx14::ostream_iterator<int> ostream_type;
  EXPECT_TRUE((cxx14::is_same<ostream_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<ostream_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<ostream_type::pointer, void>::value));

  typedef cxx14::istreambuf_iterator<char> ibuf_type;
  EXPECT_TRUE((cxx14::is_same<ibuf_type::iterator_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<ibuf_type::value_type, char>::value));
  EXPECT_TRUE((cxx14::is_same<ibuf_type::difference_type,
                              host_char_traits::off_type>::value));
  EXPECT_TRUE((cxx14::is_same<ibuf_type::pointer, char*>::value));
  EXPECT_TRUE((cxx14::is_same<ibuf_type::reference, char>::value));

  typedef cxx14::ostreambuf_iterator<char> obuf_type;
  EXPECT_TRUE((cxx14::is_same<obuf_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<obuf_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<obuf_type::difference_type, void>::value));
}

TEST(IteratorTraits, StdFacilitiesOverCxx14Adapters)
{
  typedef cxx14::reverse_iterator<int*> reverse_type;
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<reverse_type>::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::iterator_traits<reverse_type>::iterator_category,
                               host_random_access_category>::value));

  typedef cxx14::move_iterator<int*> move_type;
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<move_type>::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::iterator_traits<move_type>::iterator_category,
                               host_random_access_category>::value));

  int values[3] = {10, 20, 30};
  EXPECT_EQ(3, cxx14::distance(cxx14::reverse_iterator<int*>(values + 3),
                               cxx14::reverse_iterator<int*>(values)));
  EXPECT_EQ(3, cxx14::distance(cxx14::move_iterator<int*>(values),
                               cxx14::move_iterator<int*>(values + 3)));
}

namespace
{

struct derived_host_category : public host_random_access_category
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
  pointer operator->() const { return p; }
  reference operator[](difference_type n) const { return p[n]; }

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
  tag_carrier_iterator& operator--()
  {
    --p;
    return *this;
  }
  tag_carrier_iterator operator--(int)
  {
    tag_carrier_iterator old(*this);
    --p;
    return old;
  }
  tag_carrier_iterator& operator+=(difference_type n)
  {
    p += n;
    return *this;
  }
  tag_carrier_iterator& operator-=(difference_type n)
  {
    p -= n;
    return *this;
  }
  tag_carrier_iterator operator+(difference_type n) const
  {
    return tag_carrier_iterator(p + n);
  }
  tag_carrier_iterator operator-(difference_type n) const
  {
    return tag_carrier_iterator(p - n);
  }
  difference_type operator-(const tag_carrier_iterator& rhs) const
  {
    return p - rhs.p;
  }
  bool operator==(const tag_carrier_iterator& rhs) const { return p == rhs.p; }
  bool operator!=(const tag_carrier_iterator& rhs) const { return p != rhs.p; }
  bool operator<(const tag_carrier_iterator& rhs) const { return p < rhs.p; }
};

}

TEST(IteratorTraits, PublicNormalizeIteratorTag)
{
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag< host_input_category>::type,
               cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag< host_output_category>::type,
               cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag< host_forward_category>::type,
               cxx14::forward_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 host_bidirectional_category>::type,
               cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 host_random_access_category>::type,
               cxx14::random_access_iterator_tag>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<derived_host_category>::type,
               cxx14::random_access_iterator_tag>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 cxx14::random_access_iterator_tag>::type,
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<derived_cxx_category>::type,
               derived_cxx_category>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<int>::type,
                              int>::value));
}

TEST(IteratorTraits, PublicIteratorCategoryEntryPoints)
{
  typedef cxx14::iterator_category_t< host_vector_iterator>::type
    vector_category;
  typedef cxx14::iterator_category_t< host_list_iterator>::type
    list_category;
  typedef cxx14::iterator_category_t< host_deque_iterator>::type
    deque_category;
  typedef cxx14::iterator_category_t< host_istream_iterator >::type
    stream_category;
  typedef cxx14::iterator_category_t<int*>::type pointer_category;
  typedef cxx14::iterator_category_t<tag_carrier_iterator<
    derived_host_category> >::type derived_host_iterator_category;

  EXPECT_TRUE((cxx14::is_same<vector_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<list_category,
                              cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<deque_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<stream_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<pointer_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<derived_host_iterator_category,
                              cxx14::random_access_iterator_tag>::value));

  typedef cxx14::iterator_category_t<cxx14::vector<int>::iterator>::type
    own_vector_category;
  EXPECT_TRUE((cxx14::is_same<own_vector_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<own_vector_category,
                               host_random_access_category>::value));

  typedef cxx14::iterator_category_t<tag_carrier_iterator<
    derived_cxx_category> >::type derived_cxx_iterator_category;
  EXPECT_TRUE((cxx14::is_same<derived_cxx_iterator_category,
                              derived_cxx_category>::value));

  std::vector<int> host_vector(3);
  std::list<int> host_list;
  host_list.push_back(1);
  std::deque<int> host_deque(2);
  EXPECT_EQ(4, tag_depth(cxx14::normalize_iterator_category(host_vector.begin())));
  EXPECT_EQ(3, tag_depth(cxx14::normalize_iterator_category(host_list.begin())));
  EXPECT_EQ(4, tag_depth(cxx14::normalize_iterator_category(host_deque.begin())));
  EXPECT_EQ(1, tag_depth(cxx14::normalize_iterator_category(
                      host_istream_iterator())));

  EXPECT_EQ(3, static_cast<int>(
                cxx14::distance(host_vector.begin(), host_vector.end())));
  EXPECT_EQ(1, static_cast<int>(
                cxx14::distance(host_list.begin(), host_list.end())));
}
