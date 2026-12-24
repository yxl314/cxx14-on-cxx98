// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：`hash<error_code>` 是 C++11 [syserr.hash] 设施；C++98 无 `std::hash`，本库 `cxx14::hash` 不特化，沿用 C 类不提供。替代：自定义哈希/按 `value()`+`category()` 组合。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* C 类（未提供）：C++11 的 hash<error_code> 特化不在 error 模块承诺内
 * （docs/cxx14兼容说明.md / system_error.hpp 头注释「hash<error_code> 特化跳过」）。 */
#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::error_code ec(1, cxx14::generic_category());
	cxx14::hash<cxx14::error_code> hasher;  // NEG-LINE
	return (int)hasher(ec);
}
// NEG-EXPECT: no match for call|invalid .*static_cast|static_cast.*size_t|no matching|does not provide a call operator
