// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <sstream>
#include <string>

namespace
{

const std::size_t kShiftCases[] = {0, 1, 7, 8, 63, 64, 65, 100};

template <std::size_t N>
void check_bitset_matches_std(unsigned long long seed)
{
  cxx14::bitset<N> actual(seed);
  std::bitset<N> expected(seed);
  const std::string expected_string = expected.to_string();

  EXPECT_EQ(actual.to_string(), expected_string);
  EXPECT_EQ(actual.size(), expected.size());
  EXPECT_EQ(actual.count(), expected.count());
  EXPECT_EQ(actual.all(), expected.all());
  EXPECT_EQ(actual.any(), expected.any());
  EXPECT_EQ(actual.none(), expected.none());
  for (std::size_t i = 0; i < N; ++i)
  {
    EXPECT_EQ(static_cast<bool>(actual[i]), static_cast<bool>(expected[i]));
  }

  cxx14::bitset<N> actual_copy(actual);
  std::bitset<N> expected_copy(expected);
  EXPECT_EQ((~actual_copy).to_string(), (~expected_copy).to_string());
  EXPECT_EQ((actual_copy & ~actual_copy).to_string(),
            (expected_copy & ~expected_copy).to_string());
  EXPECT_EQ((actual_copy | ~actual_copy).to_string(),
            (expected_copy | ~expected_copy).to_string());
  EXPECT_EQ((actual_copy ^ actual_copy).to_string(),
            (expected_copy ^ expected_copy).to_string());

  for (std::size_t k = 0; k < sizeof(kShiftCases) / sizeof(kShiftCases[0]);
       ++k)
  {
    const std::size_t shift = kShiftCases[k];
    EXPECT_EQ((actual_copy << shift).to_string(),
              (expected_copy << shift).to_string());
    EXPECT_EQ((actual_copy >> shift).to_string(),
              (expected_copy >> shift).to_string());
  }

  cxx14::bitset<N> actual_modified(actual);
  std::bitset<N> expected_modified(expected);
  actual_modified.flip();
  expected_modified.flip();
  EXPECT_EQ(actual_modified.to_string(), expected_modified.to_string());
  actual_modified.set();
  expected_modified.set();
  EXPECT_EQ(actual_modified.to_string(), expected_modified.to_string());
  actual_modified.reset();
  expected_modified.reset();
  EXPECT_EQ(actual_modified.to_string(), expected_modified.to_string());
  EXPECT_TRUE(actual_modified == cxx14::bitset<N>());
  EXPECT_TRUE(expected_modified == std::bitset<N>());
  EXPECT_TRUE((actual == cxx14::bitset<N>(expected_string)));
  EXPECT_EQ(actual != cxx14::bitset<N>(expected_string), false);
  EXPECT_EQ((actual == cxx14::bitset<N>()),
            (expected == std::bitset<N>()));

  if (N == 0)
  {
    EXPECT_THROW(actual.set(0), std::out_of_range);
  }
}

template <std::size_t N>
void check_shift_assign_and_io(unsigned long long seed)
{
  cxx14::bitset<N> actual(seed);
  std::bitset<N> expected(seed);
  actual <<= 3;
  expected <<= 3;
  EXPECT_EQ(actual.to_string(), expected.to_string());
  actual >>= 5;
  expected >>= 5;
  EXPECT_EQ(actual.to_string(), expected.to_string());
  actual &= ~cxx14::bitset<N>(actual);
  expected &= ~std::bitset<N>(expected);
  EXPECT_EQ(actual.to_string(), expected.to_string());
}

}

