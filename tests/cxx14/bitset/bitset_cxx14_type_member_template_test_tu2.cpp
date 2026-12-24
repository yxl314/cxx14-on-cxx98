// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 1.1.10 属性复审（类型 / 成员 / 模板）· 显式实例化定义 TU（2-TU 用例）。
// 本 TU 持有 bitset<65>、hash<bitset<65>>、_Base_bitset<2>、_Sanitize_val<8/64>
// 与 wchar_t to_string 成员模板的显式实例化定义；主 TU 以 extern template
// 抑制隐式实例化，只经本 TU 的符号链接（见主测试文件）。helper 文件由
// tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动收拢。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <string>

// 显式实例化定义：全部符号在本 TU 生成（explicit instantiation definition）。
namespace cxx14 {

template class bitset<65>;
template struct hash< bitset<65> >;
template struct _Base_bitset<2>;
template struct _Sanitize_val<8>;
template struct _Sanitize_val<64>;
template std::wstring
bitset<65>::to_string<wchar_t, std::char_traits<wchar_t>,
                      std::allocator<wchar_t> >() const;

} // namespace cxx14

namespace bitset_tmt_test {

cxx14::bitset<65> tu2_make_bitset65()
{
  cxx14::bitset<65> __b;
  __b.set(0);
  __b.set(64);
  return __b;
}

std::wstring tu2_wstring65()
{
  cxx14::bitset<65> __b = tu2_make_bitset65();
  __b.set(1);
  return __b.to_string<wchar_t, std::char_traits<wchar_t>,
                        std::allocator<wchar_t> >();
}

cxx14::uint64_t tu2_sanitize8(cxx14::uint64_t __v)
{
  return cxx14::_Sanitize_val<8>::_S_do_sanitize_val(__v);
}

cxx14::uint64_t tu2_sanitize64(cxx14::uint64_t __v)
{
  return cxx14::_Sanitize_val<64>::_S_do_sanitize_val(__v);
}

unsigned long tu2_base2_getword(const cxx14::_Base_bitset<2>& __b,
                                std::size_t __i)
{
  return __b._M_getword(__i);
}

unsigned long tu2_base2_hiword(const cxx14::_Base_bitset<2>& __b)
{
  return __b._M_hiword();
}

std::size_t tu2_hash65(const cxx14::bitset<65>& __b)
{
  cxx14::hash< cxx14::bitset<65> > __h;
  return __h(__b);
}

} // namespace bitset_tmt_test
