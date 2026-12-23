// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/functional/functional_cxx14_decl_link_test_tu2.cpp
//
// functional · 1.1.9 声明与链接 2-TU 测试的第二翻译单元（只含公开聚合头
// <cxx14/functional/functional.hpp>）：经 tests/CMakeLists.txt 的主测自动链接
// 规则与 functional_cxx14_decl_link_test.cpp 链接为同一可执行文件。用于验证
// 跨 TU 的 result_of/function/bind/invoke/ref/hash/typeinfo 使用同一实体与
// 类型；ODR 相同的跨 TU 共同类型在三个 TU 中定义一致。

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

inline int decl_link_add(int a, int b) { return a + b; }

struct decl_link_functor
{
	typedef int result_type;
	int operator()(int x) const { return x; }
};

struct decl_link_unary
{
	typedef int result_type;
	int operator()(int x) const { return x + 1; }
};

int tu2_result_of_value()
{
	typedef cxx14::result_of<decl_link_functor(int)>::type result_t;
	return result_t(2);
}

std::size_t tu2_hash_long_long(long long v)
{
	return cxx14::hash<long long>()(v);
}

std::size_t tu2_hash_enum(decl_link_enum v)
{
	return cxx14::hash<decl_link_enum>()(v);
}

std::size_t tu2_hash_const_enum(const decl_link_enum &v)
{
	return cxx14::hash<const decl_link_enum>()(v);
}

int tu2_function_call()
{
	decl_link_unary u;
	cxx14::function<int(int)> f(u);
	return f(41);
}

int tu2_ref_cref_probe()
{
	int x = 7;
	int score = 0;
	if (&cxx14::ref(x).get() == &x)
		score += 1;
	if (&cxx14::cref(x).get() == &x)
		score += 2;
	if (&cxx14::ref(cxx14::ref(x)).get() == &x)
		score += 4;
	if (&cxx14::cref(cxx14::ref(x)).get() == &x)
		score += 8;
	return score;
}

int tu2_bind_placeholder_dispatch()
{
	return cxx14::bind(&decl_link_add,
	                   cxx14::placeholders::_1,
	                   cxx14::placeholders::_2)(20, 22);
}

int tu2_invoke_probe()
{
	int a = 40;
	int b = 2;
	return cxx14::invoke(&decl_link_add, a, b);
}

const void *tu2_typeinfo_bind()
{
	return &typeid(cxx14::bind(&decl_link_add,
	                           cxx14::placeholders::_1,
	                           cxx14::placeholders::_2));
}

const void *tu2_typeinfo_mem_fn()
{
	return &typeid(cxx14::mem_fn(&decl_link_probe::twice));
}

} // namespace functional_cxx14_decl_link_test
