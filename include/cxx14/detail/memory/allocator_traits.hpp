#ifndef CXX14_DETAIL_MEMORY_ALLOCATOR_TRAITS_HPP
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/alloc_traits.h（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
#define CXX14_DETAIL_MEMORY_ALLOCATOR_TRAITS_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/detail/memory/allocator_traits.hpp —— allocator_traits 完整版
//
// 来源：GCC 6.4 libstdc++ bits/alloc_traits.h（C++14 分支）；保留其公开成员与
// 语义（allocator_type / value_type / pointer 族 / difference_type / size_type /
// propagate_on_container_* / is_always_equal / allocate(2 参、3 参 hint) /
// deallocate / max_size / select_on_container_copy_construction / construct /
// destroy / rebind_traits）；1.1.9 起 construct/destroy 由共享基类
// `__alloc_construct_ops` 承载：C++14 档单一变参转发（分配器成员钩子优先，缺失
// 回退 placement new/直接析构），C++98 档 0~8 元固定重载。
//
// C++98 词汇替换：GCC 用表达式 SFINAE（__void_t/__detected_or）探测可选成员，
// 这里用 sizeof 重载探测 + bool 特化选择；回退类型按 GCC 6.4 推导链派生
// （const/void 指针经 pointer_traits<pointer>::rebind、difference_type 经
// pointer_traits、size_type 经 make_unsigned）。allocate hint 与 max_size 的
// 探测分派、propagate_* 的「有则用、无则默认」语义同 GCC；construct/destroy 由
// 共享基类 __alloc_construct_ops 承载（LWG2070：分配器成员钩子优先、缺失回退
// placement new / p->~T()，与 detail::container::allocator_traits 一致）；C++14 档
// 变参转发，C++98 档 0~8 元固定重载。
//
// 注：本头只定义公开的 cxx14::allocator_traits；容器继续用
// detail::container::allocator_traits 子集，两者互不替换。

#include <cstddef>
#include <limits>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/memory/traits_probe.hpp>
#include <cxx14/detail/memory/pointer_traits.hpp> // pointer_traits（回退类型派生）
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp> // __alloc_rebind / allocator（已 GCC 原文改造）

