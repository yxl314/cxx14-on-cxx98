// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <sstream>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

TEST(BitsetRef, LvalueMutatorChainsAndReturnRefs)
{
  cxx14::bitset<8> bits;

  cxx14::bitset<8>& same = bits.set();
  EXPECT_EQ(&bits, &same);
  bits.reset();
  EXPECT_TRUE(bits.none());
  bits.set(1).set(3);
  EXPECT_TRUE(bits.test(1));
  EXPECT_TRUE(bits.test(3));
  bits.reset(1).flip(2);
  EXPECT_FALSE(bits.test(1));
  EXPECT_TRUE(bits.test(2));

  cxx14::bitset<8> operand(bstest::u64_t(0x0FUL));
  cxx14::bitset<8>& and_ref = (bits = operand);
  EXPECT_EQ(&bits, &and_ref);
  bits &= cxx14::bitset<8>(bstest::u64_t(0x03UL));
  EXPECT_EQ(0x03UL, bits.to_ulong());
  bits |= cxx14::bitset<8>(bstest::u64_t(0x0CUL));
  EXPECT_EQ(0x0FUL, bits.to_ulong());
  bits ^= cxx14::bitset<8>(bstest::u64_t(0x05UL));
  EXPECT_EQ(0x0AUL, bits.to_ulong());
  bits <<= 1;
  EXPECT_EQ(0x14UL, bits.to_ulong());
  bits >>= 2;
  EXPECT_EQ(0x05UL, bits.to_ulong());
}

TEST(BitsetRef, RvalueObjectObserverAndMutatorCalls)
{
  EXPECT_EQ(8u, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).size());
  EXPECT_EQ(4u, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).count());
  EXPECT_EQ(0xA5UL, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_ulong());
  EXPECT_EQ(bstest::text("10100101"),
            cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_string());
  EXPECT_FALSE(cxx14::bitset<8>(bstest::u64_t(0x0FUL)).all());
  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0x00UL)).none());
  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0x01UL)).any());
  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0x01UL))[0]);
  EXPECT_FALSE(cxx14::bitset<8>(bstest::u64_t(0x01UL)).test(1));

  EXPECT_EQ(0xF0UL, cxx14::bitset<8>(bstest::u64_t(0x0FUL)).flip().to_ulong());
  EXPECT_EQ(0xFFUL, cxx14::bitset<8>(bstest::u64_t(0x00UL)).set().to_ulong());
  EXPECT_EQ(0x00UL, cxx14::bitset<8>(bstest::u64_t(0xFFUL)).reset().to_ulong());
  EXPECT_EQ(0x8FUL,
            cxx14::bitset<8>(bstest::u64_t(0x0FUL)).set(7).to_ulong());
  EXPECT_EQ(0xF0UL, (~cxx14::bitset<8>(bstest::u64_t(0x0FUL))).to_ulong());
  EXPECT_EQ(0x02UL,
            (cxx14::bitset<8>(bstest::u64_t(0x01UL)) << 1).to_ulong());
  EXPECT_EQ(0x01UL,
            (cxx14::bitset<8>(bstest::u64_t(0x02UL)) >> 1).to_ulong());
}

TEST(BitsetRef, SubscriptProxyPrvalueAndChain)
{
  cxx14::bitset<8> bits;

  (bits[0] = true) = false;
  EXPECT_FALSE(bits.test(0));
  bits[0] = bits[1] = true;
  EXPECT_TRUE(bits.test(0));
  EXPECT_TRUE(bits.test(1));

  (bits[2].flip()).flip();
  EXPECT_FALSE(bits.test(2));
  bits[3].flip();
  EXPECT_TRUE(bits.test(3));

  EXPECT_FALSE(~bits[0]);
  EXPECT_TRUE(~bits[4]);
  EXPECT_TRUE(!(~bits[0]));
  EXPECT_TRUE(static_cast<bool>(bits[1]));
}

TEST(BitsetRef, ProxyConstReferenceLifetime)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  const cxx14::bitset<8>::reference& proxy_ref = bits[1];
  EXPECT_TRUE(static_cast<bool>(proxy_ref));
  EXPECT_FALSE(~proxy_ref);
  bits.reset(1);
  EXPECT_FALSE(static_cast<bool>(proxy_ref));

  bits.set(1);
  const cxx14::bitset<8>::reference copied = bits[1];
  EXPECT_TRUE(static_cast<bool>(copied));
}

