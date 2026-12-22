// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.7 virtual/override/final 审计（访问控制证据，C++14 标准模式）
//
// cxx14::type_index 的唯一数据成员 _M_target 为 private：标准 [type.index]
// 只公开成员函数，不向用户暴露 type_info 指针；1.1.7 审计确认其访问控制为
// private（非 protected/public、无 friend 开放）。用户代码直接读取必须编译
// 失败；若未来误改为 public（或改成公开基类成员），本例将不再命中
// NEG-EXPECT，从而暴露封装边界回归。
// 只 include 公开聚合头与标准库；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: is private|private within this context|private member
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_private_member_not_accessible()
{
  cxx14::type_index value(typeid(int));
  const std::type_info *raw = value._M_target; // NEG-LINE: 私有成员，须编译失败
  (void)raw;
}
