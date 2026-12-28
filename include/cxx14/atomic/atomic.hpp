// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_ATOMIC_HPP
#define CXX14_ATOMIC_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/atomic/detail/traits_minimal_include.hpp>
#include <cxx14/detail/platform/platform.hpp>

#if CXX14_COMPILER_GNU_BEFORE_4006
CXX14_SYSTEM_HEADER
#endif

#include <cstddef>
#include <cstring>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/platform.hpp>

#include <cxx14/atomic/detail/pre47_compat_include.hpp>

#include <cxx14/detail/platform/platform.hpp>

#if CXX14_TT_CXX11
# define CXX14_DETAIL_ATOMIC_COPY_SEAL(_Type) \
    _Type(const _Type&) = delete; \
    _Type& operator=(const _Type&) = delete; \
    _Type& operator=(const _Type&) volatile = delete
#else
# define CXX14_DETAIL_ATOMIC_COPY_SEAL(_Type) \
    _Type(const _Type&); \
    _Type& operator=(const _Type&); \
    _Type& operator=(const _Type&) volatile
#endif

namespace cxx14
{

using detail::int_least8_t;
using detail::int_least16_t;
using detail::int_least32_t;
using detail::int_least64_t;
using detail::uint_least8_t;
using detail::uint_least16_t;
using detail::uint_least32_t;
using detail::uint_least64_t;
using detail::int_fast8_t;
using detail::int_fast16_t;
using detail::int_fast32_t;
using detail::int_fast64_t;
using detail::uint_fast8_t;
using detail::uint_fast16_t;
using detail::uint_fast32_t;
using detail::uint_fast64_t;
using detail::intptr_t;
using detail::uintptr_t;

namespace detail
{

using ::cxx14::detail::minimal::remove_cv;

template <typename T>
struct is_complete_object_type
{
	template <typename U>
	static char probe(char (*)[sizeof(U)]);
	template <typename U>
	static long probe(...);
	enum { value = sizeof(probe<T>(0)) == 1 };
};

typedef platform::compiler::long_long cxx14_long_long;
typedef platform::compiler::unsigned_long_long cxx14_unsigned_long_long;

template <bool B>
struct static_check;

template <>
struct static_check<true>
{
};

template <typename _Tp>
inline _Tp atomic_wrap_add(_Tp __a, _Tp __b)
{
	return static_cast<_Tp>(
	    static_cast<cxx14_unsigned_long_long>(__a)
	    + static_cast<cxx14_unsigned_long_long>(__b));
}

template <typename _Tp>
inline _Tp atomic_wrap_sub(_Tp __a, _Tp __b)
{
	return static_cast<_Tp>(
	    static_cast<cxx14_unsigned_long_long>(__a)
	    - static_cast<cxx14_unsigned_long_long>(__b));
}

}

class spinlock
{
public:
	spinlock() : _M_lock(0) { }
	~spinlock() { }

	void lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		while (CXX14_ATOMIC_RAW_TEST_AND_SET(&_M_lock, __ATOMIC_ACQUIRE))
			CXX14_DETAIL_CPU_RELAX();
#elif CXX14_HAS_MSVC_ATOMIC
		while (detail::msvc_atomic::flag_test_and_set(&_M_lock))
			CXX14_DETAIL_CPU_RELAX();
#else
		while (CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(&_M_lock, 1))
			CXX14_DETAIL_CPU_RELAX();
#endif
	}

	bool try_lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		return !CXX14_ATOMIC_RAW_TEST_AND_SET(&_M_lock, __ATOMIC_ACQUIRE);
#elif CXX14_HAS_MSVC_ATOMIC
		return !detail::msvc_atomic::flag_test_and_set(&_M_lock);
#else
		return CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(&_M_lock, 1) == 0;
#endif
	}

	void unlock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		CXX14_ATOMIC_RAW_CLEAR(&_M_lock, __ATOMIC_RELEASE);
#elif CXX14_HAS_MSVC_ATOMIC
		detail::msvc_atomic::flag_clear(&_M_lock);
#else
		CXX14_ATOMIC_RAW_SYNC_LOCK_RELEASE(&_M_lock);
#endif
	}

private:
	spinlock(const spinlock&);
	spinlock& operator=(const spinlock&);

	unsigned char _M_lock;
};

template <typename Lock>
class CXX14_ATOMIC_LOCK_GUARD
{
public:
	explicit CXX14_ATOMIC_LOCK_GUARD(Lock& lock) : _M_lock(lock) { _M_lock.lock(); }
	~CXX14_ATOMIC_LOCK_GUARD() { _M_lock.unlock(); }

private:
	CXX14_ATOMIC_LOCK_GUARD(const CXX14_ATOMIC_LOCK_GUARD&);
	CXX14_ATOMIC_LOCK_GUARD& operator=(const CXX14_ATOMIC_LOCK_GUARD&);

	Lock& _M_lock;
};

namespace detail
{

enum atomic_backend_id
{
	atomic_backend_lock = 0,
	atomic_backend_sync = 1,
	atomic_backend_atomic = 2,
	atomic_backend_msvc = 3
};

template <typename Tag>
struct spinlock_pool
{
	enum { lock_count = 64 };

