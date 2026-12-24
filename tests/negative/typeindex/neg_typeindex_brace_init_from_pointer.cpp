// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.10 类型/成员/模板属性审查（C++14 标准模式负向用例）
//
// 契约点：A1 / A12 / A16（构造面与隐式转换边界）。type_index 不是聚合（唯一
// 数据成员 _M_target 为 private，且用户提供 type_index(const type_info&)），
// 亦无指针构造/指针到引用的隐式转换：`type_index value = { &typeid(int) };`
// 不能借花括号列表把 const type_info* 折成 const type_info&（GCC 6.4 与宿主
// std::type_index 同失败）。若未来误加指针构造或把 type_index 变成聚合，本例
// 会编译通过（COMPILED）并暴露构造边界回归。
// 只 include 公开聚合头与标准库；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: could not convert|cannot convert|no matching constructor|no matching function
// 1.1.11 N1 依据：C++14 [type.index] 仅 type_index(const type_info&) 且非聚合，[dcl.init.list] 下 { const type_info* } 无可行构造；GCC 6.4 同；宿主 std 同拒（探针 s09）。
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_brace_init_from_pointer()
{
  cxx14::type_index value = { &typeid(int) }; // NEG-LINE: 指针不能花括号初始化 type_index
  (void)value;
}
