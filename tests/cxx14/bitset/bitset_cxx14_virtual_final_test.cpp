// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::bitset<8> bits8;
typedef cxx14::bitset<0> bits0;
typedef cxx14::bitset<100> bits100;
typedef cxx14::bitset<8>::reference ref8;
typedef cxx14::hash<bits8> hash8;
typedef ::std::bitset<8> std_bits8;

struct user_poly_base
{
  virtual ~user_poly_base() { }
  virtual int value() const { return 0; }
};

struct user_poly_derived final : user_poly_base
{
  ~user_poly_derived() override { }
  int value() const override { return 9; }
};

struct user_plain_final final
{
  int data;
};

constexpr int user_constexpr_value()
{
  return 42;
}

void user_noexcept_fn() noexcept { }

struct derived_bitset : bits8
{
  derived_bitset() : bits8(0x5AUL) { }
};

struct final_bitset final : bits8
{
  final_bitset() : bits8(0x01UL) { }
};

struct derived_hash : hash8
{
};

struct final_derived_hash final : hash8
{
};

TEST(BitsetVirtualFinalCxx14, ReferencesKeepAccessControlAndNonPolymorphism)
{
  bits8 b(0x5AUL);
  EXPECT_EQ(b.count(), std::size_t(4));

  b[2] = true;
  EXPECT_EQ(b.to_ulong(), 0x5EUL);
  EXPECT_EQ(b.count(), std::size_t(5));
  EXPECT_TRUE(b[2]);
  EXPECT_TRUE(static_cast<bool>(b[2]));

  ref8 r = b[2];
  EXPECT_TRUE(static_cast<bool>(r));
  r = false;
  EXPECT_FALSE(b[2]);
  EXPECT_FALSE(static_cast<bool>(b[2]));

  const bits8& cb = b;
  EXPECT_FALSE(cb[0]);
  EXPECT_TRUE(cb[1]);
  EXPECT_FALSE(cb[2]);
  EXPECT_TRUE(cb[3]);

  EXPECT_THROW(b.test(8), std::out_of_range);
  EXPECT_THROW(b.set(8), std::out_of_range);
  EXPECT_THROW(b.reset(8), std::out_of_range);
  EXPECT_THROW(b.flip(8), std::out_of_range);

  bits100 big;
  big.set();
  EXPECT_THROW(big.to_ulong(), std::overflow_error);
  EXPECT_THROW(big.to_ullong(), std::overflow_error);

  bits0 zero;
  EXPECT_EQ(zero.count(), std::size_t(0));
  EXPECT_FALSE(zero.any());
  EXPECT_TRUE(zero.none());
  EXPECT_THROW(zero.test(0), std::out_of_range);
}

TEST(BitsetVirtualFinalCxx14, PublicTypesRemainDerivableAndHashable)
{
  derived_bitset db;
  EXPECT_EQ(db.size(), std::size_t(8));
  EXPECT_EQ(db.to_ulong(), 0x5AUL);
  EXPECT_EQ(db.count(), std::size_t(4));
  EXPECT_TRUE(db[1]);
  EXPECT_FALSE(db[0]);
  EXPECT_EQ(db._Find_first(), std::size_t(1));
  EXPECT_EQ(db._Find_next(1), std::size_t(3));

  final_bitset fb;
  EXPECT_EQ(fb.count(), std::size_t(1));
  EXPECT_TRUE(fb[0]);
  EXPECT_FALSE(fb[1]);

  derived_hash dh;
  final_derived_hash fdh;
  hash8 h;
  EXPECT_EQ(h(db), dh(db));
  EXPECT_EQ(h(db), fdh(db));
  EXPECT_EQ(h(db), cxx14::hash<bits8>()(bits8(0x5AUL)));

  bits8 h1(0x5AUL);
  bits8 h2;
  for (std::size_t i = 0; i < 8; ++i)
  {
    if (((0x5AUL >> i) & 1UL) != 0)
      h2.set(i);
  }
  EXPECT_EQ(h(h1), h(h2));
  bits0 z;
  EXPECT_EQ(cxx14::hash<bits0>()(z), std::size_t(0));

  bits8 s;
  s.set(0);
  s.set(7);
  s.flip(3);
  EXPECT_TRUE(s[0]);
  EXPECT_TRUE(s[3]);
  EXPECT_TRUE(s[7]);
  s.reset(0);
  EXPECT_FALSE(s[0]);
  EXPECT_EQ(s.to_ullong(), 0x88UL);
  EXPECT_TRUE(s.any());
  EXPECT_FALSE(s.none());
}

TEST(BitsetVirtualFinalCxx14, UserOverrideFinalAndExceptionSemanticsStayIntact)
{
  user_poly_derived derived;
  user_poly_base *base = &derived;
  EXPECT_EQ(base->value(), 9);
user_plain_final plain;
  plain.data = 13;
  EXPECT_EQ(plain.data, 13);

  user_noexcept_fn();
  EXPECT_EQ(user_constexpr_value(), 42);

  bits8 b;
  bool caught_logic = false;
  try
  {
    b.test(8);
  }
  catch (const std::logic_error&)
  {
    caught_logic = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_logic);

  bool caught_range = false;
  try
  {
    b.set(8);
  }
  catch (const std::out_of_range&)
  {
    caught_range = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_range);

  bits100 big;
  big.set();
  bool caught_runtime = false;
  try
  {
    big.to_ulong();
  }
  catch (const std::runtime_error&)
  {
    caught_runtime = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_runtime);

  bool caught_overflow = false;
  try
  {
    big.to_ullong();
  }
  catch (const std::overflow_error&)
  {
    caught_overflow = true;
  }
  catch (...)
  {
  }
  EXPECT_TRUE(caught_overflow);
}

}
