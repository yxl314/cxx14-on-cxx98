// Deque implementation -*- C++ -*-

// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

/*
 *
 * Copyright (c) 1994
 * Hewlett-Packard Company
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Hewlett-Packard Company makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 *
 *
 * Copyright (c) 1997
 * Silicon Graphics Computer Systems, Inc.
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Silicon Graphics makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 */

/** @file bits/stl_deque.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{deque}
 */

// ===========================================================================
// cxx14/container/deque.hpp —— std::deque 的 C++98 改造版（GCC 6.4 源码拷贝改造）
//
// 来源：GCC 6.4 libstdc++ `bits/stl_deque.h`（2283 行）与 `bits/deque.tcc`
//       （1096 行）。保留 `_Deque_base` / `_Deque_iterator` / `_Deque_impl` /
//       `_S_buffer_size` / `_M_*` 等类名、成员名、注释与控制流，逐段移植。
//
// C++11/14/17 设施处理（与全库其它容器任务一致）：
//   - 右值引用（deque&&、value_type&&）→ cxx14::tag<T> 载体 + cxx14::move；
//     容器 tag 移动构造/赋值 O(1) 接管 map，源容器变为空；
//   - 变参模板 emplace/emplace_back/emplace_front → 0~8 元定长重载，
//     快路径用 allocator_traits::construct 就地构造；节点边界/中间位置的慢
//     路径也把实参原样转发到目标节点就地构造（XM-2/BUG-COMPOSITE-001 修复：
//     emplace 不再“先构造临时对象再拷贝插入”，元素自身拷贝 0 次，与 std 一致）；
//   - emplace 中 std::forward 按 C++98 语义退化为 const 引用转发；
//   - constexpr/noexcept/=delete/using 别名/auto/decltype → 按 C++98 改写或去掉；
//   - initializer_list 构造/赋值/插入不实现（C++98 无法模拟）；
//   - C++17 废弃接口（如旧式 allocator 成员）不实现；
//   - C++14 口径（__cplusplus == 201402L 下选中的分支）按
//     docs/cxx14差分-02-STL.md 逐条核对并落地：deque(n)/deque(n,alloc)
//     拆成「默认初始化」与「n 份拷贝」两个构造（_M_default_initialize）、
//     resize(n) → _M_default_append、shrink_to_fit() → _M_shrink_to_fit、
//     insert* 返回 iterator 且位置类型为 const_iterator、copy+allocator 构造。
//
// 与 GCC 源的可观察差异（详见 docs/cxx14差分-02-STL.md）：
//   - 移动构造/移动赋值在 C++98 下不标注 noexcept；
//   - 元素搬移按 move_if_noexcept 分派：有 tag 移动入口的元素真正搬移（实现
//     GCC 的 _GLIBCXX_MOVE/MOVE3/MOVE_BACKWARD3），无 tag 移动入口的元素退化
//     为拷贝（对应 C++14 中无移动构造时移动退化为拷贝）；__uninitialized_*
//     等未初始化区间构造仍为拷贝语义；
//   - tag 载体插入（push_front/push_back/insert(tag)）命中移动语义（源被搬
//     空，move-only 元素可用）；push/pop 等未标 tag 的入口仍按 const T& 拷贝；
//   - swap/tag 移动假设两个 deque 的分配器相等（C++98 标准同样要求）；
//   - 迭代器/引用失效语义与 GCC 6.4 完全一致（map 重分配使全部失效，
//     首尾插入只使迭代器失效、引用保持有效等）。
//
//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（无隐式右值推导）；注意
//      C++14 里 `push_back(T(1))` 这类“临时对象实参”会命中 T&& 移动重载，
//      C++98 没有右值引用无法区分，只能绑定 const T& 拷贝 —— move-only 元素
//      必须写成 `push_back(cxx14::move(named_lvalue))`；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
// 本文件属于容器模块内部细头：只允许通过 <cxx14/container/container.hpp>
// 或伞头 <cxx14/cxx14.hpp> 使用（布局守卫 L4/L5）。
// ===========================================================================
#ifndef _CXX14_CONTAINER_DEQUE_HPP
#define _CXX14_CONTAINER_DEQUE_HPP 1

#include <cstddef>
#include <new>
#include <stdexcept>
#include <iterator>
#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>

// GCC 源在 deque::_M_destroy_data 里用 __has_trivial_destructor 判断元素是否
// 平凡析构（stl_deque.h L2031-2036 的 std::allocator 特化路径）。clang 已废弃
// 该 builtin（-Wdeprecated-builtins，probe_headers 92 条告警全部来自这里），
// 改用 __is_trivially_destructible；GCC 4.4 只有 __has_trivial_destructor，
// 故按编译器分档（本库 type_traits 不提供 is_trivially_destructible）。
#if CXX14_COMPILER_CLANG && CXX14_COMPILER_HAS_BUILTIN(__is_trivially_destructible)
# define CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR(_Tp) __is_trivially_destructible(_Tp)
#else
# define CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR(_Tp) __has_trivial_destructor(_Tp)
#endif

namespace cxx14
{

// GCC 源在 std 命名空间内直接使用 size_t/ptrdiff_t；引入到 cxx14 作用域。
using ::std::size_t;
using ::std::ptrdiff_t;

// ===========================================================================
// deque 内部辅助设施（本头私有命名空间，避免与其它容器任务生成的重名符号
// 在 container/container.hpp 聚合时冲突）。
//
// GCC 6.4 的这些设施在 bits/stl_uninitialized.h 的 std 命名空间里；容器源码
// 用 std::__uninitialized_* 调用。C++98 版只需拷贝语义（没有移动构造），
// 这里按 GCC 语义实现所需子集，异常时销毁已构造区间并重新抛出。
// ===========================================================================
namespace __deque_detail
{

// GCC: allocator_traits<A>::reference / const_reference（6.4 的 traits 有这两
// 个别名；容器支撑层的 C++98 简化契约没带，这里补一个轻量派生别名）。
template <typename _Alloc>
struct __alloc_traits : cxx14::detail::container::allocator_traits<_Alloc>
{
  typedef typename cxx14::detail::container::allocator_traits<_Alloc>::value_type
    value_type;
  typedef value_type&		reference;
  typedef const value_type&	const_reference;
};

template <typename _ForwardIterator, typename _Alloc>
void
_Destroy(_ForwardIterator __first, _ForwardIterator __last, _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  for (; __first != __last; ++__first)
    _Traits::destroy(__alloc, cxx14::addressof(*__first));
}

// ---------------------------------------------------------------------------
// tag 载体的构造/赋值分派（BUG-COMPOSITE-001 / XM-2 适配）。
//
// C++14 中 `push_back(std::move(x))` 对“有移动构造”的元素走移动构造，对
// “无移动构造但可拷贝”的类型 T&& 绑定拷贝构造（可观察行为是拷贝）。本库用
// tag<T> 载体表达右值，这里按同一规则分派（与 vector 的适配层 5b 同构）：
//   - T 有 tag 移动构造 -> 真正转移；
//   - T 无 tag 移动构造 -> 退化为拷贝；
//   - 赋值优先用 tag 移动赋值，其次经 tag 临时对象 + 普通赋值，最后拷贝。
// ---------------------------------------------------------------------------
template <typename _Tp>
struct __has_tag_assign
{
  // A-CONTAINER-W2-002：与 vector 同构缺陷（true_type/false_type sizeof 均为 1
  // → value 恒真、false 分支死代码）。C++98 用返回类型 sizeof 区分。
  struct __tag_assign_yes { char _M_pad[2]; };
  struct __tag_assign_no { char _M_pad; };

#if CXX14_COMPILER_MSVC
  /* MSVC 对形参类型里的依赖表达式 SFINAE 会误判（同 move.hpp has_tag_ctor
     的注释）：改用 trailing return type + decltype，语义等价。 */
  template <typename _Up>
  static auto test(int)
    -> decltype(*(_Up *)0 = *(const cxx14::tag<_Up> *)0, __tag_assign_yes());

  template <typename _Up>
  static __tag_assign_no test(...);
#else
  template <typename _Up>
  static __tag_assign_yes
  test(char (*)[sizeof(*(_Up *)0 = *(const cxx14::tag<_Up> *)0)]);

  template <typename _Up>
  static __tag_assign_no test(...);
#endif

  enum { value = sizeof(test<_Tp>(0)) == sizeof(__tag_assign_yes) };
};

template <typename _Alloc, typename _Tp>
void
__construct_tag_impl(_Alloc& __a, _Tp* __p, const cxx14::tag<_Tp>& __x,
                     cxx14::true_type)
{
  cxx14::detail::container::allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp>
void
__construct_tag_impl(_Alloc& __a, _Tp* __p, const cxx14::tag<_Tp>& __x,
                     cxx14::false_type)
{
  cxx14::detail::container::allocator_traits<_Alloc>::construct(__a, __p,
                                                               __x.get());
}

// 就地构造：tag 载体（T 有 tag 移动构造 -> 转移；否则拷贝）。
template <typename _Alloc, typename _Tp>
void
__construct_tag(_Alloc& __a, _Tp* __p, const cxx14::tag<_Tp>& __x)
{
  __construct_tag_impl(
      __a, __p, __x,
      cxx14::integral_constant<bool,
          cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

// 就地构造的实参分派：普通 const T& -> 拷贝构造；tag<T> -> 上面的分派。
template <typename _Alloc, typename _Tp>
void
__construct_arg(_Alloc& __a, _Tp* __p, const _Tp& __x)
{
  cxx14::detail::container::allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp, typename _Up>
void
__construct_arg(_Alloc& __a, _Up* __p, const cxx14::tag<_Tp>& __x)
{
  __construct_tag(__a, __p, __x);
}

template <typename _Tp>
void
__assign_tag_impl2(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::true_type)
{
  __dst = _Tp(__src);
}

template <typename _Tp>
void
__assign_tag_impl2(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::false_type)
{
  __dst = __src.get();
}

template <typename _Tp>
void
__assign_tag_impl(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::true_type)
{
  __dst = __src;
}

template <typename _Tp>
void
__assign_tag_impl(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::false_type)
{
  __assign_tag_impl2(
      __dst, __src,
      cxx14::integral_constant<bool,
          cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

template <typename _Tp>
void
__assign_arg(_Tp& __dst, const _Tp& __src)
{
  __dst = __src;
}

template <typename _Tp>
void
__assign_arg(_Tp& __dst, const cxx14::tag<_Tp>& __src)
{
  __assign_tag_impl(
      __dst, __src,
      cxx14::integral_constant<bool, __has_tag_assign<_Tp>::value != 0>());
}

// 移动感知的区间搬移（GCC 6.4 _GLIBCXX_MOVE3 / _GLIBCXX_MOVE_BACKWARD3 的
// C++98 等价）：逐元素 move_if_noexcept 赋值（有 tag 移动赋值的元素真正
// 搬移，否则拷贝），向后处理保证重叠区间安全。
template <typename _ForwardIterator>
void
__move_a(_ForwardIterator __first, _ForwardIterator __last,
         _ForwardIterator __result)
{
  for (; __first != __last; ++__first, ++__result)
    __assign_arg(*__result, cxx14::move_if_noexcept(*__first));
}

template <typename _BidirectionalIterator>
void
__move_backward_a(_BidirectionalIterator __first,
                  _BidirectionalIterator __last,
                  _BidirectionalIterator __result)
{
  while (__first != __last)
    {
      --__last;
      --__result;
      __assign_arg(*__result, cxx14::move_if_noexcept(*__last));
    }
}

// ---------------------------------------------------------------------------
// emplace 慢路径的“就地构造器”（0~8 元定长，XM-2 / BUG-COMPOSITE-001 适配）。
//
// GCC 6.4 的变参 emplace_back/emplace_front/emplace 慢路径把 std::forward 后
// 的实参直接交给 _M_push_back_aux/_M_push_front_aux/_M_insert_aux 在目标节点
// 就地构造；C++98 没有变参模板，这里用一组构造器对象携带定长实参，慢路径
// helper 在新节点上调用它，等价于 allocator_traits::construct(实参...)。
// ---------------------------------------------------------------------------
template <typename _Alloc, typename _Tp>
struct __emplace_ctor0
{
  _Alloc& _M_alloc;
  explicit __emplace_ctor0(_Alloc& __a) : _M_alloc(__a) { }
  void operator()(_Tp* __p) const
  { cxx14::detail::container::allocator_traits<_Alloc>::construct(_M_alloc, __p); }
};
template <typename _Alloc, typename _Tp, typename _A1>
struct __emplace_ctor1
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  __emplace_ctor1(_Alloc& __a, const _A1& __a1) : _M_alloc(__a), _M_a1(__a1) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2>
struct __emplace_ctor2
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  const _A2& _M_a2;
  __emplace_ctor2(_Alloc& __a, const _A1& __a1, const _A2& __a2) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3>
struct __emplace_ctor3
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  const _A2& _M_a2;
  const _A3& _M_a3;
  __emplace_ctor3(_Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
struct __emplace_ctor4
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  const _A2& _M_a2;
  const _A3& _M_a3;
  const _A4& _M_a4;
  __emplace_ctor4(_Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct __emplace_ctor5
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  const _A2& _M_a2;
  const _A3& _M_a3;
  const _A4& _M_a4;
  const _A5& _M_a5;
  __emplace_ctor5(_Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct __emplace_ctor6
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  const _A2& _M_a2;
  const _A3& _M_a3;
  const _A4& _M_a4;
  const _A5& _M_a5;
  const _A6& _M_a6;
  __emplace_ctor6(_Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct __emplace_ctor7
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  const _A2& _M_a2;
  const _A3& _M_a3;
  const _A4& _M_a4;
  const _A5& _M_a5;
  const _A6& _M_a6;
  const _A7& _M_a7;
  __emplace_ctor7(_Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct __emplace_ctor8
{
  _Alloc& _M_alloc;
  const _A1& _M_a1;
  const _A2& _M_a2;
  const _A3& _M_a3;
  const _A4& _M_a4;
  const _A5& _M_a5;
  const _A6& _M_a6;
  const _A7& _M_a7;
  const _A8& _M_a8;
  __emplace_ctor8(_Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6), _M_a7(__a7), _M_a8(__a8) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7, _M_a8);
  }
};
template <typename _Alloc, typename _Tp>
struct __emplace_ctor_tag
{
  _Alloc& _M_alloc;
  const cxx14::tag<_Tp>& _M_x;
  __emplace_ctor_tag(_Alloc& __a, const cxx14::tag<_Tp>& __x)
  : _M_alloc(__a), _M_x(__x) { }
  void operator()(_Tp* __p) const
  { __construct_tag(_M_alloc, __p, _M_x); }
};

// GCC: __uninitialized_move_a / __uninitialized_fill_a 等（C++98 用拷贝代替移动）
template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_move_a(_InputIterator __first, _InputIterator __last,
                       _ForwardIterator __result, _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  _ForwardIterator __cur = __result;
  try
    {
      for (; __first != __last; ++__first, ++__cur)
        _Traits::construct(__alloc, cxx14::addressof(*__cur), *__first);
      return __cur;
    }
  catch (...)
    {
      __deque_detail::_Destroy(__result, __cur, __alloc);
      throw;
    }
}

template <typename _ForwardIterator, typename _Tp, typename _Alloc>
void
__uninitialized_fill_a(_ForwardIterator __first, _ForwardIterator __last,
                       const _Tp& __x, _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  _ForwardIterator __cur = __first;
  try
    {
      for (; __cur != __last; ++__cur)
        _Traits::construct(__alloc, cxx14::addressof(*__cur), __x);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first, __cur, __alloc);
      throw;
    }
}

// GCC: std::__uninitialized_default_a（bits/stl_uninitialized.h）。C++14 的
// deque(n)/resize(n) 按默认构造就地创建新元素（GCC 6.4 deque.tcc 的
// _M_default_initialize / _M_default_append）；C++98 无移动/值初始化差异，
// 逐元素默认构造，异常时销毁已构造区间并重抛。
template <typename _ForwardIterator, typename _Alloc>
void
__uninitialized_default_a(_ForwardIterator __first, _ForwardIterator __last,
                          _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  _ForwardIterator __cur = __first;
  try
    {
      for (; __cur != __last; ++__cur)
        _Traits::construct(__alloc, cxx14::addressof(*__cur));
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first, __cur, __alloc);
      throw;
    }
}

// GCC: std::__shrink_to_fit_aux<deque>（bits/stl_vector.h 的 deque 特化）：
// shrink_to_fit 是非绑定请求，拷贝到恰好 size 的临时容器后交换；拷贝抛出时
// 原容器不变（强保证）。返回值对应 GCC 的 _S_do_it。
template <typename _Deque>
struct __shrink_to_fit_aux
{
  static bool
  _S_do_it(_Deque& __c)
  {
    _Deque __tmp(__c);
    __c.swap(__tmp);
    return true;
  }
};

template <typename _InputIterator, typename _ForwardIterator,
          typename _Tp, typename _Alloc>
void
__uninitialized_move_fill(_InputIterator __first1, _InputIterator __last1,
                          _ForwardIterator __first2, _ForwardIterator __last2,
                          const _Tp& __x, _Alloc& __alloc)
{
  // GCC 6.4 bits/stl_uninitialized.h:418（__uninitialized_move_fill）：
  // 先移动构造 [first1,last1) -> [first2,...)，再填充 [cur,last2)；填充抛出时
  // 必须销毁本 helper 已构造的元素。A-CONTAINER-W2-003：移植时丢失该清理，
  // deque::insert(pos,count,value) 异常回滚泄漏已构造元素（P1）。
  _ForwardIterator __cur = __deque_detail::__uninitialized_move_a(__first1, __last1,
                                                  __first2, __alloc);
  try
    {
      __deque_detail::__uninitialized_fill_a(__cur, __last2, __x, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first2, __cur, __alloc);
      throw;
    }
}

template <typename _ForwardIterator, typename _Tp,
          typename _InputIterator, typename _Alloc>
void
__uninitialized_fill_move(_ForwardIterator __first, _ForwardIterator __last,
                          const _Tp& __x, _InputIterator __first2,
                          _InputIterator __last2, _Alloc& __alloc)
{
  // GCC 6.4 bits/stl_uninitialized.h:437（__uninitialized_fill_move）：
  // 先填充 [first,last)，再移动构造 [first2,last2) -> [last,...)；移动抛出时
  // 销毁已填充元素（A-CONTAINER-W2-003 同批补齐）。
  __deque_detail::__uninitialized_fill_a(__first, __last, __x, __alloc);
  try
    {
      __deque_detail::__uninitialized_move_a(__first2, __last2, __last, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first, __last, __alloc);
      throw;
    }
}

template <typename _InputIterator1, typename _InputIterator2,
          typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_move_copy(_InputIterator1 __first1, _InputIterator1 __last1,
                          _InputIterator2 __first2, _InputIterator2 __last2,
                          _ForwardIterator __result, _Alloc& __alloc)
{
  _ForwardIterator __cur = __deque_detail::__uninitialized_move_a(__first1, __last1,
                                                  __result, __alloc);
  try
    {
      return cxx14::detail::container::__uninitialized_copy_a(__first2, __last2,
                                                             __cur, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__result, __cur, __alloc);
      throw;
    }
}

template <typename _InputIterator1, typename _InputIterator2,
          typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_copy_move(_InputIterator1 __first1, _InputIterator1 __last1,
                          _InputIterator2 __first2, _InputIterator2 __last2,
                          _ForwardIterator __result, _Alloc& __alloc)
{
  _ForwardIterator __cur = __result;
  try
    {
      __cur = cxx14::detail::container::__uninitialized_copy_a(__first1, __last1,
                                                               __cur, __alloc);
      return __deque_detail::__uninitialized_move_a(__first2, __last2, __cur, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__result, __cur, __alloc);
      throw;
    }
}

// 迭代器 tag 归一：cxx14 迭代器设施用 cxx14::*_iterator_tag；用户迭代器
// （如 std::istream_iterator）的 iterator_category 是 std::*_iterator_tag。
// deque 的 tag 分派只认 cxx14 版，这里统一转换后再分派。
template <typename _Tag>
struct __tag_map
{
  typedef _Tag type;
};
template <> struct __tag_map< ::std::input_iterator_tag>
{ typedef cxx14::input_iterator_tag type; };
template <> struct __tag_map< ::std::forward_iterator_tag>
{ typedef cxx14::forward_iterator_tag type; };
template <> struct __tag_map< ::std::bidirectional_iterator_tag>
{ typedef cxx14::bidirectional_iterator_tag type; };
template <> struct __tag_map< ::std::random_access_iterator_tag>
{ typedef cxx14::random_access_iterator_tag type; };

template <typename _Tag>
inline typename __tag_map<_Tag>::type
__to_tag(_Tag)
{ return typename __tag_map<_Tag>::type(); }

// GCC: std::distance / std::advance（按 C++98 分类标签分派）
template <typename _It>
typename cxx14::iterator_traits<_It>::difference_type
__do_distance(_It __first, _It __last, cxx14::input_iterator_tag)
{
  typename cxx14::iterator_traits<_It>::difference_type __n = 0;
  for (; __first != __last; ++__first)
    ++__n;
  return __n;
}

template <typename _It>
typename cxx14::iterator_traits<_It>::difference_type
__do_distance(_It __first, _It __last, cxx14::random_access_iterator_tag)
{ return __last - __first; }

template <typename _It>
typename cxx14::iterator_traits<_It>::difference_type
__distance(_It __first, _It __last)
{
  typedef typename cxx14::iterator_traits<_It>::iterator_category _Cat;
  return __do_distance(__first, __last, __to_tag(_Cat()));
}

template <typename _It, typename _Dist>
void
__do_advance(_It& __i, _Dist __n, cxx14::input_iterator_tag)
{
  for (; __n > 0; --__n)
    ++__i;
}

template <typename _It, typename _Dist>
void
__do_advance(_It& __i, _Dist __n, cxx14::bidirectional_iterator_tag)
{
  if (__n >= 0)
    for (; __n > 0; --__n)
      ++__i;
  else
    for (; __n < 0; ++__n)
      --__i;
}

template <typename _It, typename _Dist>
void
__do_advance(_It& __i, _Dist __n, cxx14::random_access_iterator_tag)
{ __i += __n; }

template <typename _It, typename _Dist>
void
__advance(_It& __i, _Dist __n)
{
  typedef typename cxx14::iterator_traits<_It>::iterator_category _Cat;
  __do_advance(__i, __n, __to_tag(_Cat()));
}

// GCC 6.4 用 __throw_out_of_range_fmt(fmt, n, size) 报 at() 越界；C++98 没有
// 该格式化设施，退化为标准 out_of_range 消息（消息文本不参与接口契约）。
inline void
__out_of_range_check(const char*, ::std::size_t, ::std::size_t)
{
  ::cxx14::detail::container::__throw_out_of_range(
      "deque::_M_range_check: index out of range");
}

// C++14 _Alloc_traits::_S_on_swap 的等价钩子：POC-SW=true 时交换分配器
// 实例，false 时不动（[container.requirements.general]；A-R5-ALLOC-002）。
template <typename _Alloc>
void
__alloc_on_swap(_Alloc& __one, _Alloc& __two)
{
  ::cxx14::detail::container::__alloc_on_swap(__one, __two);
}

} // namespace __deque_detail



  /**
   *  @brief This function controls the size of memory nodes.
   *  @param  __size  The size of an element.
   *  @return   The number (not byte size) of elements per node.
   *
   *  This function started off as a compiler kludge from SGI, but
   *  seems to be a useful wrapper around a repeated constant
   *  expression.  The @b 512 is tunable (and no other code needs to
   *  change), but no investigation has been done since inheriting the
   *  SGI code.  Touch 512 only if you know what
   *  you are doing, however: changing it breaks the binary
   *  compatibility!!
  */


   inline size_t
  __deque_buf_size(size_t __size)
  { return (__size < 512
	    ? size_t(512 / __size) : size_t(1)); }


  /**
   *  @brief A deque::iterator.
   *
   *  Quite a bit of intelligence here.  Much of the functionality of
   *  deque is actually passed off to this class.  A deque holds two
   *  of these internally, marking its valid range.  Access to
   *  elements is done as offsets of either of those two, relying on
   *  operator overloading in this class.
   *
   *  All the functions are op overloads except for _M_set_node.
  */
  template<typename _Tp, typename _Ref, typename _Ptr>
    struct _Deque_iterator
    {
      typedef _Deque_iterator<_Tp, _Tp&, _Tp*>             iterator;
      typedef _Deque_iterator<_Tp, const _Tp&, const _Tp*> const_iterator;
      typedef _Tp*                                         _Elt_pointer;
      typedef _Tp**                                        _Map_pointer;

      static size_t _S_buffer_size() 
      { return __deque_buf_size(sizeof(_Tp)); }

      typedef cxx14::random_access_iterator_tag iterator_category;
      typedef _Tp                             value_type;
      typedef _Ptr                            pointer;
      typedef _Ref                            reference;
      typedef size_t                          size_type;
      typedef ptrdiff_t                       difference_type;
      typedef _Deque_iterator                 _Self;

      _Elt_pointer _M_cur;
      _Elt_pointer _M_first;
      _Elt_pointer _M_last;
      _Map_pointer _M_node;

      _Deque_iterator(_Elt_pointer __x, _Map_pointer __y) 
      : _M_cur(__x), _M_first(*__y),
        _M_last(*__y + _S_buffer_size()), _M_node(__y) { }

      _Deque_iterator() 
      : _M_cur(), _M_first(), _M_last(), _M_node() { }

      _Deque_iterator(const iterator& __x) 
      : _M_cur(__x._M_cur), _M_first(__x._M_first),
        _M_last(__x._M_last), _M_node(__x._M_node) { }

      // C++14 编译本头时上面的 copy ctor 会触发 -Wdeprecated-copy（隐式拷贝
      // 赋值被弃用）；显式实现等价拷贝赋值，C++98/11/14 行为一致。
      _Deque_iterator&
      operator=(const _Deque_iterator& __x)
      {
	_M_cur = __x._M_cur;
	_M_first = __x._M_first;
	_M_last = __x._M_last;
	_M_node = __x._M_node;
	return *this;
      }

      iterator
      _M_const_cast() const 
      { return iterator(_M_cur, _M_node); }

      reference
      operator*() const 
      { return *_M_cur; }

      pointer
      operator->() const 
      { return _M_cur; }

      _Self&
      operator++() 
      {
	++_M_cur;
	if (_M_cur == _M_last)
	  {
	    _M_set_node(_M_node + 1);
	    _M_cur = _M_first;
	  }
	return *this;
      }

      _Self
      operator++(int) 
      {
	_Self __tmp = *this;
	++*this;
	return __tmp;
      }

      _Self&
      operator--() 
      {
	if (_M_cur == _M_first)
	  {
	    _M_set_node(_M_node - 1);
	    _M_cur = _M_last;
	  }
	--_M_cur;
	return *this;
      }

      _Self
      operator--(int) 
      {
	_Self __tmp = *this;
	--*this;
	return __tmp;
      }

      _Self&
      operator+=(difference_type __n) 
      {
	const difference_type __offset = __n + (_M_cur - _M_first);
	if (__offset >= 0 && __offset < difference_type(_S_buffer_size()))
	  _M_cur += __n;
	else
	  {
	    const difference_type __node_offset =
	      __offset > 0 ? __offset / difference_type(_S_buffer_size())
	                   : -difference_type((-__offset - 1)
					      / _S_buffer_size()) - 1;
	    _M_set_node(_M_node + __node_offset);
	    _M_cur = _M_first + (__offset - __node_offset
				 * difference_type(_S_buffer_size()));
	  }
	return *this;
      }

      _Self
      operator+(difference_type __n) const 
      {
	_Self __tmp = *this;
	return __tmp += __n;
      }

      _Self&
      operator-=(difference_type __n) 
      { return *this += -__n; }

      _Self
      operator-(difference_type __n) const 
      {
	_Self __tmp = *this;
	return __tmp -= __n;
      }

      reference
      operator[](difference_type __n) const 
      { return *(*this + __n); }

      /** 
       *  Prepares to traverse new_node.  Sets everything except
       *  _M_cur, which should therefore be set by the caller
       *  immediately afterwards, based on _M_first and _M_last.
       */
      void
      _M_set_node(_Map_pointer __new_node) 
      {
	_M_node = __new_node;
	_M_first = *__new_node;
	_M_last = _M_first + difference_type(_S_buffer_size());
      }
    };

  // Note: we also provide overloads whose operands are of the same type in
  // order to avoid ambiguous overload resolution when std::rel_ops operators
  // are in scope (for additional details, see libstdc++/3628)
  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator==(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return __x._M_cur == __y._M_cur; }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator==(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return __x._M_cur == __y._M_cur; }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator!=(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return !(__x == __y); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator!=(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return !(__x == __y); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator<(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	      const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return (__x._M_node == __y._M_node) ? (__x._M_cur < __y._M_cur)
                                          : (__x._M_node < __y._M_node); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator<(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	      const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return (__x._M_node == __y._M_node) ? (__x._M_cur < __y._M_cur)
	                                  : (__x._M_node < __y._M_node); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator>(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	      const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return __y < __x; }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator>(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	      const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return __y < __x; }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator<=(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return !(__y < __x); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator<=(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return !(__y < __x); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator>=(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return !(__x < __y); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator>=(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return !(__x < __y); }

  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // According to the resolution of DR179 not only the various comparison
  // operators but also operator- must accept mixed iterator/const_iterator
  // parameters.
  template<typename _Tp, typename _Ref, typename _Ptr>
    inline typename _Deque_iterator<_Tp, _Ref, _Ptr>::difference_type
    operator-(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	      const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    {
      return typename _Deque_iterator<_Tp, _Ref, _Ptr>::difference_type
	(_Deque_iterator<_Tp, _Ref, _Ptr>::_S_buffer_size())
	* (__x._M_node - __y._M_node - 1) + (__x._M_cur - __x._M_first)
	+ (__y._M_last - __y._M_cur);
    }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline typename _Deque_iterator<_Tp, _RefL, _PtrL>::difference_type
    operator-(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	      const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    {
      return typename _Deque_iterator<_Tp, _RefL, _PtrL>::difference_type
	(_Deque_iterator<_Tp, _RefL, _PtrL>::_S_buffer_size())
	* (__x._M_node - __y._M_node - 1) + (__x._M_cur - __x._M_first)
	+ (__y._M_last - __y._M_cur);
    }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline _Deque_iterator<_Tp, _Ref, _Ptr>
    operator+(ptrdiff_t __n, const _Deque_iterator<_Tp, _Ref, _Ptr>& __x)
    
    { return __x + __n; }

  template<typename _Tp>
    void
    fill(const _Deque_iterator<_Tp, _Tp&, _Tp*>&,
	 const _Deque_iterator<_Tp, _Tp&, _Tp*>&, const _Tp&);

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy(_Deque_iterator<_Tp, const _Tp&, const _Tp*>,
	 _Deque_iterator<_Tp, const _Tp&, const _Tp*>,
	 _Deque_iterator<_Tp, _Tp&, _Tp*>);

  template<typename _Tp>
    inline _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy(_Deque_iterator<_Tp, _Tp&, _Tp*> __first,
	 _Deque_iterator<_Tp, _Tp&, _Tp*> __last,
	 _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    { return cxx14::copy(_Deque_iterator<_Tp, const _Tp&, const _Tp*>(__first),
		       _Deque_iterator<_Tp, const _Tp&, const _Tp*>(__last),
		       __result); }

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy_backward(_Deque_iterator<_Tp, const _Tp&, const _Tp*>,
		  _Deque_iterator<_Tp, const _Tp&, const _Tp*>,
		  _Deque_iterator<_Tp, _Tp&, _Tp*>);

  template<typename _Tp>
    inline _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy_backward(_Deque_iterator<_Tp, _Tp&, _Tp*> __first,
		  _Deque_iterator<_Tp, _Tp&, _Tp*> __last,
		  _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    { return cxx14::copy_backward(_Deque_iterator<_Tp,
				const _Tp&, const _Tp*>(__first),
				_Deque_iterator<_Tp,
				const _Tp&, const _Tp*>(__last),
				__result); }


  /**
   *  Deque base class.  This class provides the unified face for %deque's
   *  allocation.  This class's constructor and destructor allocate and
   *  deallocate (but do not initialize) storage.  This makes %exception
   *  safety easier.
   *
   *  Nothing in this class ever constructs or destroys an actual Tp element.
   *  (Deque handles that itself.)  Only/All memory management is performed
   *  here.
  */
  template<typename _Tp, typename _Alloc>
    class _Deque_base
    {
    protected:
      typedef typename cxx14::detail::container::__alloc_rebind<_Alloc, _Tp>::type _Tp_alloc_type;
      typedef __deque_detail::__alloc_traits<_Tp_alloc_type>	 _Alloc_traits;

      typedef _Tp*					_Ptr;
      typedef const _Tp*				_Ptr_const;

      typedef typename cxx14::detail::container::__alloc_rebind<_Tp_alloc_type, _Ptr>::type
	_Map_alloc_type;
      typedef __deque_detail::__alloc_traits<_Map_alloc_type> _Map_alloc_traits;

    public:
      typedef _Alloc                  allocator_type;
      typedef typename _Alloc_traits::size_type size_type;

      allocator_type
      get_allocator() const 
      { return allocator_type(_M_get_Tp_allocator()); }

      typedef _Deque_iterator<_Tp, _Tp&, _Ptr>          iterator;
      typedef _Deque_iterator<_Tp, const _Tp&, _Ptr_const>   const_iterator;

      _Deque_base()
      : _M_impl()
      { _M_initialize_map(0); }

      _Deque_base(size_t __num_elements)
      : _M_impl()
      { _M_initialize_map(__num_elements); }

      _Deque_base(const allocator_type& __a, size_t __num_elements)
      : _M_impl(__a)
      { _M_initialize_map(__num_elements); }

      _Deque_base(const allocator_type& __a)
      : _M_impl(__a)
      { /* Caller must initialize map. */ }


      ~_Deque_base() ;

    protected:
      typedef typename iterator::_Map_pointer _Map_pointer;

      //This struct encapsulates the implementation of the std::deque
      //standard container and at the same time makes use of the EBO
      //for empty allocators.
      struct _Deque_impl
      : public _Tp_alloc_type
      {
	_Map_pointer _M_map;
	size_t _M_map_size;
	iterator _M_start;
	iterator _M_finish;

	_Deque_impl()
	: _Tp_alloc_type(), _M_map(), _M_map_size(0),
	  _M_start(), _M_finish()
	{ }

	_Deque_impl(const _Tp_alloc_type& __a) 
	: _Tp_alloc_type(__a), _M_map(), _M_map_size(0),
	  _M_start(), _M_finish()
	{ }


		void _M_swap_data(_Deque_impl& __x)
	{
	  ::std::swap(this->_M_start, __x._M_start);
	  ::std::swap(this->_M_finish, __x._M_finish);
	  ::std::swap(this->_M_map, __x._M_map);
	  ::std::swap(this->_M_map_size, __x._M_map_size);
	}
      };

      _Tp_alloc_type&
      _M_get_Tp_allocator() 
      { return *static_cast<_Tp_alloc_type*>(&this->_M_impl); }

      const _Tp_alloc_type&
      _M_get_Tp_allocator() const 
      { return *static_cast<const _Tp_alloc_type*>(&this->_M_impl); }

      _Map_alloc_type
      _M_get_map_allocator() const 
      { return _Map_alloc_type(_M_get_Tp_allocator()); }

      _Ptr
      _M_allocate_node()
      { 
	typedef __deque_detail::__alloc_traits<_Tp_alloc_type> _Traits;
	return _Traits::allocate(_M_impl, __deque_buf_size(sizeof(_Tp)));
      }

      void
      _M_deallocate_node(_Ptr __p) 
      {
	typedef __deque_detail::__alloc_traits<_Tp_alloc_type> _Traits;
	_Traits::deallocate(_M_impl, __p, __deque_buf_size(sizeof(_Tp)));
      }

      _Map_pointer
      _M_allocate_map(size_t __n)
      {
	_Map_alloc_type __map_alloc = _M_get_map_allocator();
	return _Map_alloc_traits::allocate(__map_alloc, __n);
      }

      void
      _M_deallocate_map(_Map_pointer __p, size_t __n) 
      {
	_Map_alloc_type __map_alloc = _M_get_map_allocator();
	_Map_alloc_traits::deallocate(__map_alloc, __p, __n);
      }

    protected:
      void _M_initialize_map(size_t);
      void _M_create_nodes(_Map_pointer __nstart, _Map_pointer __nfinish);
      void _M_destroy_nodes(_Map_pointer __nstart,
			    _Map_pointer __nfinish) ;
      enum { _S_initial_map_size = 8 };

      _Deque_impl _M_impl;

    };

  template<typename _Tp, typename _Alloc>
    _Deque_base<_Tp, _Alloc>::
    ~_Deque_base() 
    {
      if (this->_M_impl._M_map)
	{
	  _M_destroy_nodes(this->_M_impl._M_start._M_node,
			   this->_M_impl._M_finish._M_node + 1);
	  _M_deallocate_map(this->_M_impl._M_map, this->_M_impl._M_map_size);
	}
    }

  /**
   *  @brief Layout storage.
   *  @param  __num_elements  The count of T's for which to allocate space
   *                          at first.
   *  @return   Nothing.
   *
   *  The initial underlying memory layout is a bit complicated...
  */
  template<typename _Tp, typename _Alloc>
    void
    _Deque_base<_Tp, _Alloc>::
    _M_initialize_map(size_t __num_elements)
    {
      const size_t __num_nodes = (__num_elements/ __deque_buf_size(sizeof(_Tp))
				  + 1);

      this->_M_impl._M_map_size = (cxx14::max)((size_t) _S_initial_map_size,
					   size_t(__num_nodes + 2));
      this->_M_impl._M_map = _M_allocate_map(this->_M_impl._M_map_size);

      // For "small" maps (needing less than _M_map_size nodes), allocation
      // starts in the middle elements and grows outwards.  So nstart may be
      // the beginning of _M_map, but for small maps it may be as far in as
      // _M_map+3.

      _Map_pointer __nstart = (this->_M_impl._M_map
			       + (this->_M_impl._M_map_size - __num_nodes) / 2);
      _Map_pointer __nfinish = __nstart + __num_nodes;

      try
	{ _M_create_nodes(__nstart, __nfinish); }
      catch(...)
	{
	  _M_deallocate_map(this->_M_impl._M_map, this->_M_impl._M_map_size);
	  this->_M_impl._M_map = _Map_pointer();
	  this->_M_impl._M_map_size = 0;
	  throw;
	}

      this->_M_impl._M_start._M_set_node(__nstart);
      this->_M_impl._M_finish._M_set_node(__nfinish - 1);
      this->_M_impl._M_start._M_cur = _M_impl._M_start._M_first;
      this->_M_impl._M_finish._M_cur = (this->_M_impl._M_finish._M_first
					+ __num_elements
					% __deque_buf_size(sizeof(_Tp)));
    }

  template<typename _Tp, typename _Alloc>
    void
    _Deque_base<_Tp, _Alloc>::
    _M_create_nodes(_Map_pointer __nstart, _Map_pointer __nfinish)
    {
      _Map_pointer __cur;
      try
	{
	  for (__cur = __nstart; __cur < __nfinish; ++__cur)
	    *__cur = this->_M_allocate_node();
	}
      catch(...)
	{
	  _M_destroy_nodes(__nstart, __cur);
	  throw;
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    _Deque_base<_Tp, _Alloc>::
    _M_destroy_nodes(_Map_pointer __nstart,
		     _Map_pointer __nfinish) 
    {
      for (_Map_pointer __n = __nstart; __n < __nfinish; ++__n)
	_M_deallocate_node(*__n);
    }

  /**
   *  @brief  A standard container using fixed-size memory allocation and
   *  constant-time manipulation of elements at either end.
   *
   *  @ingroup sequences
   *
   *  @tparam _Tp  Type of element.
   *  @tparam _Alloc  Allocator type, defaults to allocator<_Tp>.
   *
   *  Meets the requirements of a <a href="tables.html#65">container</a>, a
   *  <a href="tables.html#66">reversible container</a>, and a
   *  <a href="tables.html#67">sequence</a>, including the
   *  <a href="tables.html#68">optional sequence requirements</a>.
   *
   *  In previous HP/SGI versions of deque, there was an extra template
   *  parameter so users could control the node size.  This extension turned
   *  out to violate the C++ standard (it can be detected using template
   *  template parameters), and it was removed.
   *
   *  Here's how a deque<Tp> manages memory.  Each deque has 4 members:
   *
   *  - Tp**        _M_map
   *  - size_t      _M_map_size
   *  - iterator    _M_start, _M_finish
   *
   *  map_size is at least 8.  %map is an array of map_size
   *  pointers-to-@a nodes.  (The name %map has nothing to do with the
   *  std::map class, and @b nodes should not be confused with
   *  std::list's usage of @a node.)
   *
   *  A @a node has no specific type name as such, but it is referred
   *  to as @a node in this file.  It is a simple array-of-Tp.  If Tp
   *  is very large, there will be one Tp element per node (i.e., an
   *  @a array of one).  For non-huge Tp's, node size is inversely
   *  related to Tp size: the larger the Tp, the fewer Tp's will fit
   *  in a node.  The goal here is to keep the total size of a node
   *  relatively small and constant over different Tp's, to improve
   *  allocator efficiency.
   *
   *  Not every pointer in the %map array will point to a node.  If
   *  the initial number of elements in the deque is small, the
   *  /middle/ %map pointers will be valid, and the ones at the edges
   *  will be unused.  This same situation will arise as the %map
   *  grows: available %map pointers, if any, will be on the ends.  As
   *  new nodes are created, only a subset of the %map's pointers need
   *  to be copied @a outward.
   *
   *  Class invariants:
   * - For any nonsingular iterator i:
   *    - i.node points to a member of the %map array.  (Yes, you read that
   *      correctly:  i.node does not actually point to a node.)  The member of
   *      the %map array is what actually points to the node.
   *    - i.first == *(i.node)    (This points to the node (first Tp element).)
   *    - i.last  == i.first + node_size
   *    - i.cur is a pointer in the range [i.first, i.last).  NOTE:
   *      the implication of this is that i.cur is always a dereferenceable
   *      pointer, even if i is a past-the-end iterator.
   * - Start and Finish are always nonsingular iterators.  NOTE: this
   * means that an empty deque must have one node, a deque with <N
   * elements (where N is the node buffer size) must have one node, a
   * deque with N through (2N-1) elements must have two nodes, etc.
   * - For every node other than start.node and finish.node, every
   * element in the node is an initialized object.  If start.node ==
   * finish.node, then [start.cur, finish.cur) are initialized
   * objects, and the elements outside that range are uninitialized
   * storage.  Otherwise, [start.cur, start.last) and [finish.first,
   * finish.cur) are initialized objects, and [start.first, start.cur)
   * and [finish.cur, finish.last) are uninitialized storage.
   * - [%map, %map + map_size) is a valid, non-empty range.
   * - [start.node, finish.node] is a valid range contained within
   *   [%map, %map + map_size).
   * - A pointer in the range [%map, %map + map_size) points to an allocated
   *   node if and only if the pointer is in the range
   *   [start.node, finish.node].
   *
   *  Here's the magic:  nothing in deque is @b aware of the discontiguous
   *  storage!
   *
   *  The memory setup and layout occurs in the parent, _Base, and the iterator
   *  class is entirely responsible for @a leaping from one node to the next.
   *  All the implementation routines for deque itself work only through the
   *  start and finish iterators.  This keeps the routines simple and sane,
   *  and we can use other standard algorithms as well.
  */
  template<typename _Tp, typename _Alloc = cxx14::detail::container::allocator<_Tp> >
    class deque : protected _Deque_base<_Tp, _Alloc>
    {
      // concept requirements
      typedef typename _Alloc::value_type        _Alloc_value_type;

      typedef _Deque_base<_Tp, _Alloc>			_Base;
      typedef typename _Base::_Tp_alloc_type		_Tp_alloc_type;
      typedef typename _Base::_Alloc_traits		_Alloc_traits;
      typedef typename _Base::_Map_pointer		_Map_pointer;

    public:
      typedef _Tp                                        value_type;
      typedef typename _Alloc_traits::pointer            pointer;
      typedef typename _Alloc_traits::const_pointer      const_pointer;
      typedef typename _Alloc_traits::reference          reference;
      typedef typename _Alloc_traits::const_reference    const_reference;
      typedef typename _Base::iterator                   iterator;
      typedef typename _Base::const_iterator             const_iterator;
      typedef cxx14::reverse_iterator<const_iterator>      const_reverse_iterator;
      typedef cxx14::reverse_iterator<iterator>            reverse_iterator;
      typedef size_t                             size_type;
      typedef ptrdiff_t                          difference_type;
      typedef _Alloc                             allocator_type;

    protected:
      static size_t _S_buffer_size() 
      { return __deque_buf_size(sizeof(_Tp)); }

      // Functions controlling memory layout, and nothing else.
      using _Base::_M_initialize_map;
      using _Base::_M_create_nodes;
      using _Base::_M_destroy_nodes;
      using _Base::_M_allocate_node;
      using _Base::_M_deallocate_node;
      using _Base::_M_allocate_map;
      using _Base::_M_deallocate_map;
      using _Base::_M_get_Tp_allocator;

      /** 
       *  A total of four data members accumulated down the hierarchy.
       *  May be accessed via _M_impl.*
       */
      using _Base::_M_impl;

    public:
      // [23.2.1.1] construct/copy/destroy
      // (assign() and get_allocator() are also listed in this section)

      /**
       *  @brief  Creates a %deque with no elements.
       */
      deque() : _Base() { }

      /**
       *  @brief  Creates a %deque with no elements.
       *  @param  __a  An allocator object.
       */
      explicit
      deque(const allocator_type& __a)
      : _Base(__a, 0) { }

      /**
       *  @brief  Creates a %deque with default constructed elements.
       *  @param  __n  The number of elements to initially create.
       *  @param  __a  An allocator.
       *
       *  This constructor fills the %deque with @a n default
       *  constructed elements.
       */
      explicit
      deque(size_type __n, const allocator_type& __a = allocator_type())
      : _Base(__a, __n)
      { _M_default_initialize(); }

      /**
       *  @brief  Creates a %deque with copies of an exemplar element.
       *  @param  __n  The number of elements to initially create.
       *  @param  __value  An element to copy.
       *  @param  __a  An allocator.
       *
       *  This constructor fills the %deque with @a __n copies of @a __value.
       */
      deque(size_type __n, const value_type& __value,
	    const allocator_type& __a = allocator_type())
      : _Base(__a, __n)
      { _M_fill_initialize(__value); }

      /**
       *  @brief  %Deque copy constructor.
       *  @param  __x  A %deque of identical element and allocator types.
       *
       *  The newly-created %deque uses a copy of the allocation object used
       *  by @a __x.
       */
      deque(const deque& __x)
      : _Base(_Alloc_traits::select_on_container_copy_construction(__x._M_get_Tp_allocator()),
	      __x.size())
      { cxx14::detail::container::__uninitialized_copy_a(__x.begin(), __x.end(), 
				    this->_M_impl._M_start,
				    _M_get_Tp_allocator()); }

      /// Copy constructor with alternative allocator
      deque(const deque& __x, const allocator_type& __a)
      : _Base(__a, __x.size())
      { cxx14::detail::container::__uninitialized_copy_a(__x.begin(), __x.end(),
				    this->_M_impl._M_start,
				    _M_get_Tp_allocator()); }


      /**
       *  @brief  Builds a %deque from a range.
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @param  __a  An allocator object.
       *
       *  Create a %deque consisting of copies of the elements from [__first,
       *  __last).
       *
       *  If the iterators are forward, bidirectional, or random-access, then
       *  this will call the elements' copy constructor N times (where N is
       *  distance(__first,__last)) and do no memory reallocation.  But if only
       *  input iterators are used, then this will do at most 2N calls to the
       *  copy constructor, and logN memory reallocations.
       */
      template<typename _InputIterator>
        deque(_InputIterator __first, _InputIterator __last,
	      const allocator_type& __a = allocator_type())
	: _Base(__a)
        {
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_initialize_dispatch(__first, __last, _Integral());
	}

      /**
       *  The dtor only erases the elements, and note that if the elements
       *  themselves are pointers, the pointed-to memory is not touched in any
       *  way.  Managing the pointer is the user's responsibility.
       */
      ~deque()
      { _M_destroy_data(begin(), end(), _M_get_Tp_allocator()); }

      /**
       *  @brief  %Deque assignment operator.
       *  @param  __x  A %deque of identical element and allocator types.
       *
       *  All the elements of @a x are copied, but unlike the copy constructor,
       *  the allocator object is not copied.
       */
      deque&
      operator=(const deque& __x);


      /**
       *  @brief  Assigns a given value to a %deque.
       *  @param  __n  Number of elements to be assigned.
       *  @param  __val  Value to be assigned.
       *
       *  This function fills a %deque with @a n copies of the given
       *  value.  Note that the assignment completely changes the
       *  %deque and that the resulting %deque's size is the same as
       *  the number of elements assigned.  Old data may be lost.
       */
      void
      assign(size_type __n, const value_type& __val)
      { _M_fill_assign(__n, __val); }

      /**
       *  @brief  Assigns a range to a %deque.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *
       *  This function fills a %deque with copies of the elements in the
       *  range [__first,__last).
       *
       *  Note that the assignment completely changes the %deque and that the
       *  resulting %deque's size is the same as the number of elements
       *  assigned.  Old data may be lost.
       */
      template<typename _InputIterator>
        void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_assign_dispatch(__first, __last, _Integral());
	}


      /// Get a copy of the memory allocation object.
      allocator_type
      get_allocator() const 
      { return _Base::get_allocator(); }

      // iterators
      /**
       *  Returns a read/write iterator that points to the first element in the
       *  %deque.  Iteration is done in ordinary element order.
       */
      iterator
      begin() 
      { return this->_M_impl._M_start; }

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %deque.  Iteration is done in ordinary element order.
       */
      const_iterator
      begin() const 
      { return this->_M_impl._M_start; }

      /**
       *  Returns a read/write iterator that points one past the last
       *  element in the %deque.  Iteration is done in ordinary
       *  element order.
       */
      iterator
      end() 
      { return this->_M_impl._M_finish; }

      /**
       *  Returns a read-only (constant) iterator that points one past
       *  the last element in the %deque.  Iteration is done in
       *  ordinary element order.
       */
      const_iterator
      end() const 
      { return this->_M_impl._M_finish; }

      /**
       *  Returns a read/write reverse iterator that points to the
       *  last element in the %deque.  Iteration is done in reverse
       *  element order.
       */
      reverse_iterator
      rbegin() 
      { return reverse_iterator(this->_M_impl._M_finish); }

      /**
       *  Returns a read-only (constant) reverse iterator that points
       *  to the last element in the %deque.  Iteration is done in
       *  reverse element order.
       */
      const_reverse_iterator
      rbegin() const 
      { return const_reverse_iterator(this->_M_impl._M_finish); }

      /**
       *  Returns a read/write reverse iterator that points to one
       *  before the first element in the %deque.  Iteration is done
       *  in reverse element order.
       */
      reverse_iterator
      rend() 
      { return reverse_iterator(this->_M_impl._M_start); }

      /**
       *  Returns a read-only (constant) reverse iterator that points
       *  to one before the first element in the %deque.  Iteration is
       *  done in reverse element order.
       */
      const_reverse_iterator
      rend() const 
      { return const_reverse_iterator(this->_M_impl._M_start); }


      // [23.2.1.2] capacity
      /**  Returns the number of elements in the %deque.  */
      size_type
      size() const 
      { return this->_M_impl._M_finish - this->_M_impl._M_start; }

      /**  Returns the size() of the largest possible %deque.  */
      size_type
      max_size() const 
      { return _Alloc_traits::max_size(_M_get_Tp_allocator()); }

      /**
       *  @brief  Resizes the %deque to the specified number of elements.
       *  @param  __new_size  Number of elements the %deque should contain.
       *  @param  __x  Data with which new elements should be populated.
       *
       *  This function will %resize the %deque to the specified
       *  number of elements.  If the number is smaller than the
       *  %deque's current size the %deque is truncated, otherwise the
       *  %deque is extended and new elements are populated with given
       *  data.
       */
      void
      resize(size_type __new_size)
      {
	const size_type __len = size();
	if (__new_size > __len)
	  _M_default_append(__new_size - __len);
	else if (__new_size < __len)
	  _M_erase_at_end(this->_M_impl._M_start
			  + difference_type(__new_size));
      }

      void
      resize(size_type __new_size, const value_type& __x)
      {
	const size_type __len = size();
	if (__new_size > __len)
	  insert(this->_M_impl._M_finish, __new_size - __len, __x);
	else if (__new_size < __len)
	  _M_erase_at_end(this->_M_impl._M_start
			  + difference_type(__new_size));
      }


      /**
       *  Returns true if the %deque is empty.  (Thus begin() would
       *  equal end().)
       */
      bool
      empty() const 
      { return this->_M_impl._M_finish == this->_M_impl._M_start; }

      // element access
      /**
       *  @brief Subscript access to the data contained in the %deque.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read/write reference to data.
       *
       *  This operator allows for easy, array-style, data access.
       *  Note that data access with this operator is unchecked and
       *  out_of_range lookups are not defined. (For checked lookups
       *  see at().)
       */
      reference
      operator[](size_type __n) 
      { return this->_M_impl._M_start[difference_type(__n)]; }

      /**
       *  @brief Subscript access to the data contained in the %deque.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read-only (constant) reference to data.
       *
       *  This operator allows for easy, array-style, data access.
       *  Note that data access with this operator is unchecked and
       *  out_of_range lookups are not defined. (For checked lookups
       *  see at().)
       */
      const_reference
      operator[](size_type __n) const 
      { return this->_M_impl._M_start[difference_type(__n)]; }

    protected:
      /// Safety check used only from at().
      void
      _M_range_check(size_type __n) const
      {
	if (__n >= this->size())
	  __deque_detail::__out_of_range_check("deque::_M_range_check: __n "
				       "(which is %zu)>= this->size() "
				       "(which is %zu)",
				   __n, this->size());
      }

    public:
      /**
       *  @brief  Provides access to the data contained in the %deque.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read/write reference to data.
       *  @throw  std::out_of_range  If @a __n is an invalid index.
       *
       *  This function provides for safer data access.  The parameter
       *  is first checked that it is in the range of the deque.  The
       *  function throws out_of_range if the check fails.
       */
      reference
      at(size_type __n)
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      /**
       *  @brief  Provides access to the data contained in the %deque.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read-only (constant) reference to data.
       *  @throw  std::out_of_range  If @a __n is an invalid index.
       *
       *  This function provides for safer data access.  The parameter is first
       *  checked that it is in the range of the deque.  The function throws
       *  out_of_range if the check fails.
       */
      const_reference
      at(size_type __n) const
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      /**
       *  Returns a read/write reference to the data at the first
       *  element of the %deque.
       */
      reference
      front() 
      { return *begin(); }

      /**
       *  Returns a read-only (constant) reference to the data at the first
       *  element of the %deque.
       */
      const_reference
      front() const 
      { return *begin(); }

      /**
       *  Returns a read/write reference to the data at the last element of the
       *  %deque.
       */
      reference
      back() 
      {
	iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }

      /**
       *  Returns a read-only (constant) reference to the data at the last
       *  element of the %deque.
       */
      const_reference
      back() const 
      {
	const_iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }


      // =====================================================================
      // C++98 适配：tag 移动语义 / C++14 定长 emplace / C++14 纯增接口
      // （GCC 6.4 源里这些成员位于 __cplusplus >= 201103L 分支，C++98 无法
      //  直接编译；按本库 move 模块约定改为 tag<T>/rvalue<T> 载体，emplace
      //  用 0~8 元定长重载 + allocator_traits::construct 就地构造。）
      // =====================================================================

      /** C++14 deque(deque&&) 的 C++98 载体形态：O(1) 接管源 map，源变为空。 */
      deque(const cxx14::tag<deque>& __x)
      : _Base(__x.get()._M_get_Tp_allocator(), 0)
      { this->_M_impl._M_swap_data(__x.get()._M_impl); }

      /** C++14 `deque(deque&&, const Allocator&)` 的 C++98 载体形态
       *  （契约 #54；A-R5-ALLOC-003 修复）。
       *
       *  C++14 [deque.cons] 语义：allocator 相等 → O(1) 接管源 map（源变
       *  空，元素构造 0 次）；不等 → 用传入的 `__a` 分配存储、逐元素
       *  move_if_noexcept 搬运后清空源（源节点由源 allocator 释放，禁止跨
       *  allocator deallocate 的 UB；move-only 元素经 tag 移动入口可用）。
       *  判据是运行期 allocator 相等性，不是编译期 is_always_equal 近似。
       *
       *  修复前：本构造函数缺失，`deque(cxx14::move(x), a)` 会经
       *  `deque(const deque&, const allocator_type&)` 的隐式转换（tag 先
       *  RVO 成临时 deque）落地 —— 等 allocator 下也逐元素拷贝、move-only
       *  元素不可用。 */
      deque(const cxx14::tag<deque>& __x, const allocator_type& __a)
      : _Base(__a, 0)
      {
	if (this->_M_get_Tp_allocator() == __x.get()._M_get_Tp_allocator())
	  {
	    // O(1)：只交换 map/start/finish（分配器实例相等，存储可安全易主）；
	    // 源拿到本对象刚分配的 map，恢复为空容器。
	    if (__x.get()._M_impl._M_map)
	      this->_M_impl._M_swap_data(__x.get()._M_impl);
	  }
	else
	  {
	    // 用**传入的** __a 分配存储，逐元素 move_if_noexcept 搬运。
	    // 注意用非 const iterator（tag::get() 返回 deque&，__x 是 const
	    // 载体但被标记对象可搬空）：const 左值会让 move_if_noexcept 降级
	    // 为拷贝，move-only 元素因此不可用。
	    try
	      {
		for (iterator __i = __x.get().begin();
		     __i != __x.get().end(); ++__i)
		  this->push_back(cxx14::move_if_noexcept(*__i));
	      }
	    catch (...)
	      {
		// 本对象（构造中）不会跑 ~deque()；先销毁已构造元素，节点/桶
		// 由 _Deque_base 析构回收，避免元素资源泄漏。
		this->_M_destroy_data(this->begin(), this->end(),
				      this->_M_get_Tp_allocator());
		throw;
	      }
	    __x.get().clear();
	  }
      }

      /** C++14 operator=(deque&&) 的 C++98 载体形态。
       *  分配器相等 → O(1) 窃取；不相等 → 逐元素 move_if_noexcept 到自身
       *  allocator（A-011 同族修复：避免跨 allocator deallocate 的 UB）。 */
      deque&
      operator=(const cxx14::tag<deque>& __x)
      {
	if (&__x.get() != this)
	  {
	    if (this->_M_get_Tp_allocator()
		== __x.get()._M_get_Tp_allocator())
	      {
		clear();
		this->swap(__x.get());
	      }
	    else
	      {
		clear();
		for (iterator __i = __x.get().begin();
		     __i != __x.get().end(); ++__i)
		  this->push_back(cxx14::move_if_noexcept(*__i));
		__x.get().clear();
	      }
	  }
	return *this;
      }

      /** C++14 cbegin()。 */
      const_iterator
      cbegin() const
      { return this->_M_impl._M_start; }

      /** C++14 cend()。 */
      const_iterator
      cend() const
      { return this->_M_impl._M_finish; }

      /** C++14 crbegin()。 */
      const_reverse_iterator
      crbegin() const
      { return const_reverse_iterator(this->_M_impl._M_finish); }

      /** C++14 crend()。 */
      const_reverse_iterator
      crend() const
      { return const_reverse_iterator(this->_M_impl._M_start); }

      /** C++11 shrink_to_fit（非绑定请求）的 C++98 等价实现。 */
      void
      shrink_to_fit()
      { _M_shrink_to_fit(); }

      /** C++14 insert(pos, value_type&&) 的载体形态。
       *  BUG-COMPOSITE-001：tag 命中移动/载体重载 —— 两端的插入复用
       *  push_front/push_back(tag)（就构造/移动），中间位置先 tag 构造临时
       *  对象（源被搬空，与 C++14 insert(pos, T&&) 的可观察语义一致），再按
       *  deque 文档化的拷贝语义搬运（deque 元素搬移为拷贝，见文件头）。 */
      iterator
      insert(const_iterator __position, const cxx14::tag<value_type>& __x)
      { return _M_insert_tag(__position._M_const_cast(), __x); }

      /** BUG-CONTAINER-001：C++14 insert(iterator, value_type&&) 的 C++98
       *  载体形态。C++98 的 insert(iterator, const value_type&) 与 C++14 的
       *  insert(const_iterator, const tag<value_type>&) 对 (iterator, tag<T>)
       *  实参各胜一项 -> 二义；补一个精确实参重载消解。 */
      iterator
      insert(iterator __position, const cxx14::tag<value_type>& __x)
      { return _M_insert_tag(__position, __x); }

      /** C++14 insert(iterator, ...) 的 const_iterator 重载。 */
      iterator
      insert(const_iterator __position, const value_type& __x)
      { return insert(__position._M_const_cast(), __x); }

      /** C++14 insert(const_iterator, size_type, const value_type&)：返回指向
          首个插入元素的迭代器（GCC 里该重载位于 __cplusplus >= 201103L 分支）。 */
      iterator
      insert(const_iterator __position, size_type __n, const value_type& __x)
      {
	difference_type __offset = __position - cbegin();
	_M_fill_insert(__position._M_const_cast(), __n, __x);
	return begin() + __offset;
      }

      /** C++14 insert(const_iterator, first, last)：返回指向首个插入元素的
          迭代器；C++14 的 _RequireInputIter 约束在 C++98 用整型分派等价实现。 */
      template<typename _InputIterator>
        iterator
        insert(const_iterator __position, _InputIterator __first,
	       _InputIterator __last)
        {
	  difference_type __offset = __position - cbegin();
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_insert_dispatch(__position._M_const_cast(), __first, __last,
			     _Integral());
	  return begin() + __offset;
	}

      /** C++14 erase(const_iterator)。 */
      iterator
      erase(const_iterator __position)
      { return _M_erase(__position._M_const_cast()); }

      /** C++14 erase(const_iterator, const_iterator)。 */
      iterator
      erase(const_iterator __first, const_iterator __last)
      { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

      /** C++14 push_front/push_back 的 tag 载体形态。
       *  BUG-COMPOSITE-001：tag 命中移动/载体重载（C++14 push_front(T&&) /
       *  push_back(T&&)）；T 无 tag 移动构造时退化为拷贝（等价 C++14 中
       *  T&& 绑定拷贝构造）。节点边界处的慢路径也直接就地构造，不经过临时
       *  对象拷贝。 */
      void
      push_front(const cxx14::tag<value_type>& __x)
      {
	if (this->_M_impl._M_start._M_cur != this->_M_impl._M_start._M_first)
	  {
	    __deque_detail::__construct_tag(this->_M_impl,
					    this->_M_impl._M_start._M_cur - 1,
					    __x);
	    --this->_M_impl._M_start._M_cur;
	  }
	else
	  _M_push_front_aux_ctor(
	      __deque_detail::__emplace_ctor_tag<_Tp_alloc_type, value_type>(
		  this->_M_get_Tp_allocator(), __x));
      }

      void
      push_back(const cxx14::tag<value_type>& __x)
      {
	if (this->_M_impl._M_finish._M_cur
	    != this->_M_impl._M_finish._M_last - 1)
	  {
	    __deque_detail::__construct_tag(this->_M_impl,
					    this->_M_impl._M_finish._M_cur,
					    __x);
	    ++this->_M_impl._M_finish._M_cur;
	  }
	else
	  _M_push_back_aux_ctor(
	      __deque_detail::__emplace_ctor_tag<_Tp_alloc_type, value_type>(
		  this->_M_get_Tp_allocator(), __x));
      }
      void
      emplace_back()
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor0<_Tp_alloc_type, value_type>(this->_M_get_Tp_allocator()));
          }
      }

      void
      emplace_front()
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor0<_Tp_alloc_type, value_type>(this->_M_get_Tp_allocator()));
          }
      }

      iterator
      emplace(const_iterator __position)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(); return begin(); }
        if (__p == end())
          { emplace_back(); return end() - 1; }
        value_type __x = value_type();
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1>
      void
      emplace_back(const _A1& __a1)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor1<_Tp_alloc_type, value_type, _A1>(this->_M_get_Tp_allocator(), __a1));
          }
      }

      template<typename _A1>
      void
      emplace_front(const _A1& __a1)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor1<_Tp_alloc_type, value_type, _A1>(this->_M_get_Tp_allocator(), __a1));
          }
      }

      template<typename _A1>
      iterator
      emplace(const_iterator __position, const _A1& __a1)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1); return begin(); }
        if (__p == end())
          { emplace_back(__a1); return end() - 1; }
        value_type __x(__a1);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2>
      void
      emplace_back(const _A1& __a1, const _A2& __a2)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor2<_Tp_alloc_type, value_type, _A1, _A2>(this->_M_get_Tp_allocator(), __a1, __a2));
          }
      }

      template<typename _A1, typename _A2>
      void
      emplace_front(const _A1& __a1, const _A2& __a2)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor2<_Tp_alloc_type, value_type, _A1, _A2>(this->_M_get_Tp_allocator(), __a1, __a2));
          }
      }

