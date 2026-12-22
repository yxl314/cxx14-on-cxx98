// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：integer_sequence / make_integer_sequence / index_sequence /
// make_index_sequence / index_sequence_for / seq_at 与序列编码的 tuple 接口。
//
// 来源：docs/test-contract/utility.md §1 的 A/B 契约行（#32–#38；#39 大 N 在
// index_sequence_large_test.cpp）。只使用公开接口：
// <cxx14/utility/utility.hpp> + <cxx14/type_traits/type_traits.hpp>（integral_constant）
// + <cxx14/variadic/variadic.hpp>（typelist，index_sequence_for 的 C++98 形参）。
// 不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cstddef>

namespace
{

// index_sequence_for 的 C++98 形参：类型表（0/1/3 元边界）。
typedef cxx14::typelist<int, cxx14::null_type> one_type;
typedef cxx14::typelist<
  int,
  cxx14::typelist<double, cxx14::typelist<char, cxx14::null_type> > > three_types;

} // namespace

// CONTRACT: utility:32
// CONTRACT: utility:34
TEST(UtilityIndexSequence, TypeContracts)
{
  // #32 integer_sequence<T, TL>：value_type = T，size 可读，元素为
  // integral_constant<T, 值>。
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

  // size 是静态数据成员（不是 size() 函数）：可 ODR 使用。
  const cxx14::size_t* size_address = &int_sequence::size;
  EXPECT_EQ(3u, *size_address);

  // #34 index_sequence<TL>：元素类型为 size_t 的整数序列。
  typedef cxx14::make_index_sequence<3>::type index_encoding;
  typedef cxx14::index_sequence<index_encoding> index_seq;

  EXPECT_TRUE((cxx14::is_same<index_seq::value_type, cxx14::size_t>::value));
  EXPECT_EQ(3u, index_seq::size);
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<2, index_encoding>::type,
               cxx14::integral_constant< cxx14::size_t, 2> >::value));

  // index_sequence 继承 integer_sequence<size_t, TL> 的公开面。
  EXPECT_EQ(3u, (cxx14::tuple_size<index_encoding>::value));
}

// CONTRACT: utility:33
// CONTRACT: utility:35
// CONTRACT: utility:36
TEST(UtilityIndexSequence, BothAliasNames)
{
  // #33/#35/#36：C++14 alias template 在 C++98 用 struct + type/__type 双名；
  // 两个名字必须指向同一序列编码。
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

  // 同一编码经两个名字读取的长度/元素一致。
  EXPECT_EQ(5u, (cxx14::tuple_size<
                 cxx14::make_index_sequence<5>::__type>::value));
  EXPECT_EQ(0, (cxx14::seq_at<
                cxx14::make_index_sequence<5>::__type, 0>::value));
  EXPECT_EQ(4, (cxx14::seq_at<
                cxx14::make_index_sequence<5>::__type, 4>::value));
}

// CONTRACT: utility:36
TEST(UtilityIndexSequence, IndexSequenceFor)
{
  // #36 index_sequence_for<TL>：长度 = 类型表元素数（0/1/3 边界）。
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

  // 元素类型为 size_t 的 integral_constant。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<2, three_sequence>::type,
               cxx14::integral_constant< cxx14::size_t, 2> >::value));
}

// CONTRACT: utility:32
// CONTRACT: utility:37
TEST(UtilityIndexSequence, SeqAtValues)
{
  // #37 seq_at<TL, I>::value 取第 I 个元素值；value_type 可读。
  typedef cxx14::make_integer_sequence<int, 3>::type int_encoding;

  EXPECT_EQ(0, (cxx14::seq_at<int_encoding, 0>::value));
  EXPECT_EQ(1, (cxx14::seq_at<int_encoding, 1>::value));
  EXPECT_EQ(2, (cxx14::seq_at<int_encoding, 2>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::seq_at<int_encoding, 1>::value_type, int>::value));

  // value 是静态数据成员：可 ODR 使用。
  const int* value_address = &cxx14::seq_at<int_encoding, 2>::value;
  EXPECT_EQ(2, *value_address);

  // 显式 typelist 编码（元素为 integral_constant）同样支持 seq_at。
  typedef cxx14::typelist<
    cxx14::integral_constant<int, 5>,
    cxx14::typelist<cxx14::integral_constant<int, 7>, cxx14::null_type> >
    explicit_encoding;
  EXPECT_EQ(5, (cxx14::seq_at<explicit_encoding, 0>::value));
  EXPECT_EQ(7, (cxx14::seq_at<explicit_encoding, 1>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::seq_at<explicit_encoding, 1>::value_type, int>::value));

  // integer_sequence 的 size 与显式编码长度一致。
  typedef cxx14::integer_sequence<int, explicit_encoding> explicit_sequence;
  EXPECT_EQ(2u, explicit_sequence::size);
  EXPECT_EQ(7, (cxx14::seq_at<explicit_sequence::__type, 1>::value));
}

// CONTRACT: utility:33
// CONTRACT: utility:35
TEST(UtilityIndexSequence, Boundaries)
{
  // #35 N = 0：空 index 序列。
  typedef cxx14::make_index_sequence<0>::type empty_index;
  EXPECT_EQ(0u, (cxx14::tuple_size<empty_index>::value));

  // #33 N = 0 对任意元素类型都成立。
  typedef cxx14::make_integer_sequence<int, 0>::type empty_int;
  EXPECT_EQ(0u, (cxx14::tuple_size<empty_int>::value));

  // #35 N = 1：唯一元素值 0。
  typedef cxx14::make_index_sequence<1>::type one_index;
  EXPECT_EQ(1u, (cxx14::tuple_size<one_index>::value));
  EXPECT_EQ(0, (cxx14::seq_at<one_index, 0>::value));

  // #35 N = 64：首尾元素正确。
  typedef cxx14::make_index_sequence<64>::type index_64;
  EXPECT_EQ(64u, (cxx14::tuple_size<index_64>::value));
  EXPECT_EQ(0, (cxx14::seq_at<index_64, 0>::value));
  EXPECT_EQ(63, (cxx14::seq_at<index_64, 63>::value));

  // #35 N = 255：首尾元素正确。
  typedef cxx14::make_index_sequence<255>::type index_255;
  EXPECT_EQ(255u, (cxx14::tuple_size<index_255>::value));
  EXPECT_EQ(0, (cxx14::seq_at<index_255, 0>::value));
  EXPECT_EQ(254, (cxx14::seq_at<index_255, 254>::value));

  // #33 非 int 元素类型：元素值按 T 转换，元素类型为 integral_constant<T, i>。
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

// CONTRACT: utility:38
TEST(UtilityIndexSequence, TupleInterfaceExtensions)
{
  // #38 序列编码的 tuple_size / tuple_element 读取接口（长度、第 I 元素类型）。
  typedef cxx14::make_index_sequence<4>::type index_encoding;

  EXPECT_EQ(4u, (cxx14::tuple_size<index_encoding>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, index_encoding>::type,
               cxx14::integral_constant< cxx14::size_t, 0> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<3, index_encoding>::type,
               cxx14::integral_constant< cxx14::size_t, 3> >::value));

  // cv 限定的序列编码转发到同一读取接口。
  EXPECT_EQ(4u, (cxx14::tuple_size<const index_encoding>::value));
  EXPECT_EQ(4u, (cxx14::tuple_size<volatile index_encoding>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const index_encoding>::type,
               const cxx14::integral_constant< cxx14::size_t, 0> >::value));

  // make_integer_sequence / index_sequence_for 的结果同样接入 tuple 接口。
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
