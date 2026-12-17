// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C 类诚实降级（docs/test-contract/chrono.md #36、#52）：源码内把
// CXX14_CHRONO_HAS_STEADY_CLOCK 覆盖成 0，复现“无单调时钟源平台”——
// 此时 steady_clock 类型必须不存在（不拿墙钟冒充单调时钟）。
#define CXX14_CHRONO_HAS_STEADY_CLOCK 0
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: has not been declared|no type named|not a member|no member named
int main()
{
	cxx14::chrono::steady_clock::now(); // NEG-LINE
	return 0;
}