      template<typename _A1, typename _A2>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2); return end() - 1; }
        value_type __x(__a1, __a2);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor3<_Tp_alloc_type, value_type, _A1, _A2, _A3>(this->_M_get_Tp_allocator(), __a1, __a2, __a3));
          }
      }

      template<typename _A1, typename _A2, typename _A3>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor3<_Tp_alloc_type, value_type, _A1, _A2, _A3>(this->_M_get_Tp_allocator(), __a1, __a2, __a3));
          }
      }

      template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3); return end() - 1; }
        value_type __x(__a1, __a2, __a3);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor4<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor4<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor5<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor5<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor6<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5, _A6>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor6<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5, _A6>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor7<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor7<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6, __a7); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor8<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor8<_Tp_alloc_type, value_type, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
        return _M_insert_aux_value(__p, __x);
      }

      // [23.2.1.2] modifiers
      /**
       *  @brief  Add data to the front of the %deque.
       *  @param  __x  Data to be added.
       *
       *  This is a typical stack operation.  The function creates an
       *  element at the front of the %deque and assigns the given
       *  data to it.  Due to the nature of a %deque this operation
       *  can be done in constant time.
       */
      void
      push_front(const value_type& __x)
      {
	if (this->_M_impl._M_start._M_cur != this->_M_impl._M_start._M_first)
	  {
	    _Alloc_traits::construct(this->_M_impl,
	                             this->_M_impl._M_start._M_cur - 1,
	                             __x);
	    --this->_M_impl._M_start._M_cur;
	  }
	else
	  _M_push_front_aux(__x);
      }


      /**
       *  @brief  Add data to the end of the %deque.
       *  @param  __x  Data to be added.
       *
       *  This is a typical stack operation.  The function creates an
       *  element at the end of the %deque and assigns the given data
       *  to it.  Due to the nature of a %deque this operation can be
       *  done in constant time.
       */
      void
      push_back(const value_type& __x)
      {
	if (this->_M_impl._M_finish._M_cur
	    != this->_M_impl._M_finish._M_last - 1)
	  {
	    _Alloc_traits::construct(this->_M_impl,
	                             this->_M_impl._M_finish._M_cur, __x);
	    ++this->_M_impl._M_finish._M_cur;
	  }
	else
	  _M_push_back_aux(__x);
      }


      /**
       *  @brief  Removes first element.
       *
       *  This is a typical stack operation.  It shrinks the %deque by one.
       *
       *  Note that no data is returned, and if the first element's data is
       *  needed, it should be retrieved before pop_front() is called.
       */
      void
      pop_front() 
      {
	if (this->_M_impl._M_start._M_cur
	    != this->_M_impl._M_start._M_last - 1)
	  {
	    _Alloc_traits::destroy(this->_M_impl,
	                           this->_M_impl._M_start._M_cur);
	    ++this->_M_impl._M_start._M_cur;
	  }
	else
	  _M_pop_front_aux();
      }

      /**
       *  @brief  Removes last element.
       *
       *  This is a typical stack operation.  It shrinks the %deque by one.
       *
       *  Note that no data is returned, and if the last element's data is
       *  needed, it should be retrieved before pop_back() is called.
       */
      void
      pop_back() 
      {
	if (this->_M_impl._M_finish._M_cur
	    != this->_M_impl._M_finish._M_first)
	  {
	    --this->_M_impl._M_finish._M_cur;
	    _Alloc_traits::destroy(this->_M_impl,
	                           this->_M_impl._M_finish._M_cur);
	  }
	else
	  _M_pop_back_aux();
      }

      /**
       *  @brief  Inserts given value into %deque before specified iterator.
       *  @param  __position  An iterator into the %deque.
       *  @param  __x  Data to be inserted.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert a copy of the given value before the
       *  specified location.
       */
      iterator
      insert(iterator __position, const value_type& __x);


      /**
       *  @brief  Inserts a number of copies of given data into the %deque.
       *  @param  __position  An iterator into the %deque.
       *  @param  __n  Number of elements to be inserted.
       *  @param  __x  Data to be inserted.
       *
       *  This function will insert a specified number of copies of the given
       *  data before the location specified by @a __position.
       */
      iterator
      insert(iterator __position, size_type __n, const value_type& __x)
      {
	difference_type __offset = __position - begin();
	_M_fill_insert(__position, __n, __x);
	return begin() + __offset;
      }

      /**
       *  @brief  Inserts a range into the %deque.
       *  @param  __position  An iterator into the %deque.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *
       *  This function will insert copies of the data in the range
       *  [__first,__last) into the %deque before the location specified
       *  by @a __position.  This is known as <em>range insert</em>.
       */
      template<typename _InputIterator>
        iterator
        insert(iterator __position, _InputIterator __first,
	       _InputIterator __last)
        {
	  difference_type __offset = __position - begin();
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_insert_dispatch(__position, __first, __last, _Integral());
	  return begin() + __offset;
	}

      /**
       *  @brief  Remove element at given position.
       *  @param  __position  Iterator pointing to element to be erased.
       *  @return  An iterator pointing to the next element (or end()).
       *
       *  This function will erase the element at the given position and thus
       *  shorten the %deque by one.
       *
       *  The user is cautioned that
       *  this function only erases the element, and that if the element is
       *  itself a pointer, the pointed-to memory is not touched in any way.
       *  Managing the pointer is the user's responsibility.
       */
      iterator
      erase(iterator __position)
      { return _M_erase(__position._M_const_cast()); }

      /**
       *  @brief  Remove a range of elements.
       *  @param  __first  Iterator pointing to the first element to be erased.
       *  @param  __last  Iterator pointing to one past the last element to be
       *                erased.
       *  @return  An iterator pointing to the element pointed to by @a last
       *           prior to erasing (or end()).
       *
       *  This function will erase the elements in the range
       *  [__first,__last) and shorten the %deque accordingly.
       *
       *  The user is cautioned that
       *  this function only erases the elements, and that if the elements
       *  themselves are pointers, the pointed-to memory is not touched in any
       *  way.  Managing the pointer is the user's responsibility.
       */
      iterator
      erase(iterator __first, iterator __last)
      { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

      /**
       *  @brief  Swaps data with another %deque.
       *  @param  __x  A %deque of the same element and allocator types.
       *
       *  This exchanges the elements between two deques in constant time.
       *  (Four pointers, so it should be quite fast.)
       *  Note that the global ::std::swap() function is specialized such that
       *  ::std::swap(d1,d2) will feed to this function.
       */
      void
      swap(deque& __x) 
      {
	_M_impl._M_swap_data(__x._M_impl);
	__deque_detail::__alloc_on_swap(_M_get_Tp_allocator(),
				  __x._M_get_Tp_allocator());
      }

      /**
       *  Erases all the elements.  Note that this function only erases the
       *  elements, and that if the elements themselves are pointers, the
       *  pointed-to memory is not touched in any way.  Managing the pointer is
       *  the user's responsibility.
       */
      void
      clear() 
      { _M_erase_at_end(begin()); }

    protected:
      // Internal constructor functions follow.

      // called by the range constructor to implement [23.1.1]/9

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_initialize_dispatch(_Integer __n, _Integer __x, true_type)
        {
	  _M_initialize_map(static_cast<size_type>(__n));
	  _M_fill_initialize(__x);
	}

      // called by the range constructor to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			       false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_range_initialize(__first, __last, __deque_detail::__to_tag(_IterCategory()));
	}

      // called by the second initialize_dispatch above
      //@{
      /**
       *  @brief Fills the deque with whatever is in [first,last).
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @return   Nothing.
       *
       *  If the iterators are actually forward iterators (or better), then the
       *  memory layout can be done all at once.  Else we move forward using
       *  push_back on each value from the iterator.
       */
      template<typename _InputIterator>
        void
        _M_range_initialize(_InputIterator __first, _InputIterator __last,
			    cxx14::input_iterator_tag);

      // called by the second initialize_dispatch above
      template<typename _ForwardIterator>
        void
        _M_range_initialize(_ForwardIterator __first, _ForwardIterator __last,
			    cxx14::forward_iterator_tag);
      //@}

      /**
       *  @brief Fills the %deque with copies of value.
       *  @param  __value  Initial value.
       *  @return   Nothing.
       *  @pre _M_start and _M_finish have already been initialized,
       *  but none of the %deque's elements have yet been constructed.
       *
       *  This function is called only when the user provides an explicit size
       *  (with or without an explicit exemplar value).
       */
      void
      _M_fill_initialize(const value_type& __value);

      // called by deque(n)（GCC stl_deque.h 里位于 __cplusplus >= 201103L 分支）。
      void
      _M_default_initialize();


      // Internal assign functions follow.  The *_aux functions do the actual
      // assignment work for the range versions.

      // called by the range assign to implement [23.1.1]/9

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_assign_dispatch(_Integer __n, _Integer __val, true_type)
        { _M_fill_assign(__n, __val); }

      // called by the range assign to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			   false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_assign_aux(__first, __last, __deque_detail::__to_tag(_IterCategory()));
	}

      // called by the second assign_dispatch above
      template<typename _InputIterator>
        void
        _M_assign_aux(_InputIterator __first, _InputIterator __last,
		      cxx14::input_iterator_tag);

      // called by the second assign_dispatch above
      template<typename _ForwardIterator>
        void
        _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		      cxx14::forward_iterator_tag)
        {
	  const size_type __len = __deque_detail::__distance(__first, __last);
	  if (__len > size())
	    {
	      _ForwardIterator __mid = __first;
	      __deque_detail::__advance(__mid, size());
	      cxx14::copy(__first, __mid, begin());
	      insert(end(), __mid, __last);
	    }
	  else
	    _M_erase_at_end(cxx14::copy(__first, __last, begin()));
	}

      // Called by assign(n,t), and the range assign when it turns out
      // to be the same thing.
      void
      _M_fill_assign(size_type __n, const value_type& __val)
      {
	if (__n > size())
	  {
	    cxx14::fill(begin(), end(), __val);
	    insert(end(), __n - size(), __val);
	  }
	else
	  {
	    _M_erase_at_end(begin() + difference_type(__n));
	    cxx14::fill(begin(), end(), __val);
	  }
      }

      //@{
      /// Helper functions for push_* and pop_*.
      void _M_push_back_aux(const value_type&);

      void _M_push_front_aux(const value_type&);

      // XM-2 / BUG-COMPOSITE-001：节点边界处的就地构造版本（_Ctor 携带
      // 定长实参，等价 GCC 变参 _M_push_back_aux/_M_push_front_aux 的
      // std::forward 转发），不经过临时对象拷贝。
      template <typename _Ctor>
      void _M_push_back_aux_ctor(const _Ctor& __ctor);

      template <typename _Ctor>
      void _M_push_front_aux_ctor(const _Ctor& __ctor);

      void _M_pop_back_aux();

      void _M_pop_front_aux();
      //@}

      // Internal insert functions follow.  The *_aux functions do the actual
      // insertion work when all shortcuts fail.

      // called by the range insert to implement [23.1.1]/9

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_insert_dispatch(iterator __pos,
			   _Integer __n, _Integer __x, true_type)
        { _M_fill_insert(__pos, __n, __x); }

      // called by the range insert to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_insert_dispatch(iterator __pos,
			   _InputIterator __first, _InputIterator __last,
			   false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
          _M_range_insert_aux(__pos, __first, __last, __deque_detail::__to_tag(_IterCategory()));
	}

      // called by the second insert_dispatch above
      template<typename _InputIterator>
        void
        _M_range_insert_aux(iterator __pos, _InputIterator __first,
			    _InputIterator __last, cxx14::input_iterator_tag);

      // called by the second insert_dispatch above
      template<typename _ForwardIterator>
        void
        _M_range_insert_aux(iterator __pos, _ForwardIterator __first,
			    _ForwardIterator __last, cxx14::forward_iterator_tag);

      // Called by insert(p,n,x), and the range insert when it turns out to be
      // the same thing.  Can use fill functions in optimal situations,
      // otherwise passes off to insert_aux(p,n,x).
      void
      _M_fill_insert(iterator __pos, size_type __n, const value_type& __x);

      // called by insert(p,x)
      iterator
      _M_insert_aux(iterator __pos, const value_type& __x);

      // called by emplace(pos, args...) 的中间位置：__x 是独立临时对象（不
      // 引用容器元素），无需再拷贝一份；搬运后用 move_if_noexcept 赋值。
      iterator
      _M_insert_aux_value(iterator __pos, value_type& __x);

      // called by insert(p, tag)：tag 命中移动，中间位置先构造独立临时对象
      // 再走 _M_insert_aux_value（T 无 tag 移动构造时回退到拷贝入口）。
      iterator
      _M_insert_tag(iterator __pos, const cxx14::tag<value_type>& __x);

      iterator
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::true_type);

      iterator
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::false_type);

      // called by insert(p,n,x) via fill_insert
      void
      _M_insert_aux(iterator __pos, size_type __n, const value_type& __x);

      // called by range_insert_aux for forward iterators
      template<typename _ForwardIterator>
        void
        _M_insert_aux(iterator __pos,
		      _ForwardIterator __first, _ForwardIterator __last,
		      size_type __n);


      // Internal erase functions follow.

      void
      _M_destroy_data_aux(iterator __first, iterator __last);

      // Called by ~deque().
      // NB: Doesn't deallocate the nodes.
      template<typename _Alloc1>
        void
        _M_destroy_data(iterator __first, iterator __last, const _Alloc1&)
        { _M_destroy_data_aux(__first, __last); }

      void
      _M_destroy_data(iterator __first, iterator __last,
		      const cxx14::detail::container::allocator<_Tp>&)
      {
	if (!CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR(value_type))
	  _M_destroy_data_aux(__first, __last);
      }

      // Called by erase(q1, q2).
      void
      _M_erase_at_begin(iterator __pos)
      {
	_M_destroy_data(begin(), __pos, _M_get_Tp_allocator());
	_M_destroy_nodes(this->_M_impl._M_start._M_node, __pos._M_node);
	this->_M_impl._M_start = __pos;
      }

      // Called by erase(q1, q2), resize(), clear(), _M_assign_aux,
      // _M_fill_assign, operator=.
      void
      _M_erase_at_end(iterator __pos)
      {
	_M_destroy_data(__pos, end(), _M_get_Tp_allocator());
	_M_destroy_nodes(__pos._M_node + 1,
			 this->_M_impl._M_finish._M_node + 1);
	this->_M_impl._M_finish = __pos;
      }

      iterator
      _M_erase(iterator __pos);

      iterator
      _M_erase(iterator __first, iterator __last);


      //@{
      /// Memory-handling helpers for the previous internal insert functions.
      iterator
      _M_reserve_elements_at_front(size_type __n)
      {
	const size_type __vacancies = this->_M_impl._M_start._M_cur
	                              - this->_M_impl._M_start._M_first;
	if (__n > __vacancies)
	  _M_new_elements_at_front(__n - __vacancies);
	return this->_M_impl._M_start - difference_type(__n);
      }

      iterator
      _M_reserve_elements_at_back(size_type __n)
      {
	const size_type __vacancies = (this->_M_impl._M_finish._M_last
				       - this->_M_impl._M_finish._M_cur) - 1;
	if (__n > __vacancies)
	  _M_new_elements_at_back(__n - __vacancies);
	return this->_M_impl._M_finish + difference_type(__n);
      }

      void
      _M_new_elements_at_front(size_type __new_elements);

      void
      _M_new_elements_at_back(size_type __new_elements);
      //@}


      //@{
      /**
       *  @brief Memory-handling helpers for the major %map.
       *
       *  Makes sure the _M_map has space for new nodes.  Does not
       *  actually add the nodes.  Can invalidate _M_map pointers.
       *  (And consequently, %deque iterators.)
       */
      void
      _M_reserve_map_at_back(size_type __nodes_to_add = 1)
      {
	if (__nodes_to_add + 1 > this->_M_impl._M_map_size
	    - (this->_M_impl._M_finish._M_node - this->_M_impl._M_map))
	  _M_reallocate_map(__nodes_to_add, false);
      }

      void
      _M_reserve_map_at_front(size_type __nodes_to_add = 1)
      {
	if (__nodes_to_add > size_type(this->_M_impl._M_start._M_node
				       - this->_M_impl._M_map))
	  _M_reallocate_map(__nodes_to_add, true);
      }

      void
      _M_reallocate_map(size_type __nodes_to_add, bool __add_at_front);
      //@}

      // Called by resize(sz).
      void
      _M_default_append(size_type __n);

      bool
      _M_shrink_to_fit();

    };

