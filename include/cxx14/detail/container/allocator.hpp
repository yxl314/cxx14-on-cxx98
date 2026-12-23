#ifndef CXX14_CONTAINER_ALLOCATOR_HPP
#define CXX14_CONTAINER_ALLOCATOR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/allocator.h>（third_party 只读参考），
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
//

// cxx14/detail/container/allocator.hpp —— 容器支撑层：分配器与 allocator_traits
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/allocator.h（std::allocator、
// allocator<void>、比较运算、__alloc_swap/__alloc_neq）、bits/alloc_traits.h
// （std::allocator_traits、__alloc_rebind）、ext/new_allocator.h（new_allocator）。
//
// 保真口径：GCC 原文的函数体/变量名/注释顺序逐字保留，只在 C++98 语法层面做最小
// 替换；无法保留的行随行标注 `cxx14 适配：<原因>（非 GCC 原文）`。审计口径见
// docs/cxx14差分-02-STL.md。
//
// C++98 改造约定（与全库一致）：
//   - namespace std → cxx14::detail::container（**刻意不放到 cxx14 顶层**：smart_ptr
//     cxx14 顶层的 cxx14::allocator 由 container 聚合头与 memory 模块统一
//     using 暴露，放本头会重复定义；冲突点见
//     docs/cxx14差分-02-STL.md §6）。
//   - 1.1.9：C++14 档（CXX14_TT_CXX11）的 construct/destroy 按 GCC 6.4 的 C++11+
//     分支实现为变参 construct(_Up*, _Args&&...) + 模板 destroy(_Up*)（引用实参
//     按值类别转发）；allocator_traits 的 construct 转发在 C++14 档同样变为单一
//     变参模板（见 __alloc_construct_ops）。C++98 档的变参 construct(...) → 0~8 元
//     固定重载，转发用 cxx14::variadic::construct<...>::in_place（引用实参由
//     construct_param 折叠）。
//   - noexcept / GCC 的 noexcept 宏 在 C++98 下落地为 CXX14_DETAIL_NOEXCEPT。
//   - C++17 从 std::allocator 删除的成员（address/construct/destroy/pointer/
//     reference）按 GCC 6.4 的 C++98 分支实现，故 new_allocator 保留它们；
//     allocator_traits 按 LWG2070 优先调用分配器成员 construct/destroy，缺失才回退
//     placement new / 直接析构（见 __alloc_construct_ops 的探测/分派）。

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>

#include <cxx14/detail/iterator/addressof.hpp>
#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

using ::std::size_t;
using ::std::ptrdiff_t;

// 兼容垫片：GCC 原文直接使用的内部设施（__addressof 来自 bits/move.h、
// __throw_bad_alloc 来自 bits/functexcept.h、std::swap）。本库把这些设施内联提供，
// 使 GCC 原文行可以原样保留；C++98 没有 std::__addressof/__throw_bad_alloc 名字
// （非 GCC 原文）。

// 唯一实现见 <detail/container/addressof.hpp>，这里只做薄转发（GCC 原文内部名
// 保持可用）。
template<typename _Tp>
  inline _Tp*
  __addressof(_Tp& __r) CXX14_DETAIL_NOEXCEPT
  {
    return ::cxx14::addressof(__r);
  }

// 扩展对齐（over-aligned）分配助手（C++98 的 ::operator new / malloc 只保证基础
// 对齐）。
//
// make_shared/allocate_shared 把用户对象就地放进控制块，控制块类型对齐等于用户
// 类型对齐；容器对 over-aligned 元素也有同样要求。只对 CXX14_ALIGNOF(_Tp) > 基础
// 对齐的类型走 malloc + 手工对齐路径，其它类型仍走原生 ::operator new / delete，
// 行为/开销不变。GCC 6.4 new_allocator 无该分支（非 GCC 原文）。
inline ::std::size_t
__aligned_default_align()
{ return CXX14_ALIGNOF(long double); }

inline void*
__aligned_alloc(::std::size_t __bytes, ::std::size_t __align)
{
  // cxx14 适配（非 GCC 原文）：先做上界检查。
  //   * C++ 对象大小不能超过 PTRDIFF_MAX，请求超过它必然无法满足，直接 bad_alloc
  //     （否则 n == max_size() 会把 ~SIZE_MAX 字节交给 malloc，在消毒器/大页分配器
  //     上表现为“分配上限中止”而不是 bad_alloc）；
  //   * __bytes 接近 SIZE_MAX 时 `__bytes + __align + sizeof(void*)` 会回绕成小值，
  //     malloc 得到过小缓冲区，下面写隐藏指针槽即堆越界。用 PTRDIFF_MAX 作上限、
  //     先判 __align 上界后，这两处减法都不会下溢，且请求不会回绕。
  const ::std::size_t __limit = static_cast< ::std::size_t>(
    (::std::numeric_limits< ::std::ptrdiff_t>::max)());
  if (__align > __limit - sizeof(void*)
      || __bytes > __limit - __align - sizeof(void*))
    __throw_bad_alloc();

  // 多要 __align 字节 + 一个指针槽：把原始 malloc 指针藏在返回地址前。
  void* __raw = ::std::malloc(__bytes + __align + sizeof(void*));
  if (__raw == 0)
    __throw_bad_alloc();
  ::std::size_t __p = reinterpret_cast< ::std::size_t>(__raw) + sizeof(void*);
  ::std::size_t __aligned = (__p + (__align - 1)) & ~(__align - 1);
  *reinterpret_cast<void**>(__aligned - sizeof(void*)) = __raw;
  return reinterpret_cast<void*>(__aligned);
}

inline void
__aligned_free(void* __p)
{ ::std::free(*reinterpret_cast<void**>(static_cast<char*>(__p) - sizeof(void*))); }

