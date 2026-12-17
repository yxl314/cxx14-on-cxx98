// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_COMPILER_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_COMPILER_HPP 1

// cxx14/detail/platform/compiler/compiler.hpp —— 编译器设施统一封装（总入口）
//
// 本库主体是「C++14 语义、C++98 语法」的移植：源码大量直接使用 GCC/Clang
// 扩展（__attribute__ / __builtin_* / __typeof__ / __alignof__ / __extension__
// / #pragma GCC ...）。MSVC 19.51（VS2022，x64/x86，/std:c++14）没有这些
// 拼写，但每项都有等价设施；这些差异全部收进 detail/platform/compiler/
// 编译器轴，业务头只使用归一化宏。
//
// 轴内分工（本文件只是总伞头）：version/traits/attributes/builtins 分文件实现
// 编译器族/版本/能力宏/属性/内建等价物；编译器**族**由 detect.hpp 统一探测后
// 输出 CXX14_COMPILER_MSVC / _CLANG / _GNU（本轴只消费；未知族为三者皆 0，
// 用 CXX14_COMPILER_KNOWN 判断）。
//
// 使用约定
//   1) 本头是 detail 内部设施，不承诺 ABI/接口兼容；只允许库头包含。
//   2) 使用前后**不要**再手写 __attribute__/__declspec/__builtin_*；改用这里的
//      宏，这样新增编译器后端只改平台层 compiler 轴。
//   3) 宏名统一 CXX14_ 前缀；个别带 CXX14_DETAIL_ 前缀的只在编译期折叠用。
//   4) 本头不定义任何 C++ 类型/函数接口（MSVC 分支的 C 库头与其辅助函数只为
//      给宏提供等价实现），对 C++98 调用方无侵入。
//   5) 不覆盖/不清理宿主宏；MSVC 分支需要 <cstring>/<cmath>/<cstdlib> 提供
//      memset/ceil/abort（GNU 分支零额外依赖）。
//
// 编译器 ID 采「唯一编译器 ID」：clang-cl → MSVC=1/CLANG=0。

#include <cxx14/detail/platform/detect.hpp>
#include <cxx14/detail/platform/compiler/version.hpp>
#include <cxx14/detail/platform/compiler/traits.hpp>
#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/attributes.hpp>
#include <cxx14/detail/platform/compiler/builtins.hpp>

#endif // CXX14_DETAIL_PLATFORM_COMPILER_COMPILER_HPP
