// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B3/K1 边界：TLS 载体不豁免 pair 元素默认构造；C++14 合法 TLS 用法但本库 C++98 载体限制，保留 B。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// utility · 1.1.8 属性审查（TLS，C++14 标准模式负向用例）
//
// 契约点：B3 / K1（TLS 载体不豁免 pair 的元素默认构造要求）。语义：C++14 档
// pair() 默认构造已按 GCC 6.4 `stl_pair.h:211-230` 约束化（BUG-UTILITY-009 修复，
// 1.1.10），无默认构造元素时无匹配构造；C++98 档仍无条件声明（K1 残留），实例化
// 时要求两个元素可默认构造。thread_local 存储并不改变该契约——含无默认构造元素
// 的 thread_local pair 不带初始化器时仍须编译失败。若未来把默认构造改成可用的
// 无条件声明从而让该行编译通过（COMPILED），本用例会暴露回归。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: no matching function for call|no matching constructor|no default constructor|use of deleted function
#include <cxx14/utility/utility.hpp>

struct no_default_element {
  explicit no_default_element(int value) : value(value) {}
  int value;
};

void neg_utility_thread_local_no_default_ctor()
{
  thread_local cxx14::pair<no_default_element, int> value; // NEG-LINE: thread_local 不豁免元素默认构造要求
  (void)value;
}
