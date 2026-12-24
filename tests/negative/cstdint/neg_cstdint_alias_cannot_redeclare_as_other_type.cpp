// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · 1.1.9 声明/链接审查（别名声明冲突边界，C++14 标准模式负向用例）
//
// 契约点：docs/test-contract/cxx14.md #18（`cxx14::intN_t` 是宿主 `<stdint.h>`
// typedef 的 `using` 转发，已在 `cxx14` 命名空间内形成一个类型声明；1.1.9 登记
// 见报告 B-15）。
// 语义：`cxx14::int32_t` 已由公开头声明为宿主 `::int32_t`（受支持 ABI 上即
// `int`）。在 `cxx14` 命名空间内以 `typedef long int32_t;` 重新声明为不同类型
// （受支持 ABI 上 `long` 恒为与 `int` 不同的类型，即便同宽）必须被拒绝；若
// 实现退化为「未在 cxx14 命名空间留下类型声明」或把别名做成可重定义载体，
// 本 TU 可能编译通过（COMPILED），从而暴露声明面/实体一致性回归。正确实现下
// 编译器报「与先前声明冲突 / typedef 重定义」，本 TU 必须编译失败。
// 说明：只 include `<cxx14/cstdint.hpp>`；不引用 CXX14_DETAIL_* 或
// cxx14::detail::。
// 1.1.11 N1 依据：C++14 [cstdint.syn]/C99 7.18.1.1（int32_t 为 32 位精确宽度有符号整型，
// x86_64 LP64 为 int）+ 同一命名空间内以异构类型重声明已有 typedef 名必 ill-formed；
// GCC 6.4 <cstdint> 已声明该名（using 转发）。std:: 对拍：namespace std { typedef long
// int32_t; } 同样报 conflicts with a previous declaration（g++/clang++ -std=c++14）。
// NEG-STD: c++14
// NEG-EXPECT: conflicts with a previous declaration|typedef redefinition with different types|redefinition of
#include <cxx14/cstdint.hpp>

namespace cxx14
{

typedef long int32_t; // NEG-LINE: cxx14::int32_t 已是宿主 int32_t 的 using 转发，不得重声明为 long

} // namespace cxx14
