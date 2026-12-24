// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：`get_terminate` 是 C++11 [exception.terminate] 设施；C++98 无，沿用 C 类不提供。替代：`std::set_terminate` 返回旧处理器，或宿主扩展。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* C 类（C++98 无法诚实模拟）：get_terminate 是 C++11 新增；cxx14 只提供
 * terminate/set_terminate/terminate_handler（与 C++14 参考实现 的 C++14 分支一致，
 * 见 error/exception.hpp 的 using 列表），不提供 get_terminate。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::get_terminate();  // NEG-LINE
	return 0;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