// new_allocator（GCC: ext/new_allocator.h，逐字保留；noexcept 宏 → CXX14_DETAIL_NOEXCEPT）

  template<typename _Tp>
    class new_allocator
    {
    public:
      typedef size_t     size_type;
      typedef ptrdiff_t  difference_type;
      typedef _Tp*       pointer;
      typedef const _Tp* const_pointer;
      typedef _Tp&       reference;
      typedef const _Tp& const_reference;
      typedef _Tp        value_type;

      template<typename _Tp1>
        struct rebind
        { typedef new_allocator<_Tp1> other; };

      // cxx14 适配：GCC 原文该 typedef 属 C++11 新增接口（std::true_type）；
      // 本库按 C++14 公开面语义在 C++98 下同样提供。
      // LWG 缺陷
      // 2103. propagate_on_container_move_assignment
      typedef cxx14::true_type propagate_on_container_move_assignment;

      new_allocator()
      CXX14_DETAIL_NOEXCEPT
      { }

      new_allocator(const new_allocator&)
      CXX14_DETAIL_NOEXCEPT
      { }

      // 拷贝赋值：保持**平凡（trivial）**，与 GCC 6.4 std::allocator 一致
      // （std::allocator 拷贝赋值平凡可赋值）。C++11+ 用 = default 显式默认化：
      // 既抑制 -Wdeprecated-copy（用户声明拷贝构造后隐式赋值被弃用），又保持
      // 平凡；C++98 不声明 → 隐式逐成员赋值，天然平凡。
      // （1.0.8 BUG-108-B-CORE-01 原以用户定义赋值消警；1.1.3 改为 = default
      //   恢复 triviality —— 无状态分配器，语义与隐式逐成员赋值一致。）
#if CXX14_TT_CXX11
      new_allocator&
      operator=(const new_allocator&) = default;
#endif

      template<typename _Tp1>
        new_allocator(const new_allocator<_Tp1>&)
	CXX14_DETAIL_NOEXCEPT
	{ }

      ~new_allocator()
      CXX14_DETAIL_NOEXCEPT
      { }

      pointer
      address(reference __x) const
      CXX14_DETAIL_NOEXCEPT
      { return ::cxx14::detail::container::__addressof(__x); }

      const_pointer
      address(const_reference __x) const
      CXX14_DETAIL_NOEXCEPT
      { return ::cxx14::detail::container::__addressof(__x); }

      // NB: __n is permitted to be 0.  The C++ standard says nothing
      // about what the return value is when __n == 0.
      pointer
      allocate(size_type __n, const void* = static_cast<const void*>(0))
      {
	if (__n > this->max_size())
	  __throw_bad_alloc();

	// cxx14 适配：扩展对齐类型走手工对齐分配（非 GCC 原文，见上方助手）。
	if (CXX14_ALIGNOF(_Tp) > ::cxx14::detail::container::__aligned_default_align())
	  return static_cast<_Tp*>(
	      ::cxx14::detail::container::__aligned_alloc(
		  __n * sizeof(_Tp), CXX14_ALIGNOF(_Tp)));

	return static_cast<_Tp*>(::operator new(__n * sizeof(_Tp)));
      }

      // __p is not permitted to be a null pointer.
      void
      deallocate(pointer __p, size_type)
      {
	// cxx14 适配：与 allocate 的扩展对齐分支对称（非 GCC 原文）。
	if (CXX14_ALIGNOF(_Tp) > ::cxx14::detail::container::__aligned_default_align())
	  ::cxx14::detail::container::__aligned_free(__p);
	else
	  ::operator delete(__p);
      }

      size_type
      max_size() const
      CXX14_DETAIL_NOEXCEPT
      {
	// cxx14 适配（非 GCC 原文）：over-aligned 类型经 __aligned_alloc 分配时额外
	// 需要 __align + sizeof(void*) 字节头部，max_size() 必须扣减该开销，否则
	// n == max_size() 时 __bytes + __align + sizeof(void*) 会回绕（返回过小缓冲区
	// 并堆越界）。非 over-aligned 类型保持 GCC 原文返回值 size_t(-1) / sizeof(_Tp)。
	if (CXX14_ALIGNOF(_Tp) > ::cxx14::detail::container::__aligned_default_align())
	  return (size_t(-1) - CXX14_ALIGNOF(_Tp) - sizeof(void*)) / sizeof(_Tp);
	return size_t(-1) / sizeof(_Tp);
      }

      // LWG 缺陷
      // 402. wrong new expression in [some_] allocator::construct
      //
      // 1.1.9 P0（allocator C++14 成员面）：GCC 6.4 的 C++11+ 分支
      // （ext/new_allocator.h 的 `#if __cplusplus >= 201103L` 段）把 construct
      // 改成变参模板、destroy 改成模板（实参按值类别完美转发，destroy(pDerived)
      // 调派生类析构）；C++14 的 std::allocator 直接继承这两行。本库 C++14 档
      // （CXX14_TT_CXX11）按 GCC 6.4 同步：0~N 元 construct 均可直调、move-only
      // 实参不再被降级为 const& 拷贝。C++98 档保留 GCC 6.4 C++98 分支的 1 元
      // construct(pointer, const _Tp&) + 模板保引用重载 + destroy(pointer) 载体
      // （契约 #6 / #10 的 C++98 边界）。
#if CXX14_TT_CXX11
      template<typename _Up, typename... _Args>
	void
	construct(_Up* __p, _Args&&... __args)
	{ ::new((void *)__p) _Up(static_cast<_Args&&>(__args)...); }

      template<typename _Up>
	void
	destroy(_Up* __p) { __p->~_Up(); }
#else
      void
      construct(pointer __p, const _Tp& __val)
      { ::new((void *)__p) _Tp(__val); }

      // cxx14 适配（C++14 std::allocator 语义，非 GCC 原文）：GCC 6.4 的 C++98
      // 分支只有上面的 1 元 `construct(pointer, const _Tp&)`；allocator_traits 的
      // 1 元钩子探测会认为它可用，于是 `make_shared<T>(x)`（x 可隐式转 T）走 "先
      // 物化临时 T 再拷贝"：对持有裸资源且隐式浅拷贝的类型，临时对象析构释放资源后
      // 控制块内副本悬空 → heap-use-after-free / double-free（C++14 的 construct 是
      // 就地构造，0 次拷贝）。这里补一个 1 元模板重载：实参按自身类型直接构造 _Up，
      // 扩展实参不再生成临时对象；传 T/const T& 时仍由非模板重载胜出（保持逐字语义）。
      // 2 元及以上由 variadic::construct 就地构造，无需另加重载。
      template<typename _Up, typename _A1>
	void
	construct(_Up* __p, const _A1& __a1)
	{ ::new((void *)__p) _Up(__a1); }

      // 保引用重载：目标构造函数形参为非 const 左值
      // 引用（T(int&)/T(volatile int&)）时，上面的 const _A1& 会剥掉引用；
      // 本模板按 _A1& 原样绑定并透传。const 左值/右值仍由上面的重载处理
      // （非 const 左值实参下模板与 const 重载都可行，模板偏序优先选本重载）。
      template<typename _Up, typename _A1>
	void
	construct(_Up* __p, _A1& __a1)
	{ ::new((void *)__p) _Up(__a1); }

      void
      destroy(pointer __p) { __p->~_Tp(); }
#endif
    };

  template<typename _Tp>
    inline bool
    operator==(const new_allocator<_Tp>&, const new_allocator<_Tp>&)
    { return true; }

  template<typename _Tp>
    inline bool
    operator!=(const new_allocator<_Tp>&, const new_allocator<_Tp>&)
    { return false; }


