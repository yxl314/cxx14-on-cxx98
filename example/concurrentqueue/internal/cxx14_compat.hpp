#ifndef MOODYCAMEL_CXX14_COMPAT_HPP
#define MOODYCAMEL_CXX14_COMPAT_HPP

#include <cxx14/cxx14.hpp>

namespace moodycamel
{
namespace details
{
namespace portstd
{

template <typename T>
struct move_eligible
{
	enum { tag_aware = (::cxx14::move_traits<T>::nothrow_move != 0) };
	enum { lang_move = (::cxx14::is_constructible<T, T&&>::value != 0) };
	enum { lang_move_assign = (::cxx14::is_assignable<T&, T&&>::value != 0) };
};

template <typename T, bool TagAware, bool LangMove>
struct construct_impl
{
	static void apply(T* dst, T& src) { ::new (static_cast<void*>(dst)) T(src); }
};
template <typename T>
struct construct_impl<T, true, false>
{
	static void apply(T* dst, T& src) { ::cxx14::move_traits<T>::steal_from(dst, src); }
};
template <typename T>
struct construct_impl<T, true, true>
{
	static void apply(T* dst, T& src) { ::cxx14::move_traits<T>::steal_from(dst, src); }
};
template <typename T>
struct construct_impl<T, false, true>
{
	static void apply(T* dst, T& src) { ::new (static_cast<void*>(dst)) T(static_cast<T&&>(src)); }
};

template <typename T>
inline void move_construct(T* dst, T& src)
{
	construct_impl<T, move_eligible<T>::tag_aware != 0,
	               move_eligible<T>::lang_move != 0>::apply(dst, src);
}

template <typename T, typename U>
inline void construct(T* dst, const U& element)
{
	::new (static_cast<void*>(dst)) T(element);
}

template <typename T>
inline void construct(T* dst, const ::cxx14::tag<T>& element)
{
	move_construct(dst, element.get());
}

template <typename T>
struct move_ctor_nothrow
{
	enum
	{
		value = move_eligible<T>::tag_aware
		            ? 1
		            : (move_eligible<T>::lang_move
		                   ? (::cxx14::is_nothrow_move_constructible<T>::value != 0)
		                   : (::cxx14::is_nothrow_copy_constructible<T>::value != 0))
	};
};

template <typename T, typename U>
struct ctor_nothrow
{
	typedef typename ::cxx14::remove_cv<
		typename ::cxx14::remove_reference<U>::type>::type raw_u;
	enum
	{
		value = (::cxx14::is_tag<raw_u>::value
		             ? (move_ctor_nothrow<T>::value != 0)
		             : (::cxx14::is_nothrow_copy_constructible<T>::value != 0))
	};
};

template <typename T, bool Class, bool TagAware, bool LangMove>
struct assign_impl
{
	static void apply(T& dst, T& src) { dst = static_cast<T&&>(src); }
};

template <typename T, bool TagAware>
struct assign_impl<T, true, TagAware, false>
{
	static void apply(T& dst, T& src) { ::cxx14::swap(dst, src); }
};

template <typename T, bool LangMove>
struct assign_impl<T, false, false, LangMove>
{
	static void apply(T& dst, T& src) { dst = src; }
};

template <typename T>
inline void move_assign(T& dst, T& src)
{
	assign_impl<T,
	            (::cxx14::is_class<T>::value || ::cxx14::is_union<T>::value),
	            (move_eligible<T>::tag_aware != 0),
	            (move_eligible<T>::lang_move_assign != 0)>::apply(dst, src);
}

template <typename U, typename T, bool Move>
struct assign_hetero
{
	static void apply(U& dst, T& src) { dst = src; }
};

template <typename U, typename T>
struct assign_hetero<U, T, true>
{
	static void apply(U& dst, T& src) { dst = static_cast<T&&>(src); }
};

template <typename U, typename T>
inline void move_assign(U& dst, T& src)
{
	assign_hetero<U, T, (::cxx14::is_assignable<U&, T&&>::value != 0)>::apply(dst, src);
}

template <typename T, bool = (::cxx14::is_class<T>::value || ::cxx14::is_union<T>::value)>
struct move_assign_nothrow
{
	enum
	{
		value = move_eligible<T>::tag_aware
		            ? 1
		            : (move_eligible<T>::lang_move
		                   ? (::cxx14::is_nothrow_move_assignable<T>::value != 0)
		                   : 0)
	};
};

template <typename T>
struct move_assign_nothrow<T, false>
{
	enum { value = ::cxx14::is_nothrow_copy_assignable<T>::value != 0 };
};

template <typename T, bool = (::cxx14::is_class<T>::value || ::cxx14::is_union<T>::value)>
struct swap_dispatch
{
	static void apply(T& a, T& b) { ::cxx14::swap(a, b); }
};

template <typename T>
struct swap_dispatch<T, false>
{
	static void apply(T& a, T& b)
	{
		T tmp(a);
		a = b;
		b = tmp;
	}
};

template <typename T>
inline void swap(T& a, T& b)
{
	if (::cxx14::addressof(a) != ::cxx14::addressof(b))
	{
		swap_dispatch<T>::apply(a, b);
	}
}

inline void fence()
{
	::cxx14::atomic_contract::atomic_ref_fence_acq_rel();
}

typedef ::cxx14::mutex mutex;
typedef ::cxx14::lock_guard< ::cxx14::mutex > lock_guard;

}
}
}

#endif
