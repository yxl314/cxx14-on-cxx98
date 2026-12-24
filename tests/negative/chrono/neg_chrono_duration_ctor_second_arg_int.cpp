// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C++14 [time.duration.cons] 20.11.5.1：duration 只有 (rep) 与 (duration)
// 两个构造入口，不存在 (int, int) 两实参构造。本库以尾随默认实参
// （__chrono_ctor_pass 标签 + enable_if* = 0）模拟函数模板默认实参，但只接受
// __chrono_ctor_pass 类型；整数 0 不能匹配标签，必须编译失败（报告 §5 B-1
// 边界的负向锁定）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: no matching function|no matching constructor|no viable constructor|cannot convert
int main()
{
	cxx14::chrono::duration<int> d(1, 0); // NEG-LINE
	(void)d;
	return 0;
}