// __allocator_base（GCC: bits/c++allocator.h 的别名）
// cxx14 适配：C++98 无别名模板（`using __allocator_base = ...`），这里用一个
// 等价的中转基类；std::allocator 仍以 `public __allocator_base<_Tp>` 原文行
// 出现。（非 GCC 原文）
template<typename _Tp>
  class __allocator_base : public new_allocator<_Tp>
  {
  public:
    __allocator_base()
    CXX14_DETAIL_NOEXCEPT
    { }

    __allocator_base(const __allocator_base& __a)
    CXX14_DETAIL_NOEXCEPT
    : new_allocator<_Tp>(__a)
    { }

    // 拷贝赋值：保持平凡（同 new_allocator::operator= 的说明）。
#if CXX14_TT_CXX11
    __allocator_base&
    operator=(const __allocator_base&) = default;
#endif
  };

// allocator（GCC: bits/allocator.h 的 C++98 分支，逐字保留）
  /**
   * @brief  The @a standard allocator, as per [20.4].
   *
   *  See https://gcc.gnu.org/onlinedocs/libstdc++/manual/memory.html#std.util.memory.allocator
   *  for further details.
   *
   *  @tparam  _Tp  Type of allocated object.
   */
  template<typename _Tp>
    class allocator: public __allocator_base<_Tp>
    {
   public:
      typedef size_t     size_type;
      typedef ptrdiff_t  difference_type;
      typedef _Tp*       pointer;
      typedef const _Tp* const_pointer;
      typedef _Tp&       reference;
      typedef const _Tp& const_reference;
      typedef _Tp        value_type;

      template<typename _Tp1>
        struct rebind
        { typedef allocator<_Tp1> other; };

      // cxx14 适配：GCC 原文属 C++11 新增接口；C++98 下按 C++14 公开面语义
      // 同样提供。
      // LWG 缺陷
      // 2103. std::allocator propagate_on_container_move_assignment
      typedef cxx14::true_type propagate_on_container_move_assignment;

      typedef cxx14::true_type is_always_equal;

      allocator() CXX14_DETAIL_NOEXCEPT { }

      allocator(const allocator& __a) CXX14_DETAIL_NOEXCEPT
      : __allocator_base<_Tp>(__a) { }

      // 拷贝赋值：保持平凡（同 new_allocator::operator= 的说明）。
#if CXX14_TT_CXX11
      allocator&
      operator=(const allocator&) = default;
#endif

      template<typename _Tp1>
        allocator(const allocator<_Tp1>&) CXX14_DETAIL_NOEXCEPT { }

      ~allocator() CXX14_DETAIL_NOEXCEPT { }

      // Inherit everything else.
    };

  /// allocator<void> specialization.
  template<>
    class allocator<void>
    {
    public:
      typedef size_t      size_type;
      typedef ptrdiff_t   difference_type;
      typedef void*       pointer;
      typedef const void* const_pointer;
      typedef void        value_type;

      template<typename _Tp1>
        struct rebind
        { typedef allocator<_Tp1> other; };

      // cxx14 适配：GCC 原文属 C++11 新增接口；C++98 下按 C++14 公开面语义
      // 同样提供（allocator<void> 走通用 traits 主模板，成员缺失会让 pocma 回退成
      // false_type）。
      // LWG 缺陷
      // 2103. std::allocator propagate_on_container_move_assignment
      typedef cxx14::true_type propagate_on_container_move_assignment;

      typedef cxx14::true_type is_always_equal;
    };


  template<typename _T1, typename _T2>
    inline bool
    operator==(const allocator<_T1>&, const allocator<_T2>&)
    CXX14_DETAIL_NOEXCEPT
    { return true; }

  template<typename _Tp>
    inline bool
    operator==(const allocator<_Tp>&, const allocator<_Tp>&)
    CXX14_DETAIL_NOEXCEPT
    { return true; }

  template<typename _T1, typename _T2>
    inline bool
    operator!=(const allocator<_T1>&, const allocator<_T2>&)
    CXX14_DETAIL_NOEXCEPT
    { return false; }

  template<typename _Tp>
    inline bool
    operator!=(const allocator<_Tp>&, const allocator<_Tp>&)
    CXX14_DETAIL_NOEXCEPT
    { return false; }

  // To implement Option 3 of DR 431.
  // cxx14 适配：GCC 的默认实参用内建 `__is_empty(_Alloc)`；C++98 用
  // cxx14::is_empty<_Alloc>::value（等价，非 GCC 原文）。
  template<typename _Alloc, bool = cxx14::is_empty<_Alloc>::value>
    struct __alloc_swap
    { static void _S_do_it(_Alloc&, _Alloc&) CXX14_DETAIL_NOEXCEPT { } };

  template<typename _Alloc>
    struct __alloc_swap<_Alloc, false>
    {
      static void
      _S_do_it(_Alloc& __one, _Alloc& __two) CXX14_DETAIL_NOEXCEPT
      {
	// Precondition: swappable allocators.
	if (__one != __two)
	  ::std::swap(__one, __two);
      }
    };

  // Optimize for stateless allocators.
  // cxx14 适配：同上，内建 __is_empty → cxx14::is_empty（非 GCC 原文）。
  template<typename _Alloc, bool = cxx14::is_empty<_Alloc>::value>
    struct __alloc_neq
    {
      static bool
      _S_do_it(const _Alloc&, const _Alloc&)
      { return false; }
    };

  template<typename _Alloc>
    struct __alloc_neq<_Alloc, false>
    {
      static bool
      _S_do_it(const _Alloc& __one, const _Alloc& __two)
      { return __one != __two; }
    };

// propagate_on_container_* 与 select_on_container_copy_construction 探测
// （GCC 6.4: bits/alloc_traits.h 的 __allocator_traits_base::__pocca/__pocma/
// __pocs + __detected_or_t<false_type>、_S_select 的表达式 SFINAE）
//
// C++98 适配：GCC 用表达式 SFINAE（__void_t）探测分配器嵌套类型/成员函数，缺失
// 时回退 false_type / 原分配器；本库用 sizeof 重载探测 + bool 特化等价实现（与
// detail/memory/allocator_traits.hpp 同构；容器模块是 memory 的下层模块，不反向
// include，故此处保留一份最小探测，非 GCC 原文）。
// 三个传播判据（[container.requirements.general]/8/9/11）：POC-CA（拷贝赋值）、
// POC-MA（移动赋值）、POC-SW（swap）都按分配器嵌套类型分派；SOCCC 按分配器成员
// 函数分派（拷贝构造取分配器）。
template<typename _Alloc>
  struct __has_pocca
  {
    template<typename _A>
      static char _S_test(typename _A::propagate_on_container_copy_assignment*);
    template<typename _A>
      static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
  };

