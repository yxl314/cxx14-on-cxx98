// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 1.1.9 声明与链接跨 TU 用例共享声明（本地 helper，仅被
// bitset_cxx14_linkage_test.cpp 与 bitset_cxx14_linkage_test_tu2.cpp 包含）。
//
// 契约 #56（声明与链接）与 §1.1 的默认实参族：公开成员函数均为 inline 类内
// 定义，非成员运算符/流运算符/hash 为 inline 函数模板；两个 TU 对同一特化
// 取地址必须得到同一实体，默认实参调用点在两个 TU 中也必须链接一致。第二
// 翻译单元同时触发 to_ulong/to_ullong 的 overflow_error 与流往返，以验证
// 跨 TU 的标准异常类型与模板实例化无 ODR 问题。

#ifndef CXX14_TEST_BITSET_LINKAGE_SHARED_HPP
#define CXX14_TEST_BITSET_LINKAGE_SHARED_HPP 1

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <iosfwd>
#include <string>

namespace bitset_linkage_test
{

typedef cxx14::bitset<65> bitset65;
typedef cxx14::bitset<8> bitset8;
typedef cxx14::bitset<0> bitset0;

// `to_string` 有 8 个重载（模板/非模板 × 无参/带参），MSVC 不支持对重载
// 成员函数模板取地址后 static_cast 到成员指针（C2440）；用共享头内 inline
// 包装函数跨 TU 取地址并调用，既保留 ODR/链接覆盖，也避免依赖该编译器扩展。
inline std::string call_to_string_3(const bitset65& __b)
{ return __b.to_string<char, std::char_traits<char>, std::allocator<char> >(); }
inline std::string call_to_string_3_zo(const bitset65& __b)
{ return __b.to_string<char, std::char_traits<char>, std::allocator<char> >('x', 'y'); }
inline std::string call_to_string_2(const bitset65& __b)
{ return __b.to_string<char, std::char_traits<char> >(); }
inline std::string call_to_string_2_zo(const bitset65& __b)
{ return __b.to_string<char, std::char_traits<char> >('x', 'y'); }
inline std::string call_to_string_1(const bitset65& __b)
{ return __b.to_string<char>(); }
inline std::string call_to_string_1_zo(const bitset65& __b)
{ return __b.to_string<char>('x', 'y'); }
inline std::string call_to_string_0(const bitset65& __b)
{ return __b.to_string(); }
inline std::string call_to_string_0_zo(const bitset65& __b)
{ return __b.to_string('x', 'y'); }

// 公开成员的精确成员指针类型与公开非成员实体的精确函数指针类型。
// 每个字段都跨 TU 直接比较；默认实参不改变函数类型，故同一字段同时覆盖
// 默认实参与显式实参两种调用点。
struct AddressTable
{
  // 观察与查询成员。
  bool (bitset65::*test)(cxx14::size_t) const;
  cxx14::size_t (bitset65::*count)() const;
  cxx14::size_t (bitset65::*size)() const;
  bool (bitset65::*all)() const;
  bool (bitset65::*any)() const;
  bool (bitset65::*none)() const;
  // 修改成员（每个名字有 0 参默认档与带参档两个重载）。
  bitset65& (bitset65::*set_all)();
  bitset65& (bitset65::*set_pos)(cxx14::size_t, bool);
  bitset65& (bitset65::*reset_all)();
  bitset65& (bitset65::*reset_pos)(cxx14::size_t);
  bitset65& (bitset65::*flip_all)();
  bitset65& (bitset65::*flip_pos)(cxx14::size_t);
  // 下标与 reference 代理成员。
  bitset65::reference (bitset65::*index)(cxx14::size_t);
  bool (bitset65::*index_const)(cxx14::size_t) const;
  bitset65::reference& (bitset65::reference::*ref_assign_bool)(bool);
  bitset65::reference& (bitset65::reference::*ref_assign_ref)(
      const bitset65::reference&);
  bool (bitset65::reference::*ref_not)() const;
  bool (bitset65::reference::*ref_bool)() const;
  bitset65::reference& (bitset65::reference::*ref_flip)();
  // 转换与 to_string 默认实参族（8 个重载）。
  unsigned long (bitset65::*to_ulong)() const;
  cxx14::uint64_t (bitset65::*to_ullong)() const;
  std::string (*to_string_3)(const bitset65&);
  std::string (*to_string_3_zo)(const bitset65&);
  std::string (*to_string_2)(const bitset65&);
  std::string (*to_string_2_zo)(const bitset65&);
  std::string (*to_string_1)(const bitset65&);
  std::string (*to_string_1_zo)(const bitset65&);
  std::string (*to_string_0)(const bitset65&);
  std::string (*to_string_0_zo)(const bitset65&);
  // 复合赋值、比较、位运算成员（大小写不敏感重载集合按公开签名取址）。
  bitset65& (bitset65::*and_assign)(const bitset65&);
  bitset65& (bitset65::*or_assign)(const bitset65&);
  bitset65& (bitset65::*xor_assign)(const bitset65&);
  bitset65& (bitset65::*shl_eq)(cxx14::size_t);
  bitset65& (bitset65::*shr_eq)(cxx14::size_t);
  bool (bitset65::*eq)(const bitset65&) const;
  bool (bitset65::*ne)(const bitset65&) const;
  bitset65 (bitset65::*complement)() const;
  bitset65 (bitset65::*shl)(cxx14::size_t) const;
  bitset65 (bitset65::*shr)(cxx14::size_t) const;
  // SGI 扩展成员（公开契约 #53/#54 与 _Unchecked_*）。
  cxx14::size_t (bitset65::*find_first)() const;
  cxx14::size_t (bitset65::*find_next)(cxx14::size_t) const;
  bitset65& (bitset65::*unchecked_set1)(cxx14::size_t);
  bitset65& (bitset65::*unchecked_set2)(cxx14::size_t, int);
  bitset65& (bitset65::*unchecked_reset)(cxx14::size_t);
  bitset65& (bitset65::*unchecked_flip)(cxx14::size_t);
  bool (bitset65::*unchecked_test)(cxx14::size_t) const;
  // 命名空间作用域 inline 模板：自由运算符、流运算符、hash 特化。
  bitset65 (*op_and)(const bitset65&, const bitset65&);
  bitset65 (*op_or)(const bitset65&, const bitset65&);
  bitset65 (*op_xor)(const bitset65&, const bitset65&);
  std::ostream& (*op_ostream)(std::ostream&, const bitset65&);
  std::istream& (*op_istream)(std::istream&, bitset65&);
  cxx14::size_t (cxx14::hash<bitset65>::*hash_65)(const bitset65&) const;
  cxx14::size_t (cxx14::hash<bitset0>::*hash_0)(const bitset0&) const;
};

// 第二翻译单元提供的地址表与默认实参/异常/流/查找调用点。
const AddressTable& tu2_addresses();

bitset65 tu2_ctor_string_default();
bitset65 tu2_ctor_string_pos();
bitset65 tu2_ctor_string_pos_n();
bitset65 tu2_ctor_string_full();
bitset65 tu2_ctor_charptr_default();
bitset65 tu2_ctor_charptr_n();
bitset65 tu2_ctor_charptr_zo();
bitset65 tu2_ctor_charptr_full();
bitset65 tu2_set_default();
bitset65 tu2_reset_default();
bitset65 tu2_flip_default();
unsigned long tu2_to_ulong_defaults();
cxx14::uint64_t tu2_to_ullong_defaults();
std::string tu2_to_string_defaults();
unsigned long tu2_to_ulong_overflow();
cxx14::uint64_t tu2_to_ullong_overflow();
cxx14::size_t tu2_hash65(const bitset65& __b);
cxx14::size_t tu2_hash0();
bitset0 tu2_zero_bitset();
std::string tu2_stream_roundtrip(const std::string& __s);
bitset8 tu2_combine(const bitset8& __a, const bitset8& __b);
cxx14::size_t tu2_find_checksum();

} // namespace bitset_linkage_test

#endif // CXX14_TEST_BITSET_LINKAGE_SHARED_HPP