	static spinlock& select(const void* address)
	{
		::std::size_t index = reinterpret_cast< ::std::size_t>(address) >> 4;
		return locks_[index & (lock_count - 1)];
	}

private:
	static spinlock locks_[lock_count];
};

template <typename Tag>
spinlock spinlock_pool<Tag>::locks_[spinlock_pool<Tag>::lock_count];

struct atomic_lock_pool_tag
{
};

typedef spinlock_pool<atomic_lock_pool_tag> atomic_lock_pool;

#if CXX14_HAS_ALWAYS_LOCK_FREE
template <typename T>
struct compile_time_lock_free
{
	enum
	{
		value = CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE(sizeof(T), 0) ? 1 : 0
	};
};
#elif CXX14_HAS_MSVC_ATOMIC
template <typename T>
struct compile_time_lock_free
{
	enum { value = msvc_atomic::is_lock_free_size<sizeof(T)>::value };
};
#else
template <typename T>
struct compile_time_lock_free
{
	enum { value = (sizeof(T) <= sizeof(void*)) ? 1 : 0 };
};
#endif

template <typename T>
struct selected_backend
{
#if (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_ATOMIC) \
    && CXX14_HAS_ALWAYS_LOCK_FREE \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_ID_ATOMIC
		            : CXX14_ATOMIC_BACKEND_ID_LOCK
	};
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC
	enum
	{
		value = (sizeof(T) <= sizeof(void *))
		            ? CXX14_ATOMIC_BACKEND_ID_SYNC

		            : CXX14_ATOMIC_BACKEND_ID_LOCK
	};
#elif (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC) \
    && CXX14_HAS_MSVC_ATOMIC
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_ID_MSVC

		            : CXX14_ATOMIC_BACKEND_ID_LOCK
	};
#else
	enum { value = CXX14_ATOMIC_BACKEND_ID };
#endif
};

template <typename T>
struct lock_free_check
{
#if CXX14_HAS_ALWAYS_LOCK_FREE
	enum
	{
		value = (static_cast<int>(selected_backend<T>::value)
		             == static_cast<int>(atomic_backend_lock))
		            ? 0
		            : (CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE(sizeof(T), 0) ? 1 : 0)
	};
#elif CXX14_HAS_MSVC_ATOMIC
	enum
	{
		value = (static_cast<int>(selected_backend<T>::value)
		             == static_cast<int>(atomic_backend_lock))
		            ? 0
		            : (msvc_atomic::is_lock_free_size<sizeof(T)>::value ? 1 : 0)
	};
#else
	enum
	{
		value = (static_cast<int>(selected_backend<T>::value)
		             == static_cast<int>(atomic_backend_lock))
		            ? 0
		            : 1
	};
#endif
};

template <int Backend, typename T>
struct atomic_ops;

#if CXX14_HAS_ATOMIC_BUILTINS
template <typename T>
struct atomic_ops<atomic_backend_atomic, T>
{
	typedef CXX14_ALIGNED_TYPE(T, sizeof(T)) _Aligned;
	typedef CXX14_ALIGNED_TYPE(const T, sizeof(T)) _ConstAligned;

	static T load(const T* address)
	{
#if CXX14_COMPILER_GNU_AT_LEAST_12000
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wstringop-overflow"
#endif
		return CXX14_ATOMIC_RAW_LOAD_N(
		    reinterpret_cast<_ConstAligned*>(const_cast<T*>(address)),
		    __ATOMIC_SEQ_CST);
#if CXX14_COMPILER_GNU_AT_LEAST_12000
# pragma GCC diagnostic pop
#endif
	}

	static void store(T* address, T value)
	{
		CXX14_ATOMIC_RAW_STORE_N(reinterpret_cast<_Aligned*>(address), value,
		                         __ATOMIC_SEQ_CST);
	}

