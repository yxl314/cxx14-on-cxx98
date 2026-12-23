// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 1.1.9 跨 TU 链接/ODR、默认实参与使用声明/无隐藏友元用例。
// 第二翻译单元 bitset_cxx14_linkage_test_tu2.cpp 与本文件链接为同一测试
// 可执行文件（tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动收拢）。
//
// 覆盖点：
//  1) 成员函数（含重载）与公开 inline 模板（自由运算符/流运算符/hash 特化）
//     跨 TU 取地址得到同一实体（无重复强符号、无内部链接副本）；
//  2) 4 个构造函数族与 set/reset/flip/to_string 全部默认实参调用点在第二
//     TU 中实例化并链接一致；
//  3) to_ulong/to_ullong 的 overflow_error 从第二 TU 抛出、主 TU 以标准
//     异常类型捕获（跨 TU 异常与模板实例化无 ODR 冲突）；
//  4) 流往返、自由位运算、hash 与 SGI 扩展查找跨 TU 一致；
//  5) bitset<0> 边界。

#include "bitset_cxx14_linkage_shared.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{

bitset_linkage_test::AddressTable main_addresses()
{
  bitset_linkage_test::AddressTable __t = {
      &bitset_linkage_test::bitset65::test,
      &bitset_linkage_test::bitset65::count,
      &bitset_linkage_test::bitset65::size,
      &bitset_linkage_test::bitset65::all,
      &bitset_linkage_test::bitset65::any,
      &bitset_linkage_test::bitset65::none,
      &bitset_linkage_test::bitset65::set,
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(cxx14::size_t, bool)>(
          &bitset_linkage_test::bitset65::set),
      &bitset_linkage_test::bitset65::reset,
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(cxx14::size_t)>(
          &bitset_linkage_test::bitset65::reset),
      &bitset_linkage_test::bitset65::flip,
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(cxx14::size_t)>(
          &bitset_linkage_test::bitset65::flip),
      static_cast<bitset_linkage_test::bitset65::reference (
          bitset_linkage_test::bitset65::*)(cxx14::size_t)>(
          &bitset_linkage_test::bitset65::operator[]),
      static_cast<bool (bitset_linkage_test::bitset65::*)(
          cxx14::size_t) const>(
          &bitset_linkage_test::bitset65::operator[]),
      static_cast<bitset_linkage_test::bitset65::reference& (
          bitset_linkage_test::bitset65::reference::*)(bool)>(
          &bitset_linkage_test::bitset65::reference::operator=),
      static_cast<bitset_linkage_test::bitset65::reference& (
          bitset_linkage_test::bitset65::reference::*)(
          const bitset_linkage_test::bitset65::reference&)>(
          &bitset_linkage_test::bitset65::reference::operator=),
      &bitset_linkage_test::bitset65::reference::operator~,
      static_cast<bool (bitset_linkage_test::bitset65::reference::*)() const>(
          &bitset_linkage_test::bitset65::reference::operator bool),
      &bitset_linkage_test::bitset65::reference::flip,
      &bitset_linkage_test::bitset65::to_ulong,
      &bitset_linkage_test::bitset65::to_ullong,
      static_cast<std::string (bitset_linkage_test::bitset65::*)() const>(
          &bitset_linkage_test::bitset65::to_string<char,
                                                    std::char_traits<char>,
                                                    std::allocator<char> >),
      static_cast<std::string (bitset_linkage_test::bitset65::*)(char, char)
                      const>(
          &bitset_linkage_test::bitset65::to_string<char,
                                                    std::char_traits<char>,
                                                    std::allocator<char> >),
      static_cast<std::string (bitset_linkage_test::bitset65::*)() const>(
          &bitset_linkage_test::bitset65::to_string<char,
                                                    std::char_traits<char> >),
      static_cast<std::string (bitset_linkage_test::bitset65::*)(char, char)
                      const>(
          &bitset_linkage_test::bitset65::to_string<char,
                                                    std::char_traits<char> >),
      static_cast<std::string (bitset_linkage_test::bitset65::*)() const>(
          &bitset_linkage_test::bitset65::to_string<char>),
      static_cast<std::string (bitset_linkage_test::bitset65::*)(char, char)
                      const>(&bitset_linkage_test::bitset65::to_string<char>),
      static_cast<std::string (bitset_linkage_test::bitset65::*)() const>(
          &bitset_linkage_test::bitset65::to_string),
      static_cast<std::string (bitset_linkage_test::bitset65::*)(char, char)
                      const>(&bitset_linkage_test::bitset65::to_string),
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(const bitset_linkage_test::bitset65&)>(
          &bitset_linkage_test::bitset65::operator&=),
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(const bitset_linkage_test::bitset65&)>(
          &bitset_linkage_test::bitset65::operator|=),
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(const bitset_linkage_test::bitset65&)>(
          &bitset_linkage_test::bitset65::operator^=),
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(cxx14::size_t)>(
          &bitset_linkage_test::bitset65::operator<<=),
      static_cast<bitset_linkage_test::bitset65& (
          bitset_linkage_test::bitset65::*)(cxx14::size_t)>(
          &bitset_linkage_test::bitset65::operator>>=),
      static_cast<bool (bitset_linkage_test::bitset65::*)(
          const bitset_linkage_test::bitset65&) const>(
          &bitset_linkage_test::bitset65::operator==),
      static_cast<bool (bitset_linkage_test::bitset65::*)(
          const bitset_linkage_test::bitset65&) const>(
          &bitset_linkage_test::bitset65::operator!=),
      static_cast<bitset_linkage_test::bitset65 (
          bitset_linkage_test::bitset65::*)() const>(
          &bitset_linkage_test::bitset65::operator~),
      static_cast<bitset_linkage_test::bitset65 (
          bitset_linkage_test::bitset65::*)(cxx14::size_t) const>(
          &bitset_linkage_test::bitset65::operator<<),
      static_cast<bitset_linkage_test::bitset65 (
          bitset_linkage_test::bitset65::*)(cxx14::size_t) const>(
          &bitset_linkage_test::bitset65::operator>>),
      &bitset_linkage_test::bitset65::_Find_first,
      &bitset_linkage_test::bitset65::_Find_next,
      static_cast<bitset_linkage_test::bitset65& (bitset_linkage_test::bitset65::*)(cxx14::size_t)>(
          &bitset_linkage_test::bitset65::_Unchecked_set),
      static_cast<bitset_linkage_test::bitset65& (bitset_linkage_test::bitset65::*)(cxx14::size_t, int)>(
          &bitset_linkage_test::bitset65::_Unchecked_set),
      &bitset_linkage_test::bitset65::_Unchecked_reset,
      &bitset_linkage_test::bitset65::_Unchecked_flip,
      &bitset_linkage_test::bitset65::_Unchecked_test,
      static_cast<bitset_linkage_test::bitset65 (*)(
          const bitset_linkage_test::bitset65&,
          const bitset_linkage_test::bitset65&)>(&cxx14::operator&),
      static_cast<bitset_linkage_test::bitset65 (*)(
          const bitset_linkage_test::bitset65&,
          const bitset_linkage_test::bitset65&)>(&cxx14::operator|),
      static_cast<bitset_linkage_test::bitset65 (*)(
          const bitset_linkage_test::bitset65&,
          const bitset_linkage_test::bitset65&)>(&cxx14::operator^),
      static_cast<std::ostream& (*)(
          std::ostream&, const bitset_linkage_test::bitset65&)>(
          &cxx14::operator<<),
      static_cast<std::istream& (*)(std::istream&,
                                    bitset_linkage_test::bitset65&)>(
          &cxx14::operator>>),
      &cxx14::hash<bitset_linkage_test::bitset65>::operator(),
      &cxx14::hash<bitset_linkage_test::bitset0>::operator(),
  };
  return __t;
}

