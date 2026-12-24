// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++17 新增）：clamp 超出 C++14 <algorithm> 目标范围，本库不提供。
 * 证明 cxx14::clamp 名字不存在（不是"提供了但语义错误"）。 */
/* N1 依据（1.1.11）：C++17 [alg.clamp] 不属 C++14 <algorithm>；GCC 6.4 bits/stl_algo.h 无 clamp；宿主 std C++14 对拍 std::clamp 同名不存在。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int v = cxx14::clamp(5, 1, 3); // NEG-LINE: clamp 为 C++17 名字，未提供
	return v;
}
