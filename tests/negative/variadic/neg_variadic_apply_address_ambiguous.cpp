// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// variadic · 1.1.9 声明与链接审查（B7，C++14 标准模式负向用例）
//
// 契约点：B7（重载族取址须函数指针类型消歧）。语义：construct 1~8 元特化的
// apply/in_place 各有两族同名重载——const&/值转发族（#17~#19）与左值族
// （转发引用折叠的 C++98 近似）。取地址时须以目标函数指针类型消歧；若用
// auto 直接推导（或裸取址），重载集无法唯一确定，必须编译失败。若未来合并/
// 改名两族重载使 auto 可推导，本用例会编译通过（COMPILED）而暴露声明面回归。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: unable to deduce|overloaded function type|couldn.t deduce|incompatible initializer|unable to resolve

// 1.1.11 分类：N1（C++14 [over.over]/1：重载函数名取址须由目标类型唯一确定，
//   无目标类型上下文 ill-formed；宿主 `auto p = &std::vector<int>::begin;` 两编译器
//   分别报 unable to deduce / incompatible initializer of type '<overloaded function type>'）。
#include <cxx14/variadic/variadic.hpp>

struct target_probe {
  target_probe(int) {}
};

typedef cxx14::typelist<int> one_arg_list;

void neg_variadic_apply_address_ambiguous()
{
  auto p = &cxx14::variadic::construct<target_probe, one_arg_list>::apply; // NEG-LINE: 重载族取址须函数指针类型消歧，auto 推导必失败
  (void)p;
}
