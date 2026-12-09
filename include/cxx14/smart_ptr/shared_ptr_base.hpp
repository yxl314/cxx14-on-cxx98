// 改造自 GCC 6.4 libstdc++ bits/shared_ptr_base.h —— 纯 C++98 移植版。
// 移植原则：逐行保留 GCC 原文，只替换 C++98 缺失的语法/设施；
// 等价物集中在 <cxx14/detail/platform/support/ext_shim.hpp>（cxx14::__gnu_cxx / cxx14::std / 宏）。
// 行号与 GCC 6.4 原文件基本一一对应，便于溯源对照。
// 宏兼容层在 include guard 内按“拥有者”模式引入（见 CXX14_EXT_SHIM_OWNS_BASE）。
//
// ===========================================================================
// B 类边界（文档 docs/cxx14模拟-03-智能指针.md §2 判定；改动前必读）
//
//   1) make_shared / allocate_shared 变参元数上限 = 8
//      文档 §2「B 有边界」：C++14 的 `_Args&&...` 变参模板在 C++98 展开为
//      0~8 元固定重载——0~4 元逐字保留在正文（保真度），5~8 元由本头
//      CXX14_GEN_SP_* 宏按元数表生成；**9 元及以上没有重载**，由负向用例
//      tests/negative/neg_make_shared_nine_args.cpp 固化。超出时按 C++98
//      惯例改写为显式 `new T(...)` + shared_ptr 构造。
//
//   2) 移动语义一律用 cxx14::tag<T> 载体（不伪造 T&&）
//      C++98 无右值引用：__shared_count / __weak_count / __shared_ptr /
//      __weak_ptr 的移动构造、移动赋值一律接受 `const cxx14::tag<T>&`，
//      调用点写 `cxx14::move(x)`（见 docs/cxx14兼容说明.md §4）；被移动方
//      保证源对象置于可析构/可赋值的空状态。
//
//   3) 引用计数用编译器原子内建 / 平台锁，不用 C++98 标准库原子
//      _Sp_counted_base 按 libstdc++ 原样调用
//      __gnu_cxx::__atomic_add_dispatch / __atomic_load_n /
//      __atomic_compare_exchange_n：有 __atomic_* 内建（GCC>=4.7）时直接用
//      内建；无内建时由 <cxx14/detail/platform/support/ext_shim.hpp> 回退到 __sync_* 或平台
//      自旋锁（_Sp_lock_pool）。三档锁策略 _S_single/_S_mutex/_S_atomic 见
//      _Sp_counted_base 特化。
//
//   4) 单一 seq_cst 政策（docs/cxx14差分-04-并发套件.md）
//      本头保留 GCC 原文的 __ATOMIC_* token（保真度优先；ext_shim 在无内建
//      路径忽略 order 形参、语义固定 seq_cst）；**公开原子自由函数面**
//      （shared_ptr_atomic.hpp）不暴露 memory_order / *_explicit / volatile
//      形态。公开面语义恒为 seq_cst。
//
// 已知降级 / 限制：
//   * enable_shared_from_this 只提供 C++11 的 shared_from_this()；
//     C++17 的 weak_from_this() 不提供（C++17 及以后一律排除）。
//   * shared_ptr::unique() 属 D 类（C++17 废弃 / C++20 移除），本库不提供；
//     需要「是否唯一持有」的判定用 use_count() == 1（故不再从本头导出
//     unique()，见 docs/cxx14差分-03 §4）。
//   * get_deleter 在 -fno-rtti 下不可用（返回 0，见 shared_ptr.hpp）。
// ===========================================================================

// shared_ptr and weak_ptr implementation details -*- C++ -*-

// Copyright (C) 2007-2016 Free Software Foundation, Inc.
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

/** @file bits/shared_ptr_base.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{memory}
 */

#ifndef CXX14_SHARED_PTR_BASE_H
#define CXX14_SHARED_PTR_BASE_H 1
#ifndef CXX14_EXT_SHIM_ACTIVE
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/smart_ptr/detail/ext_shim_include.hpp>
# define CXX14_EXT_SHIM_OWNS_BASE 1
#endif
#include <cxx14/detail/smart_ptr/compare_ops.hpp>
#include <typeinfo>
#include <cxx14/smart_ptr/detail/variadic_pp_include.hpp>

/* ===========================================================================
   5~8 元新增档的生成宏（P1 受限版）。

   背景：GCC 6.4 原文用变参模板 `_Args&&...` 实现 make_shared/allocate_shared
   的就地构造；C++98 展开为 0~8 元固定重载。0~4 元是逐字改造、保留在正文里
   不动（移植保真度），5~8 元是本库新增档，用下面的宏按元数表生成，避免
   32 处手写样板。

   约束（勿改）：
     * 宏体内**字面写出** make_shared / allocate_shared / shared_ptr /
       __shared_ptr / __shared_count / _Sp_counted_ptr_inplace 等符号名；
       port_audit.py 的“结构覆盖”是按单文件字符串包含判定的，不能用
       make_##name 之类拼接（否则被审计文件里没有字面 token）。
     * 元数表 CXX14_DETAIL_PP_TYPENAME_n / CONST_PARAMS_n / ARG_NAMES_n /
       COMMA_IF_n 来自 <cxx14/detail/platform/support/variadic_pp.hpp>（无 include 的 system_header，
       抑制 -pedantic 的变参宏定义告警）。
     * 每个宏只在本文件内定义/使用，用后立即 #undef，避免外泄到使用者。
   =========================================================================== */

/* _Sp_counted_ptr_inplace 的 5~8 元就地构造。 */
#define CXX14_GEN_SP_INPLACE_CTOR(n)                                           \
	template<CXX14_DETAIL_PP_TYPENAME_##n>                                            \
	_Sp_counted_ptr_inplace(                                                   \
		_Alloc __a CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_CONST_PARAMS_##n)            \
	: _M_impl(__a)                                                             \
	{                                                                          \
	  /* _GLIBCXX_RESOLVE_LIB_DEFECTS 2070. allocate_shared should use        \
	     allocator_traits<A>::construct */                                     \
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),                       \
	      CXX14_DETAIL_PP_ARG_NAMES_##n); /* might throw */                           \
	}

/* __shared_count 的 5~8 元 make_shared tag 构造。 */
#define CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(n)                                  \
	template<typename _Tp, typename _Alloc                                   \
	         CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                    \
	__shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,              \
	               CXX14_DETAIL_PP_CONST_PARAMS_##n)                                  \
	: _M_pi(0)                                                                 \
	{                                                                          \
	  typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;           \
	  /* 局部变量名避开生成形参 __a2（-Wshadow / -Werror 下会报遮蔽）。 */     \
	  typename _Sp_cp_type::__allocator_type __alloc2(__a);                        \
	  __allocated_ptr<typename _Sp_cp_type::__allocator_type> __guard          \
	      = ::cxx14::__allocate_guarded(__alloc2);                                     \
	  _Sp_cp_type* __mem = __guard.get();                                      \
	  ::new (__mem) _Sp_cp_type(__a,                                          \
	                            CXX14_DETAIL_PP_ARG_NAMES_##n);                       \
	  _M_pi = __mem;                                                           \
	  __guard.release();                                                       \
	}

/* __shared_ptr 的 5~8 元 tag 构造（RTTI 档：经 _M_get_deleter 取回对象指针）。 */
#define CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_RTTI(n)                               \
	template<typename _Alloc CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>    \
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,                \
	             CXX14_DETAIL_PP_CONST_PARAMS_##n)                                    \
	: _M_ptr(), _M_refcount(__tag, (_Tp*)0, __a,                              \
	                        CXX14_DETAIL_PP_ARG_NAMES_##n)                            \
	{                                                                          \
	  void* __p = _M_refcount._M_get_deleter(typeid(_Sp_make_shared_tag));     \
	  _M_ptr = static_cast<_Tp*>(__p);                                         \
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);           \
	}

/* __shared_ptr 的 5~8 元 tag 构造（无 RTTI 档：allocator_traits 就地构造 +
   _Deleter 指针构造，逐行对齐 0~4 元的 #else 分支）。 */
#define CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI(n)                             \
	template<typename _Alloc CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>    \
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,                \
	             CXX14_DETAIL_PP_CONST_PARAMS_##n)                                    \
	: _M_ptr(), _M_refcount()                                                  \
	{                                                                          \
	  (void)__tag; /* -fno-rtti 路径不使用 __tag */                            \
	  typedef typename allocator_traits<_Alloc>::template                      \
	    rebind_traits<typename std::remove_cv<_Tp>::type> __traits;            \
	  _Deleter<typename __traits::allocator_type> __del;                       \
	  __del._M_alloc = typename __traits::allocator_type(__a);                 \
	  __allocated_ptr<typename __traits::allocator_type> __guard               \
	      = ::cxx14::__allocate_guarded(__del._M_alloc);                           \
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();    \
	  /* _GLIBCXX_RESOLVE_LIB_DEFECTS 2070. allocate_shared should use         \
	     allocator_traits<A>::construct */                                     \
	  __traits::construct(__del._M_alloc, __ptr,                               \
	                      CXX14_DETAIL_PP_ARG_NAMES_##n);                             \
	  __guard.release();                                                       \
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);               \
	  _M_refcount._M_swap(__count);                                            \
	  _M_ptr = __ptr;                                                          \
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);           \
	}

