// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/smart_ptr/nullptr_marker.hpp —— C++98 的空指针标记类型
//
// 1.0.3 公开面收缩（extra-audit L10 / H1）：C++98 没有 nullptr 关键字，
// std::nullptr_t 不可诚实模拟；smart_ptr 内部用「专用标记类型的指针」做
// 重载决议替身（只有空指针常量 0/NULL 能转换过去），但该名字**不是**公开
// 面：标记类型收在 detail::smart_ptr::nullptr_t，cxx14::nullptr_t 不提供
// （cstddef 契约 #20，C 类）。
//
// 语义不变：shared_ptr/unique_ptr 的空指针构造（0/NULL）与比较重载仍按
// 原实现工作；布局/ABI 不受影响（仅类型名的作用域内化）。
#ifndef CXX14_DETAIL_SMART_PTR_NULLPTR_MARKER_HPP
#define CXX14_DETAIL_SMART_PTR_NULLPTR_MARKER_HPP 1

namespace cxx14
{
namespace detail
{
namespace smart_ptr
{

struct _Sp_nullptr_t;
typedef _Sp_nullptr_t* nullptr_t;

} // namespace smart_ptr
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_SMART_PTR_NULLPTR_MARKER_HPP
