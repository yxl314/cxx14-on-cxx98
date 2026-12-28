// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：1.1.10 P0：`error_condition(errc, 0)` 第二实参不得被 0/空指针/默认构造吸收；C++14 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition ec(cxx14::errc{}, 0); // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert|expected .\).
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。

