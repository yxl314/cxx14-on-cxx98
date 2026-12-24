// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// [atomics.types.generic] 指针特化：fetch_add/fetch_sub 以 sizeof(T) 为单位，
// void/函数/不完整类型指针的算术在标准中即 ill-formed；本库以静态检查拒绝。
// NEG-EXPECT: incomplete type|invalid use of incomplete|void

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<void *> p(0);
	const void *old = p.fetch_add(1); // NEG-LINE: void* 算术非法
	(void)old;
	return 0;
}