template<typename _Alloc, bool = __has_pocca<_Alloc>::value>
  struct __pocca_select
  { typedef cxx14::false_type type; };

template<typename _Alloc>
  struct __pocca_select<_Alloc, true>
  { typedef typename _Alloc::propagate_on_container_copy_assignment type; };

template<typename _Alloc>
  struct __has_pocma
  {
    template<typename _A>
      static char _S_test(typename _A::propagate_on_container_move_assignment*);
    template<typename _A>
      static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
  };

template<typename _Alloc, bool = __has_pocma<_Alloc>::value>
  struct __pocma_select
  { typedef cxx14::false_type type; };

template<typename _Alloc>
  struct __pocma_select<_Alloc, true>
  { typedef typename _Alloc::propagate_on_container_move_assignment type; };

template<typename _Alloc>
  struct __has_pocs
  {
    template<typename _A>
      static char _S_test(typename _A::propagate_on_container_swap*);
    template<typename _A>
      static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
  };

template<typename _Alloc, bool = __has_pocs<_Alloc>::value>
  struct __pocs_select
  { typedef cxx14::false_type type; };

template<typename _Alloc>
  struct __pocs_select<_Alloc, true>
  { typedef typename _Alloc::propagate_on_container_swap type; };

// GCC: select_on_container_copy_construction 的成员钩子探测（表达式 SFINAE 探测
// const _Alloc& 上的 a.select_on_container_copy_construction() 是否良构）。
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

// __alloc_rebind（GCC 6.4: bits/alloc_traits.h 的
// __allocator_traits_base::__rebind / __alloc_rebind<A,U>）
//
// GCC 6.4（C++11/14）语义（[allocator.requirements] Note A）：
//   1) Alloc 有嵌套 `template rebind<U>::other` 时用它的 other；
//   2) 否则若 Alloc 是类模板实例化 Alloc<T, Args...>，用 Alloc<U, Args...>；
//   3) 两者都不可用则无默认（使用处硬错误）。
// C++98 适配：别名模板 → traits 结构 + ::type；成员探测用 sizeof 重载 +
// bool 偏特化（非 GCC 原文）。C++98 无变参模板，第 2 分支按全库 0~8 变参
// 口径展开为 1~8 个「类型模板形参」的模板模板形参偏特化；含非类型形参或
// 超过 8 个类型形参的类模板实例不兜底（与 GCC「no default is provided」
// 对无法匹配者的行为一致：使用处硬错误）。
namespace alloc_rebind_detail
{

// 探测嵌套 rebind<_Up>::other 是否存在（GCC: __void_t<typename ...>）
template<typename _Alloc, typename _Up>
  struct __has_rebind
  {
    template<typename _A, typename _U>
      static char _S_test(typename _A::template rebind<_U>::other*);
    template<typename _A, typename _U>
      static char (&_S_test(...))[2];
    // cxx14 适配：探测实参必须是**字面量 0**（空指针常量，可转换到任意指针类型）。
    // 原写法 `(_Alloc*)0` 是带类型的空指针，无法转换到 rebind<_U>::other*，
    // 会使首个重载永远落选 → __has_rebind 恒为 false → 所有分配器都走 Note A
    // 兜底，对「模板第二参不是类型的分配器」（如 GCC testsuite 的
    // tracker_allocator<T, Alloc>）会构造出非法类型。
    enum { value = sizeof(_S_test<_Alloc, _Up>(0)) == 1 };
  };

// 有嵌套 rebind → true 分支；无嵌套 rebind → 由下方 Note A 兜底偏特化接管。
template<typename _Alloc, typename _Up,
	 bool = __has_rebind<_Alloc, _Up>::value>
  struct __alloc_rebind_impl
  { };

template<typename _Alloc, typename _Up>
  struct __alloc_rebind_impl<_Alloc, _Up, true>
  { typedef typename _Alloc::template rebind<_Up>::other type; };

template<template<typename> class _Tmpl, typename _Tp, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp>, _Up, false>
  { typedef _Tmpl<_Up> type; };

template<template<typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1>, _Up, false>
  { typedef _Tmpl<_Up, _A1> type; };

template<template<typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2> type; };

template<template<typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3> type; };

template<template<typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4> type; };

template<template<typename, typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4, _A5>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4, _A5> type; };

template<template<typename, typename, typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4, _A5, _A6>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4, _A5, _A6> type; };

template<template<typename, typename, typename, typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4, _A5, _A6, _A7>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7> type; };

} // namespace alloc_rebind_detail

template<typename _Alloc, typename _Up>
  struct __alloc_rebind : alloc_rebind_detail::__alloc_rebind_impl<_Alloc, _Up>
  { };


// cxx14 适配（LWG2070 分派）：construct/destroy 转发家族。
//
// 1.1.9 P0：C++14 档（CXX14_TT_CXX11）用单一变参 construct(_Alloc&, _Up*,
// _Args&&...) 按实参值类别转发（分配器有变参成员钩子则转发之、否则 placement new；
// 右值/move-only 不再绑定 const& 拷贝），destroy 用模板；C++98 档保留 0~8 元固定
// 重载家族（在 1~8 元 const 引用重载之后、非 const 左值重载之前，C++14 档不含）。
//
// 容器子集 traits（本文件 allocator_traits）与完整版 traits
// （detail/memory/allocator_traits.hpp）的 pointer/size/传播探测不同，保持两个实体；
// construct/destroy 与 traits 类型无关，抽到本无状态基类共享，避免两份逐字重复漂移。
//
// 分派规则（LWG2070 / allocator_traits 语义）：
//   * 分配器有成员 construct(args...) / destroy(p) 时优先调用（允许分配器
//     自定义构造/析构，例如 friend 分配器访问私有析构——allocate_shared 依赖
//     这条路径）；
//   * 没有对应成员时回退 placement new / 直接调用析构函数。
// C++98 无表达式 SFINAE：探测用“形参类型中的 sizeof 表达式 + 省略号兜底”
// （GCC/Clang 的 C++98 模式验证）；MSVC 的 C++14 模式对形参类型表达式
// SFINAE 行为不同，改用 decltype 尾置返回类型探测（与 move/move.hpp 同一
// 适配口径）。C++98 无变参模板，故 0~8 元各一个探测/分派结构。
template<typename _Alloc, typename _Tp>
  struct __alloc_has_construct0
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T>
      static auto
      _S_test(_A* __a, _T* __p, ...) -> decltype((__a->construct(__p), char()));