#undef CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR


  /**
   *  @brief  Deque equality comparison.
   *  @param  __x  A %deque.
   *  @param  __y  A %deque of the same type as @a __x.
   *  @return  True iff the size and elements of the deques are equal.
   *
   *  This is an equivalence relation.  It is linear in the size of the
   *  deques.  Deques are considered equivalent if their sizes are equal,
   *  and if corresponding elements compare equal.
  */
  template<typename _Tp, typename _Alloc>
    inline bool
    operator==(const deque<_Tp, _Alloc>& __x,
                         const deque<_Tp, _Alloc>& __y)
    { return __x.size() == __y.size()
             && cxx14::equal(__x.begin(), __x.end(), __y.begin()); }

  /**
   *  @brief  Deque ordering relation.
   *  @param  __x  A %deque.
   *  @param  __y  A %deque of the same type as @a __x.
   *  @return  True iff @a x is lexicographically less than @a __y.
   *
   *  This is a total ordering relation.  It is linear in the size of the
   *  deques.  The elements must be comparable with @c <.
   *
   *  See cxx14::lexicographical_compare() for how the determination is made.
  */
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<(const deque<_Tp, _Alloc>& __x,
	      const deque<_Tp, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					  __y.begin(), __y.end()); }

  /// Based on operator==
  template<typename _Tp, typename _Alloc>
    inline bool
    operator!=(const deque<_Tp, _Alloc>& __x,
	       const deque<_Tp, _Alloc>& __y)
    { return !(__x == __y); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>(const deque<_Tp, _Alloc>& __x,
	      const deque<_Tp, _Alloc>& __y)
    { return __y < __x; }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<=(const deque<_Tp, _Alloc>& __x,
	       const deque<_Tp, _Alloc>& __y)
    { return !(__y < __x); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>=(const deque<_Tp, _Alloc>& __x,
	       const deque<_Tp, _Alloc>& __y)
    { return !(__x < __y); }

  /// See std::deque::swap().
  template<typename _Tp, typename _Alloc>
    inline void
    swap(deque<_Tp,_Alloc>& __x, deque<_Tp,_Alloc>& __y)
    
    { __x.swap(__y); }






  template <typename _Tp, typename _Alloc>
    deque<_Tp, _Alloc>&
    deque<_Tp, _Alloc>::
    operator=(const deque& __x)
    {
      if (&__x != this)
	{
	  const size_type __len = size();
	  if (__len >= __x.size())
	    _M_erase_at_end(cxx14::copy(__x.begin(), __x.end(),
				      this->_M_impl._M_start));
	  else
	    {
	      const_iterator __mid = __x.begin() + difference_type(__len);
	      cxx14::copy(__x.begin(), __mid, this->_M_impl._M_start);
	      insert(this->_M_impl._M_finish, __mid, __x.end());
	    }
	}
      return *this;
    }



  template <typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
    deque<_Tp, _Alloc>::
    insert(iterator __position, const value_type& __x)
    {
      if (__position._M_cur == this->_M_impl._M_start._M_cur)
	{
	  push_front(__x);
	  return this->_M_impl._M_start;
	}
      else if (__position._M_cur == this->_M_impl._M_finish._M_cur)
	{
	  push_back(__x);
	  iterator __tmp = this->_M_impl._M_finish;
	  --__tmp;
	  return __tmp;
	}
      else
	return _M_insert_aux(__position._M_const_cast(), __x);
   }

  template <typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
    deque<_Tp, _Alloc>::
    _M_erase(iterator __position)
    {
      iterator __next = __position;
      ++__next;
      const difference_type __index = __position - begin();
      // R1（BUG-COMPOSITE-001 残余）：GCC 6.4 此处用 _GLIBCXX_MOVE_BACKWARD3 /
      // _GLIBCXX_MOVE3 搬移剩余元素；C++98 用 __move_backward_a/__move_a（逐元素
      // move_if_noexcept 赋值：有 tag 移动赋值的元素真移动，否则回退拷贝），
      // 使 deque<unique_ptr> 的中间/首/尾 erase 可用。
      if (static_cast<size_type>(__index) < (size() >> 1))
	{
	  if (__position != begin())
	    __deque_detail::__move_backward_a(begin(), __position, __next);
	  pop_front();
	}
      else
	{
	  if (__next != end())
	    __deque_detail::__move_a(__next, end(), __position);
	  pop_back();
	}
      return begin() + __index;
    }

  template <typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
    deque<_Tp, _Alloc>::
    _M_erase(iterator __first, iterator __last)
    {
      if (__first == __last)
	return __first;
      else if (__first == begin() && __last == end())
	{
	  clear();
	  return end();
	}
      else
	{
	  const difference_type __n = __last - __first;
	  const difference_type __elems_before = __first - begin();
	  if (static_cast<size_type>(__elems_before) <= (size() - __n) / 2)
	    {
	      // R1：同 _M_erase(iterator)，逐元素 move_if_noexcept 搬移。
	      if (__first != begin())
		__deque_detail::__move_backward_a(begin(), __first, __last);
	      _M_erase_at_begin(begin() + __n);
	    }
	  else
	    {
	      if (__last != end())
		__deque_detail::__move_a(__last, end(), __first);
	      _M_erase_at_end(end() - __n);
	    }
	  return begin() + __elems_before;
	}
    }

  template <typename _Tp, class _Alloc>
    template <typename _InputIterator>
      void
      deque<_Tp, _Alloc>::
      _M_assign_aux(_InputIterator __first, _InputIterator __last,
		    cxx14::input_iterator_tag)
      {
        iterator __cur = begin();
        for (; __first != __last && __cur != end(); ++__cur, ++__first)
          *__cur = *__first;
        if (__first == __last)
          _M_erase_at_end(__cur);
        else
          insert(end(), __first, __last);
      }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_fill_insert(iterator __pos, size_type __n, const value_type& __x)
    {
      if (__pos._M_cur == this->_M_impl._M_start._M_cur)
	{
	  iterator __new_start = _M_reserve_elements_at_front(__n);
	  try
	    {
	      __deque_detail::__uninitialized_fill_a(__new_start, this->_M_impl._M_start,
					  __x, _M_get_Tp_allocator());
	      this->_M_impl._M_start = __new_start;
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(__new_start._M_node,
			       this->_M_impl._M_start._M_node);
	      throw;
	    }
	}
      else if (__pos._M_cur == this->_M_impl._M_finish._M_cur)
	{
	  iterator __new_finish = _M_reserve_elements_at_back(__n);
	  try
	    {
	      __deque_detail::__uninitialized_fill_a(this->_M_impl._M_finish,
					  __new_finish, __x,
					  _M_get_Tp_allocator());
	      this->_M_impl._M_finish = __new_finish;
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
	      throw;
	    }
	}
      else
        _M_insert_aux(__pos, __n, __x);
    }


  // Called by deque(n)（GCC deque.tcc 里位于 __cplusplus >= 201103L 分支）：
  // 逐节点默认构造元素；异常时销毁已构造区间并重抛（GCC 的 __uninitialized_
  // default_a + _Destroy 回滚逻辑）。
  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_default_initialize()
    {
      _Map_pointer __cur;
      try
        {
          for (__cur = this->_M_impl._M_start._M_node;
	       __cur < this->_M_impl._M_finish._M_node;
	       ++__cur)
            __deque_detail::__uninitialized_default_a(*__cur, *__cur + _S_buffer_size(),
					   _M_get_Tp_allocator());
          __deque_detail::__uninitialized_default_a(this->_M_impl._M_finish._M_first,
					 this->_M_impl._M_finish._M_cur,
					 _M_get_Tp_allocator());
        }
      catch(...)
        {
          __deque_detail::_Destroy(this->_M_impl._M_start, iterator(*__cur, __cur),
			_M_get_Tp_allocator());
          throw;
        }
    }

  // Called by resize(sz)：尾部就地默认构造 __n 个元素（GCC tcc 同名函数）。
  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_default_append(size_type __n)
    {
      if (__n)
	{
	  iterator __new_finish = _M_reserve_elements_at_back(__n);
	  try
	    {
	      __deque_detail::__uninitialized_default_a(this->_M_impl._M_finish,
					     __new_finish,
					     _M_get_Tp_allocator());
	      this->_M_impl._M_finish = __new_finish;
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
	      throw;
	    }
	}
    }

  // Called by shrink_to_fit()（GCC tcc 同名函数）：非绑定请求；前/后空闲容量
  // 不足一个节点时直接返回 false，否则拷贝到恰好 size 的容器后交换。
  template <typename _Tp, typename _Alloc>
    bool
    deque<_Tp, _Alloc>::
    _M_shrink_to_fit()
    {
      const difference_type __front_capacity
	= (this->_M_impl._M_start._M_cur - this->_M_impl._M_start._M_first);
      if (__front_capacity == 0)
	return false;

      const difference_type __back_capacity
	= (this->_M_impl._M_finish._M_last - this->_M_impl._M_finish._M_cur);
      if (__front_capacity + __back_capacity < difference_type(_S_buffer_size()))
	return false;

      return __deque_detail::__shrink_to_fit_aux<deque>::_S_do_it(*this);
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_fill_initialize(const value_type& __value)
    {
      _Map_pointer __cur;
      try
        {
          for (__cur = this->_M_impl._M_start._M_node;
	       __cur < this->_M_impl._M_finish._M_node;
	       ++__cur)
            __deque_detail::__uninitialized_fill_a(*__cur, *__cur + _S_buffer_size(),
					__value, _M_get_Tp_allocator());
          __deque_detail::__uninitialized_fill_a(this->_M_impl._M_finish._M_first,
				      this->_M_impl._M_finish._M_cur,
				      __value, _M_get_Tp_allocator());
        }
      catch(...)
        {
          __deque_detail::_Destroy(this->_M_impl._M_start, iterator(*__cur, __cur),
			_M_get_Tp_allocator());
          throw;
        }
    }

  template <typename _Tp, typename _Alloc>
    template <typename _InputIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_initialize(_InputIterator __first, _InputIterator __last,
                          cxx14::input_iterator_tag)
      {
        this->_M_initialize_map(0);
        try
          {
            for (; __first != __last; ++__first)
              push_back(*__first);
          }
        catch(...)
          {
            clear();
            throw;
          }
      }

  template <typename _Tp, typename _Alloc>
    template <typename _ForwardIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_initialize(_ForwardIterator __first, _ForwardIterator __last,
                          cxx14::forward_iterator_tag)
      {
        const size_type __n = __deque_detail::__distance(__first, __last);
        this->_M_initialize_map(__n);

        _Map_pointer __cur_node;
        try
          {
            for (__cur_node = this->_M_impl._M_start._M_node;
                 __cur_node < this->_M_impl._M_finish._M_node;
                 ++__cur_node)
	      {
		_ForwardIterator __mid = __first;
		__deque_detail::__advance(__mid, _S_buffer_size());
		cxx14::detail::container::__uninitialized_copy_a(__first, __mid, *__cur_node,
					    _M_get_Tp_allocator());
		__first = __mid;
	      }
            cxx14::detail::container::__uninitialized_copy_a(__first, __last,
					this->_M_impl._M_finish._M_first,
					_M_get_Tp_allocator());
          }
        catch(...)
          {
            __deque_detail::_Destroy(this->_M_impl._M_start,
			  iterator(*__cur_node, __cur_node),
			  _M_get_Tp_allocator());
            throw;
          }
      }

  // Called only if _M_impl._M_finish._M_cur == _M_impl._M_finish._M_last - 1.
  template<typename _Tp, typename _Alloc>
      void
      deque<_Tp, _Alloc>::
      _M_push_back_aux(const value_type& __t)
      {
	_M_reserve_map_at_back();
	*(this->_M_impl._M_finish._M_node + 1) = this->_M_allocate_node();
	try
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish._M_cur, __t);
	    this->_M_impl._M_finish._M_set_node(this->_M_impl._M_finish._M_node
						+ 1);
	    this->_M_impl._M_finish._M_cur = this->_M_impl._M_finish._M_first;
	  }
	catch(...)
	  {
	    _M_deallocate_node(*(this->_M_impl._M_finish._M_node + 1));
	    throw;
	  }
      }

  // XM-2 / BUG-COMPOSITE-001：_M_push_back_aux 的“就地构造”版本（GCC 6.4
  // 变参 _M_push_back_aux(args...) 的 C++98 等价）。新节点上直接由 __ctor
  // 构造元素，不先构造临时对象再拷贝 -> move-only 元素（unique_ptr 等）
  // 首次插入可用，emplace_back 慢路径不再多 1 次拷贝。
  template<typename _Tp, typename _Alloc>
    template<typename _Ctor>
      void
      deque<_Tp, _Alloc>::
      _M_push_back_aux_ctor(const _Ctor& __ctor)
      {
	_M_reserve_map_at_back();
	*(this->_M_impl._M_finish._M_node + 1) = this->_M_allocate_node();
	try
	  {
	    __ctor(this->_M_impl._M_finish._M_cur);
	    this->_M_impl._M_finish._M_set_node(this->_M_impl._M_finish._M_node
						+ 1);
	    this->_M_impl._M_finish._M_cur = this->_M_impl._M_finish._M_first;
	  }
	catch(...)
	  {
	    _M_deallocate_node(*(this->_M_impl._M_finish._M_node + 1));
	    throw;
	  }
      }

  // Called only if _M_impl._M_start._M_cur == _M_impl._M_start._M_first.
  template<typename _Tp, typename _Alloc>
      void
      deque<_Tp, _Alloc>::
      _M_push_front_aux(const value_type& __t)
      {
	_M_reserve_map_at_front();
	*(this->_M_impl._M_start._M_node - 1) = this->_M_allocate_node();
	try
	  {
	    this->_M_impl._M_start._M_set_node(this->_M_impl._M_start._M_node
					       - 1);
	    this->_M_impl._M_start._M_cur = this->_M_impl._M_start._M_last - 1;
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_start._M_cur, __t);
	  }
	catch(...)
	  {
	    ++this->_M_impl._M_start;
	    _M_deallocate_node(*(this->_M_impl._M_start._M_node - 1));
	    throw;
	  }
      }

  // XM-2 / BUG-COMPOSITE-001：_M_push_front_aux 的“就地构造”版本。
  template<typename _Tp, typename _Alloc>
    template<typename _Ctor>
      void
      deque<_Tp, _Alloc>::
      _M_push_front_aux_ctor(const _Ctor& __ctor)
      {
	_M_reserve_map_at_front();
	*(this->_M_impl._M_start._M_node - 1) = this->_M_allocate_node();
	try
	  {
	    this->_M_impl._M_start._M_set_node(this->_M_impl._M_start._M_node
					       - 1);
	    this->_M_impl._M_start._M_cur = this->_M_impl._M_start._M_last - 1;
	    __ctor(this->_M_impl._M_start._M_cur);
	  }
	catch(...)
	  {
	    ++this->_M_impl._M_start;
	    _M_deallocate_node(*(this->_M_impl._M_start._M_node - 1));
	    throw;
	  }
      }

  // Called only if _M_impl._M_finish._M_cur == _M_impl._M_finish._M_first.
  template <typename _Tp, typename _Alloc>
    void deque<_Tp, _Alloc>::
    _M_pop_back_aux()
    {
      _M_deallocate_node(this->_M_impl._M_finish._M_first);
      this->_M_impl._M_finish._M_set_node(this->_M_impl._M_finish._M_node - 1);
      this->_M_impl._M_finish._M_cur = this->_M_impl._M_finish._M_last - 1;
      _Alloc_traits::destroy(_M_get_Tp_allocator(),
			     this->_M_impl._M_finish._M_cur);
    }

  // Called only if _M_impl._M_start._M_cur == _M_impl._M_start._M_last - 1.
  // Note that if the deque has at least one element (a precondition for this
  // member function), and if
  //   _M_impl._M_start._M_cur == _M_impl._M_start._M_last,
  // then the deque must have at least two nodes.
  template <typename _Tp, typename _Alloc>
    void deque<_Tp, _Alloc>::
    _M_pop_front_aux()
    {
      _Alloc_traits::destroy(_M_get_Tp_allocator(),
			     this->_M_impl._M_start._M_cur);
      _M_deallocate_node(this->_M_impl._M_start._M_first);
      this->_M_impl._M_start._M_set_node(this->_M_impl._M_start._M_node + 1);
      this->_M_impl._M_start._M_cur = this->_M_impl._M_start._M_first;
    }

  template <typename _Tp, typename _Alloc>
    template <typename _InputIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_insert_aux(iterator __pos,
                          _InputIterator __first, _InputIterator __last,
                          cxx14::input_iterator_tag)
      { cxx14::copy(__first, __last, cxx14::inserter(*this, __pos)); }

  template <typename _Tp, typename _Alloc>
    template <typename _ForwardIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_insert_aux(iterator __pos,
                          _ForwardIterator __first, _ForwardIterator __last,
                          cxx14::forward_iterator_tag)
      {
        const size_type __n = __deque_detail::__distance(__first, __last);
        if (__pos._M_cur == this->_M_impl._M_start._M_cur)
	  {
	    iterator __new_start = _M_reserve_elements_at_front(__n);
	    try
	      {
		cxx14::detail::container::__uninitialized_copy_a(__first, __last, __new_start,
					    _M_get_Tp_allocator());
		this->_M_impl._M_start = __new_start;
	      }
	    catch(...)
	      {
		_M_destroy_nodes(__new_start._M_node,
				 this->_M_impl._M_start._M_node);
		throw;
	      }
	  }
        else if (__pos._M_cur == this->_M_impl._M_finish._M_cur)
	  {
	    iterator __new_finish = _M_reserve_elements_at_back(__n);
	    try
	      {
		cxx14::detail::container::__uninitialized_copy_a(__first, __last,
					    this->_M_impl._M_finish,
					    _M_get_Tp_allocator());
		this->_M_impl._M_finish = __new_finish;
	      }
	    catch(...)
	      {
		_M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
				 __new_finish._M_node + 1);
		throw;
	      }
	  }
        else
          _M_insert_aux(__pos, __first, __last, __n);
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_aux(iterator __pos, const value_type& __x)
      {
	value_type __x_copy = __x; // XXX copy
	return _M_insert_aux_value(__pos, __x_copy);
      }

  // XM-2 适配：待插入值由调用方保证是“独立对象”（不引用本容器元素），因此
  // 无需像 GCC 原文那样先拷贝一份 __x_copy；搬运（deque 文档化为拷贝语义）后
  // 用 move_if_noexcept 赋值（有 tag 移动赋值的元素真正搬移）。
  // 调用方：emplace(中间位置)（独立临时对象）、insert(p, tag)（tag 构造的
  // 独立临时对象）、_M_insert_aux（已先拷贝出 __x_copy）。
  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_aux_value(iterator __pos, value_type& __x)
      {
	difference_type __index = __pos - this->_M_impl._M_start;
	if (static_cast<size_type>(__index) < size() / 2)
	  {
	    push_front(cxx14::move_if_noexcept(front()));
	    iterator __front1 = this->_M_impl._M_start;
	    ++__front1;
	    iterator __front2 = __front1;
	    ++__front2;
	    __pos = this->_M_impl._M_start + __index;
	    iterator __pos1 = __pos;
	    ++__pos1;
	    __deque_detail::__move_a(__front2, __pos1, __front1);
	  }
	else
	  {
	    push_back(cxx14::move_if_noexcept(back()));
	    iterator __back1 = this->_M_impl._M_finish;
	    --__back1;
	    iterator __back2 = __back1;
	    --__back2;
	    __pos = this->_M_impl._M_start + __index;
	    __deque_detail::__move_backward_a(__pos, __back2, __back1);
	  }
	__deque_detail::__assign_arg(*__pos, cxx14::move_if_noexcept(__x));
	return __pos;
      }

  // BUG-COMPOSITE-001：insert(p, tag) 的中间位置实现。T 有 tag 移动构造时先
  // 用 tag 构造独立临时对象（源被搬到临时对象，与 C++14 insert(pos, T&&)
  // 一致），再走 _M_insert_aux_value；无 tag 移动构造时回退到拷贝入口
  // （_M_insert_aux 先拷贝，保证实参引用容器元素时也安全）。
  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_tag(iterator __pos, const cxx14::tag<value_type>& __x)
      {
	if (__pos == begin())
	  { push_front(__x); return begin(); }
	if (__pos == end())
	  { push_back(__x); return end() - 1; }
	return _M_insert_tag_impl(
	    __pos, __x,
	    cxx14::integral_constant<bool,
		cxx14::move_detail::has_tag_ctor<value_type>::value != 0>());
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::true_type)
      {
	value_type __tmp(__x); // tag 构造（源被搬空）
	return _M_insert_aux_value(__pos, __tmp);
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::false_type)
      { return _M_insert_aux(__pos, __x.get()); }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_insert_aux(iterator __pos, size_type __n, const value_type& __x)
    {
      const difference_type __elems_before = __pos - this->_M_impl._M_start;
      const size_type __length = this->size();
      value_type __x_copy = __x;
      if (__elems_before < difference_type(__length / 2))
	{
	  iterator __new_start = _M_reserve_elements_at_front(__n);
	  iterator __old_start = this->_M_impl._M_start;
	  __pos = this->_M_impl._M_start + __elems_before;
	  try
	    {
	      if (__elems_before >= difference_type(__n))
		{
		  iterator __start_n = (this->_M_impl._M_start
					+ difference_type(__n));
		  __deque_detail::__uninitialized_move_a(this->_M_impl._M_start,
					      __start_n, __new_start,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_start = __new_start;
		  cxx14::copy(__start_n, __pos, __old_start);
		  cxx14::fill(__pos - difference_type(__n), __pos, __x_copy);
		}
	      else
		{
		  __deque_detail::__uninitialized_move_fill(this->_M_impl._M_start,
						 __pos, __new_start,
						 this->_M_impl._M_start,
						 __x_copy,
						 _M_get_Tp_allocator());
		  this->_M_impl._M_start = __new_start;
		  cxx14::fill(__old_start, __pos, __x_copy);
		}
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(__new_start._M_node,
			       this->_M_impl._M_start._M_node);
	      throw;
	    }
	}
      else
	{
	  iterator __new_finish = _M_reserve_elements_at_back(__n);
	  iterator __old_finish = this->_M_impl._M_finish;
	  const difference_type __elems_after =
	    difference_type(__length) - __elems_before;
	  __pos = this->_M_impl._M_finish - __elems_after;
	  try
	    {
	      if (__elems_after > difference_type(__n))
		{
		  iterator __finish_n = (this->_M_impl._M_finish
					 - difference_type(__n));
		  __deque_detail::__uninitialized_move_a(__finish_n,
					      this->_M_impl._M_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::copy_backward(__pos, __finish_n, __old_finish);
		  cxx14::fill(__pos, __pos + difference_type(__n), __x_copy);
		}
	      else
		{
		  __deque_detail::__uninitialized_fill_move(this->_M_impl._M_finish,
						 __pos + difference_type(__n),
						 __x_copy, __pos,
						 this->_M_impl._M_finish,
						 _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::fill(__pos, __old_finish, __x_copy);
		}
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
	      throw;
	    }
	}
    }

  template <typename _Tp, typename _Alloc>
    template <typename _ForwardIterator>
      void
      deque<_Tp, _Alloc>::
      _M_insert_aux(iterator __pos,
                    _ForwardIterator __first, _ForwardIterator __last,
                    size_type __n)
      {
        const difference_type __elemsbefore = __pos - this->_M_impl._M_start;
        const size_type __length = size();
        if (static_cast<size_type>(__elemsbefore) < __length / 2)
	  {
	    iterator __new_start = _M_reserve_elements_at_front(__n);
	    iterator __old_start = this->_M_impl._M_start;
	    __pos = this->_M_impl._M_start + __elemsbefore;
	    try
	      {
		if (__elemsbefore >= difference_type(__n))
		  {
		    iterator __start_n = (this->_M_impl._M_start
					  + difference_type(__n));
		    __deque_detail::__uninitialized_move_a(this->_M_impl._M_start,
						__start_n, __new_start,
						_M_get_Tp_allocator());
		    this->_M_impl._M_start = __new_start;
		    cxx14::copy(__start_n, __pos, __old_start);
		    cxx14::copy(__first, __last, __pos - difference_type(__n));
		  }
		else
		  {
		    _ForwardIterator __mid = __first;
		    __deque_detail::__advance(__mid, difference_type(__n) - __elemsbefore);
		    __deque_detail::__uninitialized_move_copy(this->_M_impl._M_start,
						   __pos, __first, __mid,
						   __new_start,
						   _M_get_Tp_allocator());
		    this->_M_impl._M_start = __new_start;
		    cxx14::copy(__mid, __last, __old_start);
		  }
	      }
	    catch(...)
	      {
		_M_destroy_nodes(__new_start._M_node,
				 this->_M_impl._M_start._M_node);
		throw;
	      }
	  }
        else
        {
          iterator __new_finish = _M_reserve_elements_at_back(__n);
          iterator __old_finish = this->_M_impl._M_finish;
          const difference_type __elemsafter =
            difference_type(__length) - __elemsbefore;
          __pos = this->_M_impl._M_finish - __elemsafter;
          try
            {
              if (__elemsafter > difference_type(__n))
		{
		  iterator __finish_n = (this->_M_impl._M_finish
					 - difference_type(__n));
		  __deque_detail::__uninitialized_move_a(__finish_n,
					      this->_M_impl._M_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::copy_backward(__pos, __finish_n, __old_finish);
		  cxx14::copy(__first, __last, __pos);
		}
              else
		{
		  _ForwardIterator __mid = __first;
		  __deque_detail::__advance(__mid, __elemsafter);
		  __deque_detail::__uninitialized_copy_move(__mid, __last, __pos,
						 this->_M_impl._M_finish,
						 this->_M_impl._M_finish,
						 _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::copy(__first, __mid, __pos);
		}
            }
          catch(...)
            {
              _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
              throw;
            }
        }
      }

   template<typename _Tp, typename _Alloc>
     void
     deque<_Tp, _Alloc>::
     _M_destroy_data_aux(iterator __first, iterator __last)
     {
       for (_Map_pointer __node = __first._M_node + 1;
	    __node < __last._M_node; ++__node)
	 __deque_detail::_Destroy(*__node, *__node + _S_buffer_size(),
		       _M_get_Tp_allocator());

       if (__first._M_node != __last._M_node)
	 {
	   __deque_detail::_Destroy(__first._M_cur, __first._M_last,
			 _M_get_Tp_allocator());
	   __deque_detail::_Destroy(__last._M_first, __last._M_cur,
			 _M_get_Tp_allocator());
	 }
       else
	 __deque_detail::_Destroy(__first._M_cur, __last._M_cur,
		       _M_get_Tp_allocator());
     }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_new_elements_at_front(size_type __new_elems)
    {
      if (this->max_size() - this->size() < __new_elems)
	::cxx14::detail::container::__throw_length_error(
	    "deque::_M_new_elements_at_front");

      const size_type __new_nodes = ((__new_elems + _S_buffer_size() - 1)
				     / _S_buffer_size());
      _M_reserve_map_at_front(__new_nodes);
      size_type __i;
      try
        {
          for (__i = 1; __i <= __new_nodes; ++__i)
            *(this->_M_impl._M_start._M_node - __i) = this->_M_allocate_node();
        }
      catch(...)
        {
          for (size_type __j = 1; __j < __i; ++__j)
            _M_deallocate_node(*(this->_M_impl._M_start._M_node - __j));
          throw;
        }
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_new_elements_at_back(size_type __new_elems)
    {
      if (this->max_size() - this->size() < __new_elems)
	::cxx14::detail::container::__throw_length_error(
	    "deque::_M_new_elements_at_back");

      const size_type __new_nodes = ((__new_elems + _S_buffer_size() - 1)
				     / _S_buffer_size());
      _M_reserve_map_at_back(__new_nodes);
      size_type __i;
      try
        {
          for (__i = 1; __i <= __new_nodes; ++__i)
            *(this->_M_impl._M_finish._M_node + __i) = this->_M_allocate_node();
        }
      catch(...)
        {
          for (size_type __j = 1; __j < __i; ++__j)
            _M_deallocate_node(*(this->_M_impl._M_finish._M_node + __j));
          throw;
        }
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_reallocate_map(size_type __nodes_to_add, bool __add_at_front)
    {
      const size_type __old_num_nodes
	= this->_M_impl._M_finish._M_node - this->_M_impl._M_start._M_node + 1;
      const size_type __new_num_nodes = __old_num_nodes + __nodes_to_add;

      _Map_pointer __new_nstart;
      if (this->_M_impl._M_map_size > 2 * __new_num_nodes)
	{
	  __new_nstart = this->_M_impl._M_map + (this->_M_impl._M_map_size
					 - __new_num_nodes) / 2
	                 + (__add_at_front ? __nodes_to_add : 0);
	  if (__new_nstart < this->_M_impl._M_start._M_node)
	    cxx14::copy(this->_M_impl._M_start._M_node,
		      this->_M_impl._M_finish._M_node + 1,
		      __new_nstart);
	  else
	    cxx14::copy_backward(this->_M_impl._M_start._M_node,
			       this->_M_impl._M_finish._M_node + 1,
			       __new_nstart + __old_num_nodes);
	}
      else
	{
	  size_type __new_map_size = this->_M_impl._M_map_size
	                             + (cxx14::max)(this->_M_impl._M_map_size,
						__nodes_to_add) + 2;

	  _Map_pointer __new_map = this->_M_allocate_map(__new_map_size);
	  __new_nstart = __new_map + (__new_map_size - __new_num_nodes) / 2
	                 + (__add_at_front ? __nodes_to_add : 0);
	  cxx14::copy(this->_M_impl._M_start._M_node,
		    this->_M_impl._M_finish._M_node + 1,
		    __new_nstart);
	  _M_deallocate_map(this->_M_impl._M_map, this->_M_impl._M_map_size);

	  this->_M_impl._M_map = __new_map;
	  this->_M_impl._M_map_size = __new_map_size;
	}

      this->_M_impl._M_start._M_set_node(__new_nstart);
      this->_M_impl._M_finish._M_set_node(__new_nstart + __old_num_nodes - 1);
    }

  // Overload for deque::iterators, exploiting the "segmented-iterator
  // optimization".
  template<typename _Tp>
    void
    fill(const _Deque_iterator<_Tp, _Tp&, _Tp*>& __first,
	 const _Deque_iterator<_Tp, _Tp&, _Tp*>& __last, const _Tp& __value)
    {
      typedef typename _Deque_iterator<_Tp, _Tp&, _Tp*>::_Self _Self;

      for (typename _Self::_Map_pointer __node = __first._M_node + 1;
           __node < __last._M_node; ++__node)
	cxx14::fill(*__node, *__node + _Self::_S_buffer_size(), __value);

      if (__first._M_node != __last._M_node)
	{
	  cxx14::fill(__first._M_cur, __first._M_last, __value);
	  cxx14::fill(__last._M_first, __last._M_cur, __value);
	}
      else
	cxx14::fill(__first._M_cur, __last._M_cur, __value);
    }

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy(_Deque_iterator<_Tp, const _Tp&, const _Tp*> __first,
	 _Deque_iterator<_Tp, const _Tp&, const _Tp*> __last,
	 _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    {
      typedef typename _Deque_iterator<_Tp, _Tp&, _Tp*>::_Self _Self;
      typedef typename _Self::difference_type difference_type;

      difference_type __len = __last - __first;
      while (__len > 0)
	{
	  const difference_type __clen
	    = (cxx14::min)(__len, (cxx14::min)(__first._M_last - __first._M_cur,
				       __result._M_last - __result._M_cur));
	  cxx14::copy(__first._M_cur, __first._M_cur + __clen, __result._M_cur);
	  __first += __clen;
	  __result += __clen;
	  __len -= __clen;
	}
      return __result;
    }

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy_backward(_Deque_iterator<_Tp, const _Tp&, const _Tp*> __first,
		  _Deque_iterator<_Tp, const _Tp&, const _Tp*> __last,
		  _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    {
      typedef typename _Deque_iterator<_Tp, _Tp&, _Tp*>::_Self _Self;
      typedef typename _Self::difference_type difference_type;

      difference_type __len = __last - __first;
      while (__len > 0)
	{
	  difference_type __llen = __last._M_cur - __last._M_first;
	  _Tp* __lend = __last._M_cur;

	  difference_type __rlen = __result._M_cur - __result._M_first;
	  _Tp* __rend = __result._M_cur;

	  if (!__llen)
	    {
	      __llen = _Self::_S_buffer_size();
	      __lend = *(__last._M_node - 1) + __llen;
	    }
	  if (!__rlen)
	    {
	      __rlen = _Self::_S_buffer_size();
	      __rend = *(__result._M_node - 1) + __rlen;
	    }

	  const difference_type __clen = (cxx14::min)(__len,
						  (cxx14::min)(__llen, __rlen));
	  cxx14::copy_backward(__lend - __clen, __lend, __rend);
	  __last -= __clen;
	  __result -= __clen;
	  __len -= __clen;
	}
      return __result;
    }




} // namespace cxx14

#endif // _CXX14_CONTAINER_DEQUE_HPP
