// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_ATOMIC_MSVC_ATOMIC_HPP
#define CXX14_DETAIL_ATOMIC_MSVC_ATOMIC_HPP 1

#if !defined(_MSC_VER)
# error "cxx14/detail/platform/compiler/msvc_atomic.hpp: 本头只用于 MSVC（cl.exe / clang-cl）；GCC/Clang 请用 __atomic_*/__sync_* 后端。"
#endif

#if !defined(_M_IX86) && !defined(_M_X64)
# error "cxx14/detail/platform/compiler/msvc_atomic.hpp: 当前只实现 MSVC x86/x64 目标。"
#endif

#include <cstddef>
#include <intrin.h>

#include <cxx14/detail/platform/support/traits_minimal.hpp>

namespace cxx14
{
namespace detail
{
namespace msvc_atomic
{

using ::cxx14::detail::minimal::true_type;
using ::cxx14::detail::minimal::false_type;
using ::cxx14::detail::minimal::is_same;

template <typename _To>
inline _To
bit_cast_dispatch(const _To& from, true_type)
{
	return from;
}

template <typename _To, typename _From>
inline _To
bit_cast_dispatch(const _From& from, false_type)
{
	union
	{
		_From from;
		_To to;
	} u;
	u.from = from;
	return u.to;
}

template <typename _To, typename _From>
inline _To
bit_cast(const _From& from)
{
	return bit_cast_dispatch<_To>(from, is_same<_To, _From>());
}

inline void
compiler_fence()
{
	_ReadWriteBarrier();
}

inline void
thread_fence()
{
	_ReadWriteBarrier();
	_mm_mfence();
	_ReadWriteBarrier();
}

inline void
signal_fence()
{
	_ReadWriteBarrier();
}

inline void
cpu_relax()
{
	_mm_pause();
}

template <int _Size>
struct width_ops;

#define CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(_Width, _UType, _SType,                   \
                                           _FnCmpxchg, _FnXchg, _FnAdd,              \
                                           _FnAnd, _FnOr, _FnXor)                    \
	template <>                                                                  \
	struct width_ops<_Width>                                                     \
	{                                                                            \
		typedef _UType u_t;                                                  \
		typedef _SType s_t;                                                  \
                                                                                     \
		static u_t load(const volatile void* _p)                             \
		{                                                                    \
			u_t _v = *reinterpret_cast<const volatile u_t*>(_p);         \
			_ReadWriteBarrier();                                         \
			return _v;                                                   \
		}                                                                    \
                                                                                     \
		static u_t exchange(volatile void* _p, u_t _v)                       \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnXchg(reinterpret_cast<volatile s_t*>(_p),        \
			                 bit_cast<s_t>(_v));                         \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t cas(volatile void* _p, u_t _cmp, u_t _xchg)               \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnCmpxchg(reinterpret_cast<volatile s_t*>(_p),     \
			                    bit_cast<s_t>(_xchg),                    \
			                    bit_cast<s_t>(_cmp));                    \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t add(volatile void* _p, u_t _v)                            \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnAdd(reinterpret_cast<volatile s_t*>(_p),         \
			                bit_cast<s_t>(_v));                          \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t bit_and(volatile void* _p, u_t _v)                        \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnAnd(reinterpret_cast<volatile s_t*>(_p),         \
			                bit_cast<s_t>(_v));                          \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t bit_or(volatile void* _p, u_t _v)                         \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnOr(reinterpret_cast<volatile s_t*>(_p),          \
			               bit_cast<s_t>(_v));                           \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t bit_xor(volatile void* _p, u_t _v)                        \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnXor(reinterpret_cast<volatile s_t*>(_p),         \
			                bit_cast<s_t>(_v));                          \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
	}

CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(1, unsigned char, char,
                                  _InterlockedCompareExchange8, _InterlockedExchange8,
                                  _InterlockedExchangeAdd8, _InterlockedAnd8,
                                  _InterlockedOr8, _InterlockedXor8);
CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(2, unsigned short, short,
                                  _InterlockedCompareExchange16, _InterlockedExchange16,
                                  _InterlockedExchangeAdd16, _InterlockedAnd16,
                                  _InterlockedOr16, _InterlockedXor16);
CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(4, unsigned long, long,
                                  _InterlockedCompareExchange, _InterlockedExchange,
                                  _InterlockedExchangeAdd, _InterlockedAnd,
                                  _InterlockedOr, _InterlockedXor);

#undef CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS

template <>
struct width_ops<8>
{
	typedef unsigned __int64 u_t;
	typedef __int64 s_t;