#else
    template<typename _A, typename _T>
      static char
      _S_test(_A* __a, _T* __p,
              char (*)[sizeof((__a->construct(__p), 0))]);
#endif
    template<typename _A, typename _T>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp>((_Alloc*)0, (_Tp*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1>
  struct __alloc_has_construct1
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, ...) -> decltype((__a->construct(__p, *__b1), char()));
#else
    template<typename _A, typename _T, typename _B1>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1,
              char (*)[sizeof((__a->construct(__p, *__b1), 0))]);
#endif
    template<typename _A, typename _T, typename _B1>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1>((_Alloc*)0, (_Tp*)0, (_A1*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2>
  struct __alloc_has_construct2
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, ...) -> decltype((__a->construct(__p, *__b1, *__b2), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3>
  struct __alloc_has_construct3
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
  struct __alloc_has_construct4
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  struct __alloc_has_construct5
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  struct __alloc_has_construct6
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5, _A6>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, (_A6*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  struct __alloc_has_construct7
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5, _A6, _A7>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, (_A6*)0, (_A7*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  struct __alloc_has_construct8
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7, typename _B8>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7, _B8* __b8, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7, *__b8), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7, typename _B8>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7, _B8* __b8,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7, *__b8), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7, typename _B8>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, (_A6*)0, (_A7*)0, (_A8*)0, 0)) == 1
    };
  };

// 右值模拟（cxx14::tag<T>）不能交给 C++98 复制型 construct 成员：复制构造
// 在 body 里才实例化，对 move-only 类型会硬错误。tag 实参一律回退
// variadic::construct（按 tag 走移动构造），与 C++14 语义一致。
template <typename _Tp>
  struct __alloc_is_move_tag : public cxx14::false_type
  {
  };

template <typename _Tp>
  struct __alloc_is_move_tag<cxx14::tag<_Tp> > : public cxx14::true_type
  {
  };

// 保引用分派用：const tag<T> 左值在 _A1& 形参下会推导出 const tag<T>，
// 需要剥离 cv 后仍识别为 move tag，避免把 tag 交给复制型 construct 成员。
template <typename _Tp>
  struct __alloc_is_move_tag<const _Tp> : public __alloc_is_move_tag<_Tp>
  {
  };

template<typename _Alloc, typename _Tp>
  struct __alloc_has_destroy
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T>
      static auto
      _S_test(_A* __a, _T* __p, ...) -> decltype((__a->destroy(__p), char()));
#else
    template<typename _A, typename _T>
      static char
      _S_test(_A* __a, _T* __p,
              char (*)[sizeof((__a->destroy(__p), 0))]);
#endif
    template<typename _A, typename _T>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp>((_Alloc*)0, (_Tp*)0, 0)) == 1
    };
  };


#if CXX14_COMPILER_MSVC
/* C4180 说明：标准 [dcl.fct]/7 规定函数类型上的 cv 限定被忽略（合法）；
 * MSVC /W4 仍对此给信息性告警。本段模板按标准显式支持函数类型实参，
 * 故定点抑制（仅 MSVC、仅本段，非全局关告警）。 */
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template<typename _Alloc, typename _Up, bool = __alloc_has_construct0<_Alloc, _Up>::value>
  struct __alloc_construct_dispatch0
  {
    static void
    _S_do(_Alloc& __a, _Up* __p)
    { __a.construct(__p); }
  };

template<typename _Alloc, typename _Up>
  struct __alloc_construct_dispatch0<_Alloc, _Up, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p)
    { ::new (const_cast<void *>(static_cast<const void *>(__p))) _Up(); }
  };

template<typename _Alloc, typename _Up, typename _A1, bool = __alloc_has_construct1<_Alloc, _Up, _A1>::value && !__alloc_is_move_tag<_A1>::value>
  struct __alloc_construct_dispatch1
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1)
    { __a.construct(__p, __a1); }
  };

template<typename _Alloc, typename _Up, typename _A1>
  struct __alloc_construct_dispatch1<_Alloc, _Up, _A1, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_1(_A1)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, bool = __alloc_has_construct2<_Alloc, _Up, _A1, _A2>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value>
  struct __alloc_construct_dispatch2
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2)
    { __a.construct(__p, __a1, __a2); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2>
  struct __alloc_construct_dispatch2<_Alloc, _Up, _A1, _A2, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_2(_A1, _A2)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, bool = __alloc_has_construct3<_Alloc, _Up, _A1, _A2, _A3>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value>
  struct __alloc_construct_dispatch3
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3)
    { __a.construct(__p, __a1, __a2, __a3); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3>
  struct __alloc_construct_dispatch3<_Alloc, _Up, _A1, _A2, _A3, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_3(_A1, _A2, _A3)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, bool = __alloc_has_construct4<_Alloc, _Up, _A1, _A2, _A3, _A4>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value>
  struct __alloc_construct_dispatch4
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
    { __a.construct(__p, __a1, __a2, __a3, __a4); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4>
  struct __alloc_construct_dispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_4(_A1, _A2, _A3, _A4)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, bool = __alloc_has_construct5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value>
  struct __alloc_construct_dispatch5
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  struct __alloc_construct_dispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, bool = __alloc_has_construct6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value>
  struct __alloc_construct_dispatch6
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  struct __alloc_construct_dispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_6(_A1, _A2, _A3, _A4, _A5, _A6)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, bool = __alloc_has_construct7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value>
  struct __alloc_construct_dispatch7
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  struct __alloc_construct_dispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, bool = __alloc_has_construct8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value && !__alloc_is_move_tag<_A8>::value>
  struct __alloc_construct_dispatch8
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  struct __alloc_construct_dispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
    }
  };

// 保引用分派（非 GCC 原文）：allocator_traits::construct
// 在 C++14 是完美转发；C++98 载体用固定元数重载，原实参 `const _A1&` 会把
// 非 const 左值引用剥掉，导致目标构造函数为 `T(int&)` / `T(volatile int&)`
// 时编译失败（std::allocator_traits 正常）。下面每元数增加一套 `_A1&` 分派：
//  * 有 construct 成员时原样按非 const 左值引用转发；
//  * 无 construct 成员时交给 variadic::construct，typelist 元素带引用
//    （construct_param<A&> 已有特化，引用原样进目标构造函数）。
// 实参含 cxx14::tag<T> 时不上本路径（保持 move 载体经 const tag& 透传的
// 既有语义），由 __alloc_construct_ops 重载的 enable_if 排除。
template<typename _Alloc, typename _Up, typename _A1,
	 bool = __alloc_has_construct1<_Alloc, _Up, _A1>::value>
  struct __alloc_construct_refdispatch1
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1)
    { __a.construct(__p, __a1); }
  };

