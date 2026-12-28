// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：1.1.9 默认实参约束：`__error_ctor_pass` 默认构造私有，空花括号第二实参不得绕过；C++14 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition ec(cxx14::errc::invalid_argument, {}); // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: private|no matching function|no matching constructor|no known conversion|cannot convert|expected expression
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。

