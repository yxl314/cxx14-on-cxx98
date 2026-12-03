// ===========================================================================
// src/tests/unit/bitset/bitset_members_test.cpp
//
// 契约簇：bitset 成员操作（[bitset.members]）
//   size/count/any/none/all；set/reset/flip 无参/带位/带值；test；operator[]
//   读写代理（reference 的 operator=/operator~/flip/operator bool）；SGI 扩展
//   _Find_first/_Find_next；越界位置抛 out_of_range。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "bitset_test_util.hpp"

namespace
{

template <std::size_t _Nb>
void expect_all_zero(const ::cxx14::bitset<_Nb> &__b)
{
  EXPECT_EQ(0u, __b.count());
  EXPECT_TRUE(__b.none());
  EXPECT_FALSE(__b.any());
  EXPECT_EQ(std::string(_Nb, '0'), __b.to_string());
}

} // namespace

// ---------------------------------------------------------------------------
// 查询族
// ---------------------------------------------------------------------------
TEST(BitsetMembers, Queries)
{
  ::cxx14::bitset<8> __b;
  EXPECT_EQ(8u, __b.size());
  EXPECT_EQ(0u, __b.count());
  EXPECT_TRUE(__b.none());
  EXPECT_FALSE(__b.any());
  EXPECT_FALSE(__b.all()); // N=8 全零 → false（N=0 才 vacuous true）

  __b.set();
  EXPECT_EQ(8u, __b.count());
  EXPECT_FALSE(__b.none());
  EXPECT_TRUE(__b.any());
  EXPECT_TRUE(__b.all());

  __b.reset(3);
  EXPECT_EQ(7u, __b.count());
  EXPECT_FALSE(__b.all());
  __b.set(3);
  EXPECT_TRUE(__b.all());

  __b.flip();
  expect_all_zero(__b);
  EXPECT_FALSE(__b.all());

  __b.set(0);
  EXPECT_TRUE(__b.any());
  EXPECT_FALSE(__b.all());

  // N=1 边界
  ::cxx14::bitset<1> __b1;
  EXPECT_FALSE(__b1.all()); // bit0=0 → false（空集 N=0 才 vacuous true）
  __b1.set(0);
  EXPECT_TRUE(__b1.all());
  __b1.flip(0);
  EXPECT_FALSE(__b1.all());
  EXPECT_TRUE(__b1.none());

  // N=0 边界
  ::cxx14::bitset<0> __b0;
  EXPECT_EQ(0u, __b0.size());
  EXPECT_EQ(0u, __b0.count());
  EXPECT_TRUE(__b0.none());
  EXPECT_FALSE(__b0.any());
  EXPECT_TRUE(__b0.all());
}

// ---------------------------------------------------------------------------
// set / reset / flip
// ---------------------------------------------------------------------------
TEST(BitsetMembers, Mutators)
{
  ::cxx14::bitset<16> __b;

  // 带位置（默认 true）
  __b.set(0);
  __b.set(15);
  EXPECT_EQ("1000000000000001", __b.to_string());

  // 带值
  __b.set(7, true);
  __b.set(0, false);
  EXPECT_EQ("1000000010000000", __b.to_string());

  // reset(pos)
  __b.reset(15);
  __b.reset(7);
  expect_all_zero(__b);

  // flip(pos)
  __b.flip(3);
  __b.flip(12);
  EXPECT_TRUE(__b.test(3));
  EXPECT_TRUE(__b.test(12));
  __b.flip(3);
  EXPECT_FALSE(__b.test(3));

  // 无参 set/reset/flip
  __b.set();
  EXPECT_EQ(16u, __b.count());
  __b.reset();
  EXPECT_EQ(0u, __b.count());
  __b.flip();
  EXPECT_EQ(16u, __b.count());

  // 返回值支持链式调用
  ::cxx14::bitset<8> __c;
  __c.set(1).set(2).flip(0).reset(2);
  EXPECT_TRUE(__c.test(1));
  EXPECT_TRUE(__c.test(0));  // flip(0) 后 bit0=1
  EXPECT_FALSE(__c.test(2)); // reset(2) 后 bit2=0

  // N=0：无参 set/reset/flip 合法且保持空集
  ::cxx14::bitset<0> __b0;
  __b0.set();
  __b0.reset();
  __b0.flip();
  EXPECT_EQ(0u, __b0.count());
}

// ---------------------------------------------------------------------------
// 越界位置：set/reset/flip/test 均抛 out_of_range
// ---------------------------------------------------------------------------
TEST(BitsetMembers, OutOfRange)
{
  ::cxx14::bitset<8> __b;
  EXPECT_THROW(__b.set(8), std::out_of_range);
  EXPECT_THROW(__b.set(100), std::out_of_range);
  EXPECT_THROW(__b.reset(8), std::out_of_range);
  EXPECT_THROW(__b.flip(8), std::out_of_range);
  EXPECT_THROW(__b.test(8), std::out_of_range);
  EXPECT_THROW(__b.set(8, false), std::out_of_range);

  ::cxx14::bitset<1> __b1;
  EXPECT_THROW(__b1.test(1), std::out_of_range);

  // N=0 时任何位置都越界
  ::cxx14::bitset<0> __b0;
  EXPECT_THROW(__b0.set(0), std::out_of_range);
  EXPECT_THROW(__b0.test(0), std::out_of_range);
  EXPECT_THROW(__b0.flip(0), std::out_of_range);
  EXPECT_THROW(__b0.reset(0), std::out_of_range);

  // 位置合法时不抛
  __b.set(7);
  EXPECT_NO_THROW(__b.set(6));
  EXPECT_TRUE(__b.test(6));
}

// ---------------------------------------------------------------------------
// operator[] 代理
// ---------------------------------------------------------------------------
TEST(BitsetMembers, ReferenceProxy)
{
  ::cxx14::bitset<8> __b;
  __b[0] = true;
  __b[7] = true;
  EXPECT_TRUE(__b.test(0));
  EXPECT_TRUE(__b.test(7));
  EXPECT_EQ("10000001", __b.to_string());

  // 代理转 bool / ~ / flip
  EXPECT_TRUE(static_cast<bool>(__b[0]));
  EXPECT_FALSE(static_cast<bool>(__b[1]));
  EXPECT_TRUE(~__b[1]);
  EXPECT_FALSE(~__b[0]);
  __b[1].flip();
  EXPECT_TRUE(__b.test(1));

  // 代理间赋值
  __b[2] = __b[0];
  EXPECT_TRUE(__b.test(2));
  __b[0] = __b[4]; // bit4 为 0 → bit0 被清
  EXPECT_FALSE(__b.test(0));

  // 代理赋值链返回 reference&
  __b[3] = (__b[4] = true);
  EXPECT_TRUE(__b.test(4));
  EXPECT_TRUE(__b.test(3));

  // const bitset 的 operator[] 返回 bool
  const ::cxx14::bitset<8> &__cb = __b;
  EXPECT_TRUE(__cb[4]);
  EXPECT_EQ(__b.test(4), __cb[4]);

  // 代理引用写穿原对象（通过 bitset 再查）
  __b[5] = true;
  __b[5] = false;
  EXPECT_FALSE(__b.test(5));

  // 32/64 位字边界位置
  ::cxx14::bitset<65> __b65;
  __b65[31] = true;
  __b65[32] = true;
  __b65[63] = true;
  __b65[64] = true;
  EXPECT_EQ(4u, __b65.count());
  EXPECT_TRUE(__b65.test(32));
  EXPECT_TRUE(__b65.test(64));
}

// ---------------------------------------------------------------------------
// SGI 扩展 _Find_first / _Find_next
// ---------------------------------------------------------------------------
TEST(BitsetMembers, FindExtensions)
{
  ::cxx14::bitset<65> __b;
  EXPECT_EQ(65u, __b._Find_first());
  EXPECT_EQ(65u, __b._Find_next(0));
  EXPECT_EQ(65u, __b._Find_next(64));

  // 单字特化（N<=64）的 _Find_next 路径：找到 / 后续无位 / 越过字宽
  ::cxx14::bitset<8> single_val;
  EXPECT_EQ(8u, single_val._Find_first());
  EXPECT_EQ(8u, single_val._Find_next(0));
  single_val.set(2);
  single_val.set(5);
  EXPECT_EQ(2u, single_val._Find_first());
  EXPECT_EQ(5u, single_val._Find_next(2));
  EXPECT_EQ(5u, single_val._Find_next(3));
  EXPECT_EQ(8u, single_val._Find_next(5));
  EXPECT_EQ(8u, single_val._Find_next(63)); // prev+1 越过字宽

  __b.set(3);
  __b.set(32);
  __b.set(64);
  EXPECT_EQ(3u, __b._Find_first());
  EXPECT_EQ(32u, __b._Find_next(3));
  EXPECT_EQ(32u, __b._Find_next(4));
  EXPECT_EQ(64u, __b._Find_next(32));
  EXPECT_EQ(64u, __b._Find_next(63));
  EXPECT_EQ(65u, __b._Find_next(64));

  // 起始位置超过最后一个置位
  EXPECT_EQ(65u, __b._Find_next(100));
  // 越界提前返回（泛型特化：prev >= _Nw*BITS_PER_WORD）
  EXPECT_EQ(65u, __b._Find_next(200));

  ::cxx14::bitset<0> __b0;
  EXPECT_EQ(0u, __b0._Find_first());
  EXPECT_EQ(0u, __b0._Find_next(0));

  ::cxx14::bitset<1> __b1;
  EXPECT_EQ(1u, __b1._Find_first());
  __b1.set(0);
  EXPECT_EQ(0u, __b1._Find_first());
  EXPECT_EQ(1u, __b1._Find_next(0));
}

