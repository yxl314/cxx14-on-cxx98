// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <array>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_ARRAY_HPP
#define CXX14_CONTAINER_ARRAY_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{

template <typename _Tp, ::std::size_t _Nm>
struct __array_traits
{
	typedef _Tp _Type[_Nm];

	static CXX14_DETAIL_CONSTEXPR _Tp &_S_ref(const _Type &__t, ::std::size_t __n)
	{
		return const_cast<_Tp &>(__t[__n]);
	}

	static CXX14_DETAIL_CONSTEXPR _Tp *_S_ptr(const _Type &__t)
	{
		return const_cast<_Tp *>(__t);
	}
};

template <typename _Tp>
struct __array_traits<_Tp, 0>
{
	struct _Type
	{
	};

	static CXX14_DETAIL_CONSTEXPR _Tp &_S_ref(const _Type &, ::std::size_t)
	{
		return *static_cast<_Tp *>(0);
	}

	static CXX14_DETAIL_CONSTEXPR _Tp *_S_ptr(const _Type &)
	{
		return 0;
	}
};

}
}

template <typename _Tp, ::std::size_t _Nm>
struct array
{
	typedef _Tp value_type;
	typedef value_type *pointer;
	typedef const value_type *const_pointer;
	typedef value_type &reference;
	typedef const value_type &const_reference;
	typedef value_type *iterator;
	typedef const value_type *const_iterator;
	typedef ::std::size_t size_type;
	typedef ::std::ptrdiff_t difference_type;
	typedef cxx14::reverse_iterator<iterator> reverse_iterator;
	typedef cxx14::reverse_iterator<const_iterator> const_reverse_iterator;

	typedef detail::container::__array_traits<_Tp, _Nm> _AT_Type;
	typename _AT_Type::_Type _M_elems;

	void
	fill(const value_type &__u)
	{
		cxx14::fill_n(begin(), size(), __u);
	}

	void
	swap(array &__other)
	{
		cxx14::swap_ranges(begin(), end(), __other.begin());
	}

	iterator
	begin() CXX14_DETAIL_NOEXCEPT
	{
		return iterator(data());
	}

	const_iterator
	begin() const CXX14_DETAIL_NOEXCEPT
	{
		return const_iterator(data());
	}

	iterator
	end() CXX14_DETAIL_NOEXCEPT
	{
		return iterator(data() + _Nm);
	}

	const_iterator
	end() const CXX14_DETAIL_NOEXCEPT
	{
		return const_iterator(data() + _Nm);
	}

	reverse_iterator
	rbegin() CXX14_DETAIL_NOEXCEPT
	{
		return reverse_iterator(end());
	}

	const_reverse_iterator
	rbegin() const CXX14_DETAIL_NOEXCEPT
	{
		return const_reverse_iterator(end());
	}

	reverse_iterator
	rend() CXX14_DETAIL_NOEXCEPT
	{
		return reverse_iterator(begin());
	}

	const_reverse_iterator
	rend() const CXX14_DETAIL_NOEXCEPT
	{
		return const_reverse_iterator(begin());
	}

	const_iterator
	cbegin() const CXX14_DETAIL_NOEXCEPT
	{
		return const_iterator(data());
	}

	const_iterator
	cend() const CXX14_DETAIL_NOEXCEPT
	{
		return const_iterator(data() + _Nm);
	}

	const_reverse_iterator
	crbegin() const CXX14_DETAIL_NOEXCEPT
	{
		return const_reverse_iterator(end());
	}

	const_reverse_iterator
	crend() const CXX14_DETAIL_NOEXCEPT
	{
		return const_reverse_iterator(begin());
	}

	CXX14_DETAIL_CONSTEXPR size_type
	size() const CXX14_DETAIL_NOEXCEPT
	{
		return _Nm;
	}

	CXX14_DETAIL_CONSTEXPR size_type
	max_size() const CXX14_DETAIL_NOEXCEPT
	{
		return _Nm;
	}

	CXX14_DETAIL_CONSTEXPR bool
	empty() const CXX14_DETAIL_NOEXCEPT
	{
		return size() == 0;
	}