std::string to_string_expected()
{
  std::string __base(65, '0');
  __base[60] = '1';
  __base[62] = '1';
  __base[64] = '1';
  std::string __x(__base);
  for (std::size_t __i = 0; __i < __x.size(); ++__i)
    if (__x[__i] == '0')
      __x[__i] = 'x';
  std::string __xy(__base);
  for (std::size_t __i = 0; __i < __xy.size(); ++__i)
    {
      if (__xy[__i] == '0')
	__xy[__i] = 'x';
      else if (__xy[__i] == '1')
	__xy[__i] = 'y';
    }
  const std::string* __seq[12] = { &__base, &__x, &__xy, &__base, &__x, &__xy,
                                   &__base, &__x, &__xy, &__base, &__x, &__xy };
  std::string __out;
  for (int __i = 0; __i < 12; ++__i)
    {
      if (__i != 0)
	__out += '|';
      __out += *__seq[__i];
    }
  return __out;
}

} // namespace

// CONTRACT: bitset:45
// CONTRACT: bitset:46
// CONTRACT: bitset:47
// CONTRACT: bitset:50
// CONTRACT: bitset:51
// CONTRACT: bitset:52
// CONTRACT: bitset:53
// CONTRACT: bitset:54
TEST(BitsetLinkage, PublicAddressesMatchAcrossTus)
{
  const bitset_linkage_test::AddressTable __a = main_addresses();
  const bitset_linkage_test::AddressTable& __b =
      bitset_linkage_test::tu2_addresses();

  EXPECT_TRUE(__a.test == __b.test);
  EXPECT_TRUE(__a.count == __b.count);
  EXPECT_TRUE(__a.size == __b.size);
  EXPECT_TRUE(__a.all == __b.all);
  EXPECT_TRUE(__a.any == __b.any);
  EXPECT_TRUE(__a.none == __b.none);
  EXPECT_TRUE(__a.set_all == __b.set_all);
  EXPECT_TRUE(__a.set_pos == __b.set_pos);
  EXPECT_TRUE(__a.reset_all == __b.reset_all);
  EXPECT_TRUE(__a.reset_pos == __b.reset_pos);
  EXPECT_TRUE(__a.flip_all == __b.flip_all);
  EXPECT_TRUE(__a.flip_pos == __b.flip_pos);
  EXPECT_TRUE(__a.index == __b.index);
  EXPECT_TRUE(__a.index_const == __b.index_const);
  EXPECT_TRUE(__a.ref_assign_bool == __b.ref_assign_bool);
  EXPECT_TRUE(__a.ref_assign_ref == __b.ref_assign_ref);
  EXPECT_TRUE(__a.ref_not == __b.ref_not);
  EXPECT_TRUE(__a.ref_bool == __b.ref_bool);
  EXPECT_TRUE(__a.ref_flip == __b.ref_flip);
  EXPECT_TRUE(__a.to_ulong == __b.to_ulong);
  EXPECT_TRUE(__a.to_ullong == __b.to_ullong);
  EXPECT_TRUE(__a.to_string_3 == __b.to_string_3);
  EXPECT_TRUE(__a.to_string_3_zo == __b.to_string_3_zo);
  EXPECT_TRUE(__a.to_string_2 == __b.to_string_2);
  EXPECT_TRUE(__a.to_string_2_zo == __b.to_string_2_zo);
  EXPECT_TRUE(__a.to_string_1 == __b.to_string_1);
  EXPECT_TRUE(__a.to_string_1_zo == __b.to_string_1_zo);
  EXPECT_TRUE(__a.to_string_0 == __b.to_string_0);
  EXPECT_TRUE(__a.to_string_0_zo == __b.to_string_0_zo);
  EXPECT_TRUE(__a.and_assign == __b.and_assign);
  EXPECT_TRUE(__a.or_assign == __b.or_assign);
  EXPECT_TRUE(__a.xor_assign == __b.xor_assign);
  EXPECT_TRUE(__a.shl_eq == __b.shl_eq);
  EXPECT_TRUE(__a.shr_eq == __b.shr_eq);
  EXPECT_TRUE(__a.eq == __b.eq);
  EXPECT_TRUE(__a.ne == __b.ne);
  EXPECT_TRUE(__a.complement == __b.complement);
  EXPECT_TRUE(__a.shl == __b.shl);
  EXPECT_TRUE(__a.shr == __b.shr);
  EXPECT_TRUE(__a.find_first == __b.find_first);
  EXPECT_TRUE(__a.find_next == __b.find_next);
  EXPECT_TRUE(__a.unchecked_set1 == __b.unchecked_set1);
  EXPECT_TRUE(__a.unchecked_set2 == __b.unchecked_set2);
  EXPECT_TRUE(__a.unchecked_reset == __b.unchecked_reset);
  EXPECT_TRUE(__a.unchecked_flip == __b.unchecked_flip);
  EXPECT_TRUE(__a.unchecked_test == __b.unchecked_test);
  EXPECT_TRUE(__a.op_and == __b.op_and);
  EXPECT_TRUE(__a.op_or == __b.op_or);
  EXPECT_TRUE(__a.op_xor == __b.op_xor);
  EXPECT_TRUE(__a.op_ostream == __b.op_ostream);
  EXPECT_TRUE(__a.op_istream == __b.op_istream);
  EXPECT_TRUE(__a.hash_65 == __b.hash_65);
  EXPECT_TRUE(__a.hash_0 == __b.hash_0);
}

