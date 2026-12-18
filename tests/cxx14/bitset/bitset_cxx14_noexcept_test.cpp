// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset · C++14 标准模式测试（1.1.5 异常规范轮）：noexcept 真值对拍与 P0 回归。
//
// 对拍口径：同一表达式下 `noexcept(cxx14::bitset<...>)` 必须等于 GCC 6.4 参考
// 实现（third_party/gcc-6.4/include/c++/6/bitset）的异常规范真值，并与宿主
// std 对拍（参考行号见各段注释）：
//   P0-1 bitset 无条件 noexcept 面：bitset()/bitset(uint64)（GCC 6.4:861/866，
//        GCC 13:929）、&= |= ^= <<= >>=（964/971/978/993/1006，GCC 13:1041/
//        1049/1057/1073/1087）、set()/reset()/flip()/operator~()（1067/1091/
//        1115/1136，GCC 13:1153/1179/1205/1228）、count/size/==/!=/all/any/
//        none（1287/1292/1298/1302/1326/1334/1342）、成员 <<(size_t)/>>(size_t)
//        （1348/1352）、自由 & | ^（1425/1434/1443）；
//   P0-2 SGI 扩展面：_Find_first/_Find_next（1363/1374）、_Unchecked_set/
//        _Unchecked_reset/_Unchecked_flip/_Unchecked_test（1026/1033/1043/1050/
//        1057）；
//   P0-3 reference 代理面：~reference（815）、operator=(bool)（~820）、
//        operator=(const reference&)（~830）、operator~()（842）、operator bool()
//        （846）、flip()（851）；拷贝构造保持隐式 noexcept（GCC 13:872 default）；
//   P0-4 hash 面：hash<bitset<N>>/hash<bitset<0>>::operator()（1561-1568/1573）。
// 负向对照（不得伪标 throw()，C++14 下仍 potentially-throwing）：按位置抛
// out_of_range 的 set/reset/flip(pos)/test、operator[]、to_ulong/to_ullong
// （overflow_error）、to_string、string/char* 构造、流 >>/<<、reference 构造
// （private，测试仅锁公开面）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经公开
// 聚合头。C++98 单一口径无法观察函数 throw() 规范，故本文件是唯一观测点；
// C++98 档运行期回归见 tests/unit/bitset/bitset_throw_contract_test.cpp。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/functional/functional.hpp>
#include "support/cxx14_std14_checks.hpp"

#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <functional>
#include <ostream>
#include <istream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::bitset<8> B8;
typedef cxx14::bitset<0> B0;
typedef cxx14::bitset<100> B100;
typedef std::bitset<8> SB8;
typedef std::bitset<0> SB0;
typedef std::bitset<100> SB100;

// ---------------------------------------------------------------------------
// 一、正向：GCC 6.4 无条件 noexcept 的公开面在 C++14 档必须为 noexcept(true)，
//     且标准面与 std 对拍一致。
// ---------------------------------------------------------------------------

// P0-1 构造：bitset() / bitset(uint64)（GCC 6.4:861/866；GCC 13:929/...）。
static_assert(noexcept(B8()), "bitset<8>() 必须 noexcept（GCC 6.4:861）");
static_assert(noexcept(B0()), "bitset<0>() 必须 noexcept（GCC 6.4:861）");
static_assert(noexcept(B8(0ULL)), "bitset<8>(uint64) 必须 noexcept（GCC 6.4:866）");
static_assert(noexcept(B0(0ULL)), "bitset<0>(uint64) 必须 noexcept");
static_assert(noexcept(B8()) == noexcept(SB8()), "bitset() 与 std 对拍");
static_assert(noexcept(B8(0ULL)) == noexcept(SB8(0ULL)), "bitset(uint64) 与 std 对拍");
static_assert(noexcept(B8(0UL)), "unsigned long 经 ULL 转换仍不抛（C++14 档）");
static_assert(noexcept(B8(0)), "int 经 ULL 转换仍不抛（C++14 档）");

