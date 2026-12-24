// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 负向测试（1.1.10 atomic P0-1 / 契约 A34）：C++14 整数特化 atomic<T> 的拷贝
// 构造按 [atomics.types.generic]/3 必须删除（GCC 6.4 include/c++/6/atomic:521-523
// 等整型特化的 `= delete`、bits/atomic_base.h:251-253 同形）。1.1.9 及以前以私有未定义声明近似（C++98 形制），C++14
// 错误形态不是 deleted 且破坏 is_trivially_copyable；1.1.10 起 C++11+ 档按
// 三连 `= delete`。本用例在修复前因私有未定义报 private/cannot access 而非
// deleted（或正向不可编译），修复后必须因 deleted 编译失败。只经公开 API。
// NEG-STD: c++14
// NEG-EXPECT: (use of deleted function|call to deleted constructor|deleted|no matching constructor|no match for)
#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic<int> b(a); // NEG-LINE: atomic<int> 拷贝构造为 deleted
	(void)b;
	return 0;
}
