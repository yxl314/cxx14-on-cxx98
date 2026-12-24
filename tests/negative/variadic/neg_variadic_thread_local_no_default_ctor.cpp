// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// variadic · 1.1.8 属性审查（TLS，C++14 标准模式负向用例）
//
// 契约点：B3（TLS 不豁免构造约束）。语义：库不提供 TLS 公开 API；用户可在
// thread_local 存储中配合 construct 构造目标，但 construct 0 元 apply() 仍直接
// 执行 `new T()`，要求目标 T 可默认构造；thread_local 存储/初始化上下文不改变
// 该要求——以无默认构造目标调用 0 元 apply 时仍须编译失败。若未来 0 元构造改为
// 绕过默认构造（或对无默认构造目标放行），本用例会编译通过（COMPILED）或诊断
// 失配而暴露契约回归。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: no matching function for call|no matching constructor|no default constructor|use of deleted function

// 1.1.11 分类：N1（C++14 [expr.new]：`new T()` 要求 T 可访问的默认构造；
//   thread_local 存储/初始化上下文不改变构造要求；宿主 `thread_local nd* p = new nd();`
//   两编译器均 no matching constructor / no matching function for call to nd::nd()）。
#include <cxx14/variadic/variadic.hpp>

struct no_default_target {
  explicit no_default_target(int value) : value(value) {}
  int value;
};

void neg_variadic_thread_local_no_default_ctor()
{
  thread_local no_default_target *value =
      cxx14::variadic::construct<no_default_target, cxx14::null_type>::apply(); // NEG-LINE: TLS 不豁免 0 元 apply 的默认构造要求
  (void)value;
}