TEST(BitsetCxx14AReview, MembersAndBitwiseMatchStd)
{
  check_bitset_matches_std<0>(0);
  check_bitset_matches_std<1>(1);
  check_bitset_matches_std<7>(0x5A);
  check_bitset_matches_std<8>(0xA5);
  check_bitset_matches_std<31>(0x80000001ULL);
  check_bitset_matches_std<32>(0xFFFFFFFFULL);
  check_bitset_matches_std<33>(0x1FFFFFFFFULL);
  check_bitset_matches_std<63>(0x7FFFFFFFFFFFFFFFULL);
  check_bitset_matches_std<64>(0xFFFFFFFFFFFFFFFFULL);
  check_bitset_matches_std<65>(0xFFFFFFFFFFFFFFFFULL);
  check_bitset_matches_std<100>(0x123456789ABCDEF0ULL);
  check_bitset_matches_std<129>(0xFEDCBA9876543210ULL);
  check_shift_assign_and_io<65>(0x123456789ABCDEF0ULL);
  EXPECT_EQ((cxx14::bitset<8>(0xA5ULL).count()),
            (std::bitset<8>(0xA5ULL).count()));
}

TEST(BitsetCxx14AReview, HashPortableSemanticsMatchStd)
{
  const cxx14::hash< cxx14::bitset<65> > hash_65 = cxx14::hash< cxx14::bitset<65> >();
  const cxx14::bitset<65> bits_65(0x123456789ABCDEF0ULL);
  const cxx14::bitset<65> bits_copy(bits_65);
  EXPECT_EQ(hash_65(bits_65), hash_65(bits_copy));
  EXPECT_EQ(hash_65(bits_65),
            hash_65(cxx14::bitset<65>(bits_65.to_string())));
  EXPECT_EQ(hash_65(bits_65), hash_65(cxx14::bitset<65>(bits_65)));

  const cxx14::hash< cxx14::bitset<0> > hash_0 = cxx14::hash< cxx14::bitset<0> >();
  EXPECT_EQ(static_cast<std::size_t>(0), hash_0(cxx14::bitset<0>()));

  const std::hash< std::bitset<65> > std_hash_65 = std::hash< std::bitset<65> >();
  const std::bitset<65> std_bits_65(0x123456789ABCDEF0ULL);
  const std::bitset<65> std_bits_copy(std_bits_65);
  EXPECT_EQ(hash_65(bits_65) == hash_65(bits_copy),
            std_hash_65(std_bits_65) == std_hash_65(std_bits_copy));
}

TEST(BitsetCxx14AReview, ConstructionConversionAndIoMatchStd)
{
  const cxx14::bitset<8> actual_from_string(std::string("10100101"));
  const std::bitset<8> expected_from_string(std::string("10100101"));
  EXPECT_EQ(actual_from_string.to_string(), expected_from_string.to_string());

  const cxx14::bitset<8> actual_partial(std::string("1010"), 2);
  const std::bitset<8> expected_partial(std::string("1010"), 2);
  EXPECT_EQ(actual_partial.to_string(), expected_partial.to_string());

  const cxx14::bitset<8> actual_literal("1100");
  const std::bitset<8> expected_literal("1100");
  EXPECT_EQ(actual_literal.to_string(), expected_literal.to_string());

  EXPECT_EQ(actual_from_string.test(0), expected_from_string.test(0));
  EXPECT_EQ(actual_from_string.test(1), expected_from_string.test(1));
  EXPECT_EQ(actual_from_string.to_string('0', '1'),
            expected_from_string.to_string('0', '1'));
  EXPECT_EQ(actual_from_string.to_string('x', 'o'),
            expected_from_string.to_string('x', 'o'));

  std::ostringstream actual_stream;
  std::ostringstream expected_stream;
  actual_stream << actual_from_string;
  expected_stream << expected_from_string;
  EXPECT_EQ(actual_stream.str(), expected_stream.str());

  std::istringstream actual_input("10100101");
  std::istringstream expected_input("10100101");
  cxx14::bitset<8> actual_read;
  std::bitset<8> expected_read;
  actual_input >> actual_read;
  expected_input >> expected_read;
  EXPECT_EQ(actual_read.to_string(), expected_read.to_string());
}
