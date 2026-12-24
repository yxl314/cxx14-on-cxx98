// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 `char16_t`/别名设施；C++98 不可表达，C 类不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// neg_atomic_char16_alias_not_provided.cpp —— atomic_char16_t 不提供
//
// C 类：C++98 无 char16_t 字符类型，[atomics.types.generic]/表 146 的
// atomic_char16_t 别名无法诚实兑现（同样适用 atomic_char32_t）。
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_char16_t c(0); // NEG-LINE: C++98 无 char16_t 底座类型
	(void)c;
	return 0;
}