// ---------------------------------------------------------------------------
// 多字（_Nw > 1）与边界字：_M_w[_Nw-1]、< _Nw 循环、全 1 判定
// （补强 hunt2 变异真空洞：bitset 多字/边界字 5/6 全 TU 存活）
// ---------------------------------------------------------------------------
TEST(BitsetMembers, MultiwordHighWordQueries)
{
  // _Nw == 2（128 位）：高位字参与 count/any/none/all/test/set/reset/flip
  ::cxx14::bitset<128> __b;
  EXPECT_TRUE(__b.none());
  EXPECT_FALSE(__b.any());
  EXPECT_FALSE(__b.all());
  EXPECT_EQ(0u, __b.count());

  __b.set(127); // 最高位 ⇒ 高位字
  EXPECT_FALSE(__b.none());
  EXPECT_TRUE(__b.any());
  EXPECT_FALSE(__b.all());
  EXPECT_EQ(1u, __b.count());
  EXPECT_TRUE(__b.test(127));
  EXPECT_FALSE(__b.test(126));

  __b.set();
  EXPECT_TRUE(__b.all());
  EXPECT_EQ(128u, __b.count());

  __b.reset(0);
  EXPECT_FALSE(__b.all());
  EXPECT_TRUE(__b.any());
  EXPECT_EQ(127u, __b.count());

  __b.flip(); // 1 个 0 → 127 个 1
  EXPECT_FALSE(__b.all());
  EXPECT_EQ(1u, __b.count());
  EXPECT_TRUE(__b.test(0));

  __b.reset();
  EXPECT_TRUE(__b.none());
}

TEST(BitsetMembers, PartialHighWordAllBoundary)
{
  // 130 位：末尾字只有 2 个有效位 ⇒ all() 的高位字掩码分支
  ::cxx14::bitset<130> __b;
  EXPECT_FALSE(__b.all());
  __b.set();
  EXPECT_TRUE(__b.all());
  EXPECT_EQ(130u, __b.count());
  EXPECT_TRUE(__b.test(129));
  EXPECT_TRUE(__b.test(128));
  __b.reset(129);
  EXPECT_FALSE(__b.all());
  EXPECT_EQ(129u, __b.count());
  __b.set(129);
  EXPECT_TRUE(__b.all());
  // 高字全 1 但低字缺位：不得误判 all()
  __b.reset(0);
  EXPECT_FALSE(__b.all());
  __b.set(0);
  EXPECT_TRUE(__b.all());

  // 192 位（3 字，末字满）：全 1/清一位/any/none
  ::cxx14::bitset<192> __c;
  __c.set();
  EXPECT_TRUE(__c.all());
  EXPECT_EQ(192u, __c.count());
  __c.reset(64);
  EXPECT_FALSE(__c.all());
  EXPECT_TRUE(__c.any());
  __c.reset();
  EXPECT_TRUE(__c.none());
}

TEST(BitsetMembers, MultiwordFindFirstNext)
{
  ::cxx14::bitset<192> __b;
  __b.set(3);
  __b.set(70);
  __b.set(130);
  EXPECT_EQ(3u, __b._Find_first());
  EXPECT_EQ(70u, __b._Find_next(3));
  EXPECT_EQ(130u, __b._Find_next(70));
  EXPECT_EQ(192u, __b._Find_next(130)); // npos
  __b.reset();
  EXPECT_EQ(192u, __b._Find_first());
}
