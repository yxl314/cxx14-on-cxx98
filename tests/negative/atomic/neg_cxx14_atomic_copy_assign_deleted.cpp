// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 负向测试（1.1.10 atomic P0-1 / 契约 A34）：C++14 整数特化 atomic<T> 的拷贝
// 赋值（含 volatile 形态）按 [atomics.types.generic]/3 必须删除（GCC 6.4
// include/c++/6/atomic:521-523 等整型特化的 `= delete`）。同类型 `a = b` 不得退回值赋值
// 或其他重载；宿主 std 同样因 deleted 拒绝。若封印仍是私有未定义或误走值赋值，
// 本用例的错误原因/能否编译即偏离。只经公开 API。
// NEG-STD: c++14
// NEG-EXPECT: (use of deleted function|overload resolution selected deleted operator|deleted|no match for|no viable overloaded)
#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic<int> b(2);
	a = b; // NEG-LINE: atomic<int> 拷贝赋值为 deleted
	return a.load();
}
