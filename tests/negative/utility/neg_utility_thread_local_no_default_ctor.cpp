// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// utility · 1.1.8 属性审查（TLS，C++14 标准模式负向用例）
//
// 契约点：B3 / K1（TLS 载体不豁免 pair 的元素默认构造要求）。语义：pair 的
// 默认构造在 C++98 受限实现中无条件声明（C++98 无法表达函数模板默认实参的
// 约束，已知差异 K1），实例化时要求两个元素可默认构造；thread_local 存储并不
// 改变该契约——含无默认构造元素的 thread_local pair 不带初始化器时仍须编译
// 失败。若未来把默认构造改成 SFINAE/删除声明从而让该行编译通过（COMPILED）
// 或改变 K1 行为，本用例会暴露回归。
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
