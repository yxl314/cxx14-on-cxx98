// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/functional/functional_cxx14_decl_link_test_tu3.cpp
//
// functional · 1.1.9 声明与链接 3-TU 测试的第三翻译单元（只含公开聚合头
// <cxx14/functional/functional.hpp>）：提供占位符地址表、typeinfo 身份与
// bind/mem_fn 基本路径，供主测与第二 TU 对比“跨 TU 同一实体/同一类型”。

#include <cxx14/functional/functional.hpp>

#include <cstddef>
#include <typeinfo>

namespace functional_cxx14_decl_link_test
{

enum decl_link_enum
{
	dl_alpha = 7,
	dl_beta = 42
};

struct decl_link_probe
{
	int twice(int x) const { return x * 2; }
};

std::size_t tu3_placeholder_addresses(const void *(&out)[29])
{
	using namespace cxx14::placeholders;
	out[0] = &_1;
	out[1] = &_2;
	out[2] = &_3;
	out[3] = &_4;
	out[4] = &_5;
	out[5] = &_6;
	out[6] = &_7;
	out[7] = &_8;
	out[8] = &_9;
	out[9] = &_10;
	out[10] = &_11;
	out[11] = &_12;
	out[12] = &_13;
	out[13] = &_14;
	out[14] = &_15;
	out[15] = &_16;
	out[16] = &_17;
	out[17] = &_18;
	out[18] = &_19;
	out[19] = &_20;
	out[20] = &_21;
	out[21] = &_22;
	out[22] = &_23;
	out[23] = &_24;
	out[24] = &_25;
	out[25] = &_26;
	out[26] = &_27;
	out[27] = &_28;
	out[28] = &_29;
	return 29u;
}

const void *tu3_typeinfo_bad_function_call()
{
	return &typeid(cxx14::bad_function_call);
}

const void *tu3_typeinfo_hash_int()
{
	return &typeid(cxx14::hash<int>);
}

const void *tu3_typeinfo_function()
{
	return &typeid(cxx14::function<void()>);
}

const void *tu3_typeinfo_reference_wrapper()
{
	return &typeid(cxx14::reference_wrapper<int>);
}

std::size_t tu3_hash_int(int v)
{
	return cxx14::hash<int>()(v);
}

int tu3_bind_memfn_probe(int v)
{
	return cxx14::bind(&decl_link_probe::twice,
	                   decl_link_probe(),
	                   cxx14::placeholders::_1)(v);
}

int tu3_mem_fn_probe(int v)
{
	return cxx14::mem_fn(&decl_link_probe::twice)(decl_link_probe(), v);
}

} // namespace functional_cxx14_decl_link_test
