// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C++14 [time.syn] 20.11.2：ratio 系列模板位于 std 命名空间，chrono 不注入
// ratio。本库将 ratio 放在 cxx14 命名空间（契约 chrono §1.1）；本用例锁定
// cxx14::chrono::ratio 不存在（GCC 6.4/include/c++/6/chrono:1-80 只含
// duration/time_point/时钟，ratio 在 <ratio>）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: is not a member of|no template named|has not been declared|does not name a type
int main()
{
	cxx14::chrono::ratio<1, 2> r; // NEG-LINE
	(void)r;
	return 0;
}