namespace cxx14
{
namespace detail
{
namespace memory
{

// C++98 重载探测工具（__void_t / __detected_or 的等价物）：条件选择，避免实例化
// 缺失成员。回退类型按 GCC 6.4 推导链：pointer -> value_type*；
// const_pointer / void_pointer / const_void_pointer -> pointer_traits::rebind；
// difference_type -> pointer_traits::difference_type；size_type ->
// make_unsigned<difference_type>。
template<typename _Alloc, bool = __has_pointer<_Alloc>::value>
struct __pointer_select
{ typedef typename _Alloc::value_type* type; };
template<typename _Alloc>
struct __pointer_select<_Alloc, true>
{ typedef typename _Alloc::pointer type; };

// pointer_traits<pointer>::rebind<_Tp>（GCC: 别名模板直接作类型；C++98 取
// cxx14::pointer_traits<...>::rebind<_Tp>::other）。
template<typename _Alloc, typename _Tp>
struct __pointer_rebind_select
{
  typedef typename ::cxx14::detail::memory::pointer_traits<
      typename __pointer_select<_Alloc>::type>::template rebind<_Tp>::other type;
};

template<typename _Alloc, bool = __has_const_pointer<_Alloc>::value>
struct __const_pointer_select
{
  typedef typename __pointer_rebind_select<
      _Alloc, const typename _Alloc::value_type>::type type;
};
template<typename _Alloc>
struct __const_pointer_select<_Alloc, true>
{ typedef typename _Alloc::const_pointer type; };

template<typename _Alloc, bool = __has_void_pointer<_Alloc>::value>
struct __void_pointer_select
{ typedef typename __pointer_rebind_select<_Alloc, void>::type type; };
template<typename _Alloc>
struct __void_pointer_select<_Alloc, true>
{ typedef typename _Alloc::void_pointer type; };

template<typename _Alloc, bool = __has_const_void_pointer<_Alloc>::value>
struct __const_void_pointer_select
{ typedef typename __pointer_rebind_select<_Alloc, const void>::type type; };
template<typename _Alloc>
struct __const_void_pointer_select<_Alloc, true>
{ typedef typename _Alloc::const_void_pointer type; };

template<typename _Alloc, bool = __alloc_has_difference_type<_Alloc>::value>
struct __difference_select
{
  typedef typename ::cxx14::detail::memory::pointer_traits<
      typename __pointer_select<_Alloc>::type>::difference_type type;
};
template<typename _Alloc>
struct __difference_select<_Alloc, true>
{ typedef typename _Alloc::difference_type type; };

template<typename _Alloc, bool = __has_size_type<_Alloc>::value>
struct __size_select
{
  typedef typename ::cxx14::make_unsigned<
      typename __difference_select<_Alloc>::type>::type type;
};
template<typename _Alloc>
struct __size_select<_Alloc, true>
{ typedef typename _Alloc::size_type type; };

template<typename _Alloc, bool = __has_pocca<_Alloc>::value>
struct __pocca_select { typedef cxx14::false_type type; };
template<typename _Alloc>
struct __pocca_select<_Alloc, true>
{ typedef typename _Alloc::propagate_on_container_copy_assignment type; };

template<typename _Alloc, bool = __has_pocma<_Alloc>::value>
struct __pocma_select { typedef cxx14::false_type type; };
template<typename _Alloc>
struct __pocma_select<_Alloc, true>
{ typedef typename _Alloc::propagate_on_container_move_assignment type; };

template<typename _Alloc, bool = __has_pocs<_Alloc>::value>
struct __pocs_select { typedef cxx14::false_type type; };
template<typename _Alloc>
struct __pocs_select<_Alloc, true>
{ typedef typename _Alloc::propagate_on_container_swap type; };

template<typename _Alloc, bool = __has_is_always_equal<_Alloc>::value>
struct __always_equal_select
{ typedef cxx14::integral_constant<bool, cxx14::is_empty<_Alloc>::value> type; };
template<typename _Alloc>
struct __always_equal_select<_Alloc, true>
{ typedef typename _Alloc::is_always_equal type; };

// GCC: select_on_container_copy_construction 的成员钩子探测
template<typename _Alloc>
struct __has_select
{
  template<typename _U>
    static char _S_test(char (*)[sizeof(((const _U*)0)
      ->select_on_container_copy_construction())]);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template<typename _Alloc, bool = __has_select<_Alloc>::value>
struct __select_select
{
  static _Alloc _S_select(const _Alloc& __a) { return __a; }
};
template<typename _Alloc>
struct __select_select<_Alloc, true>
{
  static _Alloc _S_select(const _Alloc& __a)
  { return __a.select_on_container_copy_construction(); }
};

// GCC: _S_allocate 的表达式 SFINAE 探测（a.allocate(n, hint) 是否良构）；
// C++98 用 sizeof 重载兜底，_Size/_Hint 传 traits 的 size_type 与
// const_void_pointer（避免重复推导）。
template<typename _Alloc, typename _Size, typename _Hint>
struct __alloc_has_allocate_hint
{
  // MSVC 的 C++14 模式对「形参类型里的 sizeof 表达式」SFINAE 行为不同，改用
  // decltype 尾置返回类型探测（与 detail/container/allocator.hpp 的 construct
  // 探测同一口径）。
#if CXX14_COMPILER_MSVC
  template<typename _A>
    static auto
    _S_test(_A* __a, _Size* __n, _Hint* __h, ...)
    -> decltype((__a->allocate(*__n, *__h), char()));
#else
  template<typename _A>
    static char
    _S_test(_A* __a, _Size* __n, _Hint* __h,
	    char (*)[sizeof((__a->allocate(*__n, *__h), 0))]);
#endif
  template<typename _A>
    static char (&_S_test(...))[2];
  enum
  {
    value = sizeof(_S_test<_Alloc>((_Alloc*)0, (_Size*)0, (_Hint*)0, 0)) == 1
  };
};

// GCC: _S_max_size 的表达式 SFINAE 探测（const Alloc& 上 a.max_size() 是否良构）
template<typename _Alloc>
struct __alloc_has_max_size
{
#if CXX14_COMPILER_MSVC
  template<typename _A>
    static auto
    _S_test(const _A* __a, ...) -> decltype((__a->max_size(), char()));
#else
  template<typename _A>
    static char _S_test(const _A* __a, char (*)[sizeof(__a->max_size())]);
#endif
  template<typename _A>
    static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Alloc>((const _Alloc*)0, 0)) == 1 };
};

/* 1.1.4：max_size 回退分支的 sizeof(value_type) 载体。对 void 无 value 成员 →
 * 实例化即硬错（C++14 中 allocator_traits<allocator<void>>::max_size 本应
 * ill-formed；GCC 的 sizeof(void) 是 GNU 扩展，默认档仅告警，会静默放行）。 */
template<typename _Tp, bool = cxx14::is_void<_Tp>::value>
struct __max_size_value_size
{
  static const ::std::size_t value = sizeof(_Tp);
};

template<typename _Tp>
struct __max_size_value_size<_Tp, true>
{
};

// 前置声明（rebind_traits 需要在类外定义时引用完整类型）
template<typename _Alloc>
struct allocator_traits;

// allocator_traits（GCC: bits/alloc_traits.h C++14 主模板）
template<typename _Alloc>
struct allocator_traits
: public cxx14::detail::container::__alloc_construct_ops<_Alloc>
{
  typedef _Alloc                                          allocator_type;
  typedef typename _Alloc::value_type                     value_type;

  typedef typename __pointer_select<_Alloc>::type         pointer;
  typedef typename __const_pointer_select<_Alloc>::type   const_pointer;
  typedef typename __void_pointer_select<_Alloc>::type    void_pointer;
  typedef typename __const_void_pointer_select<_Alloc>::type
                                                          const_void_pointer;
  typedef typename __difference_select<_Alloc>::type      difference_type;
  typedef typename __size_select<_Alloc>::type            size_type;

  typedef typename __pocca_select<_Alloc>::type
    propagate_on_container_copy_assignment;
  typedef typename __pocma_select<_Alloc>::type
    propagate_on_container_move_assignment;
  typedef typename __pocs_select<_Alloc>::type
    propagate_on_container_swap;
  typedef typename __always_equal_select<_Alloc>::type is_always_equal;

  template<typename _Up>
    struct rebind_traits;

  // GCC: allocate(__a, n) / allocate(__a, n, hint)
  static pointer
  allocate(_Alloc& __a, size_type __n)
  { return __a.allocate(__n); }

  // GCC: allocate(__a, n, hint) 在 a.allocate(n, hint) 良构时转发 hint，
  // 否则退回 allocate(__a, n)（[allocator.traits.members]/2）；C++98 用
  // sizeof 重载探测 + true_type/false_type 分派。
  static pointer
  allocate(_Alloc& __a, size_type __n, const_void_pointer __hint)
  {
    return _S_allocate(__a, __n, __hint,
	cxx14::integral_constant<bool,
	    __alloc_has_allocate_hint<_Alloc, size_type,
				      const_void_pointer>::value>());
  }

  static void
  deallocate(_Alloc& __a, pointer __p, size_type __n)
  { __a.deallocate(__p, __n); }

  // GCC: max_size 在 a.max_size() 良构时用它，否则回退
  // numeric_limits<size_type>::max() / sizeof(value_type)（LWG2466）；C++98 用
  // sizeof 重载探测 + 双分支分派。
  // 1.1.5 P0：GCC 6.4 `bits/alloc_traits.h:366`（通用）与 `:495`（allocator
  // 特化）均声明 `max_size(...) noexcept`，C++14 [allocator.traits.members] 亦
  // 为无条件 noexcept；如实补 CXX14_DETAIL_NOEXCEPT（C++11+ 即 noexcept(true)）。若用户
  // 分配器的 max_size() 自身可抛，按标准契约 terminate（与 GCC 同，不是条件
  // noexcept 被误写成无条件）。
  static size_type
  max_size(const _Alloc& __a) CXX14_DETAIL_NOEXCEPT
  {
    return _S_max_size(__a,
	cxx14::integral_constant<bool, __alloc_has_max_size<_Alloc>::value>());
  }

  static _Alloc
  select_on_container_copy_construction(const _Alloc& __rhs)
  { return __select_select<_Alloc>::_S_select(__rhs); }


  // construct/destroy 的 0~8 元转发家族由共享基类
  // cxx14::detail::container::__alloc_construct_ops 提供（容器子集 traits 与
  // 本完整版 traits 共用同一实现；pointer/size/传播探测等差异仍保留在本类）。
  // 分派规则见该基类：优先分配器成员 construct/destroy（LWG2070），缺失才
  // 回退 placement new / 析构函数（allocate_shared 的私有析构依赖前者）。

private:
  // GCC: _S_allocate(_Alloc2&, size_type, const_void_pointer, int/...) 分派
  static pointer
  _S_allocate(_Alloc& __a, size_type __n, const_void_pointer __hint,
	      cxx14::true_type)
  { return __a.allocate(__n, __hint); }

  static pointer
  _S_allocate(_Alloc& __a, size_type __n, const_void_pointer,
	      cxx14::false_type)
  { return __a.allocate(__n); }

  // GCC: _S_max_size(_Alloc2&, int/...) 分派
  static size_type
  _S_max_size(const _Alloc& __a, cxx14::true_type)
  { return __a.max_size(); }

  static size_type
  _S_max_size(const _Alloc&, cxx14::false_type)
  {
    // LWG 缺陷
    // 2466. allocator_traits::max_size() default behavior is incorrect
    // 1.1.4（explicit / 隐式转换轮）：C++14 对无 max_size() 成员的分配器回退为
    // `max()/sizeof(value_type)`；value_type=void（allocator<void>）时 std 为
    // ill-formed（GCC 6.4/15 均拒绝调用）。C++98 下 GCC 把 sizeof(void) 当 GNU
    // 扩展（仅 -Wpointer-arith 告警），默认档会静默接受 C++14 禁止的
    // `allocator_traits<allocator<void>>::max_size`；改用对 void 无成员值的
    // 辅助体，使该调用硬错（与 std 同向），非 void 回退值不变。
    return (::std::numeric_limits<size_type>::max)()
        / __max_size_value_size<value_type>::value;
  }
};

// GCC: allocator_traits<A>::rebind_traits<U>（类外定义：依赖 allocator_traits
// 完整类型，GCC 原文用别名模板，C++98 用嵌套类模板 + 类外定义）
template<typename _Alloc>
template<typename _Up>
struct allocator_traits<_Alloc>::rebind_traits
  : allocator_traits<typename cxx14::detail::container::__alloc_rebind<
      _Alloc, _Up>::type>
{ };

} // namespace memory
} // namespace detail

// 公开面：cxx14::allocator_traits（完整版，唯一实体）。容器继续用
// detail::container::allocator_traits 子集（内部实现，互不影响）；smart_ptr 兼容层
// smart_ptr 等模块也 using 本实体，故这里**无条件**暴露顶层名字（重复 using
// 同一实体合法，含序无关）。
using detail::memory::allocator_traits;

} // namespace cxx14

#endif // CXX14_DETAIL_MEMORY_ALLOCATOR_TRAITS_HPP
