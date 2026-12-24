// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：1.1.10 P0：`error_condition(errc, 0)` 第二实参不得被 0/空指针/默认构造吸收；C++14 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* 1.1.10 P0 约束面（error）：新增的 errc 重载/error_condition 模板构造不得让
 * `error_condition(errc{}, 0)` 这类越权第二实参静默可行。C++14 标准与 GCC 6.4
 * 仅提供单参 errc 构造；0 不得经默认实参/空指针常量掩盖为 ignore。 */
// NEG-STD: c++14
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition ec(cxx14::errc{}, 0);  // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert
