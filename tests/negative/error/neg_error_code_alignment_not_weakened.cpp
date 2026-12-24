// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：1.1.8 对齐约束：`error_code` 含 `const error_category*`，自然对齐不得弱于指针；反命题必败（B/对齐边界）。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// error · 1.1.8 属性审查（对齐，C++14 标准模式负向用例）
//
// 契约点：B4（error_code 自然对齐 == 指针对齐；GCC 6.4 `include/c++/6/system_error`
// 的 error_code 持有 `const error_category*` + `int`，自然对齐由指针成员决定；
// C++14 公开类不得被逐字节打包/char 数组式弱对齐载体压低到低于指针自然对齐）。
// 反命题 static_assert(alignof(cxx14::error_code) < alignof(void *)) 必须失败；
// 若实现改为弱对齐存储，对齐退化为 1，断言会成立并编译通过（COMPILED），从而
// 暴露「值 + 类别指针」自然对齐回归（同时破坏数组/结构成员的自然对齐与 ABI）。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/error/error.hpp>

static_assert(alignof(cxx14::error_code) < alignof(void *), // NEG-LINE: error_code 自然对齐不弱于指针，本断言必失败
              "error_code natural alignment must be at least pointer alignment");
