// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.8 属性审查（TLS，C++14 标准模式负向用例）
//
// 契约点：B4（TLS 无公开 API / 模块内无 TLS 载体；C++11+ 用户可自建
// thread_local 载体）。语义：type_index 只有 type_index(const type_info&)
// 构造、无默认构造（D2）；C++14 的 thread_local 存储并不豁免该契约——不带
// 初始化器的 thread_local 变量仍须编译失败。若未来误加默认构造，本用例会
// 编译通过（COMPILED）并暴露 D2/B4 回归。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: no matching function for call|no matching constructor|cannot be default-constructed|no default constructor
// 1.1.11 N1 依据：C++14 [type.index] 无默认构造，[dcl.stc]/[basic.stc.thread] 的 thread_local 不豁免构造要求；GCC 6.4 同；宿主 std 同拒（探针 s07）。
#include <cxx14/typeindex/typeindex.hpp>

void neg_typeindex_thread_local_no_default_ctor()
{
  thread_local cxx14::type_index value; // NEG-LINE: thread_local 不改变「无默认构造」契约
  (void)value;
}
