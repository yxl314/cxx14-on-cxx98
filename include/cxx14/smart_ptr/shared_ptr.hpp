// 改造自 GCC 6.4 libstdc++ bits/shared_ptr.h —— 纯 C++98 移植版。
// 保留 GCC 原文结构，只替换 C++98 缺失的语法/设施；C++11 设施用 cxx14 自身
// 等价物，内部实现见 shared_ptr_base.hpp。
//
// B 类边界：make_shared / allocate_shared 变参上限 **0~8**（0~4 元逐字保留，
// 5~8 元宏生成；9 元及以上不能编译）；移动一律 `cxx14::tag<T>` 载体，调用点写
// cxx14::move(x)；引用计数走编译器原子内建/平台锁。转换（static/dynamic/
// const_pointer_cast）与 get_deleter 为 A 类，语义与 GCC 6.4 C++14 一致；
// dynamic_pointer_cast 依赖 RTTI，-fno-rtti 时 get_deleter 返回 0。
// D 类不提供：shared_ptr::unique()、原子自由函数的 `volatile` 重载（不导出）。

// shared_ptr and weak_ptr implementation -*- C++ -*-

// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2007-2016 Free Software Foundation, Inc.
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

// GCC Note: Based on files from version 1.32.0 of the Boost library.

//  shared_count.hpp
//  Copyright (c) 2001, 2002, 2003 Peter Dimov and Multi Media Ltd.

//  shared_ptr.hpp
//  Copyright (C) 1998, 1999 Greg Colvin and Beman Dawes.
//  Copyright (C) 2001, 2002, 2003 Peter Dimov

//  weak_ptr.hpp
//  Copyright (C) 2001, 2002, 2003 Peter Dimov

//  enable_shared_from_this.hpp
//  Copyright (C) 2002 Peter Dimov

// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)

/** @file
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{memory}
 */

#ifndef CXX14_SHARED_PTR_H
#define CXX14_SHARED_PTR_H 1

#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <functional>
#include <new>
#include <ostream>

#include "shared_ptr_base.hpp"
#include <cxx14/detail/smart_ptr/unwrap_ref.hpp>
#include <cxx14/smart_ptr/detail/variadic_pp_include.hpp>

/* ===========================================================================
   5~8 元新增档的生成宏。

   GCC 6.4 原文的 make_shared / allocate_shared 是变参模板，C++98 展开为 0~8 元
   固定重载；0~4 元逐字保留在正文里不动，5~8 元用下面的宏按元数表生成。
   硬约束：宏体内字面写出 make_shared / allocate_shared / shared_ptr 等符号名
   （结构审计按单文件字面 token 判定，不能用 make_##name 拼接）；
   元数表来自 <cxx14/detail/platform/support/variadic_pp.hpp>；宏用后 #undef。
   =========================================================================== */
/* allocate_shared 5~8 元的实参解包（reference_wrapper -> 工厂侧承载格值）。
   机制与边界见 <cxx14/detail/smart_ptr/unwrap_ref.hpp>；非 wrapper 实参经
   _Unwrap_ref<A>::apply 原样按 const& 返回，模板推导类型不变。 */
#define CXX14_SMART_PTR_UNWRAP_ARG_NAMES_5 \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A1>::apply(__a1), \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A2>::apply(__a2), \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A3>::apply(__a3), \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A4>::apply(__a4), \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A5>::apply(__a5)
#define CXX14_SMART_PTR_UNWRAP_ARG_NAMES_6 \
  CXX14_SMART_PTR_UNWRAP_ARG_NAMES_5, \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A6>::apply(__a6)
#define CXX14_SMART_PTR_UNWRAP_ARG_NAMES_7 \
  CXX14_SMART_PTR_UNWRAP_ARG_NAMES_6, \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A7>::apply(__a7)
#define CXX14_SMART_PTR_UNWRAP_ARG_NAMES_8 \
  CXX14_SMART_PTR_UNWRAP_ARG_NAMES_7, \
  cxx14::detail::smart_ptr::_Unwrap_ref<_A8>::apply(__a8)

