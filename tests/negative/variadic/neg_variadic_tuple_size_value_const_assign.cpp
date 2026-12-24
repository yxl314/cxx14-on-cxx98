// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试：variadic 1.1.10 B8 静态常量成员的 const 限定边界。
//
// 契约点：B8（`tuple_size::value` / `index_of::value` / `index_of::npos` /
// `contains::value` 公开静态常量成员均为 const 限定：`const std::size_t` /
// `const bool`，与 std::integral_constant 的 value 常量及 GCC 6.4 基准一致）。
// 语义：对静态常量成员赋值必须编译失败（read-only）；若未来去掉 const 或改为
// 可变静态成员，本用例会编译通过（COMPILED）而暴露契约回归。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14

// 1.1.11 分类：N1（C++14 [class.static.data]/[dcl.type.cv]：const 静态数据成员
//   只读，赋值 ill-formed；宿主 `std::tuple_size<std::tuple<int>>::value = 1;`
//   两编译器均 assignment of read-only variable / cannot assign to variable）。

#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST(int, char) tl;
  // NEG-EXPECT: (assignment of read-only variable|cannot assign to variable)
  // NEG-LINE: B8：tuple_size::value 为 const 静态常量，赋值必须编译失败
  cxx14::tuple_size<tl>::value = 1;
  return 0;
}
