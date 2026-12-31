// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：`type_info::hash_code` 是 C++11 [type.info] 设施；C++98 宿主 `std::type_info` 无，沿用 C 类不提供。替代：`name()` 字符串哈希或 `type_index`。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/error/error.hpp>

#include <typeinfo>

int main()
{
	const cxx14::type_info &info = typeid(int);
	return static_cast<int>(info.hash_code()); // NEG-LINE
}
// NEG-REQ: host-type-info-lacks-hash-code
//   （本库 c++98 面 type_info 即宿主 std::type_info 别名；libc++ 以扩展
//   提供 hash_code()，macarm 实测用例编译通过——前提在该平台客观不成立，
//   反向能力探测判 C 类客观未验证。）
// NEG-EXPECT: no member named|has no member|is not a member of

