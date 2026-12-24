// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 负向测试（1.1.10 atomic P0-1 / 契约 A34）：C++14 atomic_flag 的拷贝构造按
// [atomics.flag]/3 必须删除（GCC 6.4 bits/atomic_base.h:164-166 的 `= delete`）；
// 1.1.9 及以前以私有未定义近似。修复后错误原因必须为 deleted（私有封印或
// 隐式可拷贝均偏离）；原子标志的拷贝/赋值封印与 17 型同宏展开。只经公开 API。
// NEG-STD: c++14
// NEG-EXPECT: (use of deleted function|call to deleted constructor|deleted|no matching constructor|no match for)
#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_flag a;
	cxx14::atomic_flag b(a); // NEG-LINE: atomic_flag 拷贝构造为 deleted
	(void)b;
	return 0;
}
