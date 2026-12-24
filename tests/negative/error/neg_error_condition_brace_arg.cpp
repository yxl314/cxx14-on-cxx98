// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：1.1.9 默认实参约束：`__error_ctor_pass` 默认构造私有，空花括号第二实参不得绕过；C++14 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* 1.1.9 B 类边界（error）：越权二参 `error_condition(errc, {})` 不得借默认构造
 * 的类类型实参（__error_ctor_pass 私有默认构造，仅友元 error_condition/
 * error_code 可用）通过删选。std/GCC 6.4 同形拒绝。 */
// NEG-STD: c++14
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition ec(cxx14::errc::invalid_argument, {});  // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: private|no matching function|no matching constructor|no known conversion|cannot convert