/* __allocate_shared 的 5~8 元友元声明（__shared_ptr 的 tag 构造是 protected）。 */
#define CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(n)                                 \
	template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc               \
	         CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                    \
	friend __shared_ptr<_Tp1, _Lp1>                                            \
	__allocate_shared(const _Alloc& __a CXX14_DETAIL_PP_COMMA_IF_##n                  \
	                  CXX14_DETAIL_PP_CONST_PARAMS_##n);

/* __allocate_shared 的 5~8 元自由函数。 */
#define CXX14_GEN_SP_ALLOCATE_SHARED(n)                                        \
  template<typename _Tp, _Lock_policy _Lp, typename _Alloc                     \
           CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                        \
    inline __shared_ptr<_Tp, _Lp>                                              \
    __allocate_shared(const _Alloc& __a CXX14_DETAIL_PP_COMMA_IF_##n                  \
                      CXX14_DETAIL_PP_CONST_PARAMS_##n)                               \
    {                                                                          \
      return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a                  \
                                    CXX14_DETAIL_PP_COMMA_IF_##n                      \
                                    CXX14_DETAIL_PP_ARG_NAMES_##n);                   \
    }

/* __make_shared 的 5~8 元自由函数。 */
#define CXX14_GEN_SP_MAKE_SHARED(n)                                            \
  template<typename _Tp, _Lock_policy _Lp                                      \
           CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                        \
    inline __shared_ptr<_Tp, _Lp>                                              \
    __make_shared(CXX14_DETAIL_PP_CONST_PARAMS_##n)                                   \
    {                                                                          \
      typedef typename std::remove_const<_Tp>::type _Tp_nc;                    \
      return __allocate_shared<_Tp, _Lp>(std::allocator<_Tp_nc>()              \
                                         CXX14_DETAIL_PP_COMMA_IF_##n                 \
                                         CXX14_DETAIL_PP_ARG_NAMES_##n);              \
    }

namespace cxx14
{
CXX14_BEGIN_NAMESPACE_VERSION

  template<typename _Tp, typename _Del>
    class unique_ptr;


 /**
   *  @brief  Exception possibly thrown by @c shared_ptr.
   *  @ingroup exceptions
   */
  class bad_weak_ptr : public std::exception
  {
  public:
    virtual char const* what() const throw()
    { return "bad_weak_ptr"; }

    virtual ~bad_weak_ptr() throw()
    { }
  };

  // Substitute for bad_weak_ptr object in the case of -fno-exceptions.
  inline void
  __throw_bad_weak_ptr()
  { CXX14_THROW_OR_ABORT(bad_weak_ptr()); }


  // Empty helper class except when the template argument is _S_mutex.
  template<_Lock_policy _Lp>
    class _Mutex_base
    {
    protected:
      // The atomic policy uses fully-fenced builtins, single doesn't care.
      enum { _S_need_barriers = 0 };
    };

  template<>
    class _Mutex_base<_S_mutex>
    : public ::cxx14::spinlock
    {
    protected:
      // This policy is used when atomic builtins are not available.
      // The replacement atomic operations might not have the necessary
      // memory barriers.
      enum { _S_need_barriers = 1 };
    };

  template<_Lock_policy _Lp = __default_lock_policy>
    class _Sp_counted_base
    : public _Mutex_base<_Lp>
    {
    public:  
      _Sp_counted_base() 
      : _M_use_count(1), _M_weak_count(1) { }
      
      virtual
      ~_Sp_counted_base() 
      { }
  
      // Called when _M_use_count drops to zero, to release the resources
      // managed by *this.
      virtual void
      _M_dispose() = 0;
      
      // Called when _M_weak_count drops to zero.
      virtual void
      _M_destroy() 
      { delete this; }
      
      virtual void*
      _M_get_deleter(const std::type_info&) = 0;

      void
      _M_add_ref_copy()
      { ::cxx14::atomic_contract::atomic_ref_add(&_M_use_count, 1); }
  
      void
      _M_add_ref_lock();

      bool
      _M_add_ref_lock_nothrow();

      void
      _M_release() 
      {
        // Be race-detector-friendly.  For more info see bits/c++config.
        CXX14_SYNCHRONIZATION_HAPPENS_BEFORE(&_M_use_count);
	if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_use_count, -1) == 1)
	  {
            CXX14_SYNCHRONIZATION_HAPPENS_AFTER(&_M_use_count);
	    _M_dispose();
	    // There must be a memory barrier between dispose() and destroy()
	    // to ensure that the effects of dispose() are observed in the
	    // thread that runs destroy().
	    // See http://gcc.gnu.org/ml/libstdc++/2005-11/msg00136.html
	    if (_Mutex_base<_Lp>::_S_need_barriers)
	      {
		::cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	      }

            // Be race-detector-friendly.  For more info see bits/c++config.
            CXX14_SYNCHRONIZATION_HAPPENS_BEFORE(&_M_weak_count);
	    if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_weak_count,
							 -1) == 1)
              {
                CXX14_SYNCHRONIZATION_HAPPENS_AFTER(&_M_weak_count);
	        _M_destroy();
              }
	  }
      }
  
      void
      _M_weak_add_ref() 
      { ::cxx14::atomic_contract::atomic_ref_add(&_M_weak_count, 1); }

      void
      _M_weak_release() 
      {
        // Be race-detector-friendly. For more info see bits/c++config.
        CXX14_SYNCHRONIZATION_HAPPENS_BEFORE(&_M_weak_count);
	if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_weak_count, -1) == 1)
	  {
            CXX14_SYNCHRONIZATION_HAPPENS_AFTER(&_M_weak_count);
	    if (_Mutex_base<_Lp>::_S_need_barriers)
	      {
	        // See _M_release(),
	        // destroy() must observe results of dispose()
		::cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	      }
	    _M_destroy();
	  }
      }
  
      long
      _M_get_use_count() const 
      {
        // No memory barrier is used here so there is no synchronization
        // with other threads.
        return ::cxx14::atomic_contract::atomic_ref_load_relaxed(&_M_use_count);
      }

    private:  
      _Sp_counted_base(_Sp_counted_base const&);
      _Sp_counted_base& operator=(_Sp_counted_base const&);

      _Atomic_word  _M_use_count;     // #shared
      _Atomic_word  _M_weak_count;    // #weak + (#shared != 0)
    };

  template<>
    inline void
    _Sp_counted_base<_S_single>::
    _M_add_ref_lock()
    {
      if (_M_use_count == 0)
	__throw_bad_weak_ptr();
      ++_M_use_count;
    }

  template<>
    inline void
    _Sp_counted_base<_S_mutex>::
    _M_add_ref_lock()
    {
      ::cxx14::CXX14_ATOMIC_LOCK_GUARD< ::cxx14::spinlock > sentry(*this);
      if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_use_count, 1) == 0)
	{
	  _M_use_count = 0;
	  __throw_bad_weak_ptr();
	}
    }

  template<> 
    inline void
    _Sp_counted_base<_S_atomic>::
    _M_add_ref_lock()
    {
      // Perform lock-free add-if-not-zero operation.
      // 引用计数实现上界为 int（_Atomic_word 即 int；标准 use_count 语义
      // 保证不会达到 long 上界），显式收窄消除 -Wconversion 告警，值域不变。
      _Atomic_word __count = static_cast<_Atomic_word>(_M_get_use_count());
      do
	{
	  if (__count == 0)
	    __throw_bad_weak_ptr();
	  // Replace the current counter value with the old value + 1, as
	  // long as it's not changed meanwhile. 
	}
      while (!::cxx14::atomic_contract::atomic_ref_compare_exchange(&_M_use_count, __count, __count + 1));
    }

  template<>
    inline bool
    _Sp_counted_base<_S_single>::
    _M_add_ref_lock_nothrow()
    {
      if (_M_use_count == 0)
	return false;
      ++_M_use_count;
      return true;
    }

  template<>
    inline bool
    _Sp_counted_base<_S_mutex>::
    _M_add_ref_lock_nothrow()
    {
      ::cxx14::CXX14_ATOMIC_LOCK_GUARD< ::cxx14::spinlock > sentry(*this);
      if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_use_count, 1) == 0)
	{
	  _M_use_count = 0;
	  return false;
	}
      return true;
    }

  template<>
    inline bool
    _Sp_counted_base<_S_atomic>::
    _M_add_ref_lock_nothrow()
    {
      // Perform lock-free add-if-not-zero operation.
      // 引用计数实现上界为 int（_Atomic_word 即 int；标准 use_count 语义
      // 保证不会达到 long 上界），显式收窄消除 -Wconversion 告警，值域不变。
      _Atomic_word __count = static_cast<_Atomic_word>(_M_get_use_count());
      do
	{
	  if (__count == 0)
	    return false;
	  // Replace the current counter value with the old value + 1, as
	  // long as it's not changed meanwhile.
	}
      while (!::cxx14::atomic_contract::atomic_ref_compare_exchange(&_M_use_count, __count, __count + 1));
      return true;
    }

  template<>
    inline void
    _Sp_counted_base<_S_single>::_M_add_ref_copy()
    { ++_M_use_count; }

  template<>
    inline void
    _Sp_counted_base<_S_single>::_M_release() 
    {
      if (--_M_use_count == 0)
        {
          _M_dispose();
          if (--_M_weak_count == 0)
            _M_destroy();
        }
    }

  template<>
    inline void
    _Sp_counted_base<_S_single>::_M_weak_add_ref() 
    { ++_M_weak_count; }

  template<>
    inline void
    _Sp_counted_base<_S_single>::_M_weak_release() 
    {
      if (--_M_weak_count == 0)
        _M_destroy();
    }

  template<>
    inline long
    _Sp_counted_base<_S_single>::_M_get_use_count() const 
    { return _M_use_count; }


  // Forward declarations.
  template<typename _Tp, _Lock_policy _Lp = __default_lock_policy>
    class __shared_ptr;

  template<typename _Tp, _Lock_policy _Lp = __default_lock_policy>
    class __weak_ptr;

  template<typename _Tp, _Lock_policy _Lp = __default_lock_policy>
    class __enable_shared_from_this;

  template<typename _Tp>
    class shared_ptr;

  template<typename _Tp>
    class weak_ptr;

  template<typename _Tp>
    struct owner_less;

  template<typename _Tp>
    class enable_shared_from_this;

  template<_Lock_policy _Lp = __default_lock_policy>
    class __weak_count;

  template<_Lock_policy _Lp = __default_lock_policy>
    class __shared_count;


  // Counted ptr with no deleter or allocator support
  template<typename _Ptr, _Lock_policy _Lp>
    class _Sp_counted_ptr final : public _Sp_counted_base<_Lp>
    {
    public:
      explicit
      _Sp_counted_ptr(_Ptr __p) 
      : _M_ptr(__p) { }

      virtual void
      _M_dispose() 
      { delete _M_ptr; }

      virtual void
      _M_destroy() 
      { delete this; }

      virtual void*
      _M_get_deleter(const std::type_info&) 
      { return nullptr; }

      _Sp_counted_ptr(const _Sp_counted_ptr&);
      _Sp_counted_ptr& operator=(const _Sp_counted_ptr&);

    private:
      _Ptr             _M_ptr;
    };

  template<>
    inline void
    _Sp_counted_ptr<nullptr_t, _S_single>::_M_dispose() { }

  template<>
    inline void
    _Sp_counted_ptr<nullptr_t, _S_mutex>::_M_dispose() { }

  template<>
    inline void
    _Sp_counted_ptr<nullptr_t, _S_atomic>::_M_dispose() { }

  template<int _Nm, typename _Tp,
	   bool __use_ebo = !__is_final(_Tp) && __is_empty(_Tp)>
    struct _Sp_ebo_helper;

  /// Specialization using EBO.
  template<int _Nm, typename _Tp>
    struct _Sp_ebo_helper<_Nm, _Tp, true> : private _Tp
    {
      explicit _Sp_ebo_helper(const _Tp& __tp) : _Tp(__tp) { }

      static _Tp&
      _S_get(_Sp_ebo_helper& __eboh) { return static_cast<_Tp&>(__eboh); }
    };

  /// Specialization not using EBO.
  template<int _Nm, typename _Tp>
    struct _Sp_ebo_helper<_Nm, _Tp, false>
    {
      explicit _Sp_ebo_helper(const _Tp& __tp) : _M_tp(__tp) { }

      static _Tp&
      _S_get(_Sp_ebo_helper& __eboh)
      { return __eboh._M_tp; }

    private:
      _Tp _M_tp;
    };

  // Support for custom deleter and/or allocator
  template<typename _Ptr, typename _Deleter, typename _Alloc, _Lock_policy _Lp>
    class _Sp_counted_deleter final : public _Sp_counted_base<_Lp>
    {
      class _Impl : _Sp_ebo_helper<0, _Deleter>, _Sp_ebo_helper<1, _Alloc>
      {
	typedef _Sp_ebo_helper<0, _Deleter>	_Del_base;
	typedef _Sp_ebo_helper<1, _Alloc>	_Alloc_base;

      public:
	_Impl(_Ptr __p, _Deleter __d, const _Alloc& __a) 
	: _Del_base(__d), _Alloc_base(__a), _M_ptr(__p)
	{ }

	_Deleter& _M_del() { return _Del_base::_S_get(*this); }
	_Alloc& _M_alloc() { return _Alloc_base::_S_get(*this); }

	_Ptr _M_ptr;
      };

    public:
      typedef _Sp_alloc_rebind<_Alloc, _Sp_counted_deleter> __allocator_type;

      // __d(__p) must not throw.
      _Sp_counted_deleter(_Ptr __p, _Deleter __d) 
      : _M_impl(__p, __d, _Alloc()) { }

      // __d(__p) must not throw.
      _Sp_counted_deleter(_Ptr __p, _Deleter __d, const _Alloc& __a) 
      : _M_impl(__p, __d, __a) { }

      ~_Sp_counted_deleter() { }

      virtual void
      _M_dispose() 
      { _M_impl._M_del()(_M_impl._M_ptr); }

      virtual void
      _M_destroy() 
      {
	__allocator_type __a(_M_impl._M_alloc());
	__allocated_ptr<__allocator_type> __guard_ptr(__a, this);
	this->~_Sp_counted_deleter();
      }

      virtual void*
      _M_get_deleter(const std::type_info& __ti) 
      {
#if CXX14_COMPILER_HAS_RTTI
	// _GLIBCXX_RESOLVE_LIB_DEFECTS
	// 2400. shared_ptr's get_deleter() should use addressof()
        return __ti == typeid(_Deleter)
	  ? ::cxx14::addressof(_M_impl._M_del())
	  : nullptr;
#else
        // -fno-rtti：无法比较 type_info（GCC 原实现在此分支同样不查 type）；
        // 显式标注形参未用，避免 -Wunused-parameter（CXX14_COMPILER_HAS_RTTI=0 构建）。
        (void)__ti;
        return nullptr;
#endif
      }

    private:
      _Impl _M_impl;
    };

  // helpers for make_shared / allocate_shared

  struct _Sp_make_shared_tag { };

  template<typename _Tp, typename _Alloc, _Lock_policy _Lp>
    class _Sp_counted_ptr_inplace final : public _Sp_counted_base<_Lp>
    {
      class _Impl : _Sp_ebo_helper<0, _Alloc>
      {
	typedef _Sp_ebo_helper<0, _Alloc>	_A_base;

      public:
	explicit _Impl(_Alloc __a) : _A_base(__a) { }

	_Alloc& _M_alloc() { return _A_base::_S_get(*this); }

	::cxx14::detail::aligned_buffer<_Tp> _M_storage;
      };

    public:
      typedef _Sp_alloc_rebind<_Alloc, _Sp_counted_ptr_inplace> __allocator_type;

	_Sp_counted_ptr_inplace(_Alloc __a)
	: _M_impl(__a)
	{
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070.  allocate_shared should use allocator_traits<A>::construct
	  allocator_traits<_Alloc>::construct(__a, _M_ptr()); // might throw
	}

      template<typename _A1>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1)
	: _M_impl(__a)
	{
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070.  allocate_shared should use allocator_traits<A>::construct
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1); // might throw
	}

      template<typename _A1, typename _A2>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2)
	: _M_impl(__a)
	{
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070.  allocate_shared should use allocator_traits<A>::construct
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1, __a2); // might throw
	}

      template<typename _A1, typename _A2, typename _A3>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2, const _A3& __a3)
	: _M_impl(__a)
	{
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070.  allocate_shared should use allocator_traits<A>::construct
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1, __a2, __a3); // might throw
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
	: _M_impl(__a)
	{
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070.  allocate_shared should use allocator_traits<A>::construct
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1, __a2, __a3, __a4); // might throw
	}

      /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
      CXX14_GEN_SP_INPLACE_CTOR(5)
      CXX14_GEN_SP_INPLACE_CTOR(6)
      CXX14_GEN_SP_INPLACE_CTOR(7)
      CXX14_GEN_SP_INPLACE_CTOR(8)


      ~_Sp_counted_ptr_inplace() { }

      virtual void
      _M_dispose() 
      {
	allocator_traits<_Alloc>::destroy(_M_impl._M_alloc(), _M_ptr());
      }

      // Override because the allocator needs to know the dynamic type
      virtual void
      _M_destroy() 
      {
	__allocator_type __a(_M_impl._M_alloc());
	__allocated_ptr<__allocator_type> __guard_ptr(__a, this);
	this->~_Sp_counted_ptr_inplace();
      }

      // Sneaky trick so __shared_ptr can get the managed pointer
      virtual void*
      _M_get_deleter(const std::type_info& __ti) 
      {
#if CXX14_COMPILER_HAS_RTTI
	if (__ti == typeid(_Sp_make_shared_tag))
	  return const_cast<typename remove_cv<_Tp>::type*>(_M_ptr());
#else
	(void)__ti; // -fno-rtti：不比较 type_info
#endif
	return nullptr;
      }

    private:
      _Tp* _M_ptr() { return _M_impl._M_storage._M_ptr(); }

      _Impl _M_impl;
    };

  // The default deleter for shared_ptr<T[]> and shared_ptr<T[N]>.
  // 数组形态的裸指针必须用 delete[] 释放（BUG-SMARTPTR-001：C++98 移植版把
  // element_type 改为 remove_extent 后，shared_ptr<T[]> 可从裸数组指针构造，
  // 但单对象控制块 _Sp_counted_ptr 的 _M_dispose 走 delete，导致 bad-free /
  // 堆破坏）。与 GCC 6.4 之后的 libstdc++（__sp_array_delete）一致：数组形态
  // 改走 _Sp_counted_deleter + 本删除器，由 delete[] 释放。
  struct __sp_array_delete
  {
    template<typename _Yp>
      void operator()(_Yp* __p) const { delete[] __p; }
  };

  template<_Lock_policy _Lp>
    class __shared_count
    {
    public:
      __shared_count() : _M_pi(0)
      { }

      template<typename _Ptr>
        explicit
	__shared_count(_Ptr __p) : _M_pi(0)
	{
	  _M_init_ptr(__p);
	}

      // 数组形态（shared_ptr<T[]> / shared_ptr<T[N]>）的控制块：改用
      // _Sp_counted_deleter + __sp_array_delete，保证 delete[] 语义。
      // C++11 的 libstdc++ 用 true_type/false_type 重载选择控制块形态；
      // C++98 不能用委托构造函数，故两条重载都显式初始化 _M_pi。
      template<typename _Ptr>
	__shared_count(_Ptr __p, true_type) : _M_pi(0)
	{
	  _M_init_deleter(__p, __sp_array_delete(), allocator<void>());
	}

      template<typename _Ptr>
	__shared_count(_Ptr __p, false_type) : _M_pi(0)
	{
	  _M_init_ptr(__p);
	}

      template<typename _Ptr, typename _Deleter>
	__shared_count(_Ptr __p, _Deleter __d)
	: _M_pi(0)
	{
	  _M_init_deleter(__p, __d, allocator<void>());
	}

      template<typename _Ptr, typename _Deleter, typename _Alloc>
	__shared_count(_Ptr __p, _Deleter __d, _Alloc __a) : _M_pi(0)
	{
	  _M_init_deleter(__p, __d, __a);
	}

      template<typename _Tp, typename _Alloc>
	__shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a)
	: _M_pi(0)
	{
	  typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
	  typename _Sp_cp_type::__allocator_type __a2(__a);
	  __allocated_ptr<typename _Sp_cp_type::__allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__a2);
	  _Sp_cp_type* __mem = __guard.get();
	  ::new (__mem) _Sp_cp_type(__a);
	  _M_pi = __mem;
	  __guard.release();
	}

      template<typename _Tp, typename _Alloc, typename _A1>
	__shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
		       const _A1& __arg1)
	: _M_pi(0)
	{
	  typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
	  typename _Sp_cp_type::__allocator_type __a2(__a);
	  __allocated_ptr<typename _Sp_cp_type::__allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__a2);
	  _Sp_cp_type* __mem = __guard.get();
	  ::new (__mem) _Sp_cp_type(__a,
				    __arg1);
	  _M_pi = __mem;
	  __guard.release();
	}

      template<typename _Tp, typename _Alloc, typename _A1, typename _A2>
	__shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
		       const _A1& __arg1, const _A2& __arg2)
	: _M_pi(0)
	{
	  typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
	  typename _Sp_cp_type::__allocator_type __a2(__a);
	  __allocated_ptr<typename _Sp_cp_type::__allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__a2);
	  _Sp_cp_type* __mem = __guard.get();
	  ::new (__mem) _Sp_cp_type(__a,
				    __arg1, __arg2);
	  _M_pi = __mem;
	  __guard.release();
	}

      template<typename _Tp, typename _Alloc, typename _A1, typename _A2, typename _A3>
	__shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
		       const _A1& __arg1, const _A2& __arg2, const _A3& __arg3)
	: _M_pi(0)
	{
	  typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
	  typename _Sp_cp_type::__allocator_type __a2(__a);
	  __allocated_ptr<typename _Sp_cp_type::__allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__a2);
	  _Sp_cp_type* __mem = __guard.get();
	  ::new (__mem) _Sp_cp_type(__a,
				    __arg1, __arg2, __arg3);
	  _M_pi = __mem;
	  __guard.release();
	}

      template<typename _Tp, typename _Alloc, typename _A1, typename _A2, typename _A3, typename _A4>
	__shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
		       const _A1& __arg1, const _A2& __arg2, const _A3& __arg3, const _A4& __arg4)
	: _M_pi(0)
	{
	  typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
	  typename _Sp_cp_type::__allocator_type __a2(__a);
	  __allocated_ptr<typename _Sp_cp_type::__allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__a2);
	  _Sp_cp_type* __mem = __guard.get();
	  ::new (__mem) _Sp_cp_type(__a,
				    __arg1, __arg2, __arg3, __arg4);
	  _M_pi = __mem;
	  __guard.release();
	}

      /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(5)
      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(6)
      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(7)
      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(8)



      // Special case for unique_ptr<_Tp,_Del> to provide the strong guarantee.
      template<typename _Tp, typename _Del>
        explicit
	__shared_count(const cxx14::tag<unique_ptr<_Tp, _Del> >& __rt) : _M_pi(0)
	{
	  unique_ptr<_Tp, _Del>& __r = __rt.get();
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2415. Inconsistency between unique_ptr and shared_ptr
	  if (__r.get() == nullptr)
	    return;

	  typedef typename unique_ptr<_Tp, _Del>::pointer _Ptr;
	  typedef typename conditional<is_reference<_Del>::value,
	      reference_wrapper<typename remove_reference<_Del>::type>,
	      _Del>::type _Del2;
	  typedef _Sp_counted_deleter<_Ptr, _Del2, allocator<void>, _Lp> _Sp_cd_type;
	  typedef allocator<_Sp_cd_type> _Alloc;
	  typedef allocator_traits<_Alloc> _Alloc_traits;
	  _Alloc __a;
	  _Sp_cd_type* __mem = _Alloc_traits::allocate(__a, 1);
	  _Alloc_traits::construct(__a, __mem, __r.release(),
				   __r.get_deleter());  // non-throwing
	  _M_pi = __mem;
	}

      // Throw bad_weak_ptr when __r._M_get_use_count() == 0.
      explicit __shared_count(const __weak_count<_Lp>& __r);

      // Does not throw if __r._M_get_use_count() == 0, caller must check.
      explicit __shared_count(const __weak_count<_Lp>& __r, std::nothrow_t);

      ~__shared_count() 
      {
	if (_M_pi != nullptr)
	  _M_pi->_M_release();
      }

      __shared_count(const __shared_count& __r) 
      : _M_pi(__r._M_pi)
      {
	if (_M_pi != 0)
	  _M_pi->_M_add_ref_copy();
      }

      __shared_count&
      operator=(const __shared_count& __r) 
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	if (__tmp != _M_pi)
	  {
	    if (__tmp != 0)
	      __tmp->_M_add_ref_copy();
	    if (_M_pi != 0)
	      _M_pi->_M_release();
	    _M_pi = __tmp;
	  }
	return *this;
      }

      void
      _M_swap(__shared_count& __r) 
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	__r._M_pi = _M_pi;
	_M_pi = __tmp;
      }

      long
      _M_get_use_count() const 
      { return _M_pi != 0 ? _M_pi->_M_get_use_count() : 0; }

      // 随 __shared_ptr::unique() 一并删除的内部辅助（D 类，见上）。

      void*
      _M_get_deleter(const std::type_info& __ti) const 
      { return _M_pi ? _M_pi->_M_get_deleter(__ti) : nullptr; }

      bool
      _M_less(const __shared_count& __rhs) const 
      { return std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      bool
      _M_less(const __weak_count<_Lp>& __rhs) const 
      { return std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      // Friend function injected into enclosing namespace and found by ADL
      friend inline bool
      operator==(const __shared_count& __a, const __shared_count& __b) 
      { return __a._M_pi == __b._M_pi; }

    private:
      friend class __weak_count<_Lp>;

      // 无删除器的单指针控制块（GCC 原文 __shared_count(_Ptr) 的 __try 块）。
      // 数组形态不会走到这里：__shared_ptr 的裸指针构造按 is_array 分派到
      // _Sp_counted_deleter + __sp_array_delete 的 delete[] 路径。
      template<typename _Ptr>
      void
      _M_init_ptr(_Ptr __p)
      {
	__try
	  {
	    _M_pi = new _Sp_counted_ptr<_Ptr, _Lp>(__p);
	  }
	__catch(...)
	  {
	    delete __p;
	    __throw_exception_again;
	  }
      }

      // C++98 没有委托构造函数：两参数/三参数删除器构造共用这段初始化。
      template<typename _Ptr, typename _Deleter, typename _Alloc>
      void
      _M_init_deleter(_Ptr __p, _Deleter __d, const _Alloc& __a)
      {
	typedef _Sp_counted_deleter<_Ptr, _Deleter, _Alloc, _Lp> _Sp_cd_type;
	__try
	  {
	    typename _Sp_cd_type::__allocator_type __a2(__a);
	    __allocated_ptr<typename _Sp_cd_type::__allocator_type> __guard
		= ::cxx14::__allocate_guarded(__a2);
	    _Sp_cd_type* __mem = __guard.get();
	    ::new (__mem) _Sp_cd_type(__p, __d, __a);
	    _M_pi = __mem;
	    __guard.release();
	  }
	__catch(...)
	  {
	    __d(__p); // Call _Deleter on __p.
	    __throw_exception_again;
	  }
      }

      _Sp_counted_base<_Lp>*  _M_pi;
    };


  template<_Lock_policy _Lp>
    class __weak_count
    {
    public:
      __weak_count() : _M_pi(nullptr)
      { }

      __weak_count(const __shared_count<_Lp>& __r) 
      : _M_pi(__r._M_pi)
      {
	if (_M_pi != nullptr)
	  _M_pi->_M_weak_add_ref();
      }

      __weak_count(const __weak_count& __r) 
      : _M_pi(__r._M_pi)
      {
	if (_M_pi != nullptr)
	  _M_pi->_M_weak_add_ref();
      }

      __weak_count(const cxx14::tag<__weak_count>& __r)
      : _M_pi(__r.get()._M_pi)
      { __r.get()._M_pi = nullptr; }

      ~__weak_count() 
      {
	if (_M_pi != nullptr)
	  _M_pi->_M_weak_release();
      }

      __weak_count&
      operator=(const __shared_count<_Lp>& __r) 
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	if (__tmp != nullptr)
	  __tmp->_M_weak_add_ref();
	if (_M_pi != nullptr)
	  _M_pi->_M_weak_release();
	_M_pi = __tmp;
	return *this;
      }

      __weak_count&
      operator=(const __weak_count& __r) 
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	if (__tmp != nullptr)
	  __tmp->_M_weak_add_ref();
	if (_M_pi != nullptr)
	  _M_pi->_M_weak_release();
	_M_pi = __tmp;
	return *this;
      }

      __weak_count&
      operator=(const cxx14::tag<__weak_count>& __r)
      {
	if (_M_pi != nullptr)
	  _M_pi->_M_weak_release();
	_M_pi = __r.get()._M_pi;
        __r.get()._M_pi = nullptr;
	return *this;
      }

      void
      _M_swap(__weak_count& __r) 
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	__r._M_pi = _M_pi;
	_M_pi = __tmp;
      }

      long
      _M_get_use_count() const 
      { return _M_pi != nullptr ? _M_pi->_M_get_use_count() : 0; }

      bool
      _M_less(const __weak_count& __rhs) const 
      { return std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      bool
      _M_less(const __shared_count<_Lp>& __rhs) const 
      { return std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      // Friend function injected into enclosing namespace and found by ADL
      friend inline bool
      operator==(const __weak_count& __a, const __weak_count& __b) 
      { return __a._M_pi == __b._M_pi; }

    private:
      friend class __shared_count<_Lp>;

      _Sp_counted_base<_Lp>*  _M_pi;
    };

  // Now that __weak_count is defined we can define this constructor:
  template<_Lock_policy _Lp>
    inline
    __shared_count<_Lp>::__shared_count(const __weak_count<_Lp>& __r)
    : _M_pi(__r._M_pi)
    {
      if (_M_pi != nullptr)
	_M_pi->_M_add_ref_lock();
      else
	__throw_bad_weak_ptr();
    }

  // Now that __weak_count is defined we can define this constructor:
  template<_Lock_policy _Lp>
    inline
    __shared_count<_Lp>::
    __shared_count(const __weak_count<_Lp>& __r, std::nothrow_t)
    : _M_pi(__r._M_pi)
    {
      if (_M_pi != nullptr)
	if (!_M_pi->_M_add_ref_lock_nothrow())
	  _M_pi = nullptr;
    }

  // Support for enable_shared_from_this.

  // Friend of __enable_shared_from_this.
  template<_Lock_policy _Lp, typename _Tp1, typename _Tp2>
    void
    __enable_shared_from_this_helper(const __shared_count<_Lp>&,
				     const __enable_shared_from_this<_Tp1,
				     _Lp>*, const _Tp2*) ;

  // Friend of enable_shared_from_this.
  template<typename _Tp1, typename _Tp2>
    void
    __enable_shared_from_this_helper(const __shared_count<>&,
				     const enable_shared_from_this<_Tp1>*,
				     const _Tp2*) ;

  template<_Lock_policy _Lp>
    inline void
    __enable_shared_from_this_helper(const __shared_count<_Lp>&, ...) 
    { }

  // C++98 等价于 GCC 6.4 __shared_ptr(_Tp1*) 里的
  //   static_assert( !is_void<_Tp1>::value, "incomplete type" );
  //   static_assert( sizeof(_Tp1) > 0, "incomplete type" );
  // 的直接 sizeof(_Tp1) 在 _Tp1=void 时会形成 void 类型非法表达式（GCC 4.4
  // 还把它当扩展接受），因此用特化把 void 的尺寸固定为 0，让两条静态断言都
  // 只依赖常量、诊断稳定；非 void 的不完整类型仍会在 sizeof 处报错（与 GCC
  // 的 static_assert(sizeof(_Tp1)>0) 同样的拒绝效果）。
  template<typename _Tp, bool = is_void<_Tp>::value>
    struct _Sp_complete_size
    { enum { value = sizeof(_Tp) }; };

  template<typename _Tp>
    struct _Sp_complete_size<_Tp, true>
    { enum { value = 0 }; };


  template<typename _Tp, _Lock_policy _Lp>
    class __shared_ptr
    {

    public:
      typedef typename remove_extent<_Tp>::type element_type;

      __shared_ptr() 
      : _M_ptr(0), _M_refcount()
      { }

      template<typename _Tp1>
	explicit __shared_ptr(_Tp1* __p)
        : _M_ptr(__p), _M_refcount(__p, typename is_array<_Tp>::type())
	{
	  __glibcxx_function_requires(_ConvertibleConcept<_Tp1*, _Tp*>)
	  // 恢复 GCC 6.4 的编译期拒绝：不能从 void*（以及不完整类型）构造
	  // shared_ptr。shared_ptr<void> 只能来自转换/别名构造，不能来自裸
	  // void*（否则 delete void* 无意义且是 UB）。
	  CXX14_STATIC_ASSERT_DEPENDENT(!is_void<_Tp1>::value, sp_raw_nonvoid);
	  CXX14_STATIC_ASSERT_DEPENDENT(
	      (_Sp_complete_size<_Tp1>::value > 0), sp_raw_complete);
	  __enable_shared_from_this_helper(_M_refcount, __p, __p);
	}

      template<typename _Tp1, typename _Deleter>
	__shared_ptr(_Tp1* __p, _Deleter __d)
	: _M_ptr(__p), _M_refcount(__p, __d)
	{
	  __glibcxx_function_requires(_ConvertibleConcept<_Tp1*, _Tp*>)
	  // TODO requires _Deleter CopyConstructible and __d(__p) well-formed
	  __enable_shared_from_this_helper(_M_refcount, __p, __p);
	}

      template<typename _Tp1, typename _Deleter, typename _Alloc>
	__shared_ptr(_Tp1* __p, _Deleter __d, _Alloc __a)
	: _M_ptr(__p), _M_refcount(__p, __d, std::move(__a))
	{
	  __glibcxx_function_requires(_ConvertibleConcept<_Tp1*, _Tp*>)
	  // TODO requires _Deleter CopyConstructible and __d(__p) well-formed
	  __enable_shared_from_this_helper(_M_refcount, __p, __p);
	}

      // C++98 的 nullptr_t 是 _Sp_nullptr_t*（不是 std::nullptr_t），若把 __p
      // 直接交给控制块，_Ptr 会被推导成 _Sp_nullptr_t*，删除器按错误指针类型
      // 实例化（BUG-SMARTPTR-003 编译期硬错误）。改以 element_type* 的
      // 空指针建控制块，可观察语义与 std 一致（get()==0、use_count()==1、
      // 析构调用 d(element_type*(0))）。
      template<typename _Deleter>
	__shared_ptr(nullptr_t __p, _Deleter __d)
	: _M_ptr(0), _M_refcount(static_cast<element_type*>(0), __d)
	{ (void)__p; }

      template<typename _Deleter, typename _Alloc>
        __shared_ptr(nullptr_t __p, _Deleter __d, _Alloc __a)
	: _M_ptr(0), _M_refcount(static_cast<element_type*>(0), __d,
				 std::move(__a))
	{ (void)__p; }

      template<typename _Tp1>
	__shared_ptr(const __shared_ptr<_Tp1, _Lp>& __r, _Tp* __p) 
	: _M_ptr(__p), _M_refcount(__r._M_refcount) // never throws
	{ }

      // GCC: __shared_ptr(const __shared_ptr&) = default;
      //      __shared_ptr& operator=(const __shared_ptr&) = default;
      //      ~__shared_ptr() = default;
      // C++98：删掉声明，交给编译器隐式生成（语义完全一致）。

      // C++98 不能给函数模板写默认模板实参：约束去掉，非法转换会在
      // _M_ptr(__r._M_ptr) 成员初始化处自然报错。
      template<typename _Tp1>
	__shared_ptr(const __shared_ptr<_Tp1, _Lp>& __r)
	: _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount)
	{ }

      __shared_ptr(const cxx14::tag<__shared_ptr>& __r)
      : _M_ptr(__r.get()._M_ptr), _M_refcount()
      {
	_M_refcount._M_swap(__r.get()._M_refcount);
	__r.get()._M_ptr = 0;
      }

      template<typename _Tp1>
	__shared_ptr(const cxx14::tag<__shared_ptr<_Tp1, _Lp> >& __r)
      : _M_ptr(__r.get()._M_ptr), _M_refcount()
      {
	_M_refcount._M_swap(__r.get()._M_refcount);
	__r.get()._M_ptr = 0;
      }

      template<typename _Tp1>
	explicit __shared_ptr(const __weak_ptr<_Tp1, _Lp>& __r)
	: _M_refcount(__r._M_refcount) // may throw
	{
	  __glibcxx_function_requires(_ConvertibleConcept<_Tp1*, _Tp*>)

	  // It is now safe to copy __r._M_ptr, as
	  // _M_refcount(__r._M_refcount) did not throw.
	  _M_ptr = __r._M_ptr;
	}

      // If an exception is thrown this constructor has no effect.
      template<typename _Tp1, typename _Del>
	__shared_ptr(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r)
	: _M_ptr(__r.get().get()), _M_refcount()
	{
	  __glibcxx_function_requires(_ConvertibleConcept<_Tp1*, _Tp*>)
	  typename remove_extent<_Tp1>::type* __raw = _S_raw_ptr(__r.get().get());
	  _M_refcount = __shared_count<_Lp>(cxx14::move(__r));
	  __enable_shared_from_this_helper(_M_refcount, __raw, __raw);
	}


      // GCC: __shared_ptr(nullptr_t) : __shared_ptr() { }
      __shared_ptr(nullptr_t) : _M_ptr(0), _M_refcount() { }

      template<typename _Tp1>
	__shared_ptr&
	operator=(const __shared_ptr<_Tp1, _Lp>& __r) 
	{
	  _M_ptr = __r._M_ptr;
	  _M_refcount = __r._M_refcount; // __shared_count::op= doesn't throw
	  return *this;
	}


      __shared_ptr&
      operator=(const cxx14::tag<__shared_ptr>& __r)
      {
	__shared_ptr(cxx14::move(__r)).swap(*this);
	return *this;
      }

      template<class _Tp1>
	__shared_ptr&
	operator=(const cxx14::tag<__shared_ptr<_Tp1, _Lp> >& __r)
	{
	  __shared_ptr(cxx14::move(__r)).swap(*this);
	  return *this;
	}

      template<typename _Tp1, typename _Del>
	__shared_ptr&
	operator=(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r)
	{
	  __shared_ptr(cxx14::move(__r)).swap(*this);
	  return *this;
	}

      void
      reset() 
      { __shared_ptr().swap(*this); }

      template<typename _Tp1>
	void
	reset(_Tp1* __p) // _Tp1 must be complete.
	{
	  // Catch self-reset errors.
	  __glibcxx_assert(__p == 0 || __p != _M_ptr);
	  __shared_ptr(__p).swap(*this);
	}

      template<typename _Tp1, typename _Deleter>
	void
	reset(_Tp1* __p, _Deleter __d)
	{ __shared_ptr(__p, __d).swap(*this); }

      template<typename _Tp1, typename _Deleter, typename _Alloc>
	void
        reset(_Tp1* __p, _Deleter __d, _Alloc __a)
        { __shared_ptr(__p, __d, std::move(__a)).swap(*this); }

      // Allow class instantiation when _Tp is [cv-qual] void.
      typename std::add_lvalue_reference<element_type>::type
      operator*() const 
      {
	__glibcxx_assert(_M_ptr != 0);
	return *_M_ptr;
      }

      element_type*
      operator->() const 
      {
	CXX14_DEBUG_PEDASSERT(_M_ptr != 0);
	return _M_ptr;
      }

      element_type*
      get() const 
      { return _M_ptr; }

      // GCC: explicit operator bool() const // never throws
      // C++98 安全布尔惯用法：转成成员函数指针，if/!/&& 可用但不会隐式变 int。
      typedef void (__shared_ptr::*_UnspecifiedBoolType_)() const;
      void _M_bool_dummy() const { }

      operator _UnspecifiedBoolType_() const // never throws
      { return _M_ptr == 0 ? 0 : &__shared_ptr::_M_bool_dummy; }

      // D 类删除说明（docs/cxx14差分-03-智能指针.md §4）：
      // GCC 6.4 此处为 `bool unique() const`（C++17 废弃、C++20 移除），
      // 本库按项目政策不提供；判「是否唯一持有」请写 use_count() == 1。
      // 不存在性由负向用例 tests/negative/neg_smart_ptr_unique.cpp 固化。

      long
      use_count() const 
      { return _M_refcount._M_get_use_count(); }

      void
      swap(__shared_ptr<_Tp, _Lp>& __other) 
      {
	std::swap(_M_ptr, __other._M_ptr);
	_M_refcount._M_swap(__other._M_refcount);
      }

      template<typename _Tp1>
	bool
	owner_before(__shared_ptr<_Tp1, _Lp> const& __rhs) const 
	{ return _M_refcount._M_less(__rhs._M_refcount); }

      template<typename _Tp1>
	bool
	owner_before(__weak_ptr<_Tp1, _Lp> const& __rhs) const 
	{ return _M_refcount._M_less(__rhs._M_refcount); }

#if CXX14_COMPILER_HAS_RTTI
    protected:
      // This constructor is non-standard, it is used by allocate_shared.
      template<typename _Alloc>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a)
	: _M_ptr(), _M_refcount(__tag, (_Tp*)0, __a)
	{
	  // _M_ptr needs to point to the newly constructed object.
	  // This relies on _Sp_counted_ptr_inplace::_M_get_deleter.
	  void* __p = _M_refcount._M_get_deleter(typeid(_Sp_make_shared_tag));
	  _M_ptr = static_cast<_Tp*>(__p);
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
		     const _A1& __a1)
	: _M_ptr(), _M_refcount(__tag, (_Tp*)0, __a,
				__a1)
	{
	  void* __p = _M_refcount._M_get_deleter(typeid(_Sp_make_shared_tag));
	  _M_ptr = static_cast<_Tp*>(__p);
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1, typename _A2>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
		     const _A1& __a1, const _A2& __a2)
	: _M_ptr(), _M_refcount(__tag, (_Tp*)0, __a,
				__a1, __a2)
	{
	  void* __p = _M_refcount._M_get_deleter(typeid(_Sp_make_shared_tag));
	  _M_ptr = static_cast<_Tp*>(__p);
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1, typename _A2, typename _A3>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
		     const _A1& __a1, const _A2& __a2, const _A3& __a3)
	: _M_ptr(), _M_refcount(__tag, (_Tp*)0, __a,
				__a1, __a2, __a3)
	{
	  void* __p = _M_refcount._M_get_deleter(typeid(_Sp_make_shared_tag));
	  _M_ptr = static_cast<_Tp*>(__p);
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1, typename _A2, typename _A3,
	       typename _A4>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
		     const _A1& __a1, const _A2& __a2, const _A3& __a3,
		     const _A4& __a4)
	: _M_ptr(), _M_refcount(__tag, (_Tp*)0, __a,
				__a1, __a2, __a3, __a4)
	{
	  void* __p = _M_refcount._M_get_deleter(typeid(_Sp_make_shared_tag));
	  _M_ptr = static_cast<_Tp*>(__p);
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_RTTI(5)
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_RTTI(6)
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_RTTI(7)
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_RTTI(8)
#else
      template<typename _Alloc>
        struct _Deleter
        {
          void operator()(typename _Alloc::value_type* __ptr)
          {
	    __allocated_ptr<_Alloc> __guard(_M_alloc, __ptr);
	    allocator_traits<_Alloc>::destroy(_M_alloc, __guard.get());
          }
          _Alloc _M_alloc;
        };

      template<typename _Alloc>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a)
	: _M_ptr(), _M_refcount()
	{
	  // 非 RTTI 版本不需要 __tag（GCC 原文 RTTI 版本把 __tag 传给
	  // _M_refcount 的 _Sp_counted_deleter 重载；本分支无此需要）。
	  (void)__tag;
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename std::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070. allocate_shared should use allocator_traits<A>::construct
	  __traits::construct(__del._M_alloc, __ptr);
	  __guard.release();
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);
	  _M_refcount._M_swap(__count);
	  _M_ptr = __ptr;
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1)
	: _M_ptr(), _M_refcount()
	{
	  (void)__tag; // -fno-rtti 路径不使用 __tag
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename std::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070. allocate_shared should use allocator_traits<A>::construct
	  __traits::construct(__del._M_alloc, __ptr,
			      __a1);
	  __guard.release();
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);
	  _M_refcount._M_swap(__count);
	  _M_ptr = __ptr;
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1, typename _A2>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1, const _A2& __a2)
	: _M_ptr(), _M_refcount()
	{
	  (void)__tag; // -fno-rtti 路径不使用 __tag
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename std::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070. allocate_shared should use allocator_traits<A>::construct
	  __traits::construct(__del._M_alloc, __ptr,
			      __a1, __a2);
	  __guard.release();
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);
	  _M_refcount._M_swap(__count);
	  _M_ptr = __ptr;
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1, typename _A2, typename _A3>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3)
	: _M_ptr(), _M_refcount()
	{
	  (void)__tag; // -fno-rtti 路径不使用 __tag
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename std::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070. allocate_shared should use allocator_traits<A>::construct
	  __traits::construct(__del._M_alloc, __ptr,
			      __a1, __a2, __a3);
	  __guard.release();
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);
	  _M_refcount._M_swap(__count);
	  _M_ptr = __ptr;
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      template<typename _Alloc, typename _A1, typename _A2, typename _A3, typename _A4>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
	: _M_ptr(), _M_refcount()
	{
	  (void)__tag; // -fno-rtti 路径不使用 __tag
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename std::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
	  // _GLIBCXX_RESOLVE_LIB_DEFECTS
	  // 2070. allocate_shared should use allocator_traits<A>::construct
	  __traits::construct(__del._M_alloc, __ptr,
			      __a1, __a2, __a3, __a4);
	  __guard.release();
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);
	  _M_refcount._M_swap(__count);
	  _M_ptr = __ptr;
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

      /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI(5)
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI(6)
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI(7)
      CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI(8)

