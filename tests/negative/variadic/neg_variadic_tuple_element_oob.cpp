// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（查询契约）：tuple_element 的下标必须落在 [0, tuple_size)；
// 越界没有匹配特化，必须编译失败（对齐标准 tuple_element 越界 ill-formed）。
// 1.1.11 分类：N1（C++14 [meta]/[tuple.helper] 要求 I < tuple_size<T>；
//   宿主 std::tuple_element<2, std::tuple<int,char>> 两编译器均触发 static_assert
//   “tuple index must be in range”；与 GCC 6.4 同口径）。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST(int, char) tl;
  // NEG-EXPECT: (incomplete|no type named|invalid use|implicit instantiation)
  // NEG-LINE: tuple_element 越界必须编译失败
  typedef cxx14::tuple_element<2, tl>::type oob;
  return sizeof(oob) != 0 ? 0 : 1;
}
