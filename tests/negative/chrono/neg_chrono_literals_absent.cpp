// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++14 `chrono_literals` 依赖用户定义字面量语法，C++98 不可表达；C 类不提供，替代显式 `seconds(n)`/`milliseconds(n)`。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C 类不提供（docs/test-contract/chrono.md #53）：C++14 <chrono> 的
// chrono_literals（operator""s/""ms/""ns…）依赖用户定义字面量语法，C++98
// 无法表达 → 本库不提供该命名空间/伪字面量。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: is not a namespace-name|no namespace named|expected namespace name|not a member
int main()
{
	using namespace cxx14::chrono_literals; // NEG-LINE
	return 0;
}