// CONTRACT: bitset:4
// CONTRACT: bitset:5
// CONTRACT: bitset:6
// CONTRACT: bitset:7
TEST(BitsetLinkage, ConstructorDefaultArgumentsAcrossTus)
{
  // string 构造默认实参：pos=0, n=npos, zero='0', one='1'。
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_string_default(),
            bitset_linkage_test::bitset65(21UL));
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_string_pos(),
            bitset_linkage_test::bitset65(5UL));
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_string_pos_n(),
            bitset_linkage_test::bitset65(1UL));
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_string_full(),
            bitset_linkage_test::bitset65(5UL));
  // char* 构造默认实参：n=basic_string::npos, zero='0', one='1'。
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_charptr_default(),
            bitset_linkage_test::bitset65(21UL));
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_charptr_n(),
            bitset_linkage_test::bitset65(5UL));
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_charptr_zo(),
            bitset_linkage_test::bitset65(5UL));
  EXPECT_EQ(bitset_linkage_test::tu2_ctor_charptr_full(),
            bitset_linkage_test::bitset65(5UL));
}

// CONTRACT: bitset:21
// CONTRACT: bitset:22
// CONTRACT: bitset:23
// CONTRACT: bitset:24
// CONTRACT: bitset:25
// CONTRACT: bitset:26
TEST(BitsetLinkage, SetResetFlipDefaultArgumentsAcrossTus)
{
  EXPECT_EQ(bitset_linkage_test::tu2_set_default(),
            bitset_linkage_test::bitset65(1UL << 3));
  EXPECT_EQ(bitset_linkage_test::tu2_reset_default(),
            ~bitset_linkage_test::bitset65(1UL << 3));
  EXPECT_EQ(bitset_linkage_test::tu2_flip_default(),
            ~bitset_linkage_test::bitset65(1UL << 5));
}

