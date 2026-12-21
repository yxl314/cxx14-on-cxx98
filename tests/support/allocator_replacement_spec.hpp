// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [1.1.5 构建参数公平] 全局分配替换函数的异常规范兼容层（仅测试 helper 使用）。
//
// C++98 标准声明形态是 `void* operator new(std::size_t) throw(std::bad_alloc)`：
//   * GCC / Clang（libstdc++、libc++）要求定义带该规范；缺失时 Clang 在严格档
//     报 -Wmissing-exception-spec；
//   * MSVC /W4 对显式 `throw(std::bad_alloc)` 报 C4290（动态异常规范已忽略），
//     而 MSVC 标准库声明本身不带该规范；此处不写规范即可与 MSVC 匹配，且不改变
//     「分配失败抛 std::bad_alloc」的运行时语义。
// 仅此一个可移植性薄层含条件编译；测试规则 R2 仅对本文件放行，且只允许下面
// 这两条固定分支。业务测试体仍不得出现编译器/平台/标准探测分支。
#ifndef CXX14_TESTS_SUPPORT_ALLOCATOR_REPLACEMENT_SPEC_HPP
#define CXX14_TESTS_SUPPORT_ALLOCATOR_REPLACEMENT_SPEC_HPP

#include <new>

#if defined(_MSC_VER)
#define CXX14_SUPPORT_ALLOCATION_THROW_SPEC
#else
#define CXX14_SUPPORT_ALLOCATION_THROW_SPEC throw(std::bad_alloc)
#endif

#endif
