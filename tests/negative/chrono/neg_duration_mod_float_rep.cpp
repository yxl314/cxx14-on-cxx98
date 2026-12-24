// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B #51 边界：C++14 浮点 rep 的 `operator%=` 为 SFINAE 软失败；本库普通成员调用时硬错，B 类登记。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// B 类边界（docs/test-contract/chrono.md #51）：C++14 标准对浮点 rep 的
// duration::operator%=(rep) 是 SFINAE 软失败；本库为普通成员，调用时硬错
// （合法程序行为一致，拒绝形态不同）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: invalid operands|no match for .*operator%|no viable
int main()
{
	cxx14::chrono::duration<double> d(10.0);
	d %= 3.0; // NEG-LINE
	return 0;
}
