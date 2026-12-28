// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_STRING_HASH_HPP
#define CXX14_CONTAINER_STRING_HASH_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <string>

#include <cxx14/detail/container/functional_hash.hpp>

namespace cxx14
{

template <typename _Alloc>
struct hash< ::std::basic_string<char, ::std::char_traits<char>, _Alloc> >
	: public detail::container::__hash_base<
		  ::std::size_t,
		  ::std::basic_string<char, ::std::char_traits<char>, _Alloc> >
{
	typedef ::std::basic_string<char, ::std::char_traits<char>, _Alloc>
		argument_type;
	typedef ::std::size_t result_type;

	::std::size_t
	operator()(const argument_type &__s) const CXX14_DETAIL_NOEXCEPT
	{
		return __s.empty()
			       ? 0
			       : detail::container::_Hash_impl::hash(
					 __s.data(),
					 __s.length() * sizeof(char));
	}
};

template <typename _Alloc>
struct hash< ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc> >
	: public detail::container::__hash_base<
		  ::std::size_t,
		  ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc> >
{
	typedef ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc>
		argument_type;
	typedef ::std::size_t result_type;

	::std::size_t
	operator()(const argument_type &__s) const CXX14_DETAIL_NOEXCEPT
	{
		return __s.empty()
			       ? 0
			       : detail::container::_Hash_impl::hash(
					 __s.data(),
					 __s.length() * sizeof(wchar_t));
	}
};

}

#endif