/* shared_ptr 的 private _Sp_make_shared_tag 构造（5~8 元）。 */
#define CXX14_GEN_SHARED_PTR_TAG_CTOR(n)                                       \
      template<typename _Alloc CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>   \
	shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a                  \
	           CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_CONST_PARAMS_##n)              \
	: __shared_ptr<_Tp>(__tag, __a CXX14_DETAIL_PP_COMMA_IF_##n                    \
	                    CXX14_DETAIL_PP_ARG_NAMES_##n)                             \
	{ }

/* allocate_shared 的友元声明（5~8 元）：它只是 private 构造的使用者。 */
#define CXX14_GEN_SHARED_PTR_ALLOC_SHARED_FRIEND(n)                            \
      template<typename _Tp1, typename _Alloc                                \
               CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                  \
	friend shared_ptr<_Tp1>                                                  \
	allocate_shared(const _Alloc& CXX14_DETAIL_PP_COMMA_IF_##n                      \
	                CXX14_DETAIL_PP_CONST_PARAMS_##n);

/* allocate_shared 自由函数（5~8 元）。 */
#define CXX14_GEN_SHARED_PTR_ALLOCATE_SHARED(n)                                \
  template<typename _Tp, typename _Alloc                                     \
           CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                      \
    inline shared_ptr<_Tp>                                                     \
    allocate_shared(const _Alloc& __a CXX14_DETAIL_PP_COMMA_IF_##n                  \
                    CXX14_DETAIL_PP_CONST_PARAMS_##n)                                 \
    {                                                                          \
      return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a                       \
                             CXX14_DETAIL_PP_COMMA_IF_##n                           \
                             CXX14_SMART_PTR_UNWRAP_ARG_NAMES_##n);                 \
    }

/* make_shared 自由函数（5~8 元）。 */
#define CXX14_GEN_SHARED_PTR_MAKE_SHARED(n)                                    \
  template<typename _Tp CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>         \
    inline shared_ptr<_Tp>                                                     \
    make_shared(CXX14_DETAIL_PP_CONST_PARAMS_##n)                                     \
    {                                                                          \
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;                    \
      return cxx14::allocate_shared<_Tp>(::cxx14::allocator<_Tp_nc>()              \
                                         CXX14_DETAIL_PP_COMMA_IF_##n                 \
                                         CXX14_DETAIL_PP_ARG_NAMES_##n);              \
    }

namespace cxx14
{

  // make_shared/allocate_shared 的 1 元裸非 const 左值引用转发用 trait。
  // reference_wrapper<T> 左值仍走既有 _Unwrap_ref 解包路径（下方重载用
  // enable_if 排除），避免把 wrapper 当普通左值二次承载。
  namespace detail { namespace smart_ptr {
  // shared_ptr/weak_ptr 异型转换构造的 C++14 标准约束
  // （[util.smartptr.shared.cons] p3/p19、[util.smartptr.weak.cons] p3/p6；
  //  GCC 6.4 `_Convertible`）：仅当 Y* 可隐式转换为 element_type* 时参与
  // 重载决议。C++98 函数模板不能带默认模板实参，故用“默认标签形参”承载
  // enable_if：条件不成立时形参的缺省类型不存在 → 替换失败（SFINAE）。
  // 不约束赋值模板：C++14 标准未要求赋值参与约束，保持与 GCC 6.4 一致。
  struct __sp_convertible_tag { };

  template<typename _From, typename _To>
  struct __sp_convertible_enable
    : ::cxx14::enable_if< ::cxx14::is_convertible<_From*, _To*>::value,
                         __sp_convertible_tag>
  { };

  template<typename _A> struct _Hunt_is_ref_wrapper : cxx14::false_type { };
  template<typename _Tp>
    struct _Hunt_is_ref_wrapper<cxx14::reference_wrapper<_Tp> >
    : cxx14::true_type { };
  } }

  /**
   * @addtogroup pointer_abstractions
   * @{
   */

  /// 20.7.2.2.11 shared_ptr I/O
  template<typename _Ch, typename _Tr, typename _Tp, _Lock_policy _Lp>
    inline std::basic_ostream<_Ch, _Tr>&
    operator<<(std::basic_ostream<_Ch, _Tr>& __os,
	       const __shared_ptr<_Tp, _Lp>& __p)
    {
      __os << __p.get();
      return __os;
    }

  /// 20.7.2.2.10 shared_ptr get_deleter
  template<typename _Del, typename _Tp, _Lock_policy _Lp>
    inline _Del*
    get_deleter(const __shared_ptr<_Tp, _Lp>& __p) CXX14_DETAIL_NOEXCEPT
    {
#if CXX14_HAS_RTTI
      return static_cast<_Del*>(__p._M_get_deleter(typeid(_Del)));
#else
      (void)__p; // -fno-rtti：get_deleter 不可用（文档化边界）
      return 0;
#endif
    }


  /**
   *  @brief  A smart pointer with reference-counted copy semantics.
   *
   *  The object pointed to is deleted when the last shared_ptr pointing to
   *  it is destroyed or reset.
  */
  template<typename _Tp>
    class shared_ptr : public __shared_ptr<_Tp>
    {

    public:

      // 1.1.9 P0-2：owner_before 不再在 shared_ptr 显式转发，直接继承基类
      // __shared_ptr 的 const __shared_ptr<_Tp1, _Lp>& / const __weak_ptr<_Tp1, _Lp>&
      // 两个重载（GCC 6.4 shared_ptr.h 同样不在 shared_ptr 声明 owner_before；
      // 基类声明见 shared_ptr_base.h:1447/1452）。标准语义等价：shared_ptr /
      // weak_ptr 实参经基类转换后仍可调用，且公开头声明的重载集与 GCC 6.4 一致。
      /**
       *  @brief  Construct an empty %shared_ptr.
       *  @post   use_count()==0 && get()==0
       */
      CXX14_DETAIL_CONSTEXPR shared_ptr() CXX14_DETAIL_NOEXCEPT
      : __shared_ptr<_Tp>() { }

      // GCC: shared_ptr(const shared_ptr&) = default;
      // C++98：隐式拷贝构造调用基类拷贝构造。

      /**
       *  @brief  Construct a %shared_ptr that owns the pointer @a __p.
       *  @param  __p  A pointer that is convertible to element_type*.
       *  @post   use_count() == 1 && get() == __p
       *  @throw  ::std::bad_alloc, in which case @c delete @a __p is called.
       */
      template<typename _Tp1>
	explicit shared_ptr(_Tp1* __p)
        : __shared_ptr<_Tp>(__p) { }

      /**
       *  @brief  Construct a %shared_ptr that owns the pointer @a __p
       *          and the deleter @a __d.
       *  @param  __p  A pointer.
       *  @param  __d  A deleter.
       *  @post   use_count() == 1 && get() == __p
       *  @throw  ::std::bad_alloc, in which case @a __d(__p) is called.
       *
       *  Requirements: _Deleter's copy constructor and destructor must
       *  not throw
       *
       *  __shared_ptr will release __p by calling __d(__p)
       */
      template<typename _Tp1, typename _Deleter>
	shared_ptr(_Tp1* __p, _Deleter __d)
        : __shared_ptr<_Tp>(__p, __d) { }

      /**
       *  @brief  Construct a %shared_ptr that owns a null pointer
       *          and the deleter @a __d.
       *  @param  __p  A null pointer constant.
       *  @param  __d  A deleter.
       *  @post   use_count() == 1 && get() == __p
       *  @throw  ::std::bad_alloc, in which case @a __d(__p) is called.
       *
       *  Requirements: _Deleter's copy constructor and destructor must
       *  not throw
       *
       *  The last owner will call __d(__p)
       */
      template<typename _Deleter>
	shared_ptr(detail::smart_ptr::nullptr_t __p, _Deleter __d)
        : __shared_ptr<_Tp>(__p, __d) { }

      /**
       *  @brief  Construct a %shared_ptr that owns the pointer @a __p
       *          and the deleter @a __d.
       *  @param  __p  A pointer.
       *  @param  __d  A deleter.
       *  @param  __a  An allocator.
       *  @post   use_count() == 1 && get() == __p
       *  @throw  ::std::bad_alloc, in which case @a __d(__p) is called.
       *
       *  Requirements: _Deleter's copy constructor and destructor must
       *  not throw _Alloc's copy constructor and destructor must not
       *  throw.
       *
       *  __shared_ptr will release __p by calling __d(__p)
       */
      template<typename _Tp1, typename _Deleter, typename _Alloc>
	shared_ptr(_Tp1* __p, _Deleter __d, _Alloc __a)
	: __shared_ptr<_Tp>(__p, __d, (__a)) { }

      /**
       *  @brief  Construct a %shared_ptr that owns a null pointer
       *          and the deleter @a __d.
       *  @param  __p  A null pointer constant.
       *  @param  __d  A deleter.
       *  @param  __a  An allocator.
       *  @post   use_count() == 1 && get() == __p
       *  @throw  ::std::bad_alloc, in which case @a __d(__p) is called.
       *
       *  Requirements: _Deleter's copy constructor and destructor must
       *  not throw _Alloc's copy constructor and destructor must not
       *  throw.
       *
       *  The last owner will call __d(__p)
       */
      template<typename _Deleter, typename _Alloc>
	shared_ptr(detail::smart_ptr::nullptr_t __p, _Deleter __d, _Alloc __a)
	: __shared_ptr<_Tp>(__p, __d, (__a)) { }

      // Aliasing constructor

      /**
       *  @brief  Constructs a %shared_ptr instance that stores @a __p
       *          and shares ownership with @a __r.
       *  @param  __r  A %shared_ptr.
       *  @param  __p  A pointer that will remain valid while @a *__r is valid.
       *  @post   get() == __p && use_count() == __r.use_count()
       *
       *  This can be used to construct a @c shared_ptr to a sub-object
       *  of an object managed by an existing @c shared_ptr.
       *
       * @code
       * shared_ptr< pair<int,int> > pii(new pair<int,int>());
       * shared_ptr<int> pi(pii, &pii->first);
       * assert(pii.use_count() == 2);
       * @endcode
       */
      template<typename _Tp1>
	shared_ptr(const shared_ptr<_Tp1>& __r, _Tp* __p) CXX14_DETAIL_NOEXCEPT
	: __shared_ptr<_Tp>(__r, __p) { }

      /**
       *  @brief  If @a __r is empty, constructs an empty %shared_ptr;
       *          otherwise construct a %shared_ptr that shares ownership
       *          with @a __r.
       *  @param  __r  A %shared_ptr.
       *  @post   get() == __r.get() && use_count() == __r.use_count()
       */
      // 约束：见 detail::smart_ptr::__sp_convertible_enable（仅 Y* -> T* 可转换）。
      template<typename _Tp1>
	shared_ptr(const shared_ptr<_Tp1>& __r,
		   typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
		   = ::cxx14::detail::smart_ptr::__sp_convertible_tag()) CXX14_DETAIL_NOEXCEPT
        : __shared_ptr<_Tp>(__r) { }

      /**
       *  @brief  Move-constructs a %shared_ptr instance from @a __r.
       *  @param  __r  A %shared_ptr rvalue.
       *  @post   *this contains the old value of @a __r, @a __r is empty.
       */
      shared_ptr(const cxx14::tag<shared_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      : __shared_ptr<_Tp>(cxx14::move(
	    static_cast<__shared_ptr<_Tp>&>(__r.get()))) { }

      template<typename _Tp1>
	shared_ptr(const cxx14::tag<shared_ptr<_Tp1> >& __r,
		   typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
		   = ::cxx14::detail::smart_ptr::__sp_convertible_tag()) CXX14_DETAIL_NOEXCEPT
	: __shared_ptr<_Tp>(cxx14::move(
	      static_cast<__shared_ptr<_Tp1>&>(__r.get()))) { }

      /**
       *  @brief  Constructs a %shared_ptr that shares ownership with @a __r
       *          and stores a copy of the pointer stored in @a __r.
       *  @param  __r  A weak_ptr.
       *  @post   use_count() == __r.use_count()
       *  @throw  bad_weak_ptr when __r.expired(),
       *          in which case the constructor has no effect.
       */
      template<typename _Tp1>
	explicit shared_ptr(const weak_ptr<_Tp1>& __r,
			    typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
			    = ::cxx14::detail::smart_ptr::__sp_convertible_tag())
	: __shared_ptr<_Tp>(__r) { }

      // 1.1.4（explicit/隐式转换版）：C++14 `shared_ptr s(std::move(wp))` 由
      // `explicit shared_ptr(const weak_ptr<Y>&)` 绑定 weak_ptr 右值（不移动
      // wp；仅按 wp 的控制块加 shared 计数 / 过期抛 bad_weak_ptr）。cxx14 的
      // move(wp) 产生 tag<weak_ptr>，不能绑定 const weak_ptr& ⇒ 补 tag 形参与
      // GCC 语义逐项一致：等价 `shared_ptr(wp)`，wp 保持不变；保持 explicit
      // （copy-init `= move(wp)` 两侧同样拒绝）。约束形态与 weak_ptr 形参版相同。
      template<typename _Tp1>
	explicit shared_ptr(const cxx14::tag<weak_ptr<_Tp1> >& __r,
			    typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
			    = ::cxx14::detail::smart_ptr::__sp_convertible_tag())
	: __shared_ptr<_Tp>(__r.get()) { }


      // LWG 缺陷
      // 2399. shared_ptr's constructor from unique_ptr should be constrained
      template<typename _Tp1, typename _Del>
	shared_ptr(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r,
		   typename ::cxx14::detail::smart_ptr::__sp_unique_ptr_convertible_enable<
		     _Tp1, _Del, _Tp>::type
		   = ::cxx14::detail::smart_ptr::__sp_unique_ptr_tag())
	: __shared_ptr<_Tp>(cxx14::move(__r)) { }

      /**
       *  @brief  Construct an empty %shared_ptr.
       *  @post   use_count() == 0 && get() == nullptr
       */
      // GCC: shared_ptr(nullptr_t) : shared_ptr() { }
      CXX14_DETAIL_CONSTEXPR shared_ptr(detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT : __shared_ptr<_Tp>(detail::smart_ptr::nullptr_t()) { }

      // GCC: shared_ptr& operator=(const shared_ptr&) = default;
      // C++98：隐式拷贝赋值调用基类拷贝赋值。

      template<typename _Tp1>
	shared_ptr&
	operator=(const shared_ptr<_Tp1>& __r) CXX14_DETAIL_NOEXCEPT
	{
	  this->__shared_ptr<_Tp>::operator=(__r);
	  return *this;
	}


      // C++98：tag 里装的是 shared_ptr（派生类），这里先构造临时对象再 swap。
      shared_ptr&
      operator=(const cxx14::tag<shared_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      {
	shared_ptr(cxx14::move(__r)).swap(*this);
	return *this;
      }

      template<class _Tp1>
	shared_ptr&
	operator=(const cxx14::tag<shared_ptr<_Tp1> >& __r) CXX14_DETAIL_NOEXCEPT
	{
	  shared_ptr(cxx14::move(__r)).swap(*this);
	  return *this;
	}

      // GCC 6.4 的 `operator=(unique_ptr&&)`（shared_ptr.h:299）无 noexcept；
      // 构造 shared_ptr 需分配控制块，可抛 bad_alloc，故不标 CXX14_DETAIL_NOEXCEPT。
      template<typename _Tp1, typename _Del>
	shared_ptr&
	operator=(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r)
	{
	  shared_ptr(cxx14::move(__r)).swap(*this);
	  return *this;
	}

    private:
      // This constructor is non-standard, it is used by allocate_shared.
      template<typename _Alloc>
	shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a)
	: __shared_ptr<_Tp>(__tag, __a)
	{ }

      template<typename _Alloc, typename _A1>
	shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1)
	: __shared_ptr<_Tp>(__tag, __a, __a1)
	{ }

      template<typename _Alloc, typename _A1, typename _A2>
	shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1, const _A2& __a2)
	: __shared_ptr<_Tp>(__tag, __a, __a1, __a2)
	{ }

      template<typename _Alloc, typename _A1, typename _A2, typename _A3>
	shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3)
	: __shared_ptr<_Tp>(__tag, __a, __a1, __a2, __a3)
	{ }

      template<typename _Alloc, typename _A1, typename _A2, typename _A3, typename _A4>
	shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
	: __shared_ptr<_Tp>(__tag, __a, __a1, __a2, __a3, __a4)
	{ }

      /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
      CXX14_GEN_SHARED_PTR_TAG_CTOR(5)
      CXX14_GEN_SHARED_PTR_TAG_CTOR(6)
      CXX14_GEN_SHARED_PTR_TAG_CTOR(7)
      CXX14_GEN_SHARED_PTR_TAG_CTOR(8)

      // allocate_shared 自由函数是 private 构造的唯一使用者。
      template<typename _Tp1, typename _Alloc>
	friend shared_ptr<_Tp1>
	allocate_shared(const _Alloc&);

      template<typename _Tp1, typename _Alloc, typename _A1>
	friend shared_ptr<_Tp1>
	allocate_shared(const _Alloc&, const _A1&);

      template<typename _Tp1, typename _Alloc, typename _A1, typename _A2>
	friend shared_ptr<_Tp1>
	allocate_shared(const _Alloc&, const _A1&, const _A2&);

      template<typename _Tp1, typename _Alloc, typename _A1, typename _A2, typename _A3>
	friend shared_ptr<_Tp1>
	allocate_shared(const _Alloc&, const _A1&, const _A2&, const _A3&);

      template<typename _Tp1, typename _Alloc, typename _A1, typename _A2, typename _A3, typename _A4>
	friend shared_ptr<_Tp1>
	allocate_shared(const _Alloc&, const _A1&, const _A2&, const _A3&, const _A4&);

      /* 5~8 元友元声明（本库新增档，宏生成） */
      CXX14_GEN_SHARED_PTR_ALLOC_SHARED_FRIEND(5)
      CXX14_GEN_SHARED_PTR_ALLOC_SHARED_FRIEND(6)
      CXX14_GEN_SHARED_PTR_ALLOC_SHARED_FRIEND(7)
      CXX14_GEN_SHARED_PTR_ALLOC_SHARED_FRIEND(8)


      // This constructor is non-standard, it is used by weak_ptr::lock().
      shared_ptr(const weak_ptr<_Tp>& __r, ::std::nothrow_t)
      : __shared_ptr<_Tp>(__r, ::std::nothrow) { }

      friend class weak_ptr<_Tp>;
    };

  // 20.7.2.2.7 shared_ptr comparisons
  template<typename _Tp1, typename _Tp2>
    inline bool
    operator==(const shared_ptr<_Tp1>& __a,
	       const shared_ptr<_Tp2>& __b) CXX14_DETAIL_NOEXCEPT
    { return __a.get() == __b.get(); }

  template<typename _Tp>
    inline bool
    operator==(const shared_ptr<_Tp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return !__a; }

  template<typename _Tp>
    inline bool
    operator==(detail::smart_ptr::nullptr_t, const shared_ptr<_Tp>& __a) CXX14_DETAIL_NOEXCEPT
    { return !__a; }

  template<typename _Tp1, typename _Tp2>
    inline bool
    operator!=(const shared_ptr<_Tp1>& __a,
	       const shared_ptr<_Tp2>& __b) CXX14_DETAIL_NOEXCEPT
    { return __a.get() != __b.get(); }

  template<typename _Tp>
    inline bool
    operator!=(const shared_ptr<_Tp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return (bool)__a; }

  template<typename _Tp>
    inline bool
    operator!=(detail::smart_ptr::nullptr_t, const shared_ptr<_Tp>& __a) CXX14_DETAIL_NOEXCEPT
    { return (bool)__a; }

  template<typename _Tp1, typename _Tp2>
    inline bool
    operator<(const shared_ptr<_Tp1>& __a,
	      const shared_ptr<_Tp2>& __b) CXX14_DETAIL_NOEXCEPT
    {
      // 注意：不能用库内 C++98 等价物（common_type）——它对任意异型
      // 指针退化为 const void*，丢失派生→基地址调整，使同一对象在
      // shared_ptr<D> / shared_ptr<B2> 下既能 == 又 <（破坏严格弱序）。
      // cxx14::common_type 用条件表达式语义，得到标准的复合指针类型。
      // 复合类型必须取**元素指针** element_type*：_Tp 为数组类型
      // （shared_ptr<T[]> / shared_ptr<T[N]>）时 _Tp* 是指向数组的指针，
      // 与 get() 的 element_type*（元素指针）不匹配（HUNT-R1-C4-03）。
      typedef typename cxx14::common_type<
	  typename shared_ptr<_Tp1>::element_type*,
	  typename shared_ptr<_Tp2>::element_type*>::type _CT;
      return ::std::less<_CT>()(__a.get(), __b.get());
    }

  template<typename _Tp>
    inline bool
    operator<(const shared_ptr<_Tp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return ::std::less<typename shared_ptr<_Tp>::element_type*>()(__a.get(), 0); }

  template<typename _Tp>
    inline bool
    operator<(detail::smart_ptr::nullptr_t, const shared_ptr<_Tp>& __a) CXX14_DETAIL_NOEXCEPT
    { return ::std::less<typename shared_ptr<_Tp>::element_type*>()(0, __a.get()); }

  template<typename _Tp1, typename _Tp2>
    inline bool
    operator<=(const shared_ptr<_Tp1>& __a,
	       const shared_ptr<_Tp2>& __b) CXX14_DETAIL_NOEXCEPT
    { return !(__b < __a); }

  template<typename _Tp>
    inline bool
    operator<=(const shared_ptr<_Tp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return !(0 < __a); }

  template<typename _Tp>
    inline bool
    operator<=(detail::smart_ptr::nullptr_t, const shared_ptr<_Tp>& __a) CXX14_DETAIL_NOEXCEPT
    { return !(__a < 0); }

  template<typename _Tp1, typename _Tp2>
    inline bool
    operator>(const shared_ptr<_Tp1>& __a,
	      const shared_ptr<_Tp2>& __b) CXX14_DETAIL_NOEXCEPT
    { return (__b < __a); }

  template<typename _Tp>
    inline bool
    operator>(const shared_ptr<_Tp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return ::std::less<typename shared_ptr<_Tp>::element_type*>()(0, __a.get()); }

  template<typename _Tp>
    inline bool
    operator>(detail::smart_ptr::nullptr_t, const shared_ptr<_Tp>& __a) CXX14_DETAIL_NOEXCEPT
    { return ::std::less<typename shared_ptr<_Tp>::element_type*>()(__a.get(), 0); }

  template<typename _Tp1, typename _Tp2>
    inline bool
    operator>=(const shared_ptr<_Tp1>& __a,
	       const shared_ptr<_Tp2>& __b) CXX14_DETAIL_NOEXCEPT
    { return !(__a < __b); }

  template<typename _Tp>
    inline bool
    operator>=(const shared_ptr<_Tp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return !(__a < 0); }

  template<typename _Tp>
    inline bool
    operator>=(detail::smart_ptr::nullptr_t, const shared_ptr<_Tp>& __a) CXX14_DETAIL_NOEXCEPT
    { return !(0 < __a); }

  template<typename _Tp>
    struct less<shared_ptr<_Tp> > : public _Sp_less<shared_ptr<_Tp> >
    { };

  // 20.7.2.2.8 shared_ptr specialized algorithms.
  template<typename _Tp>
    inline void
    swap(shared_ptr<_Tp>& __a, shared_ptr<_Tp>& __b) CXX14_DETAIL_NOEXCEPT
    { __a.swap(__b); }

  // 20.7.2.2.9 shared_ptr casts.
  template<typename _Tp, typename _Tp1>
    inline shared_ptr<_Tp>
    static_pointer_cast(const shared_ptr<_Tp1>& __r) CXX14_DETAIL_NOEXCEPT
    { return shared_ptr<_Tp>(__r, static_cast<_Tp*>(__r.get())); }

  template<typename _Tp, typename _Tp1>
    inline shared_ptr<_Tp>
    const_pointer_cast(const shared_ptr<_Tp1>& __r) CXX14_DETAIL_NOEXCEPT
    { return shared_ptr<_Tp>(__r, const_cast<_Tp*>(__r.get())); }

  template<typename _Tp, typename _Tp1>
    inline shared_ptr<_Tp>
    dynamic_pointer_cast(const shared_ptr<_Tp1>& __r) CXX14_DETAIL_NOEXCEPT
    {
      if (_Tp* __p = dynamic_cast<_Tp*>(__r.get()))
	return shared_ptr<_Tp>(__r, __p);
      return shared_ptr<_Tp>();
    }


  /**
   *  @brief  A smart pointer with weak semantics.
   *
   *  With forwarding constructors and assignment operators.
   */
  template<typename _Tp>
    class weak_ptr : public __weak_ptr<_Tp>
    {

    public:
      // GCC: weak_ptr() = default;
      CXX14_DETAIL_CONSTEXPR weak_ptr() CXX14_DETAIL_NOEXCEPT : __weak_ptr<_Tp>() { }

      // 约束：见 detail::smart_ptr::__sp_convertible_enable（仅 Y* -> T* 可转换；
      // C++14 [util.smartptr.weak.cons] p3/p6，GCC 6.4 `_Convertible`）。
      template<typename _Tp1>
	weak_ptr(const shared_ptr<_Tp1>& __r,
		 typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
		 = ::cxx14::detail::smart_ptr::__sp_convertible_tag()) CXX14_DETAIL_NOEXCEPT
	: __weak_ptr<_Tp>(__r) { }

      // 1.1.4（explicit/隐式转换版）：C++14 `weak_ptr w = std::move(sp)` /
      // `weak_ptr w(std::move(sp))` 由 `weak_ptr(const shared_ptr<Y>&)` 绑定
      // shared_ptr 右值——**不消费 sp**（sp 保持所有权，仅 weak 计数 +1）。
      // cxx14 的 move(sp) 产生 tag<shared_ptr>，不能绑定 const shared_ptr& ⇒
      // 补 tag 形参，与 GCC 一样非 explicit、不改变 sp；异型转换同理。
      template<typename _Tp1>
	weak_ptr(const cxx14::tag<shared_ptr<_Tp1> >& __r,
		 typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
		 = ::cxx14::detail::smart_ptr::__sp_convertible_tag()) CXX14_DETAIL_NOEXCEPT
	: __weak_ptr<_Tp>(__r.get()) { }

      // GCC: weak_ptr(const weak_ptr&) = default;
      // C++98：隐式拷贝构造调用基类拷贝构造。

      template<typename _Tp1>
	weak_ptr(const weak_ptr<_Tp1>& __r,
		 typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
		 = ::cxx14::detail::smart_ptr::__sp_convertible_tag()) CXX14_DETAIL_NOEXCEPT
	: __weak_ptr<_Tp>(__r) { }

      weak_ptr(const cxx14::tag<weak_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      : __weak_ptr<_Tp>(cxx14::move(
	    static_cast<__weak_ptr<_Tp>&>(__r.get()))) { }

      template<typename _Tp1>
	weak_ptr(const cxx14::tag<weak_ptr<_Tp1> >& __r,
		 typename ::cxx14::detail::smart_ptr::__sp_convertible_enable<_Tp1, _Tp>::type
		 = ::cxx14::detail::smart_ptr::__sp_convertible_tag()) CXX14_DETAIL_NOEXCEPT
	: __weak_ptr<_Tp>(cxx14::move(
	      static_cast<__weak_ptr<_Tp1>&>(__r.get()))) { }

      // GCC: weak_ptr& operator=(const weak_ptr&) = default;
      // C++98：隐式拷贝赋值即可。

      template<typename _Tp1>
	weak_ptr&
	operator=(const weak_ptr<_Tp1>& __r) CXX14_DETAIL_NOEXCEPT
	{
	  this->__weak_ptr<_Tp>::operator=(__r);
	  return *this;
	}

      template<typename _Tp1>
	weak_ptr&
	operator=(const shared_ptr<_Tp1>& __r) CXX14_DETAIL_NOEXCEPT
	{
	  this->__weak_ptr<_Tp>::operator=(__r);
	  return *this;
	}

      // 1.1.4：C++14 `w = std::move(sp)` 由 `operator=(const shared_ptr<Y>&)`
      // 绑定 shared_ptr 右值（不消费 sp）；cxx14 补 tag<shared_ptr> 赋值形参，
      // 语义与 GCC 一致（改指 sp 的控制块，sp 不变）。
      template<typename _Tp1>
	weak_ptr&
	operator=(const cxx14::tag<shared_ptr<_Tp1> >& __r) CXX14_DETAIL_NOEXCEPT
	{
	  this->__weak_ptr<_Tp>::operator=(__r.get());
	  return *this;
	}

      weak_ptr&
      operator=(const cxx14::tag<weak_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      {
	this->__weak_ptr<_Tp>::operator=(cxx14::move(
	    static_cast<__weak_ptr<_Tp>&>(__r.get())));
	return *this;
      }

      template<typename _Tp1>
	weak_ptr&
	operator=(const cxx14::tag<weak_ptr<_Tp1> >& __r) CXX14_DETAIL_NOEXCEPT
	{
	  this->__weak_ptr<_Tp>::operator=(cxx14::move(
	      static_cast<__weak_ptr<_Tp1>&>(__r.get())));
	  return *this;
	}

      shared_ptr<_Tp>
      lock() const CXX14_DETAIL_NOEXCEPT
      { return shared_ptr<_Tp>(*this, ::std::nothrow); }
    };

  // 20.7.2.3.6 weak_ptr specialized algorithms.
  template<typename _Tp>
    inline void
    swap(weak_ptr<_Tp>& __a, weak_ptr<_Tp>& __b) CXX14_DETAIL_NOEXCEPT
    { __a.swap(__b); }


  /// Primary template owner_less
  template<typename _Tp>
    struct owner_less;

  /// Partial specialization of owner_less for shared_ptr.
  template<typename _Tp>
    struct owner_less<shared_ptr<_Tp> >
    : public _Sp_owner_less<shared_ptr<_Tp>, weak_ptr<_Tp> >
    { };

  /// Partial specialization of owner_less for weak_ptr.
  template<typename _Tp>
    struct owner_less<weak_ptr<_Tp> >
    : public _Sp_owner_less<weak_ptr<_Tp>, shared_ptr<_Tp> >
    { };

  /**
   *  @brief Base class allowing use of member function shared_from_this.
   */
  template<typename _Tp>
    class enable_shared_from_this
    {
    protected:
      CXX14_DETAIL_CONSTEXPR enable_shared_from_this() CXX14_DETAIL_NOEXCEPT { }

      enable_shared_from_this(const enable_shared_from_this&) CXX14_DETAIL_NOEXCEPT { }

      enable_shared_from_this&
      operator=(const enable_shared_from_this&) CXX14_DETAIL_NOEXCEPT
      { return *this; }

      ~enable_shared_from_this() { }

    public:
      shared_ptr<_Tp>
      shared_from_this()
      { return shared_ptr<_Tp>(this->_M_weak_this); }

      shared_ptr<const _Tp>
      shared_from_this() const
      { return shared_ptr<const _Tp>(this->_M_weak_this); }

    private:
      template<typename _Tp1>
	void
	_M_weak_assign(_Tp1* __p, const __shared_count<>& __n) const CXX14_DETAIL_NOEXCEPT
	{ _M_weak_this._M_assign(__p, __n); }

      template<typename _Tp1, typename _Tp2>
	friend void
	__enable_shared_from_this_helper(const __shared_count<>&,
					 const enable_shared_from_this<_Tp1>*,
					 const _Tp2*) CXX14_DETAIL_NOEXCEPT;

      mutable weak_ptr<_Tp>  _M_weak_this;
    };

  template<typename _Tp1, typename _Tp2>
    inline void
    __enable_shared_from_this_helper(const __shared_count<>& __pn,
				     const enable_shared_from_this<_Tp1>*
				     __pe, const _Tp2* __px) CXX14_DETAIL_NOEXCEPT
    {
      if (__pe != 0)
	__pe->_M_weak_assign(const_cast<_Tp2*>(__px), __pn);
    }

  /**
   *  @brief  Create an object that is owned by a shared_ptr.
   *  @param  __a     An allocator.
   *  @param  __args  Arguments for the @a _Tp object's constructor.
   *  @return A shared_ptr that owns the newly created object.
   *  @throw  An exception thrown from @a _Alloc::allocate or from the
   *          constructor of @a _Tp.
   *
   *  A copy of @a __a will be used to allocate memory for the shared_ptr
   *  and the new object.
   */
  template<typename _Tp, typename _Alloc>
    inline shared_ptr<_Tp>
    allocate_shared(const _Alloc& __a)
    {
      return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a);
    }

  template<typename _Tp, typename _Alloc, typename _A1>
    inline shared_ptr<_Tp>
    allocate_shared(const _Alloc& __a, const _A1& __a1)
    {
      return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a,
			     cxx14::detail::smart_ptr::_Unwrap_ref<_A1>::apply(__a1));
    }

  // 1 元裸非 const 左值实参的引用转发：C++14 工厂按完美转发可把 `x`（int&）
  // 交给 `T(int&)` 构造函数；C++98 固定 `const _A1&` 会剥引用。这里经既有
  // _Ref_arg 承载格值（与 ref/cref 同一解包机制）把左值引用透传到最终构造点，
  // 不改 5 层 inplace 控制块链路。2~8 元不做（C++98 载体边界）。
  template<typename _Tp, typename _Alloc, typename _A1>
    inline typename cxx14::enable_if<
	cxx14::detail::smart_ptr::_Hunt_is_ref_wrapper<_A1>::value == false
	&& !cxx14::is_function<_A1>::value && !cxx14::is_array<_A1>::value
	/* 只有"必须非 const 左值引用"的目标构造函数才走 _Ref_arg 承载：
	 * 若目标同时可由 const _A1& 构造（会把 _Ref_arg 当 functor 存下并调用 →
	 * hard error），保持原有 const& 语义。 */
	&& !cxx14::is_constructible<_Tp, const _A1&>::value,
	shared_ptr<_Tp> >::type
    allocate_shared(const _Alloc& __a, _A1& __a1)
    {
      return cxx14::allocate_shared<_Tp>(
	  __a, cxx14::detail::smart_ptr::_Ref_arg<_A1>(__a1));
    }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2>
    inline shared_ptr<_Tp>
    allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2)
    {
      return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a,
			     cxx14::detail::smart_ptr::_Unwrap_ref<_A1>::apply(__a1), cxx14::detail::smart_ptr::_Unwrap_ref<_A2>::apply(__a2));
    }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2, typename _A3>
    inline shared_ptr<_Tp>
    allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a,
			     cxx14::detail::smart_ptr::_Unwrap_ref<_A1>::apply(__a1), cxx14::detail::smart_ptr::_Unwrap_ref<_A2>::apply(__a2), cxx14::detail::smart_ptr::_Unwrap_ref<_A3>::apply(__a3));
    }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2, typename _A3, typename _A4>
    inline shared_ptr<_Tp>
    allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
    {
      return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a,
			     cxx14::detail::smart_ptr::_Unwrap_ref<_A1>::apply(__a1), cxx14::detail::smart_ptr::_Unwrap_ref<_A2>::apply(__a2), cxx14::detail::smart_ptr::_Unwrap_ref<_A3>::apply(__a3), cxx14::detail::smart_ptr::_Unwrap_ref<_A4>::apply(__a4));
    }

  /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
  CXX14_GEN_SHARED_PTR_ALLOCATE_SHARED(5)
  CXX14_GEN_SHARED_PTR_ALLOCATE_SHARED(6)
  CXX14_GEN_SHARED_PTR_ALLOCATE_SHARED(7)
  CXX14_GEN_SHARED_PTR_ALLOCATE_SHARED(8)


  /**
   *  @brief  Create an object that is owned by a shared_ptr.
   *  @param  __args  Arguments for the @a _Tp object's constructor.
   *  @return A shared_ptr that owns the newly created object.
   *  @throw  ::std::bad_alloc, or an exception thrown from the
   *          constructor of @a _Tp.
   */
  template<typename _Tp>
    inline shared_ptr<_Tp>
    make_shared()
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return cxx14::allocate_shared<_Tp>(::cxx14::allocator<_Tp_nc>());
    }

  template<typename _Tp, typename _A1>
    inline shared_ptr<_Tp>
    make_shared(const _A1& __a1)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return cxx14::allocate_shared<_Tp>(::cxx14::allocator<_Tp_nc>(),
				       __a1);
    }

  // 1 元裸非 const 左值实参的引用转发（机制同 allocate_shared 同名重载；
  // `make_shared<T>(x)` 支持 `T(int&)`）。
  template<typename _Tp, typename _A1>
    inline typename cxx14::enable_if<
	cxx14::detail::smart_ptr::_Hunt_is_ref_wrapper<_A1>::value == false
	&& !cxx14::is_function<_A1>::value && !cxx14::is_array<_A1>::value
	/* 只有"必须非 const 左值引用"的目标构造函数才走 _Ref_arg 承载；否则
	 * 目标可能把 _Ref_arg 当 functor 存下并在调用时 hard error，保持 const& 语义。 */
	&& !cxx14::is_constructible<_Tp, const _A1&>::value,
	shared_ptr<_Tp> >::type
    make_shared(_A1& __a1)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return cxx14::allocate_shared<_Tp>(
	  ::cxx14::allocator<_Tp_nc>(),
	  cxx14::detail::smart_ptr::_Ref_arg<_A1>(__a1));
    }

  template<typename _Tp, typename _A1, typename _A2>
    inline shared_ptr<_Tp>
    make_shared(const _A1& __a1, const _A2& __a2)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return cxx14::allocate_shared<_Tp>(::cxx14::allocator<_Tp_nc>(),
				       __a1, __a2);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3>
    inline shared_ptr<_Tp>
    make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return cxx14::allocate_shared<_Tp>(::cxx14::allocator<_Tp_nc>(),
				       __a1, __a2, __a3);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
    inline shared_ptr<_Tp>
    make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return cxx14::allocate_shared<_Tp>(::cxx14::allocator<_Tp_nc>(),
				       __a1, __a2, __a3, __a4);
    }

  /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
  CXX14_GEN_SHARED_PTR_MAKE_SHARED(5)
  CXX14_GEN_SHARED_PTR_MAKE_SHARED(6)
  CXX14_GEN_SHARED_PTR_MAKE_SHARED(7)
  CXX14_GEN_SHARED_PTR_MAKE_SHARED(8)


  /// std::hash specialization for shared_ptr.
  /// 按 get() 哈希；**元素指针** element_type* 而非 _Tp*（_Tp 为数组类型时
  /// _Tp* 是指向数组的指针，与 get() 的 element_type* 不匹配，HUNT-R1-C4-04）。
  template<typename _Tp>
    struct hash<shared_ptr<_Tp> >
    : public __hash_base<size_t, shared_ptr<_Tp> >
    {
      size_t
      operator()(const shared_ptr<_Tp>& __s) const CXX14_DETAIL_NOEXCEPT
      { return ::cxx14::hash<typename shared_ptr<_Tp>::element_type*>()(__s.get()); }
    };

  // @} group pointer_abstractions

} // namespace

// C++98 无法原样编译的 GCC 原文（相邻 `>>`、函数模板默认模板实参等）见
// third_party/gcc-6.4/reference/bits/shared_ptr.h；正文用 `> >` 与等价 typedef 改写。


/* 5~8 元生成宏用后回收：只在本头内生效，不污染包含者。 */
#undef CXX14_GEN_SHARED_PTR_TAG_CTOR
#undef CXX14_GEN_SHARED_PTR_ALLOC_SHARED_FRIEND
#undef CXX14_GEN_SHARED_PTR_ALLOCATE_SHARED
#undef CXX14_GEN_SHARED_PTR_MAKE_SHARED
#undef CXX14_SMART_PTR_UNWRAP_ARG_NAMES_5
#undef CXX14_SMART_PTR_UNWRAP_ARG_NAMES_6
#undef CXX14_SMART_PTR_UNWRAP_ARG_NAMES_7
#undef CXX14_SMART_PTR_UNWRAP_ARG_NAMES_8

#endif // CXX14_SHARED_PTR_H
