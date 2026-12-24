// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 类边界（契约明示）：本库刻意不重载标量 `swap` 以避免二义；C++14 合法但公开面收缩，保留 B 并写替代 `cxx14::swap` 仅容器/对。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 通用 swap 只对类/联合与数组参与重载；标量交换由宿主 std::swap 提供，
// 本库刻意不重载标量以避免二义（契约文件 B 类边界）。
// NEG-EXPECT: no matching function|no match for
#include <cxx14/utility/utility.hpp>

void case_scalar_swap()
{
	int a = 1, b = 2;
	cxx14::swap(a, b); // NEG-LINE
}
