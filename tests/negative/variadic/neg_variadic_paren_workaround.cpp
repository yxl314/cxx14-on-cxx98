// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向边界：语言层不允许括号包裹模板实参类型（`typelist<(T), null_type>` 的 T 不是合法
// type-id），含裸逗号的类型必须用 typedef 中转，不能用括号 workaround。
// 1.1.11 分类：N1（C++14 语言层禁止：模板实参须为 type-id，括号包裹的
//   `(T)` 不是合法 type-id，[temp.arg.type]/1；与库实现无关）。
//   证据：宿主最小探针 `template<class T> struct X{}; X<(int)> x;` 在 g++/clang++
//   `-std=c++14` 均报 template argument invalid；替代：typedef 中转后传别名。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: (template argument|invalid|expected|not a type|no type)
  // NEG-LINE: 括号 workaround 不成立（VARIADIC-001），必须 typedef 中转
  typedef CXX14_TYPELIST((cxx14::typelist<int, cxx14::null_type>)) via_parens;
  return static_cast<int>(cxx14::tuple_size<via_parens>::value);
}
