// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_VARIADIC_TYPELIST_HPP
#define CXX14_VARIADIC_TYPELIST_HPP 1

#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{


struct null_type
{
};

template <typename H, typename T = null_type>
struct typelist
{
	typedef H head;
	typedef T tail;
};

namespace detail
{

template <typename A, typename B>
struct same
{
	static const bool value = false;
};

template <typename A>
struct same<A, A>
{
	static const bool value = true;
};

template <typename T>
struct add_const
{
	typedef typename ::cxx14::add_const<T>::type type;
};

template <typename T>
struct add_volatile
{
	typedef typename ::cxx14::add_volatile<T>::type type;
};

template <typename T>
struct add_cv
{
	typedef typename ::cxx14::add_cv<T>::type type;
};

}



template <typename TL>
struct tuple_size;

template <>
struct tuple_size<null_type>
{
	static const ::std::size_t value = 0;
};

template <typename H, typename T>
struct tuple_size<typelist<H, T> >
{
	static const ::std::size_t value = 1 + tuple_size<T>::value;
};


template <typename TL>
struct tuple_size<const TL> : tuple_size<TL>
{
};

template <typename TL>
struct tuple_size<volatile TL> : tuple_size<TL>
{
};

template <typename TL>
struct tuple_size<const volatile TL> : tuple_size<TL>
{
};

template < ::std::size_t I, typename TL>
struct tuple_element;

template <typename H, typename T>
struct tuple_element<0, typelist<H, T> >
{
	typedef H type;
};

template < ::std::size_t I, typename H, typename T>
struct tuple_element<I, typelist<H, T> >
{
	typedef typename tuple_element<I - 1, T>::type type;
};

template < ::std::size_t I, typename TL>
struct tuple_element<I, const TL>
{
	typedef typename detail::add_const<
		typename tuple_element<I, TL>::type>::type type;
};

template < ::std::size_t I, typename TL>
struct tuple_element<I, volatile TL>
{
	typedef typename detail::add_volatile<
		typename tuple_element<I, TL>::type>::type type;
};

template < ::std::size_t I, typename TL>
struct tuple_element<I, const volatile TL>
{
	typedef typename detail::add_cv<
		typename tuple_element<I, TL>::type>::type type;
};

template <typename TL, typename T>
struct contains;

template <typename T>
struct contains<null_type, T>
{
	static const bool value = false;
};


template <typename H, typename Tail, typename T>
struct contains<typelist<H, Tail>, T>
{
	static const bool value = contains<Tail, T>::value;
};


template <typename Tail, typename T>
struct contains<typelist<T, Tail>, T>
{
	static const bool value = true;
};


template <typename TL, typename T>
struct contains<const TL, T> : contains<TL, T>
{
};

template <typename TL, typename T>
struct contains<volatile TL, T> : contains<TL, T>
{
};

template <typename TL, typename T>
struct contains<const volatile TL, T> : contains<TL, T>
{
};

template <typename TL, typename T>
struct index_of;

template <typename T>
struct index_of<null_type, T>
{

	static const ::std::size_t value = 0;
	static const ::std::size_t npos;
};

template <typename T>
const ::std::size_t index_of<null_type, T>::npos = tuple_size<null_type>::value;


template <typename H, typename Tail, typename T>
struct index_of<typelist<H, Tail>, T>
{
	static const ::std::size_t value = 1 + index_of<Tail, T>::value;
	static const ::std::size_t npos;
};

template <typename H, typename Tail, typename T>
const ::std::size_t
index_of<typelist<H, Tail>, T>::npos = tuple_size<typelist<H, Tail> >::value;


template <typename Tail, typename T>
struct index_of<typelist<T, Tail>, T>
{
	static const ::std::size_t value = 0;
	static const ::std::size_t npos;
};

template <typename Tail, typename T>
const ::std::size_t
index_of<typelist<T, Tail>, T>::npos = tuple_size<typelist<T, Tail> >::value;


template <typename TL, typename T>
struct index_of<const TL, T> : index_of<TL, T>
{
};

template <typename TL, typename T>
struct index_of<volatile TL, T> : index_of<TL, T>
{
};

template <typename TL, typename T>
struct index_of<const volatile TL, T> : index_of<TL, T>
{
};



template <typename TL, typename T>
struct push_front;

template <typename T>
struct push_front<null_type, T>
{
	typedef typelist<T, null_type> type;
};

template <typename H, typename Tail, typename T>
struct push_front<typelist<H, Tail>, T>
{
	typedef typelist<T, typelist<H, Tail> > type;
};


template <typename TL, typename T>
struct push_back;

template <typename T>
struct push_back<null_type, T>
{
	typedef typelist<T, null_type> type;
};

template <typename H, typename Tail, typename T>
struct push_back<typelist<H, Tail>, T>
{
	typedef typelist<H, typename push_back<Tail, T>::type> type;
};


template <typename TL1, typename TL2>
struct concat;

template <typename TL2>
struct concat<null_type, TL2>
{
	typedef TL2 type;
};

template <typename H, typename Tail, typename TL2>
struct concat<typelist<H, Tail>, TL2>
{
	typedef typelist<H, typename concat<Tail, TL2>::type> type;
};


namespace detail
{
template <typename TL, typename Acc>
struct reverse_impl;

template <typename Acc>
struct reverse_impl<null_type, Acc>
{
	typedef Acc type;
};

template <typename H, typename Tail, typename Acc>
struct reverse_impl<typelist<H, Tail>, Acc>
{
	typedef typename reverse_impl<Tail, typelist<H, Acc> >::type type;
};
template <typename TL>
struct reverse
{
	typedef typename reverse_impl<TL, null_type>::type type;
};

}

template <typename H, typename T>
const ::std::size_t tuple_size<typelist<H, T> >::value;

template <typename T>
const bool contains<null_type, T>::value;

template <typename H, typename Tail, typename T>
const bool contains<typelist<H, Tail>, T>::value;

template <typename Tail, typename T>
const bool contains<typelist<T, Tail>, T>::value;

template <typename T>
const ::std::size_t index_of<null_type, T>::value;

template <typename H, typename Tail, typename T>
const ::std::size_t index_of<typelist<H, Tail>, T>::value;

template <typename Tail, typename T>
const ::std::size_t index_of<typelist<T, Tail>, T>::value;

}

#endif
