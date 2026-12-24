// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.10 类型/成员/模板属性审查（C++14 标准模式负向用例）
//
// 契约点：A1 / A12 / A16（构造面 SFINAE 边界）。[type.index] 只规定单参
// type_index(const type_info&) 构造（GCC 6.4 同形），无两参/转接构造：
// `type_index value(typeid(int), typeid(double));` 必须匹配失败（非聚合，
// 不能借聚合初始化 / 转发构造）。若未来误加两参构造或可变参构造模板，本例会
// 编译通过（COMPILED）并暴露模板/构造启用面回归。
// 只 include 公开聚合头与标准库；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|no matching constructor
// 1.1.11 N1 依据：C++14 [type.index] 仅单参 type_index(const type_info&)，无两参构造；GCC 6.4 typeindex:52-55 同；宿主 std 同拒（探针 s10）。
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_two_arg_constructor()
{
  cxx14::type_index value(typeid(int), typeid(double)); // NEG-LINE: 两参构造不存在
  (void)value;
}
