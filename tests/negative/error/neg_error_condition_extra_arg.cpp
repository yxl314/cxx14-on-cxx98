// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：1.1.9 默认实参约束 P0：枚举模板构造不得以默认实参吸收第二实参；C++14 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* 1.1.9 B 类边界（error）：GCC 6.4 的 error_condition 枚举模板构造把约束写在模板
 * 默认实参上；C++14 只接受单参 `error_condition(errc)` 与二参
 * `error_condition(int, const error_category&)`。本库 C++98 载体不得让越权二参
 * `(errc, 0)` 静默可行（默认实参 0 是空指针常量会掩盖），应像 GCC 6.4/std 一样
 * 无可匹配构造。 */
// NEG-STD: c++14
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition ec(cxx14::errc::invalid_argument, 0);  // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert
