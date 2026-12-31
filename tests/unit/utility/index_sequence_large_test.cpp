// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

const cxx14::size_t large_size = 16384u;

}

TEST(UtilityIndexSequenceLarge, DefaultDepth16384)
{
  typedef cxx14::make_index_sequence<16384>::type large_sequence;
  EXPECT_EQ(large_size, (cxx14::tuple_size<large_sequence>::value));

  EXPECT_EQ(0, (cxx14::seq_at<large_sequence, 0>::value));
  EXPECT_EQ(16383, (cxx14::seq_at<large_sequence, 16383>::value));
}

TEST(UtilityIndexSequenceLarge, WrappedSequence16384)
{
  typedef cxx14::make_index_sequence<16384>::type large_encoding;
  typedef cxx14::index_sequence<large_encoding> large_index_sequence;

  EXPECT_EQ(large_size, large_index_sequence::size);
  EXPECT_TRUE((cxx14::is_same<large_index_sequence::value_type,
                              cxx14::size_t>::value));

  typedef cxx14::integer_sequence< cxx14::size_t, large_encoding>
    large_integer_sequence;
  EXPECT_EQ(large_size, large_integer_sequence::size);

  const cxx14::size_t* size_address = &large_integer_sequence::size;
  EXPECT_EQ(large_size, *size_address);
}

TEST(UtilityIndexSequenceLarge, SeqAtMiddle)
{
  typedef cxx14::make_index_sequence<16384>::type large_sequence;

  EXPECT_EQ(8192, (cxx14::seq_at<large_sequence, 8192>::value));
  EXPECT_EQ(16382, (cxx14::seq_at<large_sequence, 16382>::value));

  typedef cxx14::integer_sequence<int,
    cxx14::make_integer_sequence<int, 16384>::type>
    large_int_sequence;
  EXPECT_EQ(large_size, large_int_sequence::size);
  EXPECT_EQ(16383, (cxx14::seq_at<large_int_sequence::__type, 16383>::value));
}
