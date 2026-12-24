// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：`type_info::hash_code` 是 C++11 [type.info] 设施；C++98 宿主 `std::type_info` 无，沿用 C 类不提供。替代：`name()` 字符串哈希或 `type_index`。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* C 类（C++98 不可诚实模拟）：type_info::hash_code() 是 C++11 [type.info] 新增
 * 成员；C++98 宿主 std::type_info 没有该成员。cxx14::type_info 是宿主实体的
 * using 别名（见 include/cxx14/error/exception.hpp），因此同样没有 hash_code。 */
#include <cxx14/error/error.hpp>

#include <typeinfo>

int main()
{
	const cxx14::type_info &info = typeid(int);
	return static_cast<int>(info.hash_code());  // NEG-LINE
}
// NEG-EXPECT: no member named|has no member|is not a member of
