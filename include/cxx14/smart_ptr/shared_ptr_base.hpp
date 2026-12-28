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

#ifndef CXX14_SHARED_PTR_BASE_H
#define CXX14_SHARED_PTR_BASE_H 1

#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/override_spec.hpp>
#include <cxx14/detail/platform/compiler/compiler.hpp>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <functional>
#include <new>
#include <typeinfo>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/smart_ptr/compare_ops.hpp>
#include <cxx14/detail/smart_ptr/hash_include.hpp>
#include <cxx14/smart_ptr/detail/allocator_include.hpp>
#include <cxx14/smart_ptr/detail/variadic_pp_include.hpp>
#include <cxx14/detail/smart_ptr/nullptr_marker.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

#define CXX14_GEN_SP_INPLACE_CTOR(n)                                           \
	template<CXX14_DETAIL_PP_TYPENAME_##n>                                            \
	_Sp_counted_ptr_inplace(                                                   \
		_Alloc __a CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_CONST_PARAMS_##n)            \
	: _M_impl(__a)                                                             \
	{                                                                          \
\
                                     \
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),                       \
	      CXX14_DETAIL_PP_ARG_NAMES_##n);                            \
	}

#define CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(n)                                  \
	template<typename _Tp, typename _Alloc                                   \
	         CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                    \
	__shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,              \
	               CXX14_DETAIL_PP_CONST_PARAMS_##n)                                  \
	: _M_pi(0)                                                                 \
	{                                                                          \
	  typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;           \
	       \
	  typename _Sp_cp_type::__allocator_type __alloc2(__a);                        \
	  __allocated_ptr<typename _Sp_cp_type::__allocator_type> __guard          \
	      = ::cxx14::__allocate_guarded(__alloc2);                                     \
	  _Sp_cp_type* __mem = __guard.get();                                      \
	  ::new (__mem) _Sp_cp_type(__a,                                          \
	                            CXX14_DETAIL_PP_ARG_NAMES_##n);                       \
	  _M_pi = __mem;                                                           \
	  __guard.release();                                                       \
	}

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

#define CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI(n)                             \
	template<typename _Alloc CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>    \
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,                \
	             CXX14_DETAIL_PP_CONST_PARAMS_##n)                                    \
	: _M_ptr(), _M_refcount()                                                  \
	{                                                                          \
	  (void)__tag;                             \
	  typedef typename allocator_traits<_Alloc>::template                      \
	    rebind_traits<typename ::cxx14::remove_cv<_Tp>::type> __traits;            \
	  _Deleter<typename __traits::allocator_type> __del;                       \
	  __del._M_alloc = typename __traits::allocator_type(__a);                 \
	  __allocated_ptr<typename __traits::allocator_type> __guard               \
	      = ::cxx14::__allocate_guarded(__del._M_alloc);                           \
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();    \
\
                                     \
	  __traits::construct(__del._M_alloc, __ptr,                               \
	                      CXX14_DETAIL_PP_ARG_NAMES_##n);                             \
	  __guard.release();                                                       \
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);               \
	  _M_refcount._M_swap(__count);                                            \
	  _M_ptr = __ptr;                                                          \
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);           \
	}

