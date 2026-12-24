// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C++14 [time.duration.cast] 20.11.5.9：duration_cast 是显式模板实参函数
// 模板 duration_cast<ToDuration>(d)，不存在无目标类型的调用。锁定函数模板
// 声明形态（默认实参/模板参数顺序不可被误用）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: no matching function|no match for|candidate template ignored|requires explicit template arguments
int main()
{
	cxx14::chrono::duration_cast(cxx14::chrono::seconds(1)); // NEG-LINE
	return 0;
}
