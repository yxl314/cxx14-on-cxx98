// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

TEST(BitsetSpecialMembers, DefaultCopyAssignAndLifetime)
{
  cxx14::bitset<8> zero;
  EXPECT_EQ(8u, zero.size());
  EXPECT_EQ(0u, zero.count());
  EXPECT_TRUE(zero.none());

  cxx14::bitset<8> source(bstest::u64_t(0xA5UL));
  cxx14::bitset<8> copied(source);
  EXPECT_EQ(source, copied);
  copied.reset(0);
  EXPECT_NE(source, copied);

  cxx14::bitset<8> assigned;
  assigned = source;
  EXPECT_EQ(source, assigned);
  assigned.flip();
  EXPECT_NE(source, assigned);
  cxx14::bitset<8>& self_alias = assigned;
  assigned = self_alias;
  EXPECT_EQ(4u, assigned.count());
  EXPECT_NE(source, assigned);

  cxx14::bitset<8> array[3];
  array[1] = source;
  EXPECT_EQ(source, array[1]);
  {
    cxx14::bitset<8> local(source);
    EXPECT_EQ(source, local);
  }
  EXPECT_EQ(source, array[1]);
}

TEST(BitsetSpecialMembers, ReferenceCopyAndViewSemantics)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  cxx14::bitset<8>::reference first = bits[1];
  cxx14::bitset<8>::reference second(first);
  EXPECT_TRUE(static_cast<bool>(second));
  second = false;
  EXPECT_FALSE(bits.test(1));
  EXPECT_FALSE(static_cast<bool>(first));

  bits.set(1);
  cxx14::bitset<8>::reference target = bits[5];
  target = first;
  EXPECT_TRUE(bits.test(5));
  bits.reset(1);
  EXPECT_TRUE(bits.test(5));

  const cxx14::bitset<8>::reference copied = bits[5];
  EXPECT_TRUE(static_cast<bool>(copied));
}

TEST(BitsetSpecialMembers, ReferencePublicOperations)
{
  cxx14::bitset<8> bits;
  (bits[0] = true) = false;
  EXPECT_FALSE(bits.test(0));
  bits[1] = bits[2] = true;
  EXPECT_TRUE(bits.test(1));
  EXPECT_TRUE(bits.test(2));
  (bits[3].flip()).flip();
  EXPECT_FALSE(bits.test(3));
  bits[4].flip();
  EXPECT_TRUE(bits.test(4));
  EXPECT_TRUE(~bits[0]);
  EXPECT_FALSE(~bits[1]);
  bool value = bits[1];
  EXPECT_TRUE(value);
  EXPECT_TRUE(static_cast<bool>(bits[4]));
}

TEST(BitsetSpecialMembers, HashSpecialMembers)
{
  cxx14::hash< cxx14::bitset<8> > hasher;
  const cxx14::hash< cxx14::bitset<8> > const_hasher = cxx14::hash< cxx14::bitset<8> >();
  cxx14::hash< cxx14::bitset<8> > copied(hasher);
  cxx14::hash< cxx14::bitset<8> > assigned;
  assigned = hasher;

  const cxx14::bitset<8> value(bstest::u64_t(0xA5UL));
  EXPECT_EQ(hasher(value), copied(value));
  EXPECT_EQ(hasher(value), assigned(value));
  EXPECT_EQ(hasher(value), const_hasher(value));

  EXPECT_TRUE((bool)cxx14::is_default_constructible<
              cxx14::hash< cxx14::bitset<8> > >::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<
              cxx14::hash< cxx14::bitset<8> > >::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<
              cxx14::hash< cxx14::bitset<8> > >::value);
}

TEST(BitsetSpecialMembers, ZeroWidthAndLargeBitsetCopy)
{
  cxx14::bitset<0> empty;
  cxx14::bitset<0> empty_copy(empty);
  cxx14::bitset<0> empty_assigned;
  empty_assigned = empty;
  EXPECT_EQ(0u, empty.size());
  EXPECT_TRUE(empty.none());
  EXPECT_EQ(empty, empty_copy);
  EXPECT_EQ(empty, empty_assigned);
  cxx14::hash< cxx14::bitset<0> > empty_hash;
  EXPECT_EQ(0u, empty_hash(empty));

  cxx14::bitset<100> wide;
  wide.set(0);
  wide.set(64);
  wide.set(99);
  cxx14::bitset<100> wide_copy(wide);
  cxx14::bitset<100> wide_assigned;
  wide_assigned = wide;
  EXPECT_EQ(wide, wide_copy);
  EXPECT_EQ(wide, wide_assigned);
  EXPECT_EQ(3u, wide_copy.count());
  cxx14::hash< cxx14::bitset<100> > wide_hash;
  EXPECT_EQ(wide_hash(wide), wide_hash(wide_copy));
  cxx14::bitset<100> not_wide = ~wide;
  EXPECT_NE(wide, not_wide);
}

TEST(BitsetSpecialMembers, PublicExtensionSurface)
{
  cxx14::bitset<100> bits;
  bits._Unchecked_set(3);
  bits._Unchecked_set(64, 1);
  bits._Unchecked_set(70, 0);
  EXPECT_TRUE(bits._Unchecked_test(3));
  EXPECT_TRUE(bits._Unchecked_test(64));
  EXPECT_FALSE(bits._Unchecked_test(70));
  EXPECT_EQ(3u, bits._Find_first());
  EXPECT_EQ(64u, bits._Find_next(3));
  EXPECT_EQ(100u, bits._Find_next(64));
  bits._Unchecked_reset(3);
  EXPECT_FALSE(bits._Unchecked_test(3));
  EXPECT_EQ(64u, bits._Find_first());
  bits._Unchecked_flip(65);
  EXPECT_TRUE(bits._Unchecked_test(65));
  EXPECT_EQ(65u, bits._Find_next(64));
}