// P0-1 复合赋值与移位赋值（GCC 6.4:964/971/978/993/1006）。
static_assert(noexcept(std::declval<B8&>() &= std::declval<const B8&>()), "&= 必须 noexcept");
static_assert(noexcept(std::declval<B8&>() |= std::declval<const B8&>()), "|= 必须 noexcept");
static_assert(noexcept(std::declval<B8&>() ^= std::declval<const B8&>()), "^= 必须 noexcept");
static_assert(noexcept(std::declval<B8&>() <<= 1), "<<= 必须 noexcept");
static_assert(noexcept(std::declval<B8&>() >>= 1), ">>= 必须 noexcept");
static_assert(noexcept(std::declval<B8&>() &= std::declval<const B8&>())
              == noexcept(std::declval<SB8&>() &= std::declval<const SB8&>()),
              "&= 与 std 对拍");
static_assert(noexcept(std::declval<B8&>() <<= 1) == noexcept(std::declval<SB8&>() <<= 1),
              "<<= 与 std 对拍");

// P0-1 无参变异与取反（GCC 6.4:1067/1091/1115/1136）。
static_assert(noexcept(std::declval<B8&>().set()), "set() 必须 noexcept");
static_assert(noexcept(std::declval<B8&>().reset()), "reset() 必须 noexcept");
static_assert(noexcept(std::declval<B8&>().flip()), "flip() 必须 noexcept");
static_assert(noexcept(~std::declval<const B8&>()), "operator~() 必须 noexcept");
static_assert(noexcept(std::declval<B8&>().set()) == noexcept(std::declval<SB8&>().set()),
              "set() 与 std 对拍");
static_assert(noexcept(~std::declval<const B8&>()) == noexcept(~std::declval<const SB8&>()),
              "operator~() 与 std 对拍");
static_assert(noexcept(std::declval<B0&>().set()), "bitset<0>::set() 必须 noexcept");
static_assert(noexcept(~std::declval<const B0&>()), "bitset<0>::operator~() 必须 noexcept");

// P0-1 查询与比较（GCC 6.4:1287/1292/1298/1302/1326/1334/1342）。
static_assert(noexcept(std::declval<const B8&>().count()), "count() 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>().size()), "size() 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>() == std::declval<const B8&>()), "== 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>() != std::declval<const B8&>()), "!= 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>().all()), "all() 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>().any()), "any() 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>().none()), "none() 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>().count())
              == noexcept(std::declval<const SB8&>().count()), "count() 与 std 对拍");
static_assert(noexcept(std::declval<const B8&>() == std::declval<const B8&>())
              == noexcept(std::declval<const SB8&>() == std::declval<const SB8&>()),
              "== 与 std 对拍");
static_assert(noexcept(std::declval<const B0&>().all()), "bitset<0>::all() 必须 noexcept");
static_assert(noexcept(std::declval<const B0&>().none()), "bitset<0>::none() 必须 noexcept");
static_assert(noexcept(std::declval<const B0&>() == std::declval<const B0&>()),
              "bitset<0>::== 必须 noexcept");

// P0-1 成员移位与自由位运算（GCC 6.4:1348/1352/1425/1434/1443）。
static_assert(noexcept(std::declval<const B8&>() << 1), "bitset << size_t 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>() >> 1), "bitset >> size_t 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>() << 1)
              == noexcept(std::declval<const SB8&>() << 1), "成员 << 与 std 对拍");
static_assert(noexcept(std::declval<const B8&>() & std::declval<const B8&>()), "自由 & 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>() | std::declval<const B8&>()), "自由 | 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>() ^ std::declval<const B8&>()), "自由 ^ 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>() & std::declval<const B8&>())
              == noexcept(std::declval<const SB8&>() & std::declval<const SB8&>()),
              "自由 & 与 std 对拍");