	reference
	operator[](size_type __n) CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ref(_M_elems, __n);
	}

	CXX14_DETAIL_CONSTEXPR const_reference
	operator[](size_type __n) const CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ref(_M_elems, __n);
	}

	reference
	at(size_type __n)
	{
		if (__n >= _Nm)
			detail::container::__throw_out_of_range("array::at: __n >= _Nm");
		return _AT_Type::_S_ref(_M_elems, __n);
	}

	CXX14_DETAIL_CONSTEXPR const_reference
	at(size_type __n) const
	{
		if (__n >= _Nm)
			detail::container::__throw_out_of_range("array::at: __n >= _Nm");
		return _AT_Type::_S_ref(_M_elems, __n);
	}

	reference
	front() CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ref(_M_elems, 0);
	}

	CXX14_DETAIL_CONSTEXPR const_reference
	front() const CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ref(_M_elems, 0);
	}

	reference
	back() CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ref(_M_elems, _Nm - 1);
	}

	CXX14_DETAIL_CONSTEXPR const_reference
	back() const CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ref(_M_elems, _Nm - 1);
	}

	pointer
	data() CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ptr(_M_elems);
	}

	const_pointer
	data() const CXX14_DETAIL_NOEXCEPT
	{
		return _AT_Type::_S_ptr(_M_elems);
	}
};

template <typename _Tp, ::std::size_t _Nm>
inline bool
operator==(const array<_Tp, _Nm> &__lhs, const array<_Tp, _Nm> &__rhs)
{
	return cxx14::equal(__lhs.begin(), __lhs.end(), __rhs.begin());
}

template <typename _Tp, ::std::size_t _Nm>
inline bool
operator!=(const array<_Tp, _Nm> &__lhs, const array<_Tp, _Nm> &__rhs)
{
	return !(__lhs == __rhs);
}

template <typename _Tp, ::std::size_t _Nm>
inline bool
operator<(const array<_Tp, _Nm> &__lhs, const array<_Tp, _Nm> &__rhs)
{
	return cxx14::lexicographical_compare(__lhs.begin(), __lhs.end(),
										  __rhs.begin(), __rhs.end());
}

template <typename _Tp, ::std::size_t _Nm>
inline bool
operator>(const array<_Tp, _Nm> &__lhs, const array<_Tp, _Nm> &__rhs)
{
	return __rhs < __lhs;
}

template <typename _Tp, ::std::size_t _Nm>
inline bool
operator<=(const array<_Tp, _Nm> &__lhs, const array<_Tp, _Nm> &__rhs)
{
	return !(__rhs < __lhs);
}

template <typename _Tp, ::std::size_t _Nm>
inline bool
operator>=(const array<_Tp, _Nm> &__lhs, const array<_Tp, _Nm> &__rhs)
{
	return !(__lhs < __rhs);
}

template <typename _Tp, ::std::size_t _Nm>
inline void
swap(array<_Tp, _Nm> &__lhs, array<_Tp, _Nm> &__rhs)
{
	__lhs.swap(__rhs);
}

template <typename _Tp, ::std::size_t _Nm>
struct tuple_size<cxx14::array<_Tp, _Nm> >
	: public integral_constant< ::std::size_t, _Nm>
{
};

template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
struct tuple_element<_Int, cxx14::array<_Tp, _Nm> >
{
private:
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm,
					_tuple_element_index_out_of_bounds);
public:
	typedef _Tp type;
};

template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
CXX14_DETAIL_CONSTEXPR inline _Tp &
get(array<_Tp, _Nm> &__arr) CXX14_DETAIL_NOEXCEPT
{
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, get_index_out_of_bounds);
	return array<_Tp, _Nm>::_AT_Type::_S_ref(__arr._M_elems, _Int);
}

template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
CXX14_DETAIL_CONSTEXPR inline const _Tp &
get(const array<_Tp, _Nm> &__arr) CXX14_DETAIL_NOEXCEPT
{
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, get_index_out_of_bounds_const);
	return array<_Tp, _Nm>::_AT_Type::_S_ref(__arr._M_elems, _Int);
}

template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
inline tag<_Tp>
get(const tag<array<_Tp, _Nm> > &__arr) CXX14_DETAIL_NOEXCEPT
{
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, get_index_out_of_bounds);
	return tag<_Tp>(__arr.get()[_Int]);
}

}

#endif
