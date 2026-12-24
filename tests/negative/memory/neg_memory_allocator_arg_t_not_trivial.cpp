// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 P0-1（[allocator.tag] 20.6.7 / GCC 6.4 bits/uses_allocator.h:46）：
// allocator_arg_t 在 C++11+ 档为 `explicit allocator_arg_t() = default;`，
// 因而 is_trivial 必须为 true。本条反命题 static_assert 必须编译失败——
// 防止回退为用户提供默认构造（C++98 载体）而使 triviality 丢失。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N1 依据：C++14 [allocator.tag] allocator_arg_t 的显式默认构造 = default，类型 trivial；反向断言必败；std C++14 对拍 p23 rc=1；契约 #48（1.1.10 P0-1 回归）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/memory/memory.hpp>

static_assert(!cxx14::is_trivial<cxx14::allocator_arg_t>::value,
              "allocator_arg_t must stay trivial (GCC 6.4 = default)"); // NEG-LINE: 反命题必失败

int main() { return 0; }
