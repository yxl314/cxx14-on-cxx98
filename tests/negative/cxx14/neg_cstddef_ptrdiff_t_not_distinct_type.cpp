// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: is negative|negative size|size of array
#include <cxx14/cstddef.hpp>

namespace
{
template <typename A, typename B>
struct same_type
{
	enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
	enum { value = 1 };
};
}

typedef __typeof__(static_cast<int *>(0) - static_cast<int *>(0)) host_ptrdiff;

typedef char neg_tripwire[((!same_type<cxx14::ptrdiff_t, host_ptrdiff>::value) ? 1 : -1)]; // NEG-LINE: ptrdiff_t 必须与宿主 ptrdiff_t 同型，本 tripwire 必触发
