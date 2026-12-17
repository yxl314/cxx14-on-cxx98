// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP 1

// cxx14/detail/platform/compiler/stddef.hpp —— 尺寸/对齐类型设施（C++98 版 <cstddef>）
//
// C++98 的 <cstddef> 只提供 size_t / ptrdiff_t / offsetof；max_align_t 是 C++11
// 才加入的类型（[cstddef.syn]：一个 POD 类型，其对齐 >= 任何受支持标量类型的对齐）。
// 本头提供 cxx14::detail::max_align_t 的唯一实现，公开面 <cxx14/cstddef.hpp>
// 只做 using 转发 —— 与 detail/platform/compiler/stdint.hpp 的「类型定义在
// detail、公开头转发」模式一致（平台层是 C++98 扩展类型的唯一 owner）。
//
// 语义（C++11 max_align_t）：
//   * 是 POD 类型（全标量成员，可作 aligned_storage 的对齐参照）；
//   * 对齐 = 受支持标量类型的最大 ABI 布局对齐。成员覆盖四类对齐来源：
//     long double（x86 扩展精度）、long long（64 位整型；本库统一走
//     compiler::long_long，避免 -pedantic 的 -Wlong-long）、void*（数据指针）、
//     函数指针（代码 ABI 对齐，部分架构上大于数据对齐）。
//
// 已知边界（B 类，文档化）：
//   * 对齐取「目标的任何数据类型的最大对齐」：GNU/Clang 用无参
//     `__attribute__((aligned))`（实测 i386 = 16、x86_64 = 16），MSVC 用成员的
//     自然 ABI 最大对齐（**x86 = 8、x64 = 8** —— MSVC 的 long double 与 double
//     同型，无 16 字节对齐的标准标量；MSVC `std::max_align_t` 亦为 8，口径一致）。
//     与 C++11 std::max_align_t 相比**对齐不更小**（部分 i386 目标上更大；过对齐
//     对 POD 载体安全）；需要「最严标量首选对齐」的调用方应改用
//     cxx14::alignment_of。
//   * 本库不提供 cxx14::nullptr_t：C++98 无 nullptr 关键字，没有 nullptr 的
//     nullptr_t 是虚假模拟（C 类，见 docs/test-contract/cxx14.md）。
//
// 本目录是 compiler 轴后端：允许使用编译器扩展类型拼写；业务头只消费归一化设施。

#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/version.hpp>

namespace cxx14
{
namespace detail
{

/* 最大对齐标量载体：数据/整型/浮点/指针四类 ABI 对齐来源各取一个成员。
 *
 * 对齐口径：
 *   * MSVC：成员自然对齐即 ABI 最大对齐（x86 = 8 / x64 = 8；MSVC 的 long double
 *     与 double 同型，无 16 字节标准标量），与 std::max_align_t 一致，无需对齐
 *     属性（__declspec(align) 不能放在成员上）。
 *   * GNU/Clang：i386 SysV 上 long long/double 的 **ABI 布局对齐** 是 4，而
 *     C++11 std::max_align_t 取 `__alignof__(long long)` = 8（preferred
 *     alignment）。无参 `__attribute__((aligned))` 表示「目标的任何数据类型
 *     的最大对齐」，与 std 口径一致且跨架构自动正确（i386 = 16、x86_64 = 16）；
 *     过对齐（如 AVX 目标 32）对 POD 载体安全。 */
#if CXX14_COMPILER_MSVC
struct max_align_t
#else
struct __attribute__((aligned)) max_align_t
#endif
{
	long double __cxx14_max_align_long_double;
	::cxx14::detail::platform::compiler::long_long __cxx14_max_align_long_long;
	void *__cxx14_max_align_void_pointer;
	void (*__cxx14_max_align_function_pointer)();
};

} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP
