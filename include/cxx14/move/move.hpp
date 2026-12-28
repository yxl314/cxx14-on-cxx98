// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_MOVE_H
#define CXX14_MOVE_H 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>
#include <algorithm>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/move/detail/traits_minimal_include.hpp>
#include <cxx14/move/detail/aligned_buffer_include.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cxx14/move/detail/addressof_include.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4316)

namespace cxx14
{

template<typename T> class tag;
template<typename T> class rvalue;
template<typename T> struct move_traits;

namespace move_detail
{

using ::cxx14::detail::minimal::false_type;
using ::cxx14::detail::minimal::true_type;
using ::cxx14::detail::minimal::enable_if;
using ::cxx14::detail::minimal::conditional;
using ::cxx14::detail::minimal::is_const;
using ::cxx14::detail::minimal::is_volatile;
using ::cxx14::detail::minimal::remove_cv;

struct yes_type { char _M_pad[2]; };
struct no_type  { char _M_pad; };

struct __tag_ctor_pass
{
	__tag_ctor_pass(const __tag_ctor_pass&) CXX14_DETAIL_NOEXCEPT { }

private:
	__tag_ctor_pass() CXX14_DETAIL_NOEXCEPT { }
	template<typename> friend class ::cxx14::tag;
};

template<typename T> struct is_tag_impl : false_type { };
template<typename T> struct is_tag_impl<tag<T> > : true_type { };
template<typename T> struct is_tag_impl<rvalue<T> > : true_type { };

template<typename T> struct is_rvalue_impl : false_type { };
template<typename T> struct is_rvalue_impl<rvalue<T> > : true_type { };

template<typename T> struct is_array : false_type { };
template<typename T> struct is_array<T[]> : true_type { };
template<typename T, ::std::size_t N> struct is_array<T[N]> : true_type { };

template<typename T>
struct is_class_or_union
{
	template<typename U> static yes_type test(void (U::*)());
	template<typename U> static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
};

#if CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template<typename T>
struct is_function
{
	enum { value = (!is_array<T>::value && !is_const<const T>::value) ? 1 : 0 };
};
#if CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA
# pragma warning(pop)
#endif

template<typename _Tp, bool _IsFunction = is_function<_Tp>::value>
struct tag_address_of
{
	static _Tp* get(_Tp& __v) { return ::cxx14::addressof(__v); }
};

template<typename _Tp>
struct tag_address_of<_Tp, true>
{
	static _Tp* get(_Tp& __v) { return &__v; }
};

struct tag_storage_tag { };

template<typename T>
struct is_trivial_for_move
{
private:
	typedef typename remove_cv<T>::type _M_base;
public:
	enum
	{
		value = (!is_class_or_union<_M_base>::value
		         && !is_array<T>::value
		         && !is_function<_M_base>::value) ? 1 : 0
	};
};

template<typename T>
struct is_tag_form : is_tag_impl<typename remove_cv<T>::type> { };

template<typename T>
struct tag_value
{
	typedef T type;
	typedef T& reference;
};

template<typename T>
struct tag_value<T&>
{
	typedef T type;
	typedef T& reference;
};

template<>
struct tag_value<void>
{
	typedef void type;
};

using ::cxx14::detail::aligned_buffer;

template<typename T>
struct has_tag_ctor
{
#if defined(CXX14_TT_CONSTRUCTIBLE)
	enum { value = __is_constructible(T, const tag<T>&) ? 1 : 0 };
#elif !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER
	template<typename U>
	static auto test(int) -> decltype(U(*(tag<U>*)0), yes_type());

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(U(*(tag<U>*)0))]);

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#endif
};

template<typename T>
struct has_tag_assign
{
#if defined(CXX14_TT_ASSIGNABLE)
	enum { value = __is_assignable(T&, const tag<T>&) ? 1 : 0 };
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(*(U *)0 = *(const tag<U> *)0)]);

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#endif
};

template<typename T>
struct has_copy_assign
{
#if defined(CXX14_TT_ASSIGNABLE)
	enum { value = __is_assignable(T&, const T&) ? 1 : 0 };
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(*(U *)0 = *(const U *)0)]);

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#endif
};