	static T exchange(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_EXCHANGE_N(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		return CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N(
		    reinterpret_cast<_Aligned*>(address),
		    reinterpret_cast<_Aligned*>(&expected), desired, 0,
		    __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
	}

	static T fetch_add(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_ADD(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_sub(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_SUB(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_and(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_AND(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_or(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_OR(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_xor(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_XOR(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}


	static T add_fetch(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_ADD_FETCH(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T sub_fetch(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_SUB_FETCH(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}
};
#endif

#if CXX14_HAS_SYNC_BUILTINS
template <typename T>
struct atomic_ops<atomic_backend_sync, T>
{
	static T load(const T* address)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T value = CXX14_ATOMIC_RAW_SYNC_LOAD(const_cast<T*>(address),
		                                     static_cast<T>(0));
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return value;
	}

	static void store(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T expected = load(address);
		while (!compare_exchange(address, expected, value))
		{
		}
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
	}

	static T exchange(T* address, T value)
	{
		T old = load(address);
		while (!compare_exchange(address, old, value))
		{
		}
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_VAL_CAS(address, expected, desired);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		if (old == expected)
			return true;
		expected = old;
		return false;
	}

	static T fetch_add(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_ADD(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_sub(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_SUB(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_and(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_AND(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_or(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_OR(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_xor(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_XOR(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}


	static T add_fetch(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T nv = CXX14_ATOMIC_RAW_SYNC_ADD_AND_FETCH(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return nv;
	}

	static T sub_fetch(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T nv = CXX14_ATOMIC_RAW_SYNC_SUB_AND_FETCH(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return nv;
	}
};
#endif

#if CXX14_HAS_MSVC_ATOMIC
template <typename T>
struct atomic_ops<atomic_backend_msvc, T>
{
	typedef msvc_atomic::ops<T> _Ops;

	static T load(const T* address)
	{
		return _Ops::load(address);
	}

	static void store(T* address, T value)
	{
		_Ops::store(address, value);
	}

	static T exchange(T* address, T value)
	{
		return _Ops::exchange(address, value);
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		return _Ops::compare_exchange(address, expected, desired);
	}

	static T fetch_add(T* address, T value)
	{
		return _Ops::fetch_add(address, value);
	}

	static T fetch_sub(T* address, T value)
	{
		return _Ops::fetch_sub(address, value);
	}

	static T fetch_and(T* address, T value)
	{
		return _Ops::fetch_and(address, value);
	}

	static T fetch_or(T* address, T value)
	{
		return _Ops::fetch_or(address, value);
	}

	static T fetch_xor(T* address, T value)
	{
		return _Ops::fetch_xor(address, value);
	}


	static T add_fetch(T* address, T value)
	{
		T old = _Ops::fetch_add(address, value);
		return atomic_wrap_add(old, value);
	}

	static T sub_fetch(T* address, T value)
	{
		T old = _Ops::fetch_sub(address, value);
		return atomic_wrap_sub(old, value);
	}
};
#endif

template <typename T>
struct atomic_ops<atomic_backend_lock, T>
{
	static spinlock& mutex_for(const void* address)
	{
		return atomic_lock_pool::select(address);
	}

	static T load(const T* address)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		return *address;
	}

	static void store(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		*address = value;
	}

	static T exchange(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = value;
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		if (*address == expected)
		{
			*address = desired;
			return true;
		}
		expected = *address;
		return false;
	}


	static T fetch_add(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = atomic_wrap_add(old, value);
		return old;
	}

	static T fetch_sub(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = atomic_wrap_sub(old, value);
		return old;
	}

	static T fetch_and(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old & value);
		return old;
	}

	static T fetch_or(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old | value);
		return old;
	}

	static T fetch_xor(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old ^ value);
		return old;
	}


	static T add_fetch(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		*address = atomic_wrap_add(*address, value);
		return *address;
	}

	static T sub_fetch(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		*address = atomic_wrap_sub(*address, value);
		return *address;
	}
};

#if !CXX14_HAS_ATOMIC_BUILTINS
namespace atomic_builtin_shim
{

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_LOAD_N_SHIM(const _PTp* __p, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::load(
      const_cast<_Tp*>(__p));
}

template <typename _PTp>
inline void
CXX14_ATOMIC_STORE_N_SHIM(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  atomic_ops<selected_backend<_Tp>::value, _Tp>::store(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_EXCHANGE_N(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::exchange(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline bool
CXX14_ATOMIC_COMPARE_EXCHANGE_N_SHIM(_PTp* __p,
                                 typename remove_cv<_PTp>::type* __expected,
                                 typename remove_cv<_PTp>::type __desired,
                                 bool __is_weak, int __succ, int __fail)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__is_weak;
  (void)__succ;
  (void)__fail;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::compare_exchange(
      const_cast<_Tp*>(__p), *__expected, __desired);
}

#define CXX14_DETAIL_FETCH_SHIM(_Name, _RawName)                              \
  template <typename _PTp>                                                    \
  inline typename remove_cv<_PTp>::type                                       \
  _RawName(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)        \
  {                                                                           \
    typedef typename remove_cv<_PTp>::type _Tp;                               \
    (void)__order;                                                            \
    return atomic_ops<selected_backend<_Tp>::value, _Tp>::_Name(              \
        const_cast<_Tp*>(__p), __v);      \
  }

CXX14_DETAIL_FETCH_SHIM(fetch_add, CXX14_ATOMIC_RAW_FETCH_ADD)
CXX14_DETAIL_FETCH_SHIM(fetch_sub, CXX14_ATOMIC_RAW_FETCH_SUB)
CXX14_DETAIL_FETCH_SHIM(fetch_and, CXX14_ATOMIC_RAW_FETCH_AND)
CXX14_DETAIL_FETCH_SHIM(fetch_or, CXX14_ATOMIC_RAW_FETCH_OR)
CXX14_DETAIL_FETCH_SHIM(fetch_xor, CXX14_ATOMIC_RAW_FETCH_XOR)

#undef CXX14_DETAIL_FETCH_SHIM

template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_FETCH_ADD(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old + static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__old);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_FETCH_SUB(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old - static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__old);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_ADD_FETCH(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old + static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__new);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_SUB_FETCH(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old - static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__new);
    }
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_ADD_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::add_fetch(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_SUB_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;

  return atomic_ops<selected_backend<_Tp>::value, _Tp>::sub_fetch(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_AND_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_and(
             const_cast<_Tp*>(__p), __v)
         & __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_OR_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_or(
             const_cast<_Tp*>(__p), __v)
         | __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_XOR_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_xor(
             const_cast<_Tp*>(__p), __v)
         ^ __v;
}

inline bool
CXX14_ATOMIC_RAW_IS_LOCK_FREE(::std::size_t __size, const void* __p)
{
  (void)__p;
#if CXX14_HAS_MSVC_ATOMIC
  return msvc_atomic::is_lock_free(__size);
#else
  return __size <= sizeof(void*) && __size <= 8;
#endif
}

inline bool
CXX14_ATOMIC_RAW_TEST_AND_SET(void* __p, int __order)
{
  (void)__order;
  unsigned char* __q = static_cast<unsigned char*>(__p);
#if CXX14_HAS_MSVC_ATOMIC
  return msvc_atomic::flag_test_and_set(__q);
#elif CXX14_HAS_SYNC_BUILTINS
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
  unsigned char __old
      = CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(__q, static_cast<unsigned char>(1));
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
  return __old != 0;
#else
  unsigned char __old = *__q;
  *__q = 1;
  CXX14_COMPILER_MEMORY_BARRIER();
  return __old != 0;
#endif
}

inline void
CXX14_ATOMIC_RAW_CLEAR(void* __p, int __order)
{
  (void)__order;
  unsigned char* __q = static_cast<unsigned char*>(__p);
#if CXX14_HAS_MSVC_ATOMIC
  msvc_atomic::flag_clear(__q);
#elif CXX14_HAS_SYNC_BUILTINS
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
  *__q = 0;
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
#else
  *__q = 0;
  CXX14_COMPILER_MEMORY_BARRIER();
#endif
}

}
#endif

#if !CXX14_HAS_ATOMIC_BUILTINS
using namespace atomic_builtin_shim;
#endif

}

  namespace detail
  {
  template <typename _P, int _Backend>
  struct atomic_pointer_ops
  {
    typedef detail::atomic_ops<_Backend, _P> _Ops;

    static _P fetch_add(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old + __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __old;
	}
    }

    static _P fetch_sub(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old - __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __old;
	}
    }

    static _P add_fetch(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old + __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __new;
	}
    }

    static _P sub_fetch(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old - __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __new;
	}
    }
  };

#if CXX14_HAS_ATOMIC_BUILTINS
  template <typename _P>
  struct atomic_pointer_ops<_P, detail::atomic_backend_atomic>
  {
    static _P fetch_add(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_ADD(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P fetch_sub(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_SUB(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P add_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_ADD_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P sub_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_SUB_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }
  };
#endif

#if CXX14_HAS_MSVC_ATOMIC
  template <typename _P>
  struct atomic_pointer_ops<_P, detail::atomic_backend_msvc>
  {
    static _P fetch_add(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_ADD(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P fetch_sub(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_SUB(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P add_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_ADD_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P sub_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_SUB_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }
  };
#endif
  }

  template<typename _IntTp>
    struct CXX14_ATOMIC_BASE;

  template<typename _Tp>
    struct atomic;

  template<typename _Tp>
    struct atomic<_Tp*>;

#ifndef __GCC_ATOMIC_TEST_AND_SET_TRUEVAL
# define __GCC_ATOMIC_TEST_AND_SET_TRUEVAL 1
#endif

  namespace detail
  {
#if __GCC_ATOMIC_TEST_AND_SET_TRUEVAL == 1
  typedef bool CXX14_ATOMIC_FLAG_DATA_TYPE;
#else
  typedef unsigned char CXX14_ATOMIC_FLAG_DATA_TYPE;
#endif

  template <typename _FlagDataT>
  inline bool
  atomic_flag_test_and_set_impl(_FlagDataT* __p)
  {
#if CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_LOCK
    typedef atomic_ops<atomic_backend_lock, _FlagDataT> _Ops;
    return _Ops::exchange(__p,
                          static_cast<_FlagDataT>(
                              __GCC_ATOMIC_TEST_AND_SET_TRUEVAL))
           != static_cast<_FlagDataT>(0);
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC
    unsigned char* __q = reinterpret_cast<unsigned char*>(__p);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    unsigned char __old = CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(
        __q, static_cast<unsigned char>(__GCC_ATOMIC_TEST_AND_SET_TRUEVAL));
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    return __old != 0;
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC
    return msvc_atomic::flag_test_and_set(__p);
#else
    return CXX14_ATOMIC_RAW_TEST_AND_SET(__p, __ATOMIC_SEQ_CST);
#endif
  }

  template <typename _FlagDataT>
  inline void
  atomic_flag_clear_impl(_FlagDataT* __p)
  {
#if CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_LOCK
    typedef atomic_ops<atomic_backend_lock, _FlagDataT> _Ops;
    _Ops::store(__p, static_cast<_FlagDataT>(0));
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC
    unsigned char* __q = reinterpret_cast<unsigned char*>(__p);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    CXX14_ATOMIC_RAW_SYNC_LOCK_RELEASE(__q);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC
    msvc_atomic::flag_clear(__p);
#else
    CXX14_ATOMIC_RAW_CLEAR(__p, __ATOMIC_SEQ_CST);
#endif
  }
  }

  struct CXX14_ATOMIC_FLAG_BASE
  {
    detail::CXX14_ATOMIC_FLAG_DATA_TYPE _M_i;
  };

  struct atomic_flag : public CXX14_ATOMIC_FLAG_BASE
  {
    atomic_flag() CXX14_DETAIL_NOEXCEPT : CXX14_ATOMIC_FLAG_BASE() { }

    CXX14_FORCE_INLINE bool
    test_and_set() CXX14_DETAIL_NOEXCEPT
    {
      return detail::atomic_flag_test_and_set_impl(&_M_i);
    }

    CXX14_FORCE_INLINE void
    clear() CXX14_DETAIL_NOEXCEPT
    {
      detail::atomic_flag_clear_impl(&_M_i);
    }

    CXX14_FORCE_INLINE bool
    test_and_set() volatile CXX14_DETAIL_NOEXCEPT
    {
      return const_cast<atomic_flag*>(this)->test_and_set();
    }

    CXX14_FORCE_INLINE void
    clear() volatile CXX14_DETAIL_NOEXCEPT
    {
      const_cast<atomic_flag*>(this)->clear();
    }

  private:
    CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic_flag);
  };

  template<typename _ITp>
    struct CXX14_ATOMIC_BASE
    {
    private:
      typedef _ITp 	__int_type;
      typedef detail::atomic_ops<detail::selected_backend<_ITp>::value, _ITp> _M_ops;

      struct CXX14_ALIGNAS(sizeof(__int_type)) _M_aligner
      {
	char _M_pad[sizeof(__int_type)];
      };

      union
      {
	__int_type _M_i;
	_M_aligner _M_align;
      };

    public:
      typedef _ITp value_type;
      typedef _ITp difference_type;

      CXX14_ATOMIC_BASE() CXX14_DETAIL_NOEXCEPT : _M_i() { }

      CXX14_DETAIL_CONSTEXPR inline CXX14_ATOMIC_BASE(__int_type __i) CXX14_DETAIL_NOEXCEPT : _M_i (__i) { }

      __int_type
      operator=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      {
	store(__i);
	return __i;
      }

      __int_type
      operator++(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_add(1); }

      __int_type
      operator--(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_sub(1); }

      __int_type
      operator++() CXX14_DETAIL_NOEXCEPT
      { return _M_ops::add_fetch(&_M_i, 1); }

      __int_type
      operator--() CXX14_DETAIL_NOEXCEPT
      { return _M_ops::sub_fetch(&_M_i, 1); }

      __int_type
      operator+=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::add_fetch(&_M_i, __i); }

      __int_type
      operator-=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::sub_fetch(&_M_i, __i); }

      __int_type
      operator&=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return (_M_ops::fetch_and(&_M_i, __i) & __i); }

      __int_type
      operator|=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return (_M_ops::fetch_or(&_M_i, __i) | __i); }

      __int_type
      operator^=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return (_M_ops::fetch_xor(&_M_i, __i) ^ __i); }

      bool
      is_lock_free() const CXX14_DETAIL_NOEXCEPT
      {

	return detail::lock_free_check<__int_type>::value != 0;
      }

      CXX14_FORCE_INLINE void
      store(__int_type __i) CXX14_DETAIL_NOEXCEPT
      {

	_M_ops::store(&_M_i, __i);
      }

      CXX14_FORCE_INLINE __int_type
      load() const CXX14_DETAIL_NOEXCEPT
      {

	return _M_ops::load(&_M_i);
      }

      CXX14_FORCE_INLINE __int_type
      exchange(__int_type __i) CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::exchange(&_M_i, __i);
      }

      CXX14_FORCE_INLINE bool
      compare_exchange_weak(__int_type& __i1, __int_type __i2) CXX14_DETAIL_NOEXCEPT
      {

	return _M_ops::compare_exchange(&_M_i, __i1, __i2);
      }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__int_type& __i1, __int_type __i2) CXX14_DETAIL_NOEXCEPT
      {

	return _M_ops::compare_exchange(&_M_i, __i1, __i2);
      }

      CXX14_FORCE_INLINE __int_type
      fetch_add(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_add(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_sub(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_sub(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_and(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_and(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_or(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_or(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_xor(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_xor(&_M_i, __i); }

      operator __int_type() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      __int_type
      operator=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator=(__i); }

      __int_type
      operator++(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(0); }

      __int_type
      operator--(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(0); }

      __int_type
      operator++() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(); }

      __int_type
      operator--() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(); }

      __int_type
      operator+=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator+=(__i); }

      __int_type
      operator-=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator-=(__i); }

      __int_type
      operator&=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator&=(__i); }

      __int_type
      operator|=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator|=(__i); }

      __int_type
      operator^=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator^=(__i); }

      bool
      is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->is_lock_free(); }

      CXX14_FORCE_INLINE void
      store(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { const_cast<CXX14_ATOMIC_BASE*>(this)->store(__i); }

      CXX14_FORCE_INLINE __int_type
      load() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      CXX14_FORCE_INLINE __int_type
      exchange(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->exchange(__i); }

      CXX14_FORCE_INLINE bool
      compare_exchange_weak(__int_type& __i1, __int_type __i2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->compare_exchange_weak(__i1, __i2); }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__int_type& __i1, __int_type __i2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->compare_exchange_strong(__i1, __i2); }

      CXX14_FORCE_INLINE __int_type
      fetch_add(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_add(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_sub(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_sub(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_and(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_and(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_or(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_or(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_xor(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_xor(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(CXX14_ATOMIC_BASE);
    };

  template<typename _PTp>
    struct CXX14_ATOMIC_BASE<_PTp*>
    {
    private:
      typedef _PTp* 	__pointer_type;

      typedef detail::atomic_ops<
	  detail::selected_backend<__pointer_type>::value,
	  __pointer_type> _M_ops;
      typedef detail::atomic_pointer_ops<
	  __pointer_type,
	  detail::selected_backend<__pointer_type>::value> _M_fetch_ops;

      __pointer_type 	_M_p;

      CXX14_DETAIL_CONSTEXPR ptrdiff_t
      _M_type_size(ptrdiff_t __d) const
      {
	enum
	{
	  __cxx14_atomic_pointer_arithmetic_requires_complete_object_type
	  = sizeof(detail::static_check<
		   detail::is_complete_object_type<_PTp>::value>)
	    - 1
	};
	return __d * sizeof(_PTp);
      }

    public:
      CXX14_ATOMIC_BASE() CXX14_DETAIL_NOEXCEPT : _M_p() { }

      CXX14_DETAIL_CONSTEXPR inline CXX14_ATOMIC_BASE(__pointer_type __p) CXX14_DETAIL_NOEXCEPT : _M_p (__p) { }

      __pointer_type
      operator=(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      {
	store(__p);
	return __p;
      }

      __pointer_type
      operator++(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_add(1); }

      __pointer_type
      operator--(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_sub(1); }

      __pointer_type
      operator++() CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::add_fetch(&_M_p, 1, _M_type_size(1)); }

      __pointer_type
      operator--() CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::sub_fetch(&_M_p, 1, _M_type_size(1)); }

      __pointer_type
      operator+=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::add_fetch(&_M_p, __d, _M_type_size(__d)); }

      __pointer_type
      operator-=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::sub_fetch(&_M_p, __d, _M_type_size(__d)); }

      bool
      is_lock_free() const CXX14_DETAIL_NOEXCEPT
      {

	return detail::lock_free_check<__pointer_type>::value != 0;
      }

      CXX14_FORCE_INLINE void
      store(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      {
	_M_ops::store(&_M_p, __p);
      }

      CXX14_FORCE_INLINE __pointer_type
      load() const CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::load(&_M_p);
      }

      CXX14_FORCE_INLINE __pointer_type
      exchange(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::exchange(&_M_p, __p);
      }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::compare_exchange(&_M_p, __p1, __p2);
      }

      CXX14_FORCE_INLINE __pointer_type
      fetch_add(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::fetch_add(&_M_p, __d, _M_type_size(__d)); }

      CXX14_FORCE_INLINE __pointer_type
      fetch_sub(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::fetch_sub(&_M_p, __d, _M_type_size(__d)); }

      operator __pointer_type() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      __pointer_type
      operator=(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator=(__p); }

      __pointer_type
      operator++(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(0); }

      __pointer_type
      operator--(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(0); }

      __pointer_type
      operator++() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(); }

      __pointer_type
      operator--() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(); }

      __pointer_type
      operator+=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator+=(__d); }

      __pointer_type
      operator-=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator-=(__d); }

      bool
      is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->is_lock_free(); }

      CXX14_FORCE_INLINE void
      store(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { const_cast<CXX14_ATOMIC_BASE*>(this)->store(__p); }

      CXX14_FORCE_INLINE __pointer_type
      load() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      CXX14_FORCE_INLINE __pointer_type
      exchange(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->exchange(__p); }

      CXX14_FORCE_INLINE bool
      compare_exchange_weak(__pointer_type& __p1,
			    __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->
	  compare_exchange_strong(__p1, __p2); }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__pointer_type& __p1,
			      __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->
	  compare_exchange_strong(__p1, __p2); }

      CXX14_FORCE_INLINE __pointer_type
      fetch_add(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_add(__d); }

      CXX14_FORCE_INLINE __pointer_type
      fetch_sub(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_sub(__d); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(CXX14_ATOMIC_BASE);
    };

  template<>
  struct atomic<bool>
  {
  private:
    CXX14_ATOMIC_BASE<bool>	_M_base;

  public:
    atomic() CXX14_DETAIL_NOEXCEPT : _M_base() { }

    CXX14_DETAIL_CONSTEXPR inline atomic(bool __i) CXX14_DETAIL_NOEXCEPT : _M_base(__i) { }

    typedef bool value_type;

    bool
    operator=(bool __i) CXX14_DETAIL_NOEXCEPT
    { return _M_base.operator=(__i); }

    bool
    is_lock_free() const CXX14_DETAIL_NOEXCEPT { return _M_base.is_lock_free(); }

    void
    store(bool __i) CXX14_DETAIL_NOEXCEPT
    { _M_base.store(__i); }

    bool
    load() const CXX14_DETAIL_NOEXCEPT
    { return _M_base.load(); }

    bool
    exchange(bool __i) CXX14_DETAIL_NOEXCEPT
    { return _M_base.exchange(__i); }

    bool
    compare_exchange_weak(bool& __i1, bool __i2) CXX14_DETAIL_NOEXCEPT
    { return _M_base.compare_exchange_weak(__i1, __i2); }

    bool
    compare_exchange_strong(bool& __i1, bool __i2) CXX14_DETAIL_NOEXCEPT
    { return _M_base.compare_exchange_strong(__i1, __i2); }

    bool
    operator=(bool __i) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->operator=(__i); }

    operator bool() const volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->load(); }

    bool
    is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->is_lock_free(); }

    void
    store(bool __i) volatile CXX14_DETAIL_NOEXCEPT
    { const_cast<atomic*>(this)->store(__i); }

    bool
    load() const volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->load(); }

    bool
    exchange(bool __i) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->exchange(__i); }

    bool
    compare_exchange_weak(bool& __i1, bool __i2) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->compare_exchange_weak(__i1, __i2); }

    bool
    compare_exchange_strong(bool& __i1, bool __i2) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->compare_exchange_strong(__i1, __i2); }

  private:
    CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
  };

  template<typename _Tp>
    struct atomic<_Tp*>
    {
      typedef _Tp* 			__pointer_type;
      typedef CXX14_ATOMIC_BASE<_Tp*>	__base_type;
      __base_type			_M_b;

      atomic() CXX14_DETAIL_NOEXCEPT : _M_b() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__pointer_type __p) CXX14_DETAIL_NOEXCEPT : _M_b(__p) { }

      typedef _Tp* value_type;
      typedef ::std::ptrdiff_t difference_type;

      __pointer_type
      operator=(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      { return _M_b.operator=(__p); }

      __pointer_type
      operator++(int) CXX14_DETAIL_NOEXCEPT
      { return _M_b++; }

      __pointer_type
      operator--(int) CXX14_DETAIL_NOEXCEPT
      { return _M_b--; }

      __pointer_type
      operator++() CXX14_DETAIL_NOEXCEPT
      { return ++_M_b; }

      __pointer_type
      operator--() CXX14_DETAIL_NOEXCEPT
      { return --_M_b; }

      __pointer_type
      operator+=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.operator+=(__d); }

      __pointer_type
      operator-=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.operator-=(__d); }

      bool
      is_lock_free() const CXX14_DETAIL_NOEXCEPT
      { return _M_b.is_lock_free(); }

      void
      store(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      { return _M_b.store(__p); }

      __pointer_type
      load() const CXX14_DETAIL_NOEXCEPT
      { return _M_b.load(); }

      __pointer_type
      exchange(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      { return _M_b.exchange(__p); }

      bool
      compare_exchange_weak(__pointer_type& __p1, __pointer_type __p2) CXX14_DETAIL_NOEXCEPT
      { return _M_b.compare_exchange_strong(__p1, __p2); }

      bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) CXX14_DETAIL_NOEXCEPT
      { return _M_b.compare_exchange_strong(__p1, __p2); }

      __pointer_type
      fetch_add(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.fetch_add(__d); }

      __pointer_type
      fetch_sub(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.fetch_sub(__d); }

      operator __pointer_type() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->load(); }

      __pointer_type
      operator=(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator=(__p); }

      __pointer_type
      operator++(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator++(0); }

      __pointer_type
      operator--(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator--(0); }

      __pointer_type
      operator++() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator++(); }

      __pointer_type
      operator--() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator--(); }

      __pointer_type
      operator+=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator+=(__d); }

      __pointer_type
      operator-=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator-=(__d); }

      bool
      is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->is_lock_free(); }

      void
      store(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { const_cast<atomic*>(this)->store(__p); }

      __pointer_type
      load() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->load(); }

      __pointer_type
      exchange(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->exchange(__p); }

      bool
      compare_exchange_weak(__pointer_type& __p1,
			    __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->compare_exchange_weak(__p1, __p2); }

      bool
      compare_exchange_strong(__pointer_type& __p1,
			      __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->
	  compare_exchange_strong(__p1, __p2); }

      __pointer_type
      fetch_add(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->fetch_add(__d); }

      __pointer_type
      fetch_sub(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->fetch_sub(__d); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<char> : CXX14_ATOMIC_BASE<char>
    {
      typedef char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<char> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<signed char> : CXX14_ATOMIC_BASE<signed char>
    {
      typedef signed char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<signed char> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned char> : CXX14_ATOMIC_BASE<unsigned char>
    {
      typedef unsigned char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned char> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<short> : CXX14_ATOMIC_BASE<short>
    {
      typedef short 			__integral_type;
      typedef CXX14_ATOMIC_BASE<short> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned short> : CXX14_ATOMIC_BASE<unsigned short>
    {
      typedef unsigned short 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned short> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<int> : CXX14_ATOMIC_BASE<int>
    {
      typedef int 			__integral_type;
      typedef CXX14_ATOMIC_BASE<int> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned int> : CXX14_ATOMIC_BASE<unsigned int>
    {
      typedef unsigned int 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned int> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<long> : CXX14_ATOMIC_BASE<long>
    {
      typedef long 			__integral_type;
      typedef CXX14_ATOMIC_BASE<long> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned long> : CXX14_ATOMIC_BASE<unsigned long>
    {
      typedef unsigned long 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned long> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<detail::cxx14_long_long> : CXX14_ATOMIC_BASE<detail::cxx14_long_long>
    {
      typedef detail::cxx14_long_long 		__integral_type;
      typedef CXX14_ATOMIC_BASE<detail::cxx14_long_long> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<detail::cxx14_unsigned_long_long>
      : CXX14_ATOMIC_BASE<detail::cxx14_unsigned_long_long>
    {
      typedef detail::cxx14_unsigned_long_long       	__integral_type;
      typedef CXX14_ATOMIC_BASE<detail::cxx14_unsigned_long_long> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<wchar_t> : CXX14_ATOMIC_BASE<wchar_t>
    {
      typedef wchar_t 			__integral_type;
      typedef CXX14_ATOMIC_BASE<wchar_t> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  typedef atomic<bool>			atomic_bool;

  typedef atomic<char>			atomic_char;

  typedef atomic<signed char>		atomic_schar;

  typedef atomic<unsigned char>		atomic_uchar;

  typedef atomic<short>			atomic_short;

  typedef atomic<unsigned short>	atomic_ushort;

  typedef atomic<int>			atomic_int;

  typedef atomic<unsigned int>		atomic_uint;

  typedef atomic<long>			atomic_long;

  typedef atomic<unsigned long>		atomic_ulong;

  typedef atomic<detail::cxx14_long_long>		atomic_llong;

  typedef atomic<detail::cxx14_unsigned_long_long>	atomic_ullong;

  typedef atomic<wchar_t>		atomic_wchar_t;

  typedef atomic<detail::int8_t>		atomic_int8_t;

  typedef atomic<detail::uint8_t>		atomic_uint8_t;

  typedef atomic<detail::int16_t>		atomic_int16_t;

  typedef atomic<detail::uint16_t>		atomic_uint16_t;

  typedef atomic<detail::int32_t>		atomic_int32_t;

  typedef atomic<detail::uint32_t>		atomic_uint32_t;

  typedef atomic<detail::int64_t>		atomic_int64_t;

  typedef atomic<detail::uint64_t>		atomic_uint64_t;

  typedef atomic<int_least8_t>		atomic_int_least8_t;

  typedef atomic<uint_least8_t>		atomic_uint_least8_t;

  typedef atomic<int_least16_t>		atomic_int_least16_t;

  typedef atomic<uint_least16_t>	atomic_uint_least16_t;

  typedef atomic<int_least32_t>		atomic_int_least32_t;

  typedef atomic<uint_least32_t>	atomic_uint_least32_t;

  typedef atomic<int_least64_t>		atomic_int_least64_t;

  typedef atomic<uint_least64_t>	atomic_uint_least64_t;

  typedef atomic<int_fast8_t>		atomic_int_fast8_t;

  typedef atomic<uint_fast8_t>		atomic_uint_fast8_t;

  typedef atomic<int_fast16_t>		atomic_int_fast16_t;

  typedef atomic<uint_fast16_t>		atomic_uint_fast16_t;

  typedef atomic<int_fast32_t>		atomic_int_fast32_t;

  typedef atomic<uint_fast32_t>		atomic_uint_fast32_t;

  typedef atomic<int_fast64_t>		atomic_int_fast64_t;

  typedef atomic<uint_fast64_t>		atomic_uint_fast64_t;

  typedef atomic<intptr_t>		atomic_intptr_t;

  typedef atomic<uintptr_t>		atomic_uintptr_t;

  typedef atomic<size_t>		atomic_size_t;

  typedef atomic<detail::intmax_t>	atomic_intmax_t;

  typedef atomic<detail::uintmax_t>	atomic_uintmax_t;

  typedef atomic<ptrdiff_t>		atomic_ptrdiff_t;

  inline bool
  atomic_flag_test_and_set(atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { return __a->test_and_set(); }

  inline void
  atomic_flag_clear(atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { __a->clear(); }

  inline bool
  atomic_flag_test_and_set(volatile atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { return __a->test_and_set(); }

  inline void
  atomic_flag_clear(volatile atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { __a->clear(); }

  template<typename _ITp>
    inline bool
    atomic_is_lock_free(const atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->is_lock_free(); }

  template<typename _ITp>
    inline void
    atomic_store(atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { __a->store(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_load(const atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->load(); }

  template<typename _ITp>
    inline _ITp
    atomic_exchange(atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->exchange(__i); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_weak(atomic<_ITp>* __a,
				 _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_weak(*__i1, __i2); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_strong(atomic<_ITp>* __a,
				   _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_strong(*__i1, __i2); }

  template<typename _ITp>
    inline bool
    atomic_is_lock_free(const volatile atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->is_lock_free(); }

  template<typename _ITp>
    inline void
    atomic_store(volatile atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { __a->store(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_load(const volatile atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->load(); }

  template<typename _ITp>
    inline _ITp
    atomic_exchange(volatile atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->exchange(__i); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_weak(volatile atomic<_ITp>* __a,
				 _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_weak(*__i1, __i2); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_strong(volatile atomic<_ITp>* __a,
				   _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_strong(*__i1, __i2); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_add(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_sub(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_and(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_and(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_or(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_or(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_xor(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_xor(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_add(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_sub(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_and(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_and(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_or(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_or(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_xor(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_xor(__i); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_add(atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__d); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_sub(atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__d); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_add(volatile atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__d); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_sub(volatile atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__d); }

namespace detail
{

template <typename T>
struct refcount_ops
{
private:
	typedef atomic_ops<selected_backend<T>::value, T> _Ops;

public:
	static T load(const T* address)
	{
		return _Ops::load(address);
	}

	static T load_relaxed(const T* address)
	{
		return _Ops::load(address);
	}

	static void increment(T* address)
	{
		_Ops::fetch_add(address, T(1));
	}

	static bool decrement_and_test(T* address)
	{
		return _Ops::fetch_sub(address, T(1)) == T(1);
	}

	static bool add_ref_lock(T* address)
	{
		T expected = _Ops::load(address);
		for (;;)
		{
			if (expected == T(0))
				return false;
			if (_Ops::compare_exchange(address, expected, T(expected + 1)))
				return true;
		}
	}
};

}

namespace detail
{

inline void
atomic_ref_add(int *__p, int __v)
{
	(void)atomic_ops<selected_backend<int>::value, int>::fetch_add(__p, __v);
}

inline int
atomic_ref_exchange_add(int *__p, int __v)
{
	return atomic_ops<selected_backend<int>::value, int>::fetch_add(__p, __v);
}

inline void
atomic_ref_fence_acq_rel()
{
	static int __s_fence_word = 0;
	(void)atomic_ops<selected_backend<int>::value, int>::fetch_add(
	    &__s_fence_word, 0);
}

inline int
atomic_ref_load_relaxed(const int *__p)
{
	return atomic_ops<selected_backend<int>::value, int>::load(__p);
}

inline bool
atomic_ref_compare_exchange(int *__p, int &__expected, int __desired)
{
	return atomic_ops<selected_backend<int>::value, int>::compare_exchange(
	    __p, __expected, __desired);
}

}

}

#undef CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS
#undef CXX14_DETAIL_CPU_RELAX
#undef CXX14_DETAIL_ATOMIC_COPY_SEAL

#if !CXX14_HAS_ATOMIC_BUILTINS
# undef CXX14_ATOMIC_RAW_LOAD_N
# undef CXX14_ATOMIC_RAW_STORE_N
# undef CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N
#endif

namespace cxx14
{
namespace detail
{
namespace atomic_futex
{
struct CXX14_ATOMIC_FUTEX_UNSIGNED_BASE;
template <unsigned _Waiter_bit> class CXX14_ATOMIC_FUTEX_UNSIGNED;
}
}
}

#include <cxx14/detail/atomic/atomic_futex.hpp>

namespace cxx14
{
namespace atomic_contract
{

using detail::atomic_ref_add;
using detail::atomic_ref_exchange_add;
using detail::atomic_ref_fence_acq_rel;
using detail::atomic_ref_load_relaxed;
using detail::atomic_ref_compare_exchange;
using detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED;
using detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED_BASE;

}
}

#endif
