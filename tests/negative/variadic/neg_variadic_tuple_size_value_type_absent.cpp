// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试：variadic 1.1.10 B8 成员面边界（value-only 常量载体）。
//
// 契约点：B8（`tuple_size` / `contains` / `index_of` 为 value-only 常量载体，
// 不派生 `integral_constant`，不提供 `value_type` / `type` 等嵌套成员；与
// GCC 6.4 `std::tuple_size` 的 UnaryTypeTrait 形状差异登记 B8）。
// 语义：`cxx14::tuple_size<tl>::value_type` 不存在，引用嵌套 `value_type`
// 必须编译失败；若未来按 std 形状补齐成员面（或误继承 `integral_constant`），
// 本用例会编译通过（COMPILED）而暴露 B8 边界变化，须同步更新契约/报告。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14

#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST(int, char) tl;
  // NEG-EXPECT: (does not name a type|no type named 'value_type')
  // NEG-LINE: B8：tuple_size 成员面仅 value；value_type 不存在，必须编译失败
  typedef typename cxx14::tuple_size<tl>::value_type probe;
  return 0;
}