template<bool _HasTagCtor>
struct steal_dispatch
{
	template<typename T>
	static void apply(T* __dst, T& __src)
	{ ::new (static_cast<void*>(__dst)) T(__src); }
};

template<>
struct steal_dispatch<true>
{
	template<typename T>
	static void apply(T* __dst, T& __src)
	{ ::new (static_cast<void*>(__dst)) T(tag<T>(__src)); }
};

#if CXX14_COMPILER_GNU_AT_LEAST_14000
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif
CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW()
CXX14_DIAGNOSTIC_IGNORE_ALIGNED_NEW()
template<bool _HasTagCtor>
struct heap_dispatch
{
	template<typename T>
	static T* apply(T& __src) { return new T(__src); }
};

template<>
struct heap_dispatch<true>
{
	template<typename T>
	static T* apply(T& __src) { return new T(tag<T>(__src)); }
};
CXX14_DIAGNOSTIC_POP_ALIGNED_NEW()
#if CXX14_COMPILER_GNU_AT_LEAST_14000
# pragma GCC diagnostic pop
#endif

}

template<typename T>
struct move_traits_base
{
	enum { nothrow_move = move_detail::has_tag_ctor<T>::value ? 1 : 0 };

	static void steal_from(T* __dst, T& __src)
	{
		move_detail::steal_dispatch<
			move_detail::has_tag_ctor<T>::value>::apply(__dst, __src);
	}

	static void destroy(T* __p) { __p->~T(); }

	static T* move_to_heap(T& __src)
	{
		return move_detail::heap_dispatch<
			move_detail::has_tag_ctor<T>::value>::apply(__src);
	}
};

template<typename T>
struct move_traits : move_traits_base<T>
{
};

template<typename T>
class tag
{
private:
	typedef typename move_detail::tag_value<T>::type _M_value_type;
	typedef typename move_detail::tag_value<T>::reference _M_reference;

public:
	explicit tag(_M_value_type& v) CXX14_DETAIL_NOEXCEPT
		: _M_ptr(move_detail::tag_address_of<_M_value_type>::get(v)) { }

	template<typename _Up>
	tag(const tag<_Up>& __o,
	    typename move_detail::enable_if<
	      ::cxx14::is_convertible<
	        typename move_detail::tag_value<_Up>::type*,
	        _M_value_type*>::value,
	      move_detail::__tag_ctor_pass>::type
	      = move_detail::__tag_ctor_pass()) CXX14_DETAIL_NOEXCEPT
		: _M_ptr(move_detail::tag_address_of<_M_value_type>::get(__o.get())) { }

	_M_reference get() const { return *_M_ptr; }

protected:
	explicit tag(move_detail::tag_storage_tag, _M_value_type* p) CXX14_DETAIL_NOEXCEPT : _M_ptr(p) { }

	mutable _M_value_type* _M_ptr;
};

template<>
class tag<void>
{
private:
	tag();
	tag(const tag<void>&);
	tag& operator=(const tag<void>&);
};

template<typename T>
class rvalue : public tag<T>
{
public:
	explicit rvalue(T* __p) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		if (__p == 0)
		{
			return;
		}
#if CXX14_COMPILER_HAS_EXCEPTIONS
		try
		{
#endif
			move_traits<T>::steal_from(_M_storage(), *__p);
#if CXX14_COMPILER_HAS_EXCEPTIONS
		}
		catch (...)
		{
			delete __p;
			throw;
		}
#endif
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
		delete __p;
	}

	explicit rvalue(T& __v) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		move_traits<T>::steal_from(_M_storage(), __v);
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
	}

	rvalue(const tag<T>& __o) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		move_traits<T>::steal_from(_M_storage(), __o.get());
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
	}

	rvalue(const rvalue& __o) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		if (__o._M_live)
		{
			move_traits<T>::steal_from(_M_storage(), __o.get());
			tag<T>::_M_ptr = _M_storage();
			_M_live = true;
#if CXX14_COMPILER_HAS_EXCEPTIONS
			try
			{
#endif
				__o._M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
			}
			catch (...)
			{
			}
#endif
		}
	}

	rvalue& operator=(const rvalue& __o)
	{
		if (this != &__o)
		{
			_M_reset();
			if (__o._M_live)
			{
				move_traits<T>::steal_from(_M_storage(), __o.get());
				tag<T>::_M_ptr = _M_storage();
				_M_live = true;
#if CXX14_COMPILER_HAS_EXCEPTIONS
				try
				{
#endif
					__o._M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
				}
				catch (...)
				{
				}
#endif
			}
		}
		return *this;
	}

	~rvalue()
	{
#if CXX14_COMPILER_HAS_EXCEPTIONS
		try
		{
#endif
			_M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
		}
		catch (...)
		{
		}
#endif
	}

	T* release()
	{
		if (!_M_live)
		{
			return 0;
		}
		T* __p = move_traits<T>::move_to_heap(*tag<T>::_M_ptr);
#if CXX14_COMPILER_HAS_EXCEPTIONS
		try
		{
#endif
			_M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
		}
		catch (...)
		{
			delete __p;
			throw;
		}
#endif
		return __p;
	}

	bool empty() const { return !_M_live; }

private:
	T* _M_storage()
	{ return _M_buf._M_ptr(); }

	void _M_reset() const
	{
		if (_M_live)
		{
			T* __p = tag<T>::_M_ptr;
			tag<T>::_M_ptr = 0;
			_M_live = false;
			move_traits<T>::destroy(__p);
		}
	}

	move_detail::aligned_buffer<T> _M_buf;
	mutable bool _M_live;
};

template<typename T>
struct is_tag : move_detail::is_tag_impl<typename move_detail::remove_cv<T>::type> { };

template<typename T>
struct is_rvalue : move_detail::is_rvalue_impl<typename move_detail::remove_cv<T>::type> { };

template<typename T>
inline rvalue<T> make_rvalue(T* p)
{
	return rvalue<T>(p);
}

template<typename T>
inline rvalue<T> make_rvalue_copy(T& v)
{
	return rvalue<T>(new T(v));
}

template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	move_detail::is_trivial_for_move<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value,
	T>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

template<typename T>
inline typename move_detail::enable_if<
	!move_detail::is_trivial_for_move<T>::value
	&& !move_detail::is_array<T>::value
	&& !move_detail::is_function<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value
	&& !move_detail::is_tag_impl<T>::value,
	tag<T> >::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(x);
}

template<typename T>
inline tag<T> move(const tag<T>& t) CXX14_DETAIL_NOEXCEPT
{
	return t;
}

template<typename T>
inline tag<T> move(const rvalue<T>& r) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(r.get());
}

template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline T (&move(T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline const T (&move(const T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline volatile T (&move(volatile T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline const volatile T (&move(const volatile T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	!move_detail::is_array<T>::value
	&& !move_detail::is_tag_form<T>::value
	&& move_detail::is_const<T>::value,
	const T&>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	!move_detail::is_array<T>::value
	&& !move_detail::is_tag_form<T>::value
	&& move_detail::is_volatile<T>::value
	&& !move_detail::is_const<T>::value,
	volatile T&>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	move_detail::is_function<T>::value, T&>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

template<typename T>
inline typename move_detail::enable_if<
	move_traits<T>::nothrow_move != 0, tag<T> >::type
move_if_noexcept(T& x) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(x);
}

template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	move_traits<T>::nothrow_move == 0, const T&>::type
move_if_noexcept(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

template<typename T>
inline tag<T> fwd(const tag<T>& t) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(t.get());
}

template<typename T>
inline tag<T> fwd(const rvalue<T>& r) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(r.get());
}

template<typename P>
CXX14_DETAIL_CONSTEXPR inline const P& fwd(const P& p) CXX14_DETAIL_NOEXCEPT
{
	return p;
}

template<typename T>
inline tag<T> forward(const tag<T>& t) CXX14_DETAIL_NOEXCEPT
{
	return fwd(t);
}

template<typename T>
inline tag<T> forward(const rvalue<T>& r) CXX14_DETAIL_NOEXCEPT
{
	return fwd(r);
}

template<typename P>
CXX14_DETAIL_CONSTEXPR inline const P& forward(const P& p) CXX14_DETAIL_NOEXCEPT
{
	return p;
}

namespace move_detail
{

template<bool _HasTagCtor, bool _HasTagAssign>
struct swap_dispatch;

template<>
struct swap_dispatch<true, true>
{
	template<typename T>
	static void apply(T& a, T& b)
	{
		T tmp(cxx14::move(a));
		a = cxx14::move(b);
		b = cxx14::move(tmp);
	}
};

template<>
struct swap_dispatch<true, false>
{
	template<typename T>
	static void apply(T& a, T& b)
	{
		T tmp(cxx14::move(a));
		a = b;
		b = T(cxx14::move(tmp));
	}
};

template<bool _HasTagAssign>
struct swap_dispatch<false, _HasTagAssign>
{
	template<typename T>
	static void apply(T& a, T& b)
	{
		T tmp(a);
		a = b;
		b = tmp;
	}
};

template<typename T>
inline void swap_one(T& a, T& b)
{
	if (::cxx14::addressof(a) != ::cxx14::addressof(b))
	{
		swap_dispatch<has_tag_ctor<T>::value,
		              has_tag_assign<T>::value>::apply(a, b);
	}
}

template<typename T>
struct has_member_swap
{
	template<typename _U>
	static char _S_test(char (*)[sizeof(((_U *)0)->swap(*(_U *)0), 0)]);
	template<typename _U>
	static char (&_S_test(...))[2];
	enum { value = sizeof(_S_test<T>(0)) == 1 };
};

namespace adl_swap_probe
{
namespace a
{
template<typename T> void swap(T&, T&);
}
namespace b
{
template<typename T> void swap(T&, T&);
}
namespace detail
{
using a::swap;
using b::swap;

template<typename T>
struct test_impl
{
#if !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER
	template<typename U>
	static auto test(int) -> decltype(swap(*(U *)0, *(U *)0), yes_type());

	template<typename U>
	static no_type test(...);
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(swap(*(U *)0, *(U *)0), 0)]);

	template<typename U>
	static no_type test(...);
#endif
	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
};
}
}

template<typename T, bool = is_class_or_union<T>::value>
struct has_adl_swap_impl
{
	enum { value = 0 };
};

template<typename T>
struct has_adl_swap_impl<T, true>
{
	enum { value = adl_swap_probe::detail::test_impl<T>::value };
};

template<typename T>
struct has_adl_swap
{
	enum { value = has_adl_swap_impl<T>::value };
};

template<typename T, typename Fallback,
	 bool AdlSwap = has_adl_swap<T>::value,
	 bool Move = has_tag_ctor<T>::value,
	 bool MemberSwap = has_member_swap<T>::value,
	 bool TagAssign = has_tag_assign<T>::value>
struct element_swap_dispatch
{
	static void apply(T& a, T& b) { ::std::swap(a, b); }
};

template<typename T, typename Fallback,
	 bool Move, bool MemberSwap, bool TagAssign>
struct element_swap_dispatch<T, Fallback, true, Move, MemberSwap, TagAssign>
{
	static void apply(T& a, T& b) { Fallback::apply(a, b); }
};

template<typename T, typename Fallback, bool TagAssign>
struct element_swap_dispatch<T, Fallback, false, true, false, TagAssign>
{
	static void apply(T& a, T& b)
	{
		swap_dispatch<true, TagAssign>::apply(a, b);
	}
};

template<typename T, typename Fallback, bool TagAssign>
struct element_swap_dispatch<T, Fallback, false, true, true, TagAssign>
{
	static void apply(T& a, T& b) { a.swap(b); }
};

template<typename T, typename Fallback, bool TagAssign>
struct element_swap_dispatch<T, Fallback, false, false, true, TagAssign>
{
	static void apply(T& a, T& b) { a.swap(b); }
};

template<typename T>
inline void swap_element(T& a, T& b)
{
	swap_one(a, b);
}

template<typename T, ::std::size_t N>
inline void swap_element(T (&a)[N], T (&b)[N])
{
	for (::std::size_t i = 0; i < N; ++i)
	{
		swap_element(a[i], b[i]);
	}
}

}

template<typename T>
inline typename move_detail::enable_if<
	move_detail::is_class_or_union<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value>::type
swap(T& a, T& b)
{
	move_detail::swap_one(a, b);
}

template<typename T, ::std::size_t N>
inline typename move_detail::enable_if<
	!move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value>::type
swap(T (&a)[N], T (&b)[N])
{
	for (::std::size_t i = 0; i < N; ++i)
	{
		move_detail::swap_element(a[i], b[i]);
	}
}

#if !CXX14_TT_CXX11
template<typename T>
inline T exchange(T& obj, const T& new_value)
{
	T old(cxx14::move_if_noexcept(obj));
	if (::cxx14::addressof(obj) != ::cxx14::addressof(new_value))
	{
		obj = new_value;
	}
	return old;
}
#endif

namespace move_detail
{

template<bool _HasTagAssign>
struct exchange_tag_apply;

template<>
struct exchange_tag_apply<true>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = cxx14::move(new_value); }
};

template<bool _CopyAssignable>
struct exchange_tag_copy_apply;

template<>
struct exchange_tag_copy_apply<true>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = new_value.get(); }
};

template<>
struct exchange_tag_copy_apply<false>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = cxx14::move(new_value); }
};

template<bool _HasTagCtor>
struct exchange_tag_ctor_apply;

template<>
struct exchange_tag_ctor_apply<true>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{
		exchange_tag_copy_apply<has_copy_assign<T>::value>::apply(obj, new_value);
	}
};

template<>
struct exchange_tag_ctor_apply<false>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = cxx14::move(new_value); }
};

template<>
struct exchange_tag_apply<false>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{
		exchange_tag_ctor_apply<has_tag_ctor<T>::value>::apply(obj, new_value);
	}
};

#if CXX14_TT_CXX11
template<typename U>
struct exchange_is_tag_arg
	: is_tag_impl<typename ::cxx14::remove_cv<
		typename ::cxx14::remove_reference<U>::type>::type>
{
};

template<typename T, typename U>
struct exchange_same_decayed
{
	typedef typename ::cxx14::remove_cv<T>::type _TDecayed;
	typedef typename ::cxx14::remove_cv<
		typename ::cxx14::remove_reference<U>::type>::type _UDecayed;

	enum { value = ::cxx14::is_same<_TDecayed, _UDecayed>::value ? 1 : 0 };
};

template<typename T, typename U>
struct exchange_forward_enable
{
	enum { value = exchange_is_tag_arg<U>::value ? 0 : 1 };
};

template<typename T, typename U>
inline typename ::cxx14::enable_if<
	exchange_same_decayed<T, U>::value != 0, bool>::type
exchange_should_assign(T& obj, U&& new_value)
{
	return ::cxx14::addressof(obj) != ::cxx14::addressof(new_value);
}

template<typename T, typename U>
inline typename ::cxx14::enable_if<
	exchange_same_decayed<T, U>::value == 0, bool>::type
exchange_should_assign(T&, U&&)
{
	return true;
}
#endif

}

template<typename T>
inline rvalue<T> exchange(T& obj, const tag<T>& new_value)
{
	rvalue<T> old(cxx14::move(obj));
	if (::cxx14::addressof(obj) != ::cxx14::addressof(new_value.get()))
	{
		move_detail::exchange_tag_apply<
			move_detail::has_tag_assign<T>::value>::apply(obj, new_value);
	}
	return old;
}

#if CXX14_TT_CXX11
template<typename T, typename U = T>
inline typename ::cxx14::enable_if<
	move_detail::exchange_forward_enable<T, U>::value != 0, T>::type
exchange(T& obj, U&& new_value)
{
	T old(cxx14::move_if_noexcept(obj));
	if (move_detail::exchange_should_assign<T, U>(
			obj, static_cast<U&&>(new_value)))
	{
		obj = static_cast<U&&>(new_value);
	}
	return old;
}
#endif

}


CXX14_DIAGNOSTIC_POP_MSVC()
#endif
