// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 1.1.9 跨 TU 链接/ODR 用例（第二翻译单元）：
// - 对公开 inline 函数模板/运算符模板取同一特化地址，与主 TU 比较，验证
//   多个 TU 中地址一致（单一实体，无内部链接副本）；
// - 在第二 TU 以默认实参/模板默认实参调用公开 API，验证声明跨 TU 可见且
//   与主 TU 解析到同一实体。

#include "iterator_cxx14_linkage_shared.hpp"

#include <cxx14/algorithm/algorithm.hpp>

#include <sstream>

namespace iterator_linkage_test
{

const AddressTable& tu2_addresses()
{
  static const AddressTable table = {
      &cxx14::next<int*>,
      &cxx14::prev<int*>,
      &cxx14::advance<int*, std::ptrdiff_t>,
      &cxx14::distance<int*>,
      &cxx14::make_reverse_iterator<int*>,
      &cxx14::make_move_iterator<int*>,
      &cxx14::begin<int, 5>,
      &cxx14::end<int, 5>,
      &cxx14::cbegin<int, 5>,
      &cxx14::cend<int, 5>,
      &cxx14::rbegin<int, 5>,
      &cxx14::rend<int, 5>,
      &cxx14::crbegin<int, 5>,
      &cxx14::crend<int, 5>,
      &cxx14::begin<std::vector<int> >,
      &cxx14::end<std::vector<int> >,
      &cxx14::cbegin<std::vector<int> >,
      &cxx14::cend<std::vector<int> >,
      &cxx14::rbegin<std::vector<int> >,
      &cxx14::rend<std::vector<int> >,
      &cxx14::crbegin<std::vector<int> >,
      &cxx14::crend<std::vector<int> >,
      &cxx14::begin<int>,
      &cxx14::end<int>,
      &cxx14::cbegin<int>,
      &cxx14::cend<int>,
      &cxx14::back_inserter<std::vector<int> >,
      &cxx14::front_inserter<std::vector<int> >,
      &cxx14::inserter<std::vector<int> >,
      &cxx14::operator==<int*, int*>,
      &cxx14::operator==<int*, int*>,
      &cxx14::operator==<int, char, std::char_traits<char>, std::ptrdiff_t>,
      &cxx14::operator==<char, std::char_traits<char> >,
  };
  return table;
}

int* tu2_next_default(int* __p)
{
  return cxx14::next(__p);
}

int* tu2_prev_default(int* __p)
{
  return cxx14::prev(__p);
}

std::ptrdiff_t tu2_distance(int* __first, int* __last)
{
  return cxx14::distance(__first, __last);
}

int tu2_read_istream_default()
{
  std::istringstream __in("7 8");
  cxx14::istream_iterator<int> __it(__in);
  return *__it;
}

std::string tu2_copy_streambuf_default(const char* __text)
{
  std::istringstream __in(__text);
  std::ostringstream __out;
  cxx14::copy(cxx14::istreambuf_iterator<char>(__in),
              cxx14::istreambuf_iterator<char>(),
              cxx14::ostreambuf_iterator<char>(__out));
  return __out.str();
}

bool tu2_find_streambuf_default(const char* __text, char __target)
{
  std::istringstream __in(__text);
  cxx14::istreambuf_iterator<char> __first(__in);
  cxx14::istreambuf_iterator<char> __last;
  cxx14::istreambuf_iterator<char> __hit =
      cxx14::find(__first, __last, __target);
  return __hit != __last;
}

} // namespace iterator_linkage_test