template<typename _Alloc, typename _Up, typename _A1>
  struct __alloc_construct_refdispatch1<_Alloc, _Up, _A1, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_1(_A1&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2,
	 bool = __alloc_has_construct2<_Alloc, _Up, _A1, _A2>::value>
  struct __alloc_construct_refdispatch2
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2)
    { __a.construct(__p, __a1, __a2); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2>
  struct __alloc_construct_refdispatch2<_Alloc, _Up, _A1, _A2, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_2(_A1&, _A2&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3,
	 bool = __alloc_has_construct3<_Alloc, _Up, _A1, _A2, _A3>::value>
  struct __alloc_construct_refdispatch3
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3)
    { __a.construct(__p, __a1, __a2, __a3); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3>
  struct __alloc_construct_refdispatch3<_Alloc, _Up, _A1, _A2, _A3, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_3(_A1&, _A2&, _A3&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4,
	 bool = __alloc_has_construct4<_Alloc, _Up, _A1, _A2, _A3, _A4>::value>
  struct __alloc_construct_refdispatch4
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
    { __a.construct(__p, __a1, __a2, __a3, __a4); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4>
  struct __alloc_construct_refdispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_4(_A1&, _A2&, _A3&, _A4&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,
	 bool = __alloc_has_construct5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5>::value>
  struct __alloc_construct_refdispatch5
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  struct __alloc_construct_refdispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_5(_A1&, _A2&, _A3&, _A4&, _A5&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6,
	 bool = __alloc_has_construct6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6>::value>
  struct __alloc_construct_refdispatch6
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  struct __alloc_construct_refdispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_6(_A1&, _A2&, _A3&, _A4&, _A5&, _A6&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7,
	 bool = __alloc_has_construct7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value>
  struct __alloc_construct_refdispatch7
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  struct __alloc_construct_refdispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_7(_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8,
	 bool = __alloc_has_construct8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value>
  struct __alloc_construct_refdispatch8
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  struct __alloc_construct_refdispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_8(_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
    }
  };

#if CXX14_COMPILER_MSVC
# pragma warning(pop)
#endif

template<typename _Alloc, typename _Up, bool = __alloc_has_destroy<_Alloc, _Up>::value>
  struct __alloc_destroy_dispatch
  {
    static void
    _S_do(_Alloc& __a, _Up* __p)
    { __a.destroy(__p); }
  };

template<typename _Alloc, typename _Up>
  struct __alloc_destroy_dispatch<_Alloc, _Up, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p)
    { __p->~_Up(); }
  };

#if CXX14_TT_CXX11
// 1.1.9 P0（construct 转发）：C++14 档的 allocator_traits::construct 按 GCC 6.4
// allocator_traits::_S_construct 语义实现（bits/alloc_traits.h 的 __construct_helper /
// _S_construct）：实参按值类别完美转发；以同样的右值/左值形态探测分配器成员
// construct（LWG2070），可调用则优先调成员，否则就地 placement new。C++98 档无
// 变参模板，继续用上方 0~8 元定长分派与 variadic::construct 载体（契约 #21 的
// C++98 边界）。探测按 `_Args&&` 形态而非 `*__b` 左值形态，既避免把只接受左值的
// 成员误判为可调用，也避免只接受右值的成员被漏判（GCC 6.4 用 declval<_Args>()）。
// 探测采用表达式 SFINAE 的 decltype 尾置返回形式（C++11+ 全编译器一致）：
// 成员 construct 以 `_Args&&` 形态探测，与调用点 `static_cast<_Args&&>(__args)`
// 完全同形。1.1.9 实现注意：原先“形参类型 sizeof + 省略号”的探测把 `_B*... __b`
// 放在非末尾参数位，Clang 对显式模板实参下的非末尾函数形参包判定为不可用 →
// 探测恒为 false，成员钩子被跳过（静默退化为 placement new）。改用 decltype
// 后两编译器探测结果一致（自定义转发分配器钩子计数实测 g++/clang++ 均为 3）。
template<typename _Alloc, typename _Tp, typename... _Args>
  struct __alloc_has_construct_fwd
  {
    template<typename _A, typename _T, typename... _B>
      static auto
      _S_test(int) -> decltype(
	  (static_cast<_A*>(0)->construct(static_cast<_T*>(0),
		static_cast<_Args&&>(*static_cast<_B*>(0))...),
	   char()));
    template<typename _A, typename _T, typename... _B>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, typename cxx14::remove_reference<_Args>::type...>(0)) == 1
    };
  };

template<typename _Alloc, typename _Up, bool, typename... _Args>
  struct __alloc_construct_fwd_impl;

template<typename _Alloc, typename _Up, typename... _Args>
  struct __alloc_construct_fwd_impl<_Alloc, _Up, true, _Args...>
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _Args&&... __args)
    { __a.construct(__p, static_cast<_Args&&>(__args)...); }
  };

template<typename _Alloc, typename _Up, typename... _Args>
  struct __alloc_construct_fwd_impl<_Alloc, _Up, false, _Args...>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _Args&&... __args)
    {
      ::new (const_cast<void *>(static_cast<const void *>(__p)))
	_Up(static_cast<_Args&&>(__args)...);
    }
  };

template<typename _Alloc, typename _Up, typename... _Args>
  struct __alloc_construct_fwd
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _Args&&... __args)
    {
      __alloc_construct_fwd_impl<_Alloc, _Up,
	  __alloc_has_construct_fwd<_Alloc, _Up, _Args...>::value,
	  _Args...>::_S_do(__a, __p, static_cast<_Args&&>(__args)...);
    }
  };
#endif

