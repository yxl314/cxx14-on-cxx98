// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 P0-1（[allocator.tag] 20.6.7 / GCC 6.4 bits/uses_allocator.h:46）：
// allocator_arg_t 为 trivial 默认构造 + 平凡拷贝/析构 → POD（trivial +
// standard-layout；cxx14 的 is_pod 属 D 类不提供，故用 cxx14 两项合取表达）
// 必须为 true。本条反命题 static_assert 必须编译失败——防止 POD 属性回退丢失。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N1 依据：C++14 [allocator.tag] allocator_arg_t 为 PL/trivial+standard-layout（C++14 POD）；反向断言必败；std C++14 对拍 p25 rc=1；契约 #48。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/memory/memory.hpp>

static_assert(!(cxx14::is_trivial<cxx14::allocator_arg_t>::value
                && cxx14::is_standard_layout<cxx14::allocator_arg_t>::value),
              "allocator_arg_t must stay POD (GCC 6.4 = default)"); // NEG-LINE: 反命题必失败

int main() { return 0; }
