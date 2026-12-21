// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 异常规范（noexcept）平台映射。
//
// 库内所有「无条件不抛」声明统一写 CXX14_DETAIL_NOEXCEPT；本头按语言标准模式
// 与编译器能力把它落到最精确、行为等价的异常规范：
//   * 现代模式（CXX14_TT_CXX11 为 1：C++11+，含 MSVC 2015+ /std:c++14）：
//     真正的 `noexcept`。C++11/14 标准要求在异常穿出 noexcept 函数时立即调用
//     std::terminate；MSVC 对 C++98 的 `throw()` 只在可直接内联看到 throw
//     时终止、跨函数调用不强制，而对 `noexcept` 一律强制（实测 19.52 /O2）。
//     因此 MSVC 必须走 noexcept，才能与 GCC/Clang 及标准语义等价。
//   * 纯 C++98 模式（GCC/Clang -std=c++98）：`throw()`。这些编译器对
//     throw() 完整执行运行期终止语义；C++98 语言没有 noexcept 关键字。
// 宏不改变 C++98 模式下的函数类型与对外 API 形态；所有编译器/平台在
// 「不抛承诺 + 违约 terminate」语义上一致。
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_NOEXCEPT_SPEC_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_NOEXCEPT_SPEC_HPP 1

#include <cxx14/detail/platform/compiler/type_traits_language.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>

#if CXX14_TT_CXX11
#  define CXX14_DETAIL_NOEXCEPT noexcept
#else
#  define CXX14_DETAIL_NOEXCEPT throw()
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_NOEXCEPT_SPEC_HPP
