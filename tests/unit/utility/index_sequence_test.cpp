// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cstddef>

namespace
{

typedef cxx14::typelist<int, cxx14::null_type> one_type;
typedef cxx14::typelist<
  int,
  cxx14::typelist<double, cxx14::typelist<char, cxx14::null_type> > > three_types;

}

TEST(UtilityIndexSequence, TypeContracts)
{
  typedef cxx14::make_integer_sequence<int, 3>::type int_encoding;
  typedef cxx14::integer_sequence<int, int_encoding> int_sequence;

  EXPECT_TRUE((cxx14::is_same<int_sequence::value_type, int>::value));
  EXPECT_EQ(3u, int_sequence::size);
  EXPECT_EQ(3u, (cxx14::tuple_size<int_encoding>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, int_encoding>::type,
               cxx14::integral_constant<int, 0> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, int_encoding>::type,
               cxx14::integral_constant<int, 1> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<2, int_encoding>::type,
               cxx14::integral_constant<int, 2> >::value));

  const cxx14::size_t* size_address = &int_sequence::size;
  EXPECT_EQ(3u, *size_address);

  typedef cxx14::make_index_sequence<3>::type index_encoding;
  typedef cxx14::index_sequence<index_encoding> index_seq;

  EXPECT_TRUE((cxx14::is_same<index_seq::value_type, cxx14::size_t>::value));
  EXPECT_EQ(3u, index_seq::size);
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<2, index_encoding>::type,
               cxx14::integral_constant< cxx14::size_t, 2> >::value));

  EXPECT_EQ(3u, (cxx14::tuple_size<index_encoding>::value));
}

TEST(UtilityIndexSequence, BothAliasNames)
{
  EXPECT_TRUE((cxx14::is_same<
               cxx14::make_integer_sequence<int, 3>::type,
               cxx14::make_integer_sequence<int, 3>::__type>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::make_integer_sequence<unsigned char, 0>::type,
               cxx14::make_integer_sequence<unsigned char, 0>::__type>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::make_index_sequence<5>::type,
               cxx14::make_index_sequence<5>::__type>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::index_sequence_for<three_types>::type,
               cxx14::index_sequence_for<three_types>::__type>::value));

  EXPECT_EQ(5u, (cxx14::tuple_size<
                 cxx14::make_index_sequence<5>::__type>::value));
  EXPECT_EQ(0, (cxx14::seq_at<
                cxx14::make_index_sequence<5>::__type, 0>::value));
  EXPECT_EQ(4, (cxx14::seq_at<
                cxx14::make_index_sequence<5>::__type, 4>::value));
}

TEST(UtilityIndexSequence, IndexSequenceFor)
{
  typedef cxx14::index_sequence_for<cxx14::null_type>::type empty_sequence;
  typedef cxx14::index_sequence_for<one_type>::type one_sequence;
  typedef cxx14::index_sequence_for<three_types>::type three_sequence;

  EXPECT_EQ(0u, (cxx14::tuple_size<empty_sequence>::value));
  EXPECT_EQ(1u, (cxx14::tuple_size<one_sequence>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<three_sequence>::value));

  EXPECT_EQ(0, (cxx14::seq_at<one_sequence, 0>::value));
  EXPECT_EQ(0, (cxx14::seq_at<three_sequence, 0>::value));
  EXPECT_EQ(1, (cxx14::seq_at<three_sequence, 1>::value));
  EXPECT_EQ(2, (cxx14::seq_at<three_sequence, 2>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<2, three_sequence>::type,
               cxx14::integral_constant< cxx14::size_t, 2> >::value));
}

TEST(UtilityIndexSequence, SeqAtValues)
{
  typedef cxx14::make_integer_sequence<int, 3>::type int_encoding;

  EXPECT_EQ(0, (cxx14::seq_at<int_encoding, 0>::value));
  EXPECT_EQ(1, (cxx14::seq_at<int_encoding, 1>::value));
  EXPECT_EQ(2, (cxx14::seq_at<int_encoding, 2>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::seq_at<int_encoding, 1>::value_type, int>::value));

  const int* value_address = &cxx14::seq_at<int_encoding, 2>::value;
  EXPECT_EQ(2, *value_address);

  typedef cxx14::typelist<
    cxx14::integral_constant<int, 5>,
    cxx14::typelist<cxx14::integral_constant<int, 7>, cxx14::null_type> >
    explicit_encoding;
  EXPECT_EQ(5, (cxx14::seq_at<explicit_encoding, 0>::value));
  EXPECT_EQ(7, (cxx14::seq_at<explicit_encoding, 1>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::seq_at<explicit_encoding, 1>::value_type, int>::value));

  typedef cxx14::integer_sequence<int, explicit_encoding> explicit_sequence;
  EXPECT_EQ(2u, explicit_sequence::size);
  EXPECT_EQ(7, (cxx14::seq_at<explicit_sequence::__type, 1>::value));
}

TEST(UtilityIndexSequence, Boundaries)
{
  typedef cxx14::make_index_sequence<0>::type empty_index;
  EXPECT_EQ(0u, (cxx14::tuple_size<empty_index>::value));

  typedef cxx14::make_integer_sequence<int, 0>::type empty_int;
  EXPECT_EQ(0u, (cxx14::tuple_size<empty_int>::value));

  typedef cxx14::make_index_sequence<1>::type one_index;
  EXPECT_EQ(1u, (cxx14::tuple_size<one_index>::value));
  EXPECT_EQ(0, (cxx14::seq_at<one_index, 0>::value));

  typedef cxx14::make_index_sequence<64>::type index_64;
  EXPECT_EQ(64u, (cxx14::tuple_size<index_64>::value));
  EXPECT_EQ(0, (cxx14::seq_at<index_64, 0>::value));
  EXPECT_EQ(63, (cxx14::seq_at<index_64, 63>::value));

  typedef cxx14::make_index_sequence<255>::type index_255;
  EXPECT_EQ(255u, (cxx14::tuple_size<index_255>::value));
  EXPECT_EQ(0, (cxx14::seq_at<index_255, 0>::value));
  EXPECT_EQ(254, (cxx14::seq_at<index_255, 254>::value));

  typedef cxx14::make_integer_sequence<char, 5>::type char_encoding;
  EXPECT_EQ(5u, (cxx14::tuple_size<char_encoding>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<4, char_encoding>::type,
               cxx14::integral_constant<char, 4> >::value));
  EXPECT_EQ(4, (cxx14::seq_at<char_encoding, 4>::value));

  typedef cxx14::make_integer_sequence<unsigned, 3>::type unsigned_encoding;
  EXPECT_EQ(3u, (cxx14::tuple_size<unsigned_encoding>::value));
  EXPECT_EQ(2u, (cxx14::seq_at<unsigned_encoding, 2>::value));
}

TEST(UtilityIndexSequence, TupleInterfaceExtensions)
{
  typedef cxx14::make_index_sequence<4>::type index_encoding;

  EXPECT_EQ(4u, (cxx14::tuple_size<index_encoding>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, index_encoding>::type,
               cxx14::integral_constant< cxx14::size_t, 0> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<3, index_encoding>::type,
               cxx14::integral_constant< cxx14::size_t, 3> >::value));

  EXPECT_EQ(4u, (cxx14::tuple_size<const index_encoding>::value));
  EXPECT_EQ(4u, (cxx14::tuple_size<volatile index_encoding>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const index_encoding>::type,
               const cxx14::integral_constant< cxx14::size_t, 0> >::value));

  typedef cxx14::make_integer_sequence<long, 3>::type long_encoding;
  EXPECT_EQ(3u, (cxx14::tuple_size<long_encoding>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, long_encoding>::type,
               cxx14::integral_constant<long, 1> >::value));

  typedef cxx14::index_sequence_for<three_types>::type for_encoding;
  EXPECT_EQ(3u, (cxx14::tuple_size<for_encoding>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<2, for_encoding>::type,
               cxx14::integral_constant< cxx14::size_t, 2> >::value));
}
