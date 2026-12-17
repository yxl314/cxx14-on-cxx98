// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_MEMORY_TRAITS_PROBE_HPP
#define CXX14_DETAIL_MEMORY_TRAITS_PROBE_HPP 1

// cxx14/detail/memory/traits_probe.hpp —— memory traits 的 C++98 探测原语
//
// allocator_traits / pointer_traits 共用的「成员是否存在」探测（GCC
// bits/alloc_traits.h / bits/ptr_traits.h 的 __void_t/__detected_or 的 C++98 等价，
// 单一实现，两个 traits 头只 include 本头）。
//
// 约定：探测结构体只提供 `enum { value = ... }`；缺失成员不实例化（SFINAE），
// 由调用方用 bool 特化条件选择默认类型。

namespace cxx14
{
namespace detail
{
namespace memory
{

// GCC: class __undefined;（用于「未探测到 element_type」的占位）
class __undefined;

// 指针类成员探测（pointer_traits）
template<typename _Tp>
struct __has_element_type
{
  template<typename _U> static char _S_test(typename _U::element_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

template<typename _Tp>
struct __has_difference_type
{
  template<typename _U> static char _S_test(typename _U::difference_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

// allocator 成员探测（allocator_traits）
template<typename _Alloc>
struct __has_pointer
{
  template<typename _U> static char _S_test(typename _U::pointer*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_const_pointer
{
  template<typename _U> static char _S_test(typename _U::const_pointer*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_void_pointer
{
  template<typename _U> static char _S_test(typename _U::void_pointer*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_const_void_pointer
{
  template<typename _U> static char _S_test(typename _U::const_void_pointer*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __alloc_has_difference_type
{
  template<typename _U> static char _S_test(typename _U::difference_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_size_type
{
  template<typename _U> static char _S_test(typename _U::size_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_pocca
{
  template<typename _U> static char _S_test(typename _U::propagate_on_container_copy_assignment*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_pocma
{
  template<typename _U> static char _S_test(typename _U::propagate_on_container_move_assignment*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_pocs
{
  template<typename _U> static char _S_test(typename _U::propagate_on_container_swap*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc>
struct __has_is_always_equal
{
  template<typename _U> static char _S_test(typename _U::is_always_equal*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

} // namespace memory
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_MEMORY_TRAITS_PROBE_HPP