	static u_t load(const volatile void* _p)
	{
#if defined(_M_X64)
		u_t _v = *reinterpret_cast<const volatile u_t*>(_p);
		_ReadWriteBarrier();
		return _v;
#else
		_ReadWriteBarrier();
		const volatile s_t* _cp = reinterpret_cast<const volatile s_t*>(_p);
		u_t _v = bit_cast<u_t>(_InterlockedCompareExchange64(
		    const_cast<volatile s_t*>(_cp), 0, 0));
		_ReadWriteBarrier();
		return _v;
#endif
	}

	static u_t cas(volatile void* _p, u_t _cmp, u_t _xchg)
	{
		_ReadWriteBarrier();
		s_t _r = _InterlockedCompareExchange64(
		    reinterpret_cast<volatile s_t*>(_p), bit_cast<s_t>(_xchg),
		    bit_cast<s_t>(_cmp));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
	}

	static u_t exchange(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedExchange64(reinterpret_cast<volatile s_t*>(_p),
		                                bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		u_t _old = load(_p);
		for (;;)
		{
			u_t _prev = cas(_p, _old, _v);
			if (_prev == _old)
				return _old;
			_old = _prev;
		}
#endif
	}

	static u_t add(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedExchangeAdd64(
		    reinterpret_cast<volatile s_t*>(_p), bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 0);
#endif
	}

	static u_t bit_and(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedAnd64(reinterpret_cast<volatile s_t*>(_p),
		                           bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 1);
#endif
	}

	static u_t bit_or(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedOr64(reinterpret_cast<volatile s_t*>(_p),
		                          bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 2);
#endif
	}

	static u_t bit_xor(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedXor64(reinterpret_cast<volatile s_t*>(_p),
		                           bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 3);
#endif
	}

private:
#if !defined(_M_X64)
	static u_t apply(u_t _old, u_t _v, int _op)
	{
		switch (_op)
		{
		case 0:
			return static_cast<u_t>(_old + _v);
		case 1:
			return static_cast<u_t>(_old & _v);
		case 2:
			return static_cast<u_t>(_old | _v);
		default:
			return static_cast<u_t>(_old ^ _v);
		}
	}

	static u_t cas_rmw(volatile void* _p, u_t _v, int _op)
	{
		u_t _old = load(_p);
		for (;;)
		{
			u_t _prev = cas(_p, _old, apply(_old, _v, _op));
			if (_prev == _old)
				return _old;
			_old = _prev;
		}
	}
#endif
};

template <typename _Tp>
struct ops
{
private:
	typedef width_ops<static_cast<int>(sizeof(_Tp))> _W;
	typedef typename _W::u_t _U;

public:
	static _Tp load(const _Tp* _p)
	{
		return bit_cast<_Tp>(_W::load(_p));
	}

	static void store(_Tp* _p, _Tp _v)
	{
		_W::exchange(_p, bit_cast<_U>(_v));
	}

	static _Tp exchange(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::exchange(_p, bit_cast<_U>(_v)));
	}

	static bool compare_exchange(_Tp* _p, _Tp& _expected, _Tp _desired)
	{
		const _U _e = bit_cast<_U>(_expected);
		const _U _old = _W::cas(_p, _e, bit_cast<_U>(_desired));
		if (_old == _e)
			return true;
		_expected = bit_cast<_Tp>(_old);
		return false;
	}

	static _Tp fetch_add(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::add(_p, bit_cast<_U>(_v)));
	}