#endif

      template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc>
	friend __shared_ptr<_Tp1, _Lp1>
	__allocate_shared(const _Alloc& __a);

      template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc,
	       typename _A1>
	friend __shared_ptr<_Tp1, _Lp1>
	__allocate_shared(const _Alloc& __a, const _A1& __a1);

      template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc,
	       typename _A1, typename _A2>
	friend __shared_ptr<_Tp1, _Lp1>
	__allocate_shared(const _Alloc& __a, const _A1& __a1,
			  const _A2& __a2);

      template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc,
	       typename _A1, typename _A2, typename _A3>
	friend __shared_ptr<_Tp1, _Lp1>
	__allocate_shared(const _Alloc& __a, const _A1& __a1,
			  const _A2& __a2, const _A3& __a3);

      template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc,
	       typename _A1, typename _A2, typename _A3, typename _A4>
	friend __shared_ptr<_Tp1, _Lp1>
	__allocate_shared(const _Alloc& __a, const _A1& __a1,
			  const _A2& __a2, const _A3& __a3,
			  const _A4& __a4);

      /* 5~8 元友元声明（本库新增档，宏生成） */
      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(5)
      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(6)
      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(7)
      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(8)

      // This constructor is used by __weak_ptr::lock() and
      // shared_ptr::shared_ptr(const weak_ptr&, std::nothrow_t).
      __shared_ptr(const __weak_ptr<_Tp, _Lp>& __r, std::nothrow_t)
      : _M_refcount(__r._M_refcount, std::nothrow)
      {
	_M_ptr = _M_refcount._M_get_use_count() ? __r._M_ptr : nullptr;
      }

      friend class __weak_ptr<_Tp, _Lp>;

    private:
      void*
      _M_get_deleter(const std::type_info& __ti) const 
      { return _M_refcount._M_get_deleter(__ti); }

      template<typename _Tp1>
	static _Tp1*
	_S_raw_ptr(_Tp1* __ptr)
	{ return __ptr; }

      // GCC: static auto _S_raw_ptr(_Tp1 __ptr) -> decltype(::cxx14::addressof(*__ptr))
      // C++98 没有 decltype，用 fancy pointer 的 element_type 表示返回类型。
      template<typename _Tp1>
	static typename _Tp1::element_type*
	_S_raw_ptr(_Tp1 __ptr)
	{ return ::cxx14::addressof(*__ptr); }

      template<typename _Tp1, _Lock_policy _Lp1> friend class __shared_ptr;
      template<typename _Tp1, _Lock_policy _Lp1> friend class __weak_ptr;

      template<typename _Del, typename _Tp1, _Lock_policy _Lp1>
	friend _Del* get_deleter(const __shared_ptr<_Tp1, _Lp1>&) ;

      element_type*	   	   _M_ptr;         // Contained pointer.
      __shared_count<_Lp>  _M_refcount;    // Reference counter.
    };


  // 20.7.2.2.7 shared_ptr comparisons（单一实现见 detail/smart_ptr/compare_ops.hpp）
  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator==(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) 
    { return detail::smart_ptr_compare::eq(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator==(const __shared_ptr<_Tp, _Lp>& __a, nullptr_t) 
    { return detail::smart_ptr_compare::eq_null(__a.get(), nullptr); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator==(nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) 
    { return detail::smart_ptr_compare::eq_null(__a.get(), nullptr); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator!=(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) 
    { return detail::smart_ptr_compare::ne(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator!=(const __shared_ptr<_Tp, _Lp>& __a, nullptr_t) 
    { return detail::smart_ptr_compare::ne_null(__a.get(), nullptr); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator!=(nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) 
    { return detail::smart_ptr_compare::ne_null(__a.get(), nullptr); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator<(const __shared_ptr<_Tp1, _Lp>& __a,
	      const __shared_ptr<_Tp2, _Lp>& __b) 
    { return detail::smart_ptr_compare::lt_common(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<(const __shared_ptr<_Tp, _Lp>& __a, nullptr_t) 
    { return detail::smart_ptr_compare::lt_null(__a.get(), nullptr); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<(nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) 
    { return detail::smart_ptr_compare::lt_null_rev(__a.get(), nullptr); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator<=(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) 
    { return detail::smart_ptr_compare::le(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<=(const __shared_ptr<_Tp, _Lp>& __a, nullptr_t) 
    { return detail::smart_ptr_compare::le_null(__a.get(), nullptr); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<=(nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) 
    { return detail::smart_ptr_compare::le_null_rev(__a.get(), nullptr); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator>(const __shared_ptr<_Tp1, _Lp>& __a,
	      const __shared_ptr<_Tp2, _Lp>& __b) 
    { return detail::smart_ptr_compare::gt(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>(const __shared_ptr<_Tp, _Lp>& __a, nullptr_t) 
    { return detail::smart_ptr_compare::gt_null(__a.get(), nullptr); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>(nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) 
    { return detail::smart_ptr_compare::gt_null_rev(__a.get(), nullptr); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator>=(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) 
    { return detail::smart_ptr_compare::ge(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>=(const __shared_ptr<_Tp, _Lp>& __a, nullptr_t) 
    { return detail::smart_ptr_compare::ge_null(__a.get(), nullptr); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>=(nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) 
    { return detail::smart_ptr_compare::ge_null_rev(__a.get(), nullptr); }

  template<typename _Sp>
    struct _Sp_less : public binary_function<_Sp, _Sp, bool>
    {
      bool
      operator()(const _Sp& __lhs, const _Sp& __rhs) const 
      {
	typedef typename _Sp::element_type element_type;
	return std::less<element_type*>()(__lhs.get(), __rhs.get());
      }
    };

  template<typename _Tp, _Lock_policy _Lp>
    struct less<__shared_ptr<_Tp, _Lp> >
    : public _Sp_less<__shared_ptr<_Tp, _Lp> >
    { };

  // 20.7.2.2.8 shared_ptr specialized algorithms.
  template<typename _Tp, _Lock_policy _Lp>
    inline void
    swap(__shared_ptr<_Tp, _Lp>& __a, __shared_ptr<_Tp, _Lp>& __b) 
    { __a.swap(__b); }

  // 20.7.2.2.9 shared_ptr casts

  // The seemingly equivalent code:
  // shared_ptr<_Tp, _Lp>(static_cast<_Tp*>(__r.get()))
  // will eventually result in undefined behaviour, attempting to
  // delete the same object twice.
  /// static_pointer_cast
  template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    static_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r) 
    { return __shared_ptr<_Tp, _Lp>(__r, static_cast<_Tp*>(__r.get())); }

  // The seemingly equivalent code:
  // shared_ptr<_Tp, _Lp>(const_cast<_Tp*>(__r.get()))
  // will eventually result in undefined behaviour, attempting to
  // delete the same object twice.
  /// const_pointer_cast
  template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    const_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r) 
    { return __shared_ptr<_Tp, _Lp>(__r, const_cast<_Tp*>(__r.get())); }

  // The seemingly equivalent code:
  // shared_ptr<_Tp, _Lp>(dynamic_cast<_Tp*>(__r.get()))
  // will eventually result in undefined behaviour, attempting to
  // delete the same object twice.
  /// dynamic_pointer_cast
  template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    dynamic_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r) 
    {
      if (_Tp* __p = dynamic_cast<_Tp*>(__r.get()))
	return __shared_ptr<_Tp, _Lp>(__r, __p);
      return __shared_ptr<_Tp, _Lp>();
    }


  template<typename _Tp, _Lock_policy _Lp>
    class __weak_ptr
    {

    public:
      typedef typename remove_extent<_Tp>::type element_type;

      __weak_ptr() 
      : _M_ptr(nullptr), _M_refcount()
      { }

      // GCC: __weak_ptr(const __weak_ptr&) = default;
      //      ~__weak_ptr() = default;
      // C++98：交给隐式拷贝构造/析构（__weak_count 拷贝会加弱引用）。

      // The "obvious" converting constructor implementation:
      //
      //  template<typename _Tp1>
      //    __weak_ptr(const __weak_ptr<_Tp1, _Lp>& __r)
      //    : _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount) // never throws
      //    { }
      //
      // has a serious problem.
      //
      //  __r._M_ptr may already have been invalidated. The _M_ptr(__r._M_ptr)
      //  conversion may require access to *__r._M_ptr (virtual inheritance).
      //
      // It is not possible to avoid spurious access violations since
      // in multithreaded programs __r._M_ptr may be invalidated at any point.
      template<typename _Tp1>
	__weak_ptr(const __weak_ptr<_Tp1, _Lp>& __r)
      : _M_refcount(__r._M_refcount)
        { _M_ptr = __r.lock().get(); }

      template<typename _Tp1>
	__weak_ptr(const __shared_ptr<_Tp1, _Lp>& __r)
      : _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount)
      { }

      __weak_ptr(const cxx14::tag<__weak_ptr>& __r)
      : _M_ptr(__r.get()._M_ptr), _M_refcount(cxx14::move(__r.get()._M_refcount))
      { __r.get()._M_ptr = nullptr; }

      template<typename _Tp1>
	__weak_ptr(const cxx14::tag<__weak_ptr<_Tp1, _Lp> >& __r)
      : _M_ptr(__r.get().lock().get()), _M_refcount(cxx14::move(__r.get()._M_refcount))
        { __r.get()._M_ptr = nullptr; }

      // GCC: __weak_ptr& operator=(const __weak_ptr&) = default;
      // C++98：隐式拷贝赋值即可（成员逐个拷贝/赋值语义相同）。

      template<typename _Tp1>
	__weak_ptr&
	operator=(const __weak_ptr<_Tp1, _Lp>& __r) 
	{
	  _M_ptr = __r.lock().get();
	  _M_refcount = __r._M_refcount;
	  return *this;
	}

      template<typename _Tp1>
	__weak_ptr&
	operator=(const __shared_ptr<_Tp1, _Lp>& __r) 
	{
	  _M_ptr = __r._M_ptr;
	  _M_refcount = __r._M_refcount;
	  return *this;
	}

      __weak_ptr&
      operator=(const cxx14::tag<__weak_ptr>& __r)
      {
	_M_ptr = __r.get()._M_ptr;
	_M_refcount = cxx14::move(__r.get()._M_refcount);
	__r.get()._M_ptr = nullptr;
	return *this;
      }

      template<typename _Tp1>
	__weak_ptr&
	operator=(const cxx14::tag<__weak_ptr<_Tp1, _Lp> >& __r)
	{
	  _M_ptr = __r.get().lock().get();
	  _M_refcount = cxx14::move(__r.get()._M_refcount);
	  __r.get()._M_ptr = nullptr;
	  return *this;
	}

      __shared_ptr<_Tp, _Lp>
      lock() const 
      { return __shared_ptr<element_type, _Lp>(*this, std::nothrow); }

      long
      use_count() const 
      { return _M_refcount._M_get_use_count(); }

      bool
      expired() const 
      { return _M_refcount._M_get_use_count() == 0; }

      template<typename _Tp1>
	bool
	owner_before(const __shared_ptr<_Tp1, _Lp>& __rhs) const 
	{ return _M_refcount._M_less(__rhs._M_refcount); }

      template<typename _Tp1>
	bool
	owner_before(const __weak_ptr<_Tp1, _Lp>& __rhs) const 
	{ return _M_refcount._M_less(__rhs._M_refcount); }

      void
      reset() 
      { __weak_ptr().swap(*this); }

      void
      swap(__weak_ptr& __s) 
      {
	std::swap(_M_ptr, __s._M_ptr);
	_M_refcount._M_swap(__s._M_refcount);
      }

    private:
      // Used by __enable_shared_from_this.
      void
      _M_assign(element_type* __ptr, const __shared_count<_Lp>& __refcount) 
      {
	if (use_count() == 0)
	  {
	    _M_ptr = __ptr;
	    _M_refcount = __refcount;
	  }
      }

      template<typename _Tp1, _Lock_policy _Lp1> friend class __shared_ptr;
      template<typename _Tp1, _Lock_policy _Lp1> friend class __weak_ptr;
      friend class __enable_shared_from_this<_Tp, _Lp>;
      friend class enable_shared_from_this<_Tp>;

      element_type*	 	 _M_ptr;         // Contained pointer.
      __weak_count<_Lp>  _M_refcount;    // Reference counter.
    };

  // 20.7.2.3.6 weak_ptr specialized algorithms.
  template<typename _Tp, _Lock_policy _Lp>
    inline void
    swap(__weak_ptr<_Tp, _Lp>& __a, __weak_ptr<_Tp, _Lp>& __b) 
    { __a.swap(__b); }

  template<typename _Tp, typename _Tp1>
    struct _Sp_owner_less : public binary_function<_Tp, _Tp, bool>
    {
      bool
      operator()(const _Tp& __lhs, const _Tp& __rhs) const 
      { return __lhs.owner_before(__rhs); }

      bool
      operator()(const _Tp& __lhs, const _Tp1& __rhs) const 
      { return __lhs.owner_before(__rhs); }

      bool
      operator()(const _Tp1& __lhs, const _Tp& __rhs) const 
      { return __lhs.owner_before(__rhs); }
    };

  template<typename _Tp, _Lock_policy _Lp>
    struct owner_less<__shared_ptr<_Tp, _Lp> >
    : public _Sp_owner_less<__shared_ptr<_Tp, _Lp>, __weak_ptr<_Tp, _Lp> >
    { };

  template<typename _Tp, _Lock_policy _Lp>
    struct owner_less<__weak_ptr<_Tp, _Lp> >
    : public _Sp_owner_less<__weak_ptr<_Tp, _Lp>, __shared_ptr<_Tp, _Lp> >
    { };


  template<typename _Tp, _Lock_policy _Lp>
    class __enable_shared_from_this
    {
    protected:
      __enable_shared_from_this() { }

      __enable_shared_from_this(const __enable_shared_from_this&) { }

      __enable_shared_from_this&
      operator=(const __enable_shared_from_this&) 
      { return *this; }

      ~__enable_shared_from_this() { }

    public:
      __shared_ptr<_Tp, _Lp>
      shared_from_this()
      { return __shared_ptr<_Tp, _Lp>(this->_M_weak_this); }

      __shared_ptr<const _Tp, _Lp>
      shared_from_this() const
      { return __shared_ptr<const _Tp, _Lp>(this->_M_weak_this); }

    private:
      template<typename _Tp1>
	void
	_M_weak_assign(_Tp1* __p, const __shared_count<_Lp>& __n) const 
	{ _M_weak_this._M_assign(__p, __n); }

      template<_Lock_policy _Lp1, typename _Tp1, typename _Tp2>
	friend void
	__enable_shared_from_this_helper(const __shared_count<_Lp1>&,
					 const __enable_shared_from_this<_Tp1,
					 _Lp1>*, const _Tp2*) ;

      mutable __weak_ptr<_Tp, _Lp>  _M_weak_this;
    };

  template<_Lock_policy _Lp1, typename _Tp1, typename _Tp2>
    inline void
    __enable_shared_from_this_helper(const __shared_count<_Lp1>& __pn,
				     const __enable_shared_from_this<_Tp1,
				     _Lp1>* __pe,
				     const _Tp2* __px) 
    {
      if (__pe != nullptr)
	__pe->_M_weak_assign(const_cast<_Tp2*>(__px), __pn);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _Alloc>
    inline __shared_ptr<_Tp, _Lp>
    __allocate_shared(const _Alloc& __a)
    {
      return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1>
    inline __shared_ptr<_Tp, _Lp>
    __allocate_shared(const _Alloc& __a, const _A1& __a1)
    {
      return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a,
				    __a1);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1,
	    typename _A2>
    inline __shared_ptr<_Tp, _Lp>
    __allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2)
    {
      return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a,
				    __a1, __a2);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1,
	    typename _A2, typename _A3>
    inline __shared_ptr<_Tp, _Lp>
    __allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3)
    {
      return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a,
				    __a1, __a2, __a3);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1,
	    typename _A2, typename _A3, typename _A4>
    inline __shared_ptr<_Tp, _Lp>
    __allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4)
    {
      return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a,
				    __a1, __a2, __a3, __a4);
    }

  /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
  CXX14_GEN_SP_ALLOCATE_SHARED(5)
  CXX14_GEN_SP_ALLOCATE_SHARED(6)
  CXX14_GEN_SP_ALLOCATE_SHARED(7)
  CXX14_GEN_SP_ALLOCATE_SHARED(8)

  template<typename _Tp, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared()
    {
      typedef typename std::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(std::allocator<_Tp_nc>());
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1)
    {
      typedef typename std::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(std::allocator<_Tp_nc>(),
					  __a1);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1, const _A2& __a2)
    {
      typedef typename std::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(std::allocator<_Tp_nc>(),
					  __a1, __a2);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2,
	    typename _A3>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef typename std::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(std::allocator<_Tp_nc>(),
					  __a1, __a2, __a3);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2,
	    typename _A3, typename _A4>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		  const _A4& __a4)
    {
      typedef typename std::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(std::allocator<_Tp_nc>(),
					  __a1, __a2, __a3, __a4);
    }

  /* 5~8 元（本库新增档，宏生成；0~4 元保持逐字改造不变） */
  CXX14_GEN_SP_MAKE_SHARED(5)
  CXX14_GEN_SP_MAKE_SHARED(6)
  CXX14_GEN_SP_MAKE_SHARED(7)
  CXX14_GEN_SP_MAKE_SHARED(8)


  /// std::hash specialization for __shared_ptr.
  template<typename _Tp, _Lock_policy _Lp>
    struct hash<__shared_ptr<_Tp, _Lp> >
    : public __hash_base<size_t, __shared_ptr<_Tp, _Lp> >
    {
      size_t
      operator()(const __shared_ptr<_Tp, _Lp>& __s) const 
      { return std::hash<_Tp*>()(__s.get()); }
    };

CXX14_END_NAMESPACE_VERSION
} // namespace

// ---------------------------------------------------------------------------
// C++98 无法原样编译的 GCC 原文行（逐字归档，不参与编译）：
// 模板实参表末尾的相邻 `>>` 在 C++98 必须写成 `> >`（C++11 才允许 `>>`）；
// 其中个别续行还属于函数模板默认模板实参（C++98 不支持）。正文用 `> >`
// 与等价 typedef 改写；以下保留原文供审计/溯源对照。
// ---------------------------------------------------------------------------
#if 0
: public _Sp_less<__shared_ptr<_Tp, _Lp>>
: public _Sp_owner_less<__shared_ptr<_Tp, _Lp>, __weak_ptr<_Tp, _Lp>>
: public _Sp_owner_less<__weak_ptr<_Tp, _Lp>, __shared_ptr<_Tp, _Lp>>
: public __hash_base<size_t, __shared_ptr<_Tp, _Lp>>
= _Convertible<typename unique_ptr<_Tp1, _Del>::pointer>>
struct hash<__shared_ptr<_Tp, _Lp>>
struct less<__shared_ptr<_Tp, _Lp>>
struct owner_less<__shared_ptr<_Tp, _Lp>>
struct owner_less<__weak_ptr<_Tp, _Lp>>
#endif

#ifdef CXX14_EXT_SHIM_OWNS_BASE
# undef CXX14_EXT_SHIM_OWNS_BASE
#include <cxx14/smart_ptr/detail/ext_shim_end_include.hpp>

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/smart_ptr/detail/cxx98_vocab_include.hpp>
#endif

/* 5~8 元生成宏用后回收：只在本头内生效，不污染包含者。 */
#undef CXX14_GEN_SP_INPLACE_CTOR
#undef CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR
#undef CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_RTTI
#undef CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI
#undef CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND
#undef CXX14_GEN_SP_ALLOCATE_SHARED
#undef CXX14_GEN_SP_MAKE_SHARED

#endif // CXX14_SHARED_PTR_BASE_H

