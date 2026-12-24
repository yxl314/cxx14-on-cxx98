// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.10 类型/成员/模板属性审查（C++14 标准模式负向用例）
//
// 契约点：B8（hash 主模板 / cv 限定边界）。[type.index.hash] 只规定
// hash<type_index> 特化；cv 限定的 hash<const type_index> 落主模板：GCC 6.4
// 仅前置声明主模板（不完整），我方主模板经 detail/container/functional_hash
// 定义但默认构造被删除/无可行 operator()——两实现均不可默认构造（宿主
// std::hash<const std::type_index> 亦不可默认构造）。若未来误加 cv 偏特化或
// 给主模板补上可构造/可调用路径，本例会编译通过（COMPILED），暴露 B8 边界
// 变化且可能让 `hash<const T>` 与 GCC 6.4 的可观察失败面分叉。
// 只 include 公开聚合头与标准库；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: deleted function|implicitly-deleted|use of deleted
// 1.1.11 N1 依据：C++14 [type.index.hash] 仅特化 hash<type_index>，cv 限定落主模板（[unord.hash]）；GCC 6.4 typeindex:98 仅前置主模板（不完整），宿主 15 主模板默认构造 deleted；两实现均不可默认构造（探针 s11/s11b）。
#include <cxx14/typeindex/typeindex.hpp>

void neg_typeindex_hash_const_not_default_constructible()
{
  cxx14::hash<const cxx14::type_index> hasher; // NEG-LINE: hash<const type_index> 不可默认构造（主模板）
  (void)hasher;
}