// CONTRACT: bitset:30
// CONTRACT: bitset:31
// CONTRACT: bitset:32
// CONTRACT: bitset:33
// CONTRACT: bitset:34
// CONTRACT: bitset:35
// CONTRACT: bitset:36
// CONTRACT: bitset:37
TEST(BitsetLinkage, ToStringDefaultArgumentsAcrossTus)
{
  EXPECT_EQ(bitset_linkage_test::tu2_to_string_defaults(),
            to_string_expected());
}

// CONTRACT: bitset:28
// CONTRACT: bitset:29
TEST(BitsetLinkage, ConversionsAndOverflowAcrossTus)
{
  EXPECT_EQ(bitset_linkage_test::tu2_to_ulong_defaults(),
            (1UL << 0) | (1UL << 7) | (1UL << 31));
  EXPECT_EQ(bitset_linkage_test::tu2_to_ullong_defaults(),
            static_cast<cxx14::uint64_t>((1ULL << 0) | (1ULL << 7) |
                                         (1ULL << 63)));
  // 65 位对象置位 bit64：to_ulong 在 32/64 位宿主都超宽，to_ullong 超 64 位。
  EXPECT_THROW(bitset_linkage_test::tu2_to_ulong_overflow(),
               std::overflow_error);
  EXPECT_THROW(bitset_linkage_test::tu2_to_ullong_overflow(),
               std::overflow_error);
}

// CONTRACT: bitset:50
// CONTRACT: bitset:51
TEST(BitsetLinkage, StreamRoundTripAcrossTus)
{
  std::string __in(65, '0');
  __in[0] = '1';
  __in[10] = '1';
  __in[64] = '1';
  EXPECT_EQ(bitset_linkage_test::tu2_stream_roundtrip(__in), __in);
}

// CONTRACT: bitset:43
// CONTRACT: bitset:44
// CONTRACT: bitset:45
// CONTRACT: bitset:46
// CONTRACT: bitset:47
// CONTRACT: bitset:52
// CONTRACT: bitset:53
// CONTRACT: bitset:54
TEST(BitsetLinkage, FreeOperatorsHashAndFindAcrossTus)
{
  const bitset_linkage_test::bitset8 __a(0xA5UL);
  const bitset_linkage_test::bitset8 __b(0x3CUL);
  const bitset_linkage_test::bitset8 __expected = (__a & __b) | (~__a ^ __b);
  EXPECT_EQ(bitset_linkage_test::tu2_combine(__a, __b), __expected);
  EXPECT_TRUE(__a == bitset_linkage_test::bitset8(0xA5UL));
  EXPECT_TRUE(__a != __b);

  bitset_linkage_test::bitset65 __h;
  __h.set(0);
  __h.set(64);
  EXPECT_EQ(cxx14::hash<bitset_linkage_test::bitset65>()(__h),
            bitset_linkage_test::tu2_hash65(__h));

  EXPECT_EQ(bitset_linkage_test::tu2_find_checksum(),
            static_cast<cxx14::size_t>(4565));
}

// CONTRACT: bitset:1
// CONTRACT: bitset:8
// CONTRACT: bitset:52
TEST(BitsetLinkage, ZeroWidthBoundaryAcrossTus)
{
  const bitset_linkage_test::bitset0 __z = bitset_linkage_test::tu2_zero_bitset();
  EXPECT_EQ(__z.size(), static_cast<cxx14::size_t>(0));
  EXPECT_EQ(__z.count(), static_cast<cxx14::size_t>(0));
  EXPECT_TRUE(__z.all());
  EXPECT_FALSE(__z.any());
  EXPECT_TRUE(__z.none());
  EXPECT_EQ(__z.to_string(), std::string());
  EXPECT_EQ(__z.to_ulong(), 0UL);
  EXPECT_EQ(__z.to_ullong(), 0ULL);
  EXPECT_EQ(cxx14::hash<bitset_linkage_test::bitset0>()(__z),
            bitset_linkage_test::tu2_hash0());
}
