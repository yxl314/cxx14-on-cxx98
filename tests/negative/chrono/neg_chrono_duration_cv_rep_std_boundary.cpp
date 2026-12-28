// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：B #61 边界：cv 限定 rep 的 `duration` 在本库兼容构造器下不可用；C++14 合法但 C++98 载体限制，B 类登记。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>

static_assert(!cxx14::is_default_constructible<cxx14::chrono::duration<const int> >::value, "B #61: duration<const int> must stay default-constructible in this library; std-strict tightening trips this tripwire"); // NEG-LINE

int main() { return 0; }

