// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：type_index 不提供 raw_name()（C 类：GCC type_info 扩展，非公开面）。
 * 契约：C++14 标准接口是 name()；raw_name() 是 libstdc++ 的 type_info 扩展，
 * 不是 type_index 成员，cxx14 不转售实现私有扩展。
 */
// 1.1.11 N1 依据：raw_name() 是 libstdc++ type_info 扩展、非 C++14 接口（[type.info] 仅 name()）；GCC 6.4 typeindex 无；宿主 std::type_index 同无（探针 s04）。
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

// NEG-EXPECT: no member named .raw_name.|has no member named .raw_name.
void ti_neg_raw_name()
{
	const char *raw = cxx14::type_index(typeid(int)).raw_name();  // NEG-LINE: raw_name 非公开接口
	(void)raw;
}