template<typename _Alloc>
  struct __alloc_construct_ops
  {
#if CXX14_TT_CXX11
    // C++14 档：单一变参完美转发入口（GCC 6.4 _S_construct 同构）。0 元调用也走
    // 这里（空包）；tag 载体实参不再特殊排除——探测以 `tag&&` 形态进行，分配器
    // 成员不可调用时自动落到就地构造，由目标类型的 tag 移动构造消费。
    template<typename _Up, typename... _Args>
      static void
      construct(_Alloc& __a, _Up* __p, _Args&&... __args)
      {
	__alloc_construct_fwd<_Alloc, _Up, _Args...>::_S_do(
	    __a, __p, static_cast<_Args&&>(__args)...);
      }
#else
    template<typename _Up>
      static void
      construct(_Alloc& __a, _Up* __p)
      { __alloc_construct_dispatch0<_Alloc, _Up>::_S_do(__a, __p); }

    template<typename _Up, typename _A1>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1)
      { __alloc_construct_dispatch1<_Alloc, _Up, _A1>::_S_do(__a, __p, __a1); }

    template<typename _Up, typename _A1, typename _A2>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2)
      {
	__alloc_construct_dispatch2<_Alloc, _Up, _A1, _A2>::_S_do(
	    __a, __p, __a1, __a2);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3)
      {
	__alloc_construct_dispatch3<_Alloc, _Up, _A1, _A2, _A3>::_S_do(
	    __a, __p, __a1, __a2, __a3);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4)
      {
	__alloc_construct_dispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	__alloc_construct_dispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4,
				    _A5>::_S_do(__a, __p, __a1, __a2, __a3,
						__a4, __a5);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5,
		const _A6& __a6)
      {
	__alloc_construct_dispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5,
				    _A6>::_S_do(__a, __p, __a1, __a2, __a3,
						__a4, __a5, __a6);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5,
		const _A6& __a6, const _A7& __a7)
      {
	__alloc_construct_dispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5,
				    _A6, _A7>::_S_do(__a, __p, __a1, __a2,
						     __a3, __a4, __a5, __a6,
						     __a7);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7,
	     typename _A8>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5,
		const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
	__alloc_construct_dispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5,
				    _A6, _A7, _A8>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
      }

    // 保引用重载：非 const 左值实参按 `_A1&...` 绑定，
    // 引用原样透传到目标构造函数（C++14 [allocator.traits.members]/5 完美转发
    // 的 C++98 载体等价）；const 左值/右值仍走上面的 const& 重载。含 move 载体
    // tag 的实参由 enable_if 排除，保持既有 tag 语义。
    template<typename _Up, typename _A1>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1)
      {
	__alloc_construct_refdispatch1<_Alloc, _Up, _A1>::_S_do(
	    __a, __p, __a1);
      }

    template<typename _Up, typename _A1, typename _A2>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2)
      {
	__alloc_construct_refdispatch2<_Alloc, _Up, _A1, _A2>::_S_do(
	    __a, __p, __a1, __a2);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3)
      {
	__alloc_construct_refdispatch3<_Alloc, _Up, _A1, _A2, _A3>::_S_do(
	    __a, __p, __a1, __a2, __a3);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	__alloc_construct_refdispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	__alloc_construct_refdispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
	__alloc_construct_refdispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
	__alloc_construct_refdispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value && !__alloc_is_move_tag<_A8>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
	__alloc_construct_refdispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
      }
#endif

    template<typename _Up>
      static void
      destroy(_Alloc& __a, _Up* __p)
      { __alloc_destroy_dispatch<_Alloc, _Up>::_S_do(__a, __p); }
  };

// allocator_traits（GCC: bits/alloc_traits.h，C++98 简化契约）
//
// 保真：public 接口按 GCC 原文行落地（allocate/deallocate/max_size/
// select_on_container_copy_construction；construct/destroy 由共享基类提供）；
// C++98 无表达式 SFINAE，探测版本统一取 GCC 的 "..." 兜底版本——本库
// 分配器契约要求五件套 + max_size，故兜底分支即可（非 GCC 原文，逐处标注）。
template<typename _Alloc>
  struct allocator_traits : public __alloc_construct_ops<_Alloc>
  {
    /// The allocator type
    typedef _Alloc allocator_type;
    /// The allocated type
    typedef typename _Alloc::value_type value_type;
    /// The allocator's pointer type.
    typedef typename _Alloc::pointer pointer;
    /// The allocator's const pointer type.
    typedef typename _Alloc::const_pointer const_pointer;
    /// The allocator's void pointer type.
    typedef void* void_pointer;
    /// The allocator's const void pointer type.
    typedef const void* const_void_pointer;
    /// The allocator's difference type
    typedef typename _Alloc::difference_type difference_type;
    /// The allocator's size type
    typedef typename _Alloc::size_type size_type;

    /// How the allocator is propagated on copy assignment
    // cxx14 适配：GCC 6.4 探测分配器嵌套类型、缺失回退 false_type；本库按同
    // 语义探测（见上方 __pocca_select；容器拷贝赋值据此分派分配器传播）。
    typedef typename __pocca_select<_Alloc>::type
      propagate_on_container_copy_assignment;
    /// How the allocator is propagated on move assignment
    // cxx14 适配：按 GCC 6.4 同款探测（见上方 __pocma_select）；容器 tag 移动
    // 赋值据此分派：true 或分配器恒等 → O(1) 接管并传播实例，false 且实例不等
    // → 用目标分配器重建节点（[container.requirements.general]/11）。
    typedef typename __pocma_select<_Alloc>::type
      propagate_on_container_move_assignment;
    /// How the allocator is propagated on swap
    // cxx14 适配：按 GCC 6.4 同款探测（见上方 __pocs_select）；容器成员/自由
    // swap 经 __alloc_on_swap 分派：POC-SW=true 时交换分配器实例，false 时不动
    // 分配器（[container.requirements.general]）。
    typedef typename __pocs_select<_Alloc>::type
      propagate_on_container_swap;
    /// Whether all instances of the allocator type compare equal.
    typedef cxx14::integral_constant<bool, cxx14::is_empty<_Alloc>::value>
      is_always_equal;

  private:
    // cxx14 适配：GCC 的 _S_select 用表达式 SFINAE 探测成员；C++98 无表达式
    // SFINAE，改由 __select_select 的 sizeof 探测分派（见上方，非 GCC 原文）。

  public:

    /**
     *  @brief  Allocate memory.
     *  @param  __a  An allocator.
     *  @param  __n  The number of objects to allocate space for.
     *
     *  Calls @c a.allocate(n)
    */
    static pointer
    allocate(_Alloc& __a, size_type __n)
    { return __a.allocate(__n); }

    /**
     *  @brief  Deallocate memory.
     *  @param  __a  An allocator.
     *  @param  __p  Pointer to the memory to deallocate.
     *  @param  __n  The number of objects space was allocated for.
     *
     *  Calls <tt> a.deallocate(p, n) </tt>
    */
    static void
    deallocate(_Alloc& __a, pointer __p, size_type __n)
    { __a.deallocate(__p, __n); }

    /**
     *  @brief  The maximum supported allocation size
     *  @param  __a  An allocator.
     *  @return @c __a.max_size()
     *
     *  cxx14 适配：GCC 的 noexcept 说明符 → CXX14_DETAIL_NOEXCEPT（C++98）。
     */
    static size_type
    max_size(const _Alloc& __a)
    CXX14_DETAIL_NOEXCEPT
    { return __a.max_size(); }

    /**
     *  @brief  Obtain an allocator to use when copying a container.
     *  @param  __rhs  An allocator.
     *  @return @c __rhs.select_on_container_copy_construction() or @a __rhs
    */
    static _Alloc
    select_on_container_copy_construction(const _Alloc& __rhs)
    { return __select_select<_Alloc>::_S_select(__rhs); }

    // construct/destroy 转发家族（C++14 档变参转发 / C++98 档 0~8 元）由
    // __alloc_construct_ops 共享：
    // 容器子集 traits（本文件）与完整版 traits
    // （detail/memory/allocator_traits.hpp）共用同一实现，避免逐字重复漂移
    // （仅共享 construct/destroy 转发家族；select_on_container_copy_construction
    // 的钩子探测在本文件独立实现）。
  };

