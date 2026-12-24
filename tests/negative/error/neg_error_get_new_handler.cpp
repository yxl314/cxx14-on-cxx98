// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：`get_new_handler` 是 C++11 [new.handler] 设施；C++98 只有 `set_new_handler`，沿用 C 类不提供。替代：保存 `set_new_handler` 返回值。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* C 类（C++98 不可诚实模拟）：get_new_handler 是 C++11 新增的 <new> 查询接口；
 * C++98 宿主标准库没有对应入口。cxx14 只提供 set_new_handler（见
 * include/cxx14/error/exception.hpp 的 using 列表），不提供 get_new_handler。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::new_handler handler = cxx14::get_new_handler();  // NEG-LINE
	return handler == 0 ? 0 : 1;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
