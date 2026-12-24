// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++17 新增）：sample 超出 C++14 目标范围，本库不提供。 */
/* N1 依据（1.1.11）：C++17 [alg.random.sample]；GCC 6.4 algorithm/numeric 无 sample；宿主 std C++14 对拍 std::sample 不存在。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int src[5] = {1, 2, 3, 4, 5};
	int dst[2] = {0, 0};
	int n = cxx14::sample(src, src + 5, dst, dst + 2, src); // NEG-LINE: sample 未提供
	return n;
}
