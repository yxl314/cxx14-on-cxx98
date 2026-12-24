// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 边界：`detail::atomic_builtin_shim` 内部名只允许在 detail 作用域内可见，不承诺公开面。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* 负向测试（1.1.9 A 类公开面；C++14 档）：无 __atomic_* 内建配置下的
 * atomic_builtin_shim 内部 shim 名只允许在 detail::atomic_builtin_shim 内按名
 * 可见，不得经 using-directive 泄漏为 cxx14::NAME 公开名。修复前该名在
 * !CXX14_HAS_ATOMIC_BUILTINS 配置下可经 cxx14:: 限定查到；修复后按期望被拒绝。
 * 默认配置下该名本来就不在 cxx14 作用域，本用例同样按期望失败。
 * 与 tests/cxx14/atomic/atomic_cxx14_linkage*.cpp 及契约 §A/§13 成对。 */
// NEG-STD: c++14
#include <cxx14/atomic/atomic.hpp>
// NEG-EXPECT: no member named|is not a member|has not been declared|not declared|does not name a type|undeclared

int main()
{
	using cxx14::CXX14_ATOMIC_LOAD_N_SHIM; // NEG-LINE: 内部 shim 名不得在 cxx14 作用域可见
	return 0;
}