TEST(BitsetRef, ProxyAssignFromProxy)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  bits[5] = bits[1];
  EXPECT_TRUE(bits.test(5));
  bits.reset(1);
  EXPECT_TRUE(bits.test(5));
  bits[6] = bits[7];
  EXPECT_FALSE(bits.test(6));
}

TEST(BitsetRef, ProxyFromRvalueBitset)
{
  EXPECT_TRUE(static_cast<bool>(cxx14::bitset<8>(bstest::u64_t(0x02UL))[1]));
  EXPECT_FALSE(static_cast<bool>(cxx14::bitset<8>(bstest::u64_t(0x02UL))[0]));

  cxx14::bitset<8> target;
  target[4] = cxx14::bitset<8>(bstest::u64_t(0x01UL))[0];
  EXPECT_TRUE(target.test(4));
}

TEST(BitsetRef, ConstObjectAndConstTemporaryObservers)
{
  cxx14::bitset<8> bits(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8>& view = bits;

  EXPECT_TRUE(view[0]);
  EXPECT_FALSE(view[1]);
  EXPECT_TRUE(view[0] == bits.test(0));
  EXPECT_EQ(4u, view.count());
  EXPECT_EQ(0xA5UL, view.to_ulong());
  EXPECT_EQ(bstest::text("10100101"), view.to_string());

  const cxx14::bitset<8> frozen(bstest::u64_t(0x0FUL));
  EXPECT_TRUE(frozen[0]);
  EXPECT_EQ(0x0FUL, frozen.to_ulong());
  EXPECT_EQ(4u, frozen.count());
  const cxx14::bitset<8> empty;
  EXPECT_TRUE(empty.none());
  EXPECT_EQ(bstest::text("00000000"), empty.to_string());
}

TEST(BitsetRef, CopyAssignAndCompareRvalue)
{
  cxx14::bitset<8> copied(cxx14::bitset<8>(bstest::u64_t(0x5AUL)));
  EXPECT_EQ(0x5AUL, copied.to_ulong());

  cxx14::bitset<8> assigned;
  assigned = cxx14::bitset<8>(bstest::u64_t(0xA5UL));
  EXPECT_EQ(0xA5UL, assigned.to_ulong());

  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0xA5UL)) == assigned);
  EXPECT_FALSE(copied == assigned);
  EXPECT_TRUE(copied != assigned);
}

TEST(BitsetRef, StreamAndHashRvalue)
{
  std::ostringstream out;
  out << cxx14::bitset<8>(bstest::u64_t(0x0FUL));
  EXPECT_EQ(bstest::text("00001111"), out.str());

  cxx14::hash< cxx14::bitset<8> > hasher;
  const cxx14::hash< cxx14::bitset<8> > const_hasher = cxx14::hash< cxx14::bitset<8> >();
  EXPECT_EQ(hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))),
            const_hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))));
  EXPECT_EQ(hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))),
            hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))));
}

TEST(BitsetRef, StringSourceValueCategories)
{
  bstest::string text("10101010");
  const bstest::string const_text("11110000");

  const cxx14::bitset<8> from_lvalue(text);
  const cxx14::bitset<8> from_const_lvalue(const_text);
  const cxx14::bitset<8> from_rvalue(bstest::text("11001100"));
  EXPECT_EQ(0xAAUL, from_lvalue.to_ulong());
  EXPECT_EQ(0xF0UL, from_const_lvalue.to_ulong());
  EXPECT_EQ(0xCCUL, from_rvalue.to_ulong());

  const cxx14::bitset<8> from_pointer("1010");
  EXPECT_EQ(0x0AUL, from_pointer.to_ulong());
}

TEST(BitsetRef, ZeroWidthRvalueCalls)
{
  EXPECT_EQ(0u, cxx14::bitset<0>().size());
  EXPECT_EQ(0u, cxx14::bitset<0>().count());
  EXPECT_TRUE(cxx14::bitset<0>().all());
  EXPECT_FALSE(cxx14::bitset<0>().any());
  EXPECT_TRUE(cxx14::bitset<0>().none());
  EXPECT_EQ(0UL, cxx14::bitset<0>().to_ulong());
  EXPECT_TRUE(cxx14::bitset<0>().to_string().empty());
  EXPECT_EQ(0u, cxx14::bitset<0>().flip().to_ulong());
  EXPECT_EQ(0u, cxx14::bitset<0>().set().to_ulong());
  EXPECT_EQ(0u, cxx14::bitset<0>().reset().to_ulong());
}
