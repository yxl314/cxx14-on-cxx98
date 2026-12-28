// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP 1

#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/version.hpp>

namespace cxx14
{
namespace detail
{

// 口径 = glibc max_align_t（{long long, long double}）：对齐由成员自然导出
// （i386=8 与该平台 operator new/malloc 保证一致；x86_64/aarch64=16）。
// 2.0.0 修正：去掉裸 __attribute__((aligned))——其取值随编译器/目标而不可控
// （clang 3.4 -m32 给 16，超出该平台分配器 8 字节保证，centos6 实测
//  new max_align_t[] 的地址断言必红）；MSVC 分支本无该属性，不变。
struct max_align_t
{
	long double __cxx14_max_align_long_double;
	::cxx14::detail::platform::compiler::long_long __cxx14_max_align_long_long;
	void *__cxx14_max_align_void_pointer;
	void (*__cxx14_max_align_function_pointer)();
};

}
}

#endif