// P0-2 SGI 扩展（GCC 6.4:1363/1374/1026/1033/1043/1050/1057）。
static_assert(noexcept(std::declval<const B8&>()._Find_first()), "_Find_first 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>()._Find_next(0)), "_Find_next 必须 noexcept");
static_assert(noexcept(std::declval<B8&>()._Unchecked_set(0)), "_Unchecked_set 必须 noexcept");
static_assert(noexcept(std::declval<B8&>()._Unchecked_set(0, 1)), "_Unchecked_set(pos,val) 必须 noexcept");
static_assert(noexcept(std::declval<B8&>()._Unchecked_reset(0)), "_Unchecked_reset 必须 noexcept");
static_assert(noexcept(std::declval<B8&>()._Unchecked_flip(0)), "_Unchecked_flip 必须 noexcept");
static_assert(noexcept(std::declval<const B8&>()._Unchecked_test(0)), "_Unchecked_test 必须 noexcept");
static_assert(noexcept(std::declval<const B0&>()._Find_first()), "bitset<0>::_Find_first 必须 noexcept");
static_assert(noexcept(std::declval<const B0&>()._Find_next(0)), "bitset<0>::_Find_next 必须 noexcept");
static_assert(noexcept(std::declval<const B0&>()._Unchecked_test(0)),
              "bitset<0>::_Unchecked_test 必须 noexcept");

// P0-3 reference 代理（GCC 6.4:815/842/846/851；GCC 13:872/878/884/896/908/913/919）。
static_assert(std::is_nothrow_destructible<B8::reference>::value, "~reference() 必须 noexcept");
static_assert(std::is_nothrow_copy_constructible<B8::reference>::value,
              "reference 拷贝构造必须 noexcept（隐式 / GCC 13:872 default）");
static_assert(noexcept(std::declval<B8::reference&>() = true), "reference=(bool) 必须 noexcept");
static_assert(noexcept(std::declval<B8::reference&>()
                       = std::declval<const B8::reference&>()), "reference=(const reference&) 必须 noexcept");
static_assert(noexcept(~std::declval<const B8::reference&>()), "reference operator~ 必须 noexcept");
static_assert(noexcept(static_cast<bool>(std::declval<const B8::reference&>())),
              "reference operator bool 必须 noexcept");
static_assert(noexcept(std::declval<B8::reference&>().flip()), "reference::flip 必须 noexcept");
static_assert(noexcept(std::declval<B8::reference&>() = true)
              == noexcept(std::declval<SB8::reference&>() = true), "reference=(bool) 与 std 对拍");
static_assert(noexcept(std::declval<B8::reference&>().flip())
              == noexcept(std::declval<SB8::reference&>().flip()), "reference::flip 与 std 对拍");

// P0-4 hash（GCC 6.4:1561-1568/1573）。
static_assert(noexcept(std::declval<cxx14::hash<B8>&>()(std::declval<const B8&>())),
              "hash<bitset<8>>::operator() 必须 noexcept");
static_assert(noexcept(std::declval<cxx14::hash<B0>&>()(std::declval<const B0&>())),
              "hash<bitset<0>>::operator() 必须 noexcept");
static_assert(noexcept(std::declval<std::hash<SB8>&>()(std::declval<const SB8&>()))
              == noexcept(std::declval<cxx14::hash<B8>&>()(std::declval<const B8&>())),
              "hash<bitset<8>> 与 std 对拍");

// ---------------------------------------------------------------------------
// 二、负向：可抛面保持 potentially-throwing（不得被误标 throw()/noexcept）。
// ---------------------------------------------------------------------------

static_assert(!noexcept(std::declval<B8&>().set(0)), "set(pos) 可抛 out_of_range，不得 noexcept");
static_assert(!noexcept(std::declval<B8&>().set(0, true)), "set(pos,val) 不得 noexcept");
static_assert(!noexcept(std::declval<B8&>().reset(0)), "reset(pos) 可抛 out_of_range，不得 noexcept");
static_assert(!noexcept(std::declval<B8&>().flip(0)), "flip(pos) 可抛 out_of_range，不得 noexcept");
static_assert(!noexcept(std::declval<const B8&>().test(0)), "test(pos) 可抛 out_of_range，不得 noexcept");
static_assert(!noexcept(std::declval<B8&>()[0]), "operator[](pos) 不得 noexcept");
static_assert(!noexcept(std::declval<const B8&>()[0]), "const operator[](pos) 不得 noexcept");
static_assert(!noexcept(std::declval<B0&>().set(0)), "bitset<0>::set(pos) 不得 noexcept");
static_assert(!noexcept(std::declval<const B8&>().to_ulong()), "to_ulong 可抛 overflow_error，不得 noexcept");
static_assert(!noexcept(std::declval<const B8&>().to_ullong()), "to_ullong 可抛 overflow_error，不得 noexcept");
static_assert(!noexcept(std::declval<const B8&>().to_string()), "to_string 可抛 bad_alloc，不得 noexcept");
static_assert(!noexcept(B8(std::declval<const std::string&>())), "string 构造不得 noexcept");
static_assert(!noexcept(B8(std::declval<const char*>())), "char* 构造不得 noexcept");
static_assert(!noexcept(std::declval<std::ostream&>() << std::declval<const B8&>()),
              "流输出不得 noexcept");
static_assert(!noexcept(std::declval<std::istream&>() >> std::declval<B8&>()),
              "流输入不得 noexcept");
// 与 std 对拍负向面。
static_assert(noexcept(std::declval<B8&>().set(0)) == noexcept(std::declval<SB8&>().set(0)),
              "set(pos) 与 std 对拍（均非 noexcept）");
static_assert(noexcept(std::declval<const B8&>().test(0)) == noexcept(std::declval<const SB8&>().test(0)),
              "test(pos) 与 std 对拍（均非 noexcept）");
static_assert(noexcept(std::declval<const B8&>().to_ulong()) == noexcept(std::declval<const SB8&>().to_ulong()),
              "to_ulong 与 std 对拍（均非 noexcept）");
static_assert(noexcept(std::declval<B8&>()[0]) == noexcept(std::declval<SB8&>()[0]),
              "operator[] 与 std 对拍（均非 noexcept）");

// ---------------------------------------------------------------------------
// 三、运行期：正向语义与可抛面传播（不 terminate）。
// ---------------------------------------------------------------------------

TEST(BitsetNoexcept, AnnotatedNoexceptOpsRunAndMatchStd)
{
  const unsigned long long seed_a = 0xA5ULL;
  const unsigned long long seed_b = 0x3CULL;
  B8 a(seed_a);
  B8 b(seed_b);
  SB8 sa(seed_a);
  SB8 sb(seed_b);

  EXPECT_EQ((a & b).to_string(), (sa & sb).to_string());
  EXPECT_EQ((a | b).to_string(), (sa | sb).to_string());
  EXPECT_EQ((a ^ b).to_string(), (sa ^ sb).to_string());
  EXPECT_EQ((a << 3).to_string(), (sa << 3).to_string());
  EXPECT_EQ((a >> 2).to_string(), (sa >> 2).to_string());
  EXPECT_EQ((~a).to_string(), (~sa).to_string());
  EXPECT_EQ(a.count(), sa.count());
  EXPECT_EQ(a.size(), sa.size());
  EXPECT_EQ(a.all(), sa.all());
  EXPECT_EQ(a.any(), sa.any());
  EXPECT_EQ(a.none(), sa.none());
  EXPECT_EQ(a == b, sa == sb);
  EXPECT_EQ(a != b, sa != sb);

  B8 c = a;
  c &= b;
  EXPECT_EQ(c.to_string(), ((sa & sb).to_string()));
  c = a;
  c |= b;
  EXPECT_EQ(c.to_string(), ((sa | sb).to_string()));
  c = a;
  c ^= b;
  EXPECT_EQ(c.to_string(), ((sa ^ sb).to_string()));
  c = a;
  c <<= 1;
  EXPECT_EQ(c.to_string(), ((sa << 1).to_string()));
  c >>= 1;
  EXPECT_EQ(c.to_string(), (((sa << 1) >> 1).to_string()));

  // 无参 set/reset/flip 与 uint64 构造（全部落在 throw() 面内）。
  B8 all;
  all.set();
  EXPECT_EQ(all.to_string(), SB8().set().to_string());
  all.reset();
  EXPECT_EQ(all.to_string(), SB8().reset().to_string());
  all.flip();
  EXPECT_EQ(all.to_string(), SB8().flip().to_string());
  EXPECT_EQ(B8(0x0FULL).to_string(), SB8(0x0FULL).to_string());
  EXPECT_EQ(B0(0x0FULL).to_string(), SB0(0x0FULL).to_string());
}

TEST(BitsetNoexcept, ReferenceProxyAnnotatedOps)
{
  B8 b;
  SB8 sb;
  b[0] = true;
  sb[0] = true;
  b[2] = b[0];
  sb[2] = sb[0];
  b[1].flip();
  sb[1].flip();
  EXPECT_EQ(b.to_string(), sb.to_string());
  EXPECT_TRUE(static_cast<bool>(b[2]));
  EXPECT_EQ(static_cast<bool>(~b[1]), static_cast<bool>(~sb[1]));
  b[3] = b[1];
  sb[3] = sb[1];
  EXPECT_EQ(b.to_string(), sb.to_string());
  EXPECT_TRUE(b[0] == b[2]);
  EXPECT_EQ(b[3], b[1]);

  // 数组式访问与代理链式赋值。
  for (std::size_t i = 0; i < 8; ++i)
  {
    b[i] = (i % 2 == 0);
    sb[i] = (i % 2 == 0);
  }
  EXPECT_EQ(b.to_string(), sb.to_string());
}

TEST(BitsetNoexcept, SgiExtensionsAndHash)
{
  B8 b;
  b.set(5);
  EXPECT_EQ(5u, b._Find_first());
  EXPECT_EQ(5u, b._Find_next(2));
  EXPECT_EQ(8u, b._Find_next(5));
  EXPECT_EQ(0u, B0()._Find_first());
  EXPECT_EQ(0u, B0()._Find_next(0));

  b.set(0);
  EXPECT_EQ(0u, b._Find_first());

  B8 u;
  u._Unchecked_set(3);
  EXPECT_TRUE(u._Unchecked_test(3));
  u._Unchecked_set(4, 0);
  EXPECT_FALSE(u._Unchecked_test(4));
  u._Unchecked_set(4, 1);
  EXPECT_TRUE(u._Unchecked_test(4));
  u._Unchecked_flip(4);
  EXPECT_FALSE(u._Unchecked_test(4));
  u._Unchecked_reset(3);
  EXPECT_FALSE(u._Unchecked_test(3));
  EXPECT_FALSE(B0()._Unchecked_test(0));

  // hash：同值同哈希、不同值可区分、bitset<0> 恒 0；返回为 size_t。
  cxx14::hash<B8> h;
  B8 x(0x5AULL);
  B8 y(0x5AULL);
  B8 z(0x5BULL);
  EXPECT_EQ(h(x), h(y));
  EXPECT_NE(h(x), h(z));
  EXPECT_EQ(0u, cxx14::hash<B0>()(B0()));
  EXPECT_EQ(sizeof(std::size_t), sizeof(h(x)));
}

TEST(BitsetNoexcept, ThrowingPathsStillPropagate)
{
  // 按位置抛 out_of_range 的公开面未被误标 noexcept。
  B8 b;
  EXPECT_THROW(b.set(8), std::out_of_range);
  EXPECT_THROW(b.set(8, true), std::out_of_range);
  EXPECT_THROW(b.reset(8), std::out_of_range);
  EXPECT_THROW(b.flip(8), std::out_of_range);
  EXPECT_THROW(b.test(8), std::out_of_range);

  B0 z;
  EXPECT_THROW(z.set(0), std::out_of_range);
  EXPECT_THROW(z.reset(0), std::out_of_range);
  EXPECT_THROW(z.flip(0), std::out_of_range);
  EXPECT_THROW(z.test(0), std::out_of_range);

  // 字符串/指针构造异常传播。
  EXPECT_THROW(B8(std::string("012")), std::invalid_argument);
  EXPECT_THROW(B8(std::string("01"), 5), std::out_of_range);
  EXPECT_THROW(B8("012"), std::invalid_argument);
  const char* null_ptr = 0;
  EXPECT_THROW(B8 b2(null_ptr), std::logic_error);

  // 整型转换溢出传播（100 位全 1 超出 unsigned long / uint64 位宽）。
  B100 all;
  all.set();
  EXPECT_THROW(all.to_ulong(), std::overflow_error);
  EXPECT_THROW(all.to_ullong(), std::overflow_error);
}

TEST(BitsetNoexcept, ZeroWidthAndMultiwordBasics)
{
  B0 z;
  EXPECT_EQ(0u, z.size());
  EXPECT_EQ(0u, z.count());
  EXPECT_TRUE(z.all());
  EXPECT_FALSE(z.any());
  EXPECT_TRUE(z.none());
  EXPECT_EQ(0ul, z.to_ulong());
  EXPECT_EQ(0ULL, z.to_ullong());
  EXPECT_EQ(std::string(), z.to_string());

  // 跨字（>64 位）正向语义仍与 std 一致。
  B100 big;
  big.set(64);
  big.set(99);
  SB100 sbig;
  sbig.set(64);
  sbig.set(99);
  EXPECT_EQ(big.to_string(), sbig.to_string());
  EXPECT_EQ(big.count(), sbig.count());
  EXPECT_EQ(64u, big._Find_first());
  EXPECT_EQ(99u, big._Find_next(64));
}

} // namespace
