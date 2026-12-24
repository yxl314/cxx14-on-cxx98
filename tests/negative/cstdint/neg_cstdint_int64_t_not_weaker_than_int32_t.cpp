// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstdint · 1.1.8 属性审查（对齐，C++14 标准模式负向用例）
//
// 契约点：docs/test-contract/cxx14.md #18（`cxx14::intN_t` 为宿主定宽整型
// typedef 的 using 转发，对齐取目标 ABI 自然对齐；1.1.8 登记见报告 B-10）。
// GCC 6.4 口径：x86_64 下 `int32_t` 对齐 4、`int64_t` 对齐 8；i386 下二者
// 对齐均为 4，`int64_t` 对齐都不弱于 `int32_t`。
// 语义：`int64_t` 是 64 位定宽整型，其对齐由宿主 ABI 的 64 位整型自然对齐
// 提供；若实现误把 `int64_t` 退化为弱对齐载体（例如 packed 结构/chars 数组
// 式包装，对齐 1），`alignof(cxx14::int64_t) < alignof(cxx14::int32_t)` 会
// 变为真并编译通过（COMPILED），从而暴露「别名只是宿主整型 typedef」契约
// 回归（同时破坏 `int64_t` 数组/结构成员的自然对齐）。
// 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// 1.1.11 N1 依据：C++14 [cstdint.syn]/C99 7.18.1.1：int64_t/int32_t 为 64/32 位精确宽度
// 有符号整型；GCC 6.4 与宿主 ABI 自然对齐 x86_64 为 8/4、i386 为 4/4，int64_t 不弱于
// int32_t。std:: 对拍：alignof(std::int64_t) < alignof(std::int32_t) 同样 static_assert
// 失败（g++/clang++ -std=c++14）。对齐排序属实现定义项，按项目基准锁 GCC 6.4（B-10/B-14）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstdint.hpp>

static_assert(alignof(cxx14::int64_t) < alignof(cxx14::int32_t), // NEG-LINE: int64_t 对齐不得弱于 int32_t，本断言必失败
              "int64_t must not be weaker-aligned than int32_t");
