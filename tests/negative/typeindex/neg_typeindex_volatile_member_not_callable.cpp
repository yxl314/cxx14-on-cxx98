// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.10 类型/成员/模板属性审查（C++14 标准模式负向用例）
//
// 契约点：A10 / A11（成员函数 cv 限定：const 而非 volatile）。[type.index]
// 规定 name() / hash_code() 均为 `const` 成员（GCC 6.4 同形），未声明 volatile
// 重载；对 volatile 对象调用 `value.name()` 必须编译失败（g++ 报 this 丢弃
// 限定符，clang++ 报成员函数未标 volatile）。若未来误给公开成员加 volatile
// 重载/去 const，本例会编译通过并暴露成员 cv 契约回归；非 const 左值、const
// 左值与右值对象的可调用性由正向 TU 锁定。
// 只 include 公开聚合头与标准库；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: discards qualifiers|not marked volatile
// 1.1.11 N1 依据：C++14 [type.index] name()/hash_code() 为 const 非 volatile，[dcl.type.cv] 下 volatile 对象不可调用；GCC 6.4 typeindex:88-95 同；宿主 std 同拒（探针 s12）。
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_volatile_member_not_callable()
{
  volatile cxx14::type_index value(typeid(int));
  const char *name = value.name(); // NEG-LINE: volatile 对象不能调用非 volatile 成员
  (void)name;
}