#define CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(n)                                 \
	template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc               \
	         CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                    \
	friend __shared_ptr<_Tp1, _Lp1>                                            \
	__allocate_shared(const _Alloc& __a CXX14_DETAIL_PP_COMMA_IF_##n                  \
	                  CXX14_DETAIL_PP_CONST_PARAMS_##n);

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

#define CXX14_GEN_SP_MAKE_SHARED(n)                                            \
  template<typename _Tp, _Lock_policy _Lp                                      \
           CXX14_DETAIL_PP_COMMA_IF_##n CXX14_DETAIL_PP_TYPENAME_##n>                        \
    inline __shared_ptr<_Tp, _Lp>                                              \
    __make_shared(CXX14_DETAIL_PP_CONST_PARAMS_##n)                                   \
    {                                                                          \
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;                    \
      return __allocate_shared<_Tp, _Lp>(::cxx14::allocator<_Tp_nc>()              \
                                         CXX14_DETAIL_PP_COMMA_IF_##n                 \
                                         CXX14_DETAIL_PP_ARG_NAMES_##n);              \
    }

namespace cxx14
{

enum _Lock_policy { _S_single, _S_mutex, _S_atomic };

static const _Lock_policy __default_lock_policy = _S_atomic;

using detail::container::allocator;
using detail::container::__alloc_rebind;
using detail::container::__allocated_ptr;
using detail::container::__allocate_guarded;
using detail::container::__hash_base;
using detail::memory::allocator_traits;

template<typename _Tp>
  struct less;

template<typename _Tp>
  class reference_wrapper;

template<typename _Arg1, typename _Arg2, typename _Result>
  struct binary_function
  {
    typedef _Arg1 first_argument_type;
    typedef _Arg2 second_argument_type;
    typedef _Result result_type;
  };

template<typename _Alloc, typename _Up>
  class _Sp_alloc_rebind
  {
    typedef typename __alloc_rebind<_Alloc, _Up>::type _Base;

  public:
    typedef typename _Base::value_type value_type;

    _Sp_alloc_rebind() : _M_alloc() { }

    template<typename _Other>
    _Sp_alloc_rebind(const _Other& __a) : _M_alloc(__a) { }

    value_type* allocate(::std::size_t __n)
    { return _M_alloc.allocate(__n); }

    void deallocate(value_type* __p, ::std::size_t __n)
    { _M_alloc.deallocate(__p, __n); }

  private:
    _Base _M_alloc;
  };

  template<typename _Tp, typename _Del>
    class unique_ptr;

  template<typename _Tp>
    class shared_ptr;

  template<typename _Tp, _Lock_policy _Lp>
    class __shared_ptr;

  namespace detail { namespace smart_ptr {
  struct __sp_unique_ptr_tag
  {
  private:
    __sp_unique_ptr_tag() CXX14_DETAIL_NOEXCEPT { }

  public:
    __sp_unique_ptr_tag(const __sp_unique_ptr_tag&) CXX14_DETAIL_NOEXCEPT { }

    template<typename _Tp>
      friend class ::cxx14::shared_ptr;

    template<typename _Tp, _Lock_policy _Lp>
      friend class ::cxx14::__shared_ptr;
  };

  template<typename _Up, typename _Del, typename _Tp>
  struct __sp_unique_ptr_convertible_enable
    : ::cxx14::enable_if<
        ::cxx14::is_convertible<
          typename unique_ptr<_Up, _Del>::pointer,
          typename remove_extent<_Tp>::type*>::value,
        __sp_unique_ptr_tag>
  { };
  } }


  class bad_weak_ptr : public ::std::exception
  {
  public:
    virtual char const* what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
    { return "bad_weak_ptr"; }

    virtual ~bad_weak_ptr() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
    { }
  };

  CXX14_NORETURN inline void
  __throw_bad_weak_ptr()
  {
#if CXX14_COMPILER_HAS_EXCEPTIONS
    throw bad_weak_ptr();
#else
    CXX14_BUILTIN_ABORT();
#endif
  }


  template<_Lock_policy _Lp>
    class _Mutex_base
    {
    protected:
      enum { _S_need_barriers = 0 };
    };

  template<>
    class _Mutex_base<_S_mutex>
    : public ::cxx14::spinlock
    {
    protected:
      enum { _S_need_barriers = 1 };
    };

  template<_Lock_policy _Lp = __default_lock_policy>
    class _Sp_counted_base
    : public _Mutex_base<_Lp>
    {
    public:  
      _Sp_counted_base() CXX14_DETAIL_NOEXCEPT
      : _M_use_count(1), _M_weak_count(1) { }
      
      virtual
      ~_Sp_counted_base() CXX14_DETAIL_NOEXCEPT
      { }
  
      virtual void
      _M_dispose() CXX14_DETAIL_NOEXCEPT = 0;
      
      virtual void
      _M_destroy() CXX14_DETAIL_NOEXCEPT
      { delete this; }
      
      virtual void*
      _M_get_deleter(const ::std::type_info&) CXX14_DETAIL_NOEXCEPT = 0;

      void
      _M_add_ref_copy()
      { ::cxx14::atomic_contract::atomic_ref_add(&_M_use_count, 1); }
  
      void
      _M_add_ref_lock();

      bool
      _M_add_ref_lock_nothrow();

      void
      _M_release() CXX14_DETAIL_NOEXCEPT
      {
	if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_use_count, -1) == 1)
	  {
	    _M_dispose();
	    if (_Mutex_base<_Lp>::_S_need_barriers)
	      {
		::cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	      }

	    if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_weak_count,
							 -1) == 1)
              {
	        _M_destroy();
              }
	  }
      }
  
      void
      _M_weak_add_ref() CXX14_DETAIL_NOEXCEPT
      { ::cxx14::atomic_contract::atomic_ref_add(&_M_weak_count, 1); }

      void
      _M_weak_release() CXX14_DETAIL_NOEXCEPT
      {
	if (::cxx14::atomic_contract::atomic_ref_exchange_add(&_M_weak_count, -1) == 1)
	  {
	    if (_Mutex_base<_Lp>::_S_need_barriers)
	      {
		::cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	      }
	    _M_destroy();
	  }
      }
  
      long
      _M_get_use_count() const CXX14_DETAIL_NOEXCEPT
      {
        return ::cxx14::atomic_contract::atomic_ref_load_relaxed(&_M_use_count);
      }

    private:  
      _Sp_counted_base(_Sp_counted_base const&);
      _Sp_counted_base& operator=(_Sp_counted_base const&);

      int  _M_use_count;
      int  _M_weak_count;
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
      int __count = static_cast<int>(_M_get_use_count());
      do
	{
	  if (__count == 0)
	    __throw_bad_weak_ptr();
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
      int __count = static_cast<int>(_M_get_use_count());
      do
	{
	  if (__count == 0)
	    return false;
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
    _Sp_counted_base<_S_single>::_M_release() CXX14_DETAIL_NOEXCEPT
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
    _Sp_counted_base<_S_single>::_M_weak_add_ref() CXX14_DETAIL_NOEXCEPT
    { ++_M_weak_count; }

  template<>
    inline void
    _Sp_counted_base<_S_single>::_M_weak_release() CXX14_DETAIL_NOEXCEPT
    {
      if (--_M_weak_count == 0)
        _M_destroy();
    }

  template<>
    inline long
    _Sp_counted_base<_S_single>::_M_get_use_count() const CXX14_DETAIL_NOEXCEPT
    { return _M_use_count; }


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


  template<typename _Ptr, _Lock_policy _Lp>
    class _Sp_counted_ptr CXX14_DETAIL_FINAL : public _Sp_counted_base<_Lp>
    {
    public:
      explicit
      _Sp_counted_ptr(_Ptr __p) CXX14_DETAIL_NOEXCEPT
      : _M_ptr(__p) { }

      virtual void
      _M_dispose() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      { delete _M_ptr; }

      virtual void
      _M_destroy() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      { delete this; }

      virtual void*
      _M_get_deleter(const ::std::type_info&) CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      { return 0; }

    private:
      _Sp_counted_ptr(const _Sp_counted_ptr&);
      _Sp_counted_ptr& operator=(const _Sp_counted_ptr&);

      _Ptr             _M_ptr;
    };

  template<>
    inline void
    _Sp_counted_ptr<detail::smart_ptr::nullptr_t, _S_single>::_M_dispose() CXX14_DETAIL_NOEXCEPT { }

  template<>
    inline void
    _Sp_counted_ptr<detail::smart_ptr::nullptr_t, _S_mutex>::_M_dispose() CXX14_DETAIL_NOEXCEPT { }

  template<>
    inline void
    _Sp_counted_ptr<detail::smart_ptr::nullptr_t, _S_atomic>::_M_dispose() CXX14_DETAIL_NOEXCEPT { }

  template<int _Nm, typename _Tp,
	   bool __use_ebo = !CXX14_DETAIL_IS_FINAL(_Tp) && __is_empty(_Tp)>
    struct _Sp_ebo_helper;

  template<int _Nm, typename _Tp>
    struct _Sp_ebo_helper<_Nm, _Tp, true> : private _Tp
    {
      explicit _Sp_ebo_helper(const _Tp& __tp) : _Tp(__tp) { }

      static _Tp&
      _S_get(_Sp_ebo_helper& __eboh) { return static_cast<_Tp&>(__eboh); }
    };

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

  template<typename _Ptr, typename _Deleter, typename _Alloc, _Lock_policy _Lp>
    class _Sp_counted_deleter CXX14_DETAIL_FINAL : public _Sp_counted_base<_Lp>
    {
      class _Impl : _Sp_ebo_helper<0, _Deleter>, _Sp_ebo_helper<1, _Alloc>
      {
	typedef _Sp_ebo_helper<0, _Deleter>	_Del_base;
	typedef _Sp_ebo_helper<1, _Alloc>	_Alloc_base;

      public:
	_Impl(_Ptr __p, _Deleter __d, const _Alloc& __a) CXX14_DETAIL_NOEXCEPT
	: _Del_base(__d), _Alloc_base(__a), _M_ptr(__p)
	{ }

	_Deleter& _M_del() CXX14_DETAIL_NOEXCEPT { return _Del_base::_S_get(*this); }
	_Alloc& _M_alloc() CXX14_DETAIL_NOEXCEPT { return _Alloc_base::_S_get(*this); }

	_Ptr _M_ptr;
      };

    public:
      typedef _Sp_alloc_rebind<_Alloc, _Sp_counted_deleter> __allocator_type;

      _Sp_counted_deleter(_Ptr __p, _Deleter __d) CXX14_DETAIL_NOEXCEPT
      : _M_impl(__p, __d, _Alloc()) { }

      _Sp_counted_deleter(_Ptr __p, _Deleter __d, const _Alloc& __a) CXX14_DETAIL_NOEXCEPT
      : _M_impl(__p, __d, __a) { }

      ~_Sp_counted_deleter() CXX14_DETAIL_NOEXCEPT { }

      virtual void
      _M_dispose() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      { _M_impl._M_del()(_M_impl._M_ptr); }

      virtual void
      _M_destroy() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      {
	__allocator_type __a(_M_impl._M_alloc());
	__allocated_ptr<__allocator_type> __guard_ptr(__a, this);
	this->~_Sp_counted_deleter();
      }

      virtual void*
      _M_get_deleter(const ::std::type_info& __ti) CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      {
#if CXX14_HAS_RTTI
        return __ti == typeid(_Deleter)
	  ? ::cxx14::addressof(_M_impl._M_del())
	  : 0;
#else
        (void)__ti;
        return 0;
#endif
      }

    private:
      _Impl _M_impl;
    };

  struct _Sp_make_shared_tag { };

  template<typename _Tp, typename _Alloc, _Lock_policy _Lp>
    class _Sp_counted_ptr_inplace CXX14_DETAIL_FINAL : public _Sp_counted_base<_Lp>
    {
      class _Impl : _Sp_ebo_helper<0, _Alloc>
      {
	typedef _Sp_ebo_helper<0, _Alloc>	_A_base;

      public:
	explicit _Impl(_Alloc __a) CXX14_DETAIL_NOEXCEPT : _A_base(__a) { }

	_Alloc& _M_alloc() CXX14_DETAIL_NOEXCEPT { return _A_base::_S_get(*this); }

	::cxx14::detail::aligned_buffer<_Tp> _M_storage;
      };

    public:
      typedef _Sp_alloc_rebind<_Alloc, _Sp_counted_ptr_inplace> __allocator_type;

	_Sp_counted_ptr_inplace(_Alloc __a)
	: _M_impl(__a)
	{
	  allocator_traits<_Alloc>::construct(__a, _M_ptr());
	}

      template<typename _A1>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1)
	: _M_impl(__a)
	{
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1);
	}

      template<typename _A1, typename _A2>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2)
	: _M_impl(__a)
	{
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1, __a2);
	}

      template<typename _A1, typename _A2, typename _A3>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2, const _A3& __a3)
	: _M_impl(__a)
	{
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1, __a2, __a3);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	_Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
	: _M_impl(__a)
	{
	  allocator_traits<_Alloc>::construct(__a, _M_ptr(),
	      __a1, __a2, __a3, __a4);
	}

      CXX14_GEN_SP_INPLACE_CTOR(5)
      CXX14_GEN_SP_INPLACE_CTOR(6)
      CXX14_GEN_SP_INPLACE_CTOR(7)
      CXX14_GEN_SP_INPLACE_CTOR(8)


      ~_Sp_counted_ptr_inplace() CXX14_DETAIL_NOEXCEPT { }

      virtual void
      _M_dispose() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      {
	allocator_traits<_Alloc>::destroy(_M_impl._M_alloc(), _M_ptr());
      }

      virtual void
      _M_destroy() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      {
	__allocator_type __a(_M_impl._M_alloc());
	__allocated_ptr<__allocator_type> __guard_ptr(__a, this);
	this->~_Sp_counted_ptr_inplace();
      }

      virtual void*
      _M_get_deleter(const ::std::type_info& __ti) CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
      {
#if CXX14_HAS_RTTI
	if (__ti == typeid(_Sp_make_shared_tag))
	  return const_cast<typename remove_cv<_Tp>::type*>(_M_ptr());
#else
	(void)__ti;
#endif
	return 0;
      }

    private:
      _Tp* _M_ptr() CXX14_DETAIL_NOEXCEPT { return _M_impl._M_storage._M_ptr(); }

      _Impl _M_impl;
    };

  struct __sp_array_delete
  {
    template<typename _Yp>
      void operator()(_Yp* __p) const { delete[] __p; }
  };

  template<typename _Del, bool = is_reference<_Del>::value>
    struct __sp_deleter_arg
    {
      typedef _Del type;
      static const _Del&
      _M_get(const _Del& __d) { return __d; }
    };

  template<typename _Del>
    struct __sp_deleter_arg<_Del, true>
    {
      typedef reference_wrapper<typename remove_reference<_Del>::type> type;
      static type
      _M_get(typename remove_reference<_Del>::type& __d)
      { return type(__d); }
    };

  template<_Lock_policy _Lp>
    class __shared_count
    {
    public:
      CXX14_DETAIL_CONSTEXPR __shared_count() CXX14_DETAIL_NOEXCEPT : _M_pi(0)
      { }

      template<typename _Ptr>
        explicit
	__shared_count(_Ptr __p) : _M_pi(0)
	{
	  _M_init_ptr(__p);
	}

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

      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(5)
      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(6)
      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(7)
      CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR(8)



      template<typename _Tp, typename _Del>
        explicit
	__shared_count(const cxx14::tag<unique_ptr<_Tp, _Del> >& __rt) : _M_pi(0)
	{
	  unique_ptr<_Tp, _Del>& __r = __rt.get();
	  if (__r.get() == 0)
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
				   __sp_deleter_arg<_Del>::_M_get(
				       __r.get_deleter()));
	  _M_pi = __mem;
	}

      explicit __shared_count(const __weak_count<_Lp>& __r);

      explicit __shared_count(const __weak_count<_Lp>& __r, ::std::nothrow_t);

      ~__shared_count() CXX14_DETAIL_NOEXCEPT
      {
	if (_M_pi != 0)
	  _M_pi->_M_release();
      }

      __shared_count(const __shared_count& __r) CXX14_DETAIL_NOEXCEPT
      : _M_pi(__r._M_pi)
      {
	if (_M_pi != 0)
	  _M_pi->_M_add_ref_copy();
      }

      __shared_count&
      operator=(const __shared_count& __r) CXX14_DETAIL_NOEXCEPT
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
      _M_swap(__shared_count& __r) CXX14_DETAIL_NOEXCEPT
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	__r._M_pi = _M_pi;
	_M_pi = __tmp;
      }

      long
      _M_get_use_count() const CXX14_DETAIL_NOEXCEPT
      { return _M_pi != 0 ? _M_pi->_M_get_use_count() : 0; }

      void*
      _M_get_deleter(const ::std::type_info& __ti) const CXX14_DETAIL_NOEXCEPT
      { return _M_pi ? _M_pi->_M_get_deleter(__ti) : 0; }

      bool
      _M_less(const __shared_count& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return ::std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      bool
      _M_less(const __weak_count<_Lp>& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return ::std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      friend inline bool
      operator==(const __shared_count& __a, const __shared_count& __b) CXX14_DETAIL_NOEXCEPT
      { return __a._M_pi == __b._M_pi; }

    private:
      friend class __weak_count<_Lp>;

      template<typename _Ptr>
      void
      _M_init_ptr(_Ptr __p)
      {
#if CXX14_COMPILER_HAS_EXCEPTIONS
	try
	  {
	    _M_pi = new _Sp_counted_ptr<_Ptr, _Lp>(__p);
	  }
	catch(...)
	  {
	    delete __p;
	    throw;
	  }
#else
	_M_pi = new _Sp_counted_ptr<_Ptr, _Lp>(__p);
#endif
      }

      template<typename _Ptr, typename _Deleter, typename _Alloc>
      void
      _M_init_deleter(_Ptr __p, _Deleter __d, const _Alloc& __a)
      {
	typedef _Sp_counted_deleter<_Ptr, _Deleter, _Alloc, _Lp> _Sp_cd_type;
#if CXX14_COMPILER_HAS_EXCEPTIONS
	try
	  {
	    typename _Sp_cd_type::__allocator_type __a2(__a);
	    __allocated_ptr<typename _Sp_cd_type::__allocator_type> __guard
		= ::cxx14::__allocate_guarded(__a2);
	    _Sp_cd_type* __mem = __guard.get();
	    ::new (__mem) _Sp_cd_type(__p, __d, __a);
	    _M_pi = __mem;
	    __guard.release();
	  }
	catch(...)
	  {
	    __d(__p);
	    throw;
	  }
#else
	typename _Sp_cd_type::__allocator_type __a2(__a);
	__allocated_ptr<typename _Sp_cd_type::__allocator_type> __guard
	    = ::cxx14::__allocate_guarded(__a2);
	_Sp_cd_type* __mem = __guard.get();
	::new (__mem) _Sp_cd_type(__p, __d, __a);
	_M_pi = __mem;
	__guard.release();
#endif
      }

      _Sp_counted_base<_Lp>*  _M_pi;
    };


  template<_Lock_policy _Lp>
    class __weak_count
    {
    public:
      CXX14_DETAIL_CONSTEXPR __weak_count() CXX14_DETAIL_NOEXCEPT : _M_pi(0)
      { }

      __weak_count(const __shared_count<_Lp>& __r) CXX14_DETAIL_NOEXCEPT
      : _M_pi(__r._M_pi)
      {
	if (_M_pi != 0)
	  _M_pi->_M_weak_add_ref();
      }

      __weak_count(const __weak_count& __r) CXX14_DETAIL_NOEXCEPT
      : _M_pi(__r._M_pi)
      {
	if (_M_pi != 0)
	  _M_pi->_M_weak_add_ref();
      }

      __weak_count(const cxx14::tag<__weak_count>& __r) CXX14_DETAIL_NOEXCEPT
      : _M_pi(__r.get()._M_pi)
      { __r.get()._M_pi = 0; }

      ~__weak_count() CXX14_DETAIL_NOEXCEPT
      {
	if (_M_pi != 0)
	  _M_pi->_M_weak_release();
      }

      __weak_count&
      operator=(const __shared_count<_Lp>& __r) CXX14_DETAIL_NOEXCEPT
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	if (__tmp != 0)
	  __tmp->_M_weak_add_ref();
	if (_M_pi != 0)
	  _M_pi->_M_weak_release();
	_M_pi = __tmp;
	return *this;
      }

      __weak_count&
      operator=(const __weak_count& __r) CXX14_DETAIL_NOEXCEPT
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	if (__tmp != 0)
	  __tmp->_M_weak_add_ref();
	if (_M_pi != 0)
	  _M_pi->_M_weak_release();
	_M_pi = __tmp;
	return *this;
      }

      __weak_count&
      operator=(const cxx14::tag<__weak_count>& __r) CXX14_DETAIL_NOEXCEPT
      {
	if (_M_pi != 0)
	  _M_pi->_M_weak_release();
	_M_pi = __r.get()._M_pi;
        __r.get()._M_pi = 0;
	return *this;
      }

      void
      _M_swap(__weak_count& __r) CXX14_DETAIL_NOEXCEPT
      {
	_Sp_counted_base<_Lp>* __tmp = __r._M_pi;
	__r._M_pi = _M_pi;
	_M_pi = __tmp;
      }

      long
      _M_get_use_count() const CXX14_DETAIL_NOEXCEPT
      { return _M_pi != 0 ? _M_pi->_M_get_use_count() : 0; }

      bool
      _M_less(const __weak_count& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return ::std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      bool
      _M_less(const __shared_count<_Lp>& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return ::std::less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

      friend inline bool
      operator==(const __weak_count& __a, const __weak_count& __b) CXX14_DETAIL_NOEXCEPT
      { return __a._M_pi == __b._M_pi; }

    private:
      friend class __shared_count<_Lp>;

      _Sp_counted_base<_Lp>*  _M_pi;
    };

  template<_Lock_policy _Lp>
    inline
    __shared_count<_Lp>::__shared_count(const __weak_count<_Lp>& __r)
    : _M_pi(__r._M_pi)
    {
      if (_M_pi != 0)
	_M_pi->_M_add_ref_lock();
      else
	__throw_bad_weak_ptr();
    }

  template<_Lock_policy _Lp>
    inline
    __shared_count<_Lp>::
    __shared_count(const __weak_count<_Lp>& __r, ::std::nothrow_t)
    : _M_pi(__r._M_pi)
    {
      if (_M_pi != 0)
	if (!_M_pi->_M_add_ref_lock_nothrow())
	  _M_pi = 0;
    }

  template<_Lock_policy _Lp, typename _Tp1, typename _Tp2>
    void
    __enable_shared_from_this_helper(const __shared_count<_Lp>&,
				     const __enable_shared_from_this<_Tp1,
				     _Lp>*, const _Tp2*) CXX14_DETAIL_NOEXCEPT;

  template<typename _Tp1, typename _Tp2>
    void
    __enable_shared_from_this_helper(const __shared_count<>&,
				     const enable_shared_from_this<_Tp1>*,
				     const _Tp2*) CXX14_DETAIL_NOEXCEPT;

  template<_Lock_policy _Lp>
    inline void
    __enable_shared_from_this_helper(const __shared_count<_Lp>&, ...) CXX14_DETAIL_NOEXCEPT
    { }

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

      CXX14_DETAIL_CONSTEXPR __shared_ptr() CXX14_DETAIL_NOEXCEPT
      : _M_ptr(0), _M_refcount()
      { }

      template<typename _Tp1>
	explicit __shared_ptr(_Tp1* __p)
        : _M_ptr(__p), _M_refcount(__p, typename is_array<_Tp>::type())
	{
	  CXX14_STATIC_ASSERT_DEPENDENT(!is_void<_Tp1>::value, sp_raw_nonvoid);
	  CXX14_STATIC_ASSERT_DEPENDENT(
	      (_Sp_complete_size<_Tp1>::value > 0), sp_raw_complete);
	  __enable_shared_from_this_helper(_M_refcount, __p, __p);
	}

      template<typename _Tp1, typename _Deleter>
	__shared_ptr(_Tp1* __p, _Deleter __d)
	: _M_ptr(__p), _M_refcount(__p, __d)
	{
	  __enable_shared_from_this_helper(_M_refcount, __p, __p);
	}

      template<typename _Tp1, typename _Deleter, typename _Alloc>
	__shared_ptr(_Tp1* __p, _Deleter __d, _Alloc __a)
	: _M_ptr(__p), _M_refcount(__p, __d, __a)
	{
	  __enable_shared_from_this_helper(_M_refcount, __p, __p);
	}

      template<typename _Deleter>
	__shared_ptr(detail::smart_ptr::nullptr_t __p, _Deleter __d)
	: _M_ptr(0), _M_refcount(static_cast<element_type*>(0), __d)
	{ (void)__p; }

      template<typename _Deleter, typename _Alloc>
        __shared_ptr(detail::smart_ptr::nullptr_t __p, _Deleter __d, _Alloc __a)
	: _M_ptr(0), _M_refcount(static_cast<element_type*>(0), __d,
				 __a)
	{ (void)__p; }

      template<typename _Tp1>
	__shared_ptr(const __shared_ptr<_Tp1, _Lp>& __r, _Tp* __p) CXX14_DETAIL_NOEXCEPT
	: _M_ptr(__p), _M_refcount(__r._M_refcount)
	{ }

      template<typename _Tp1>
	__shared_ptr(const __shared_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
	: _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount)
	{ }

      __shared_ptr(const cxx14::tag<__shared_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      : _M_ptr(__r.get()._M_ptr), _M_refcount()
      {
	_M_refcount._M_swap(__r.get()._M_refcount);
	__r.get()._M_ptr = 0;
      }

      template<typename _Tp1>
	__shared_ptr(const cxx14::tag<__shared_ptr<_Tp1, _Lp> >& __r) CXX14_DETAIL_NOEXCEPT
      : _M_ptr(__r.get()._M_ptr), _M_refcount()
      {
	_M_refcount._M_swap(__r.get()._M_refcount);
	__r.get()._M_ptr = 0;
      }

      template<typename _Tp1>
	explicit __shared_ptr(const __weak_ptr<_Tp1, _Lp>& __r)
	: _M_refcount(__r._M_refcount)
	{

	  _M_ptr = __r._M_ptr;
	}

      template<typename _Tp1, typename _Del>
	__shared_ptr(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r,
		     typename ::cxx14::detail::smart_ptr::__sp_unique_ptr_convertible_enable<
		       _Tp1, _Del, _Tp>::type
		     = ::cxx14::detail::smart_ptr::__sp_unique_ptr_tag())
	: _M_ptr(__r.get().get()), _M_refcount()
	{
	  typename remove_extent<_Tp1>::type* __raw = _S_raw_ptr(__r.get().get());
	  _M_refcount = __shared_count<_Lp>(cxx14::move(__r));
	  __enable_shared_from_this_helper(_M_refcount, __raw, __raw);
	}


      CXX14_DETAIL_CONSTEXPR __shared_ptr(detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT : _M_ptr(0), _M_refcount() { }

      template<typename _Tp1>
	__shared_ptr&
	operator=(const __shared_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
	{
	  _M_ptr = __r._M_ptr;
	  _M_refcount = __r._M_refcount;
	  return *this;
	}


      __shared_ptr&
      operator=(const cxx14::tag<__shared_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      {
	__shared_ptr(cxx14::move(__r)).swap(*this);
	return *this;
      }

      template<class _Tp1>
	__shared_ptr&
	operator=(const cxx14::tag<__shared_ptr<_Tp1, _Lp> >& __r) CXX14_DETAIL_NOEXCEPT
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
      reset() CXX14_DETAIL_NOEXCEPT
      { __shared_ptr().swap(*this); }

      template<typename _Tp1>
	void
	reset(_Tp1* __p)
	{
	  __shared_ptr(__p).swap(*this);
	}

      template<typename _Tp1, typename _Deleter>
	void
	reset(_Tp1* __p, _Deleter __d)
	{ __shared_ptr(__p, __d).swap(*this); }

      template<typename _Tp1, typename _Deleter, typename _Alloc>
	void
        reset(_Tp1* __p, _Deleter __d, _Alloc __a)
        { __shared_ptr(__p, __d, __a).swap(*this); }

      typename ::cxx14::add_lvalue_reference<element_type>::type
      operator*() const CXX14_DETAIL_NOEXCEPT
      {
	return *_M_ptr;
      }

      element_type*
      operator->() const CXX14_DETAIL_NOEXCEPT
      {
	return _M_ptr;
      }

      element_type*
      get() const CXX14_DETAIL_NOEXCEPT
      { return _M_ptr; }

      typedef void (__shared_ptr::*_UnspecifiedBoolType_)() const;
      void _M_bool_dummy() const { }

      operator _UnspecifiedBoolType_() const CXX14_DETAIL_NOEXCEPT
      { return _M_ptr == 0 ? 0 : &__shared_ptr::_M_bool_dummy; }

      long
      use_count() const CXX14_DETAIL_NOEXCEPT
      { return _M_refcount._M_get_use_count(); }

      void
      swap(__shared_ptr<_Tp, _Lp>& __other) CXX14_DETAIL_NOEXCEPT
      {
	::std::swap(_M_ptr, __other._M_ptr);
	_M_refcount._M_swap(__other._M_refcount);
      }

      template<typename _Tp1>
	bool
	owner_before(__shared_ptr<_Tp1, _Lp> const& __rhs) const CXX14_DETAIL_NOEXCEPT
	{ return _M_refcount._M_less(__rhs._M_refcount); }

      template<typename _Tp1>
	bool
	owner_before(__weak_ptr<_Tp1, _Lp> const& __rhs) const CXX14_DETAIL_NOEXCEPT
	{ return _M_refcount._M_less(__rhs._M_refcount); }

#if CXX14_HAS_RTTI
    protected:
      template<typename _Alloc>
	__shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a)
	: _M_ptr(), _M_refcount(__tag, (_Tp*)0, __a)
	{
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
	  (void)__tag;
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename ::cxx14::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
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
	  (void)__tag;
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename ::cxx14::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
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
	  (void)__tag;
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename ::cxx14::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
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
	  (void)__tag;
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename ::cxx14::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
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
	  (void)__tag;
	  typedef typename allocator_traits<_Alloc>::template
	    rebind_traits<typename ::cxx14::remove_cv<_Tp>::type> __traits;
	  _Deleter<typename __traits::allocator_type> __del;
	  __del._M_alloc = typename __traits::allocator_type(__a);
	  __allocated_ptr<typename __traits::allocator_type> __guard
	      = ::cxx14::__allocate_guarded(__del._M_alloc);
	  typename __traits::allocator_type::value_type* __ptr = __guard.get();
	  __traits::construct(__del._M_alloc, __ptr,
			      __a1, __a2, __a3, __a4);
	  __guard.release();
	  __shared_count<_Lp> __count(__ptr, __del, __del._M_alloc);
	  _M_refcount._M_swap(__count);
	  _M_ptr = __ptr;
	  __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
	}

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

      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(5)
      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(6)
      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(7)
      CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND(8)

      __shared_ptr(const __weak_ptr<_Tp, _Lp>& __r, ::std::nothrow_t)
      : _M_refcount(__r._M_refcount, ::std::nothrow)
      {
	_M_ptr = _M_refcount._M_get_use_count() ? __r._M_ptr : 0;
      }

      friend class __weak_ptr<_Tp, _Lp>;

    private:
      void*
      _M_get_deleter(const ::std::type_info& __ti) const CXX14_DETAIL_NOEXCEPT
      { return _M_refcount._M_get_deleter(__ti); }

      template<typename _Tp1>
	static _Tp1*
	_S_raw_ptr(_Tp1* __ptr)
	{ return __ptr; }

      template<typename _Tp1>
	static typename _Tp1::element_type*
	_S_raw_ptr(_Tp1 __ptr)
	{ return ::cxx14::addressof(*__ptr); }

      template<typename _Tp1, _Lock_policy _Lp1> friend class __shared_ptr;
      template<typename _Tp1, _Lock_policy _Lp1> friend class __weak_ptr;

      template<typename _Del, typename _Tp1, _Lock_policy _Lp1>
	friend _Del* get_deleter(const __shared_ptr<_Tp1, _Lp1>&) CXX14_DETAIL_NOEXCEPT;

      element_type*	   	   _M_ptr;
      __shared_count<_Lp>  _M_refcount;
    };


  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator==(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::eq(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator==(const __shared_ptr<_Tp, _Lp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::eq_null(__a.get(), 0); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator==(detail::smart_ptr::nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::eq_null(__a.get(), 0); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator!=(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ne(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator!=(const __shared_ptr<_Tp, _Lp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ne_null(__a.get(), 0); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator!=(detail::smart_ptr::nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ne_null(__a.get(), 0); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator<(const __shared_ptr<_Tp1, _Lp>& __a,
	      const __shared_ptr<_Tp2, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::lt_common(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<(const __shared_ptr<_Tp, _Lp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::lt_null(__a.get(), 0); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<(detail::smart_ptr::nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::lt_null_rev(__a.get(), 0); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator<=(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::le(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<=(const __shared_ptr<_Tp, _Lp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::le_null(__a.get(), 0); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator<=(detail::smart_ptr::nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::le_null_rev(__a.get(), 0); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator>(const __shared_ptr<_Tp1, _Lp>& __a,
	      const __shared_ptr<_Tp2, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::gt(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>(const __shared_ptr<_Tp, _Lp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::gt_null(__a.get(), 0); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>(detail::smart_ptr::nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::gt_null_rev(__a.get(), 0); }

  template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
    inline bool
    operator>=(const __shared_ptr<_Tp1, _Lp>& __a,
	       const __shared_ptr<_Tp2, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ge(__a, __b); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>=(const __shared_ptr<_Tp, _Lp>& __a, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ge_null(__a.get(), 0); }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    operator>=(detail::smart_ptr::nullptr_t, const __shared_ptr<_Tp, _Lp>& __a) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ge_null_rev(__a.get(), 0); }

  template<typename _Sp>
    struct _Sp_less : public binary_function<_Sp, _Sp, bool>
    {
      bool
      operator()(const _Sp& __lhs, const _Sp& __rhs) const CXX14_DETAIL_NOEXCEPT
      {
	typedef typename _Sp::element_type element_type;
	return ::std::less<element_type*>()(__lhs.get(), __rhs.get());
      }
    };

  template<typename _Tp, _Lock_policy _Lp>
    struct less<__shared_ptr<_Tp, _Lp> >
    : public _Sp_less<__shared_ptr<_Tp, _Lp> >
    { };

  template<typename _Tp, _Lock_policy _Lp>
    inline void
    swap(__shared_ptr<_Tp, _Lp>& __a, __shared_ptr<_Tp, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { __a.swap(__b); }

  template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    static_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
    { return __shared_ptr<_Tp, _Lp>(__r, static_cast<_Tp*>(__r.get())); }

  template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    const_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
    { return __shared_ptr<_Tp, _Lp>(__r, const_cast<_Tp*>(__r.get())); }

  template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    dynamic_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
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

      CXX14_DETAIL_CONSTEXPR __weak_ptr() CXX14_DETAIL_NOEXCEPT
      : _M_ptr(0), _M_refcount()
      { }

      template<typename _Tp1>
	__weak_ptr(const __weak_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
      : _M_refcount(__r._M_refcount)
        { _M_ptr = __r.lock().get(); }

      template<typename _Tp1>
	__weak_ptr(const __shared_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
      : _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount)
      { }

      __weak_ptr(const cxx14::tag<__weak_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      : _M_ptr(__r.get()._M_ptr), _M_refcount(cxx14::move(__r.get()._M_refcount))
      { __r.get()._M_ptr = 0; }

      template<typename _Tp1>
	__weak_ptr(const cxx14::tag<__weak_ptr<_Tp1, _Lp> >& __r) CXX14_DETAIL_NOEXCEPT
      : _M_ptr(__r.get().lock().get()), _M_refcount(cxx14::move(__r.get()._M_refcount))
        { __r.get()._M_ptr = 0; }

      template<typename _Tp1>
	__weak_ptr&
	operator=(const __weak_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
	{
	  _M_ptr = __r.lock().get();
	  _M_refcount = __r._M_refcount;
	  return *this;
	}

      template<typename _Tp1>
	__weak_ptr&
	operator=(const __shared_ptr<_Tp1, _Lp>& __r) CXX14_DETAIL_NOEXCEPT
	{
	  _M_ptr = __r._M_ptr;
	  _M_refcount = __r._M_refcount;
	  return *this;
	}

      __weak_ptr&
      operator=(const cxx14::tag<__weak_ptr>& __r) CXX14_DETAIL_NOEXCEPT
      {
	_M_ptr = __r.get()._M_ptr;
	_M_refcount = cxx14::move(__r.get()._M_refcount);
	__r.get()._M_ptr = 0;
	return *this;
      }

      template<typename _Tp1>
	__weak_ptr&
	operator=(const cxx14::tag<__weak_ptr<_Tp1, _Lp> >& __r) CXX14_DETAIL_NOEXCEPT
	{
	  _M_ptr = __r.get().lock().get();
	  _M_refcount = cxx14::move(__r.get()._M_refcount);
	  __r.get()._M_ptr = 0;
	  return *this;
	}

      __shared_ptr<_Tp, _Lp>
      lock() const CXX14_DETAIL_NOEXCEPT
      { return __shared_ptr<element_type, _Lp>(*this, ::std::nothrow); }

      long
      use_count() const CXX14_DETAIL_NOEXCEPT
      { return _M_refcount._M_get_use_count(); }

      bool
      expired() const CXX14_DETAIL_NOEXCEPT
      { return _M_refcount._M_get_use_count() == 0; }

      template<typename _Tp1>
	bool
	owner_before(const __shared_ptr<_Tp1, _Lp>& __rhs) const CXX14_DETAIL_NOEXCEPT
	{ return _M_refcount._M_less(__rhs._M_refcount); }

      template<typename _Tp1>
	bool
	owner_before(const __weak_ptr<_Tp1, _Lp>& __rhs) const CXX14_DETAIL_NOEXCEPT
	{ return _M_refcount._M_less(__rhs._M_refcount); }

      void
      reset() CXX14_DETAIL_NOEXCEPT
      { __weak_ptr().swap(*this); }

      void
      swap(__weak_ptr& __s) CXX14_DETAIL_NOEXCEPT
      {
	::std::swap(_M_ptr, __s._M_ptr);
	_M_refcount._M_swap(__s._M_refcount);
      }

    private:
      void
      _M_assign(element_type* __ptr, const __shared_count<_Lp>& __refcount) CXX14_DETAIL_NOEXCEPT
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

      element_type*	 	 _M_ptr;
      __weak_count<_Lp>  _M_refcount;
    };

  template<typename _Tp, _Lock_policy _Lp>
    inline void
    swap(__weak_ptr<_Tp, _Lp>& __a, __weak_ptr<_Tp, _Lp>& __b) CXX14_DETAIL_NOEXCEPT
    { __a.swap(__b); }

  template<typename _Tp, typename _Tp1>
    struct _Sp_owner_less : public binary_function<_Tp, _Tp, bool>
    {
      bool
      operator()(const _Tp& __lhs, const _Tp& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return __lhs.owner_before(__rhs); }

      bool
      operator()(const _Tp& __lhs, const _Tp1& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return __lhs.owner_before(__rhs); }

      bool
      operator()(const _Tp1& __lhs, const _Tp& __rhs) const CXX14_DETAIL_NOEXCEPT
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
      CXX14_DETAIL_CONSTEXPR __enable_shared_from_this() CXX14_DETAIL_NOEXCEPT { }

      __enable_shared_from_this(const __enable_shared_from_this&) CXX14_DETAIL_NOEXCEPT { }

      __enable_shared_from_this&
      operator=(const __enable_shared_from_this&) CXX14_DETAIL_NOEXCEPT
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
	_M_weak_assign(_Tp1* __p, const __shared_count<_Lp>& __n) const CXX14_DETAIL_NOEXCEPT
	{ _M_weak_this._M_assign(__p, __n); }

      template<_Lock_policy _Lp1, typename _Tp1, typename _Tp2>
	friend void
	__enable_shared_from_this_helper(const __shared_count<_Lp1>&,
					 const __enable_shared_from_this<_Tp1,
					 _Lp1>*, const _Tp2*) CXX14_DETAIL_NOEXCEPT;

      mutable __weak_ptr<_Tp, _Lp>  _M_weak_this;
    };

  template<_Lock_policy _Lp1, typename _Tp1, typename _Tp2>
    inline void
    __enable_shared_from_this_helper(const __shared_count<_Lp1>& __pn,
				     const __enable_shared_from_this<_Tp1,
				     _Lp1>* __pe,
				     const _Tp2* __px) CXX14_DETAIL_NOEXCEPT
    {
      if (__pe != 0)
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

  CXX14_GEN_SP_ALLOCATE_SHARED(5)
  CXX14_GEN_SP_ALLOCATE_SHARED(6)
  CXX14_GEN_SP_ALLOCATE_SHARED(7)
  CXX14_GEN_SP_ALLOCATE_SHARED(8)

  template<typename _Tp, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared()
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(::cxx14::allocator<_Tp_nc>());
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(::cxx14::allocator<_Tp_nc>(),
					  __a1);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1, const _A2& __a2)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(::cxx14::allocator<_Tp_nc>(),
					  __a1, __a2);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2,
	    typename _A3>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(::cxx14::allocator<_Tp_nc>(),
					  __a1, __a2, __a3);
    }

  template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2,
	    typename _A3, typename _A4>
    inline __shared_ptr<_Tp, _Lp>
    __make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		  const _A4& __a4)
    {
      typedef typename ::cxx14::remove_const<_Tp>::type _Tp_nc;
      return __allocate_shared<_Tp, _Lp>(::cxx14::allocator<_Tp_nc>(),
					  __a1, __a2, __a3, __a4);
    }

  CXX14_GEN_SP_MAKE_SHARED(5)
  CXX14_GEN_SP_MAKE_SHARED(6)
  CXX14_GEN_SP_MAKE_SHARED(7)
  CXX14_GEN_SP_MAKE_SHARED(8)


  template<typename _Tp, _Lock_policy _Lp>
    struct hash<__shared_ptr<_Tp, _Lp> >
    : public __hash_base<size_t, __shared_ptr<_Tp, _Lp> >
    {
      size_t
      operator()(const __shared_ptr<_Tp, _Lp>& __s) const CXX14_DETAIL_NOEXCEPT
      { return ::cxx14::hash<
	  typename __shared_ptr<_Tp, _Lp>::element_type*>()(__s.get()); }
    };

}

#undef CXX14_GEN_SP_INPLACE_CTOR
#undef CXX14_GEN_SP_SHARED_COUNT_TAG_CTOR
#undef CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_RTTI
#undef CXX14_GEN_SP_SHARED_PTR_TAG_CTOR_NORTTI
#undef CXX14_GEN_SP_ALLOCATE_SHARED_FRIEND
#undef CXX14_GEN_SP_ALLOCATE_SHARED
#undef CXX14_GEN_SP_MAKE_SHARED

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
