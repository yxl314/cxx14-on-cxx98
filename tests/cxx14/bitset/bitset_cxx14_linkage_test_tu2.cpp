// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 1.1.9 跨 TU 链接/ODR 用例：第二翻译单元。
// 提供 tu2_addresses() 与全部默认实参调用点、标准异常抛出点、流往返、
// hash/位运算/查找调用点；与 bitset_cxx14_linkage_test.cpp 链接为同一测试
// 可执行文件（tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动收拢）。

#include "bitset_cxx14_linkage_shared.hpp"

#include <sstream>

namespace bitset_linkage_test
{

namespace
{

AddressTable make_addresses()
{
  AddressTable __t = {
      &bitset65::test,
      &bitset65::count,
      &bitset65::size,
      &bitset65::all,
      &bitset65::any,
      &bitset65::none,
      &bitset65::set,
      static_cast<bitset65& (bitset65::*)(cxx14::size_t, bool)>(
          &bitset65::set),
      &bitset65::reset,
      static_cast<bitset65& (bitset65::*)(cxx14::size_t)>(
          &bitset65::reset),
      &bitset65::flip,
      static_cast<bitset65& (bitset65::*)(cxx14::size_t)>(
          &bitset65::flip),
      static_cast<bitset65::reference (bitset65::*)(cxx14::size_t)>(
          &bitset65::operator[]),
      static_cast<bool (bitset65::*)(cxx14::size_t) const>(
          &bitset65::operator[]),
      static_cast<bitset65::reference& (bitset65::reference::*)(bool)>(
          &bitset65::reference::operator=),
      static_cast<bitset65::reference& (bitset65::reference::*)(
          const bitset65::reference&)>(&bitset65::reference::operator=),
      &bitset65::reference::operator~,
      static_cast<bool (bitset65::reference::*)() const>(
          &bitset65::reference::operator bool),
      &bitset65::reference::flip,
      &bitset65::to_ulong,
      &bitset65::to_ullong,
      static_cast<std::string (bitset65::*)() const>(
          &bitset65::to_string<char, std::char_traits<char>,
                               std::allocator<char> >),
      static_cast<std::string (bitset65::*)(char, char) const>(
          &bitset65::to_string<char, std::char_traits<char>,
                               std::allocator<char> >),
      static_cast<std::string (bitset65::*)() const>(
          &bitset65::to_string<char, std::char_traits<char> >),
      static_cast<std::string (bitset65::*)(char, char) const>(
          &bitset65::to_string<char, std::char_traits<char> >),
      static_cast<std::string (bitset65::*)() const>(
          &bitset65::to_string<char>),
      static_cast<std::string (bitset65::*)(char, char) const>(
          &bitset65::to_string<char>),
      static_cast<std::string (bitset65::*)() const>(&bitset65::to_string),
      static_cast<std::string (bitset65::*)(char, char) const>(
          &bitset65::to_string),
      static_cast<bitset65& (bitset65::*)(const bitset65&)>(
          &bitset65::operator&=),
      static_cast<bitset65& (bitset65::*)(const bitset65&)>(
          &bitset65::operator|=),
      static_cast<bitset65& (bitset65::*)(const bitset65&)>(
          &bitset65::operator^=),
      static_cast<bitset65& (bitset65::*)(cxx14::size_t)>(
          &bitset65::operator<<=),
      static_cast<bitset65& (bitset65::*)(cxx14::size_t)>(
          &bitset65::operator>>=),
      static_cast<bool (bitset65::*)(const bitset65&) const>(
          &bitset65::operator==),
      static_cast<bool (bitset65::*)(const bitset65&) const>(
          &bitset65::operator!=),
      static_cast<bitset65 (bitset65::*)() const>(&bitset65::operator~),
      static_cast<bitset65 (bitset65::*)(cxx14::size_t) const>(
          &bitset65::operator<<),
      static_cast<bitset65 (bitset65::*)(cxx14::size_t) const>(
          &bitset65::operator>>),
      &bitset65::_Find_first,
      &bitset65::_Find_next,
      static_cast<bitset65& (bitset65::*)(cxx14::size_t)>(
          &bitset65::_Unchecked_set),
      static_cast<bitset65& (bitset65::*)(cxx14::size_t, int)>(
          &bitset65::_Unchecked_set),
      &bitset65::_Unchecked_reset,
      &bitset65::_Unchecked_flip,
      &bitset65::_Unchecked_test,
      static_cast<bitset65 (*)(const bitset65&, const bitset65&)>(
          &cxx14::operator&),
      static_cast<bitset65 (*)(const bitset65&, const bitset65&)>(
          &cxx14::operator|),
      static_cast<bitset65 (*)(const bitset65&, const bitset65&)>(
          &cxx14::operator^),
      static_cast<std::ostream& (*)(std::ostream&, const bitset65&)>(
          &cxx14::operator<<),
      static_cast<std::istream& (*)(std::istream&, bitset65&)>(
          &cxx14::operator>>),
      &cxx14::hash<bitset65>::operator(),
      &cxx14::hash<bitset0>::operator(),
  };
  return __t;
}

} // namespace

const AddressTable& tu2_addresses()
{
  static const AddressTable __t = make_addresses();
  return __t;
}

bitset65 tu2_ctor_string_default()
{
  const std::string __s("10101");
  return bitset65(__s);
}

bitset65 tu2_ctor_string_pos()
{
  const std::string __s("10101");
  return bitset65(__s, 1);
}

bitset65 tu2_ctor_string_pos_n()
{
  const std::string __s("10101");
  return bitset65(__s, 1, 2);
}

bitset65 tu2_ctor_string_full()
{
  const std::string __s("yxy");
  return bitset65(__s, 0, 3, 'x', 'y');
}

bitset65 tu2_ctor_charptr_default()
{
  return bitset65("10101");
}

bitset65 tu2_ctor_charptr_n()
{
  return bitset65("10101", 3);
}

bitset65 tu2_ctor_charptr_zo()
{
  // zero 非默认（'x'），one 取默认 '1'：只有 '1'/'x' 是合法字符。
  return bitset65("1x1", 3, 'x');
}

bitset65 tu2_ctor_charptr_full()
{
  return bitset65("yxy", 3, 'x', 'y');
}

bitset65 tu2_set_default()
{
  bitset65 __b;
  __b.set(3);
  return __b;
}

bitset65 tu2_reset_default()
{
  bitset65 __b;
  __b.set();
  __b.reset(3);
  return __b;
}

bitset65 tu2_flip_default()
{
  bitset65 __b;
  __b.set();
  __b.flip(5);
  return __b;
}

unsigned long tu2_to_ulong_defaults()
{
  bitset65 __b;
  __b.set(0);
  __b.set(7);
  __b.set(31);
  return __b.to_ulong();
}

cxx14::uint64_t tu2_to_ullong_defaults()
{
  bitset65 __b;
  __b.set(0);
  __b.set(7);
  __b.set(63);
  return __b.to_ullong();
}

std::string tu2_to_string_defaults()
{
  bitset65 __b;
  __b.set(0);
  __b.set(2);
  __b.set(4);

  std::string __out;
  __out += __b.to_string<char, std::char_traits<char>, std::allocator<char> >();
  __out += '|';
  __out += __b.to_string<char, std::char_traits<char>, std::allocator<char> >('x');
  __out += '|';
  __out += __b.to_string<char, std::char_traits<char>, std::allocator<char> >('x', 'y');
  __out += '|';
  __out += __b.to_string<char, std::char_traits<char> >();
  __out += '|';
  __out += __b.to_string<char, std::char_traits<char> >('x');
  __out += '|';
  __out += __b.to_string<char, std::char_traits<char> >('x', 'y');
  __out += '|';
  __out += __b.to_string<char>();
  __out += '|';
  __out += __b.to_string<char>('x');
  __out += '|';
  __out += __b.to_string<char>('x', 'y');
  __out += '|';
  __out += __b.to_string();
  __out += '|';
  __out += __b.to_string('x');
  __out += '|';
  __out += __b.to_string('x', 'y');
  return __out;
}

unsigned long tu2_to_ulong_overflow()
{
  bitset65 __b;
  __b.set(64);
  return __b.to_ulong();
}

cxx14::uint64_t tu2_to_ullong_overflow()
{
  bitset65 __b;
  __b.set(64);
  return __b.to_ullong();
}

cxx14::size_t tu2_hash65(const bitset65& __b)
{
  return cxx14::hash<bitset65>()(__b);
}

cxx14::size_t tu2_hash0()
{
  return cxx14::hash<bitset0>()(bitset0());
}

bitset0 tu2_zero_bitset()
{
  return bitset0();
}

std::string tu2_stream_roundtrip(const std::string& __s)
{
  std::istringstream __is(__s);
  bitset65 __b;
  __is >> __b;
  std::ostringstream __os;
  __os << __b;
  return __os.str();
}

bitset8 tu2_combine(const bitset8& __a, const bitset8& __b)
{
  return (__a & __b) | (~__a ^ __b);
}

cxx14::size_t tu2_find_checksum()
{
  bitset65 __b;
  __b.set(3);
  __b.set(9);
  __b.set(60);
  return (__b._Find_first() * 1000) + (__b._Find_next(3) * 100) +
         (__b._Find_next(9) * 10) + __b._Find_next(60);
}

} // namespace bitset_linkage_test