	static _Tp fetch_sub(_Tp* _p, _Tp _v)
	{
		const _U _neg = static_cast<_U>(static_cast<_U>(0) - bit_cast<_U>(_v));
		return bit_cast<_Tp>(_W::add(_p, _neg));
	}

	static _Tp fetch_and(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::bit_and(_p, bit_cast<_U>(_v)));
	}

	static _Tp fetch_or(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::bit_or(_p, bit_cast<_U>(_v)));
	}

	static _Tp fetch_xor(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::bit_xor(_p, bit_cast<_U>(_v)));
	}
};

template <typename _Tp>
struct ops<_Tp*>
{
	typedef _Tp* ptr_t;

	static ptr_t load(const ptr_t* _p)
	{
		ptr_t _v = *reinterpret_cast<const volatile ptr_t*>(_p);
		_ReadWriteBarrier();
		return _v;
	}

	static void store(ptr_t* _p, ptr_t _v)
	{
		_ReadWriteBarrier();
		_InterlockedExchangePointer(_as_void_ptr_to_ptr(_p), _to_void_ptr(_v));
		_ReadWriteBarrier();
	}

	static ptr_t exchange(ptr_t* _p, ptr_t _v)
	{
		_ReadWriteBarrier();
		void* _r = _InterlockedExchangePointer(_as_void_ptr_to_ptr(_p),
		                                       _to_void_ptr(_v));
		_ReadWriteBarrier();
		return _from_void_ptr(_r);
	}

	static bool compare_exchange(ptr_t* _p, ptr_t& _expected, ptr_t _desired)
	{
		void* _e = _to_void_ptr(_expected);
		_ReadWriteBarrier();
		void* _old = _InterlockedCompareExchangePointer(
		    _as_void_ptr_to_ptr(_p), _to_void_ptr(_desired), _e);
		_ReadWriteBarrier();
		if (_old == _e)
			return true;
		_expected = _from_void_ptr(_old);
		return false;
	}

	static ptr_t fetch_add(ptr_t* _p, std::ptrdiff_t _byte_offset)
	{
		return cas_add(_p, _byte_offset);
	}

	static ptr_t fetch_sub(ptr_t* _p, std::ptrdiff_t _byte_offset)
	{
		return cas_add(_p, -_byte_offset);
	}

private:
	static void* _to_void_ptr(ptr_t _v)
	{
		return const_cast<void*>(static_cast<const volatile void*>(_v));
	}

	static ptr_t _from_void_ptr(void* _v)
	{
		return static_cast<ptr_t>(_v);
	}

	static void* volatile* _as_void_ptr_to_ptr(ptr_t* _p)
	{
		return reinterpret_cast<void* volatile*>(reinterpret_cast<char*>(_p));
	}

	static ptr_t cas_add(ptr_t* _p, std::ptrdiff_t _byte_offset)
	{
		ptr_t _old = load(_p);
		for (;;)
		{
			ptr_t _new = reinterpret_cast<ptr_t>(
			    reinterpret_cast<char*>(_old) + _byte_offset);
			if (compare_exchange(_p, _old, _new))
				return _old;
		}
	}
};

inline bool
flag_test_and_set(void* _p)
{
	_ReadWriteBarrier();
	char _old = _InterlockedExchange8(reinterpret_cast<volatile char*>(_p), 1);
	_ReadWriteBarrier();
	return _old != 0;
}

inline void
flag_clear(void* _p)
{
	_ReadWriteBarrier();
	_InterlockedExchange8(reinterpret_cast<volatile char*>(_p), 0);
	_ReadWriteBarrier();
}

template <std::size_t _Size>
struct is_lock_free_size
{
	enum
	{
		value = (_Size == 1 || _Size == 2 || _Size == 4 || _Size == 8) ? 1 : 0
	};
};

inline bool
is_lock_free(std::size_t _size)
{
	return _size == 1 || _size == 2 || _size == 4 || _size == 8;
}

}
}
}

#endif
