// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.7 virtual/override/final 审计（无多态类证据，C++14 标准模式）
//
// cxx14::type_index 是 const std::type_info* 的单指针薄封装，无基类、无虚函数、
// 无虚析构、非 final；公开类不是多态类。C++14 [expr.dynamic.cast] 要求
// dynamic_cast 的源类型为多态类（至少一个虚函数），因此从 type_index* 向
// void* 的动态转换必须被拒绝。若未来误给 type_index 添加虚函数/多态基类，
// 该转换会变为合法，本应失败的用例将不再命中 NEG-EXPECT，从而暴露“无多态类”
// 契约回归。
// 只 include 公开聚合头与标准库；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: not polymorphic
// 1.1.11 N1 依据：C++14 [expr.dynamic.cast]/6 要求 dynamic_cast<void*> 源类型多态（至少一个虚函数）；[type.index] 不要求虚函数；GCC 6.4 typeindex:52-105 无虚函数；宿主 std 同拒（探针 s05）。
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_not_polymorphic()
{
  cxx14::type_index value(typeid(int));
  (void)dynamic_cast<void *>(&value); // NEG-LINE: 源类型非多态，须编译失败
}