// __alloc_on_swap（GCC 6.4: bits/alloc_traits.h 的 std::__alloc_on_swap /
// __do_alloc_on_swap）
//
// 语义：POC-SW = true 时交换两个分配器实例；false 时不动分配器
// （[container.requirements.general]：此时标准要求两个容器的分配器相等）。
// 若用户分配器声明 propagate_on_container_swap=true 且实例不等，不交换会让 swap
// 后存储易主但分配器实例不换 -> 析构时用错误实例释放（跨 allocator deallocate，
// UB）。std 语义是交换分配器（id 1<->2）。
//
// cxx14 适配：GCC 的 `using std::swap; swap(...)`（保留自定义 swap 的 ADL）
// → 直接 ::std::swap；C++98 容器契约要求分配器满足 CopyAssignable/
// CopyConstructible（[allocator.requirements]），::std::swap 即等价三交换。
template<typename _Alloc>
  void
  __do_alloc_on_swap(_Alloc& __one, _Alloc& __two, cxx14::true_type)
  { ::std::swap(__one, __two); }

template<typename _Alloc>
  void
  __do_alloc_on_swap(_Alloc&, _Alloc&, cxx14::false_type)
  { }

template<typename _Alloc>
  void
  __alloc_on_swap(_Alloc& __one, _Alloc& __two)
  {
    typedef typename allocator_traits<_Alloc>::propagate_on_container_swap
      __pocs;
    __do_alloc_on_swap(__one, __two, __pocs());
  }

// __alloc_on_copy / __alloc_on_move（GCC 6.4: bits/alloc_traits.h 的
// std::__alloc_on_copy / __do_alloc_on_copy / __alloc_on_move /
// __do_alloc_on_move）
//
// 语义（[container.requirements.general]/9/11）：POC-CA / POC-MA 为 true 时，
// 容器拷贝/移动赋值把分配器实例从源复制过来；false 时保持目标实例。
// cxx14 适配：C++98 无移动，移动即复制（分配器契约要求 CopyAssignable，移动
// 分配器在 C++98 下没有可观察差异）。
template<typename _Alloc>
  void
  __do_alloc_on_copy(_Alloc& __one, const _Alloc& __two, cxx14::true_type)
  { __one = __two; }

template<typename _Alloc>
  void
  __do_alloc_on_copy(_Alloc&, const _Alloc&, cxx14::false_type)
  { }

template<typename _Alloc>
  void
  __alloc_on_copy(_Alloc& __one, const _Alloc& __two)
  {
    typedef typename allocator_traits<_Alloc>::propagate_on_container_copy_assignment
      __pocca;
    __do_alloc_on_copy(__one, __two, __pocca());
  }

template<typename _Alloc>
  _Alloc
  __alloc_on_copy(const _Alloc& __a)
  { return allocator_traits<_Alloc>::select_on_container_copy_construction(__a); }

template<typename _Alloc>
  void
  __do_alloc_on_move(_Alloc& __one, _Alloc& __two, cxx14::true_type)
  { __one = __two; }

template<typename _Alloc>
  void
  __do_alloc_on_move(_Alloc&, _Alloc&, cxx14::false_type)
  { }

template<typename _Alloc>
  void
  __alloc_on_move(_Alloc& __one, _Alloc& __two)
  {
    typedef typename allocator_traits<_Alloc>::propagate_on_container_move_assignment
      __pocma;
    __do_alloc_on_move(__one, __two, __pocma());
  }

// GCC: __alloc_traits（容器源码里用 _Tp_alloc_type 的 traits 别名）。
// 本库的 C++98 简化契约下它就是 allocator_traits，保留别名便于源码对照；
// _S_* 为 GCC __alloc_traits 的分配器传播判据/钩子（GCC 原文的
// `_Alloc_traits::_S_on_swap`/`_S_select_on_copy`/`_S_propagate_on_*_assign`/
// `_S_always_equal` 调用点逐字保留）。
template<typename _Alloc>
  struct __alloc_traits : public allocator_traits<_Alloc>
  {
    static _Alloc
    _S_select_on_copy(const _Alloc& __a)
    { return allocator_traits<_Alloc>::select_on_container_copy_construction(__a); }

    static void
    _S_on_swap(_Alloc& __one, _Alloc& __two)
    { __alloc_on_swap(__one, __two); }

    static void
    _S_on_copy(_Alloc& __one, const _Alloc& __two)
    { __alloc_on_copy(__one, __two); }

    static void
    _S_on_move(_Alloc& __one, _Alloc& __two)
    { __alloc_on_move(__one, __two); }

    static bool
    _S_propagate_on_copy_assign()
    { return allocator_traits<_Alloc>::propagate_on_container_copy_assignment::value; }

    static bool
    _S_propagate_on_move_assign()
    { return allocator_traits<_Alloc>::propagate_on_container_move_assignment::value; }

    static bool
    _S_always_equal()
    { return allocator_traits<_Alloc>::is_always_equal::value; }
  };

// GCC: allocator_traits<A>::rebind_traits<U>（shared_ptr 里用到；容器亦可能用）。
template<typename _Alloc, typename _Up>
  struct __alloc_rebind_traits
  : public allocator_traits<typename __alloc_rebind<_Alloc, _Up>::type>
  {
  };

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // CXX14_CONTAINER_ALLOCATOR_HPP
