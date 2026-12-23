// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstddef · 1.1.9 声明/链接审查（宏命名空间化边界，C++14 标准模式负向用例）
//
// 契约点：docs/test-contract/cxx14.md #19（`offsetof` 转发宿主 C 标准宏；
// 1.1.9 登记为 B-13）。`offsetof` 是 C 标准宏：它只能进入全局命名空间，
// C++11 [cstddef.syn]/[support.types] 甚至不要求它位于 `std` 命名空间；
// 本库公开头只做 `#include <cstddef>` 转发、**不**提供 `cxx14::offsetof`
// 函数/包装/别名。若某次改动把宏包装成命名空间内的库实体（例如新增
// `cxx14::offsetof` 兼容函数或对象式宏），本 TU 会编译通过（COMPILED），
// 从而暴露「把宿主宏伪装成库公开 API」的声明面越界。
// 语义：`cxx14::offsetof(...)` 经宏展开为 `cxx14::__builtin_offsetof(...)`，
// 命名空间限定后不是合法声明/表达式，正确实现下必编译失败。
// 说明：只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: expected unqualified-id
#include <cxx14/cstddef.hpp>

int bad_offset =
    cxx14::offsetof(cxx14::max_align_t, __cxx14_max_align_long_double); // NEG-LINE: offsetof 是全局宏，不得以 cxx14::offsetof 形式调用
