//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
#ifndef _CXX14_CONTAINER_ARRAY_HPP
#define _CXX14_CONTAINER_ARRAY_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <array>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2007-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/container/array.hpp —— array 定长容器（GCC 6.4 源码改造）
//
// 来源（third_party 只读参考，GPLv3 + GCC Runtime Library Exception）：
//   - `array`（GCC 6.4 参考树把 array 定义在顶层头里；原 bits/stl_array.h
//     未收录）。类结构/成员/注释/控制流保留。
//
// C++98 改造约定：
//   - namespace std -> cxx14；`_GLIBCXX_STD_C::__array_traits` -> 本地
//     cxx14::detail::container::__array_traits。
//   - 保持 **聚合语义**：array 不能有用户构造函数，`cxx14::array<int,3> a
//     = {{1,2,3}};` 聚合初始化必须可用（C++98 聚合 + 花括号省略）。
//   - constexpr/noexcept/decltype/using 别名全部改写；`std::__throw_*_fmt`
//     换成 cxx14::detail::container::__throw_out_of_range。
//   - tuple 接口：`tuple_size`/`tuple_element` 复用 variadic::typelist 的
//     主模板（cxx14::tuple_size / cxx14::tuple_element），在 array.hpp 内追加
//     array 偏特化；`get` 提供 左值/const 左值 两个重载（C++14 的右值重载
//     需要右值引用，C++98 无法表达 -> 不提供，文档写明；tag 形态的
//     “移动取元素” 由 cxx14::move(get<I>(a)) 表达）。
//   - C++17 起废弃接口无（array 的 to_array 是 C++20，不实现）。
//
// 复杂度：size/max_size/empty 常量；at 越界异常；其余 O(1)（fill/swap 为 O(N)）。
// ===========================================================================

#include <cstddef>
#include <new>
#include <stdexcept>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{

// 与 vector.hpp 共享同一组异常助手（inline + 宏保护，避免重复定义）。
#ifndef _CXX14_CONTAINER_THROW_HELPERS
#define _CXX14_CONTAINER_THROW_HELPERS

inline void
__throw_length_error(const char *__s)
{
	throw ::std::length_error(__s);
}

inline void
__throw_out_of_range(const char *__s)
{
	throw ::std::out_of_range(__s);
}

inline void
__throw_logic_error(const char *__s)
{
	throw ::std::logic_error(__s);
}

#endif // _CXX14_CONTAINER_THROW_HELPERS

// ---------------------------------------------------------------------------
// __array_traits（GCC: `array` 头里的 std::__array_traits）
// 零长数组是标准强制要求的支持：N==0 时用空结构体表示元素数组。
// ---------------------------------------------------------------------------
template <typename _Tp, ::std::size_t _Nm>
struct __array_traits
{
	typedef _Tp _Type[_Nm];

	static _Tp &_S_ref(const _Type &__t, ::std::size_t __n)
	{
		return const_cast<_Tp &>(__t[__n]);
	}

	static _Tp *_S_ptr(const _Type &__t)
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

	static _Tp &_S_ref(const _Type &, ::std::size_t)
	{
		// N==0 时任何下标都是越界；与 GCC 原文一致，返回一个“不可解引用”
		// 的引用（标准规定 N==0 时 data() 返回的指针不可解引用）。
		return *static_cast<_Tp *>(0);
	}

	static _Tp *_S_ptr(const _Type &)
	{
		return 0;
	}
};

} // namespace container
} // namespace detail

// ---------------------------------------------------------------------------
// array 本体（GCC: `array` 头的 std::array；保持聚合语义，不写用户构造函数）
// ---------------------------------------------------------------------------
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

	// Support for zero-sized arrays mandatory.
	typedef detail::container::__array_traits<_Tp, _Nm> _AT_Type;
	typename _AT_Type::_Type _M_elems;

	// No explicit construct/copy/destroy for aggregate type.

	// DR 776.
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

	// Iterators.
	iterator
	begin()
	{
		return iterator(data());
	}

	const_iterator
	begin() const
	{
		return const_iterator(data());
	}

	iterator
	end()
	{
		return iterator(data() + _Nm);
	}

	const_iterator
	end() const
	{
		return const_iterator(data() + _Nm);
	}

	reverse_iterator
	rbegin()
	{
		return reverse_iterator(end());
	}

	const_reverse_iterator
	rbegin() const
	{
		return const_reverse_iterator(end());
	}

	reverse_iterator
	rend()
	{
		return reverse_iterator(begin());
	}

	const_reverse_iterator
	rend() const
	{
		return const_reverse_iterator(begin());
	}

	const_iterator
	cbegin() const
	{
		return const_iterator(data());
	}

	const_iterator
	cend() const
	{
		return const_iterator(data() + _Nm);
	}

	const_reverse_iterator
	crbegin() const
	{
		return const_reverse_iterator(end());
	}

	const_reverse_iterator
	crend() const
	{
		return const_reverse_iterator(begin());
	}

	// Capacity.
	size_type
	size() const
	{
		return _Nm;
	}

	size_type
	max_size() const
	{
		return _Nm;
	}

	bool
	empty() const
	{
		return size() == 0;
	}

	// Element access.
	reference
	operator[](size_type __n)
	{
		return _AT_Type::_S_ref(_M_elems, __n);
	}

	const_reference
	operator[](size_type __n) const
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

	const_reference
	at(size_type __n) const
	{
		if (__n >= _Nm)
			detail::container::__throw_out_of_range("array::at: __n >= _Nm");
		return _AT_Type::_S_ref(_M_elems, __n);
	}

	reference
	front()
	{
		return _AT_Type::_S_ref(_M_elems, 0);
	}

	const_reference
	front() const
	{
		return _AT_Type::_S_ref(_M_elems, 0);
	}

	reference
	back()
	{
		return _AT_Type::_S_ref(_M_elems, _Nm - 1);
	}

	const_reference
	back() const
	{
		return _AT_Type::_S_ref(_M_elems, _Nm - 1);
	}

	pointer
	data()
	{
		return _AT_Type::_S_ptr(_M_elems);
	}

	const_pointer
	data() const
	{
		return _AT_Type::_S_ptr(_M_elems);
	}
};

// ---------------------------------------------------------------------------
// 比较运算符（GCC: `array` 头）
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// swap（GCC: `array` 头）
// ---------------------------------------------------------------------------
template <typename _Tp, ::std::size_t _Nm>
inline void
swap(array<_Tp, _Nm> &__lhs, array<_Tp, _Nm> &__rhs)
{
	__lhs.swap(__rhs);
}

// ---------------------------------------------------------------------------
// tuple 接口：tuple_size / tuple_element 偏特化（复用 variadic 主模板）
// ---------------------------------------------------------------------------
template <typename _Tp, ::std::size_t _Nm>
struct tuple_size<cxx14::array<_Tp, _Nm> >
	: public integral_constant< ::std::size_t, _Nm>
{
};

template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
struct tuple_element<_Int, cxx14::array<_Tp, _Nm> >
{
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, tuple_element_index_out_of_bounds);
	typedef _Tp type;
};

// ---------------------------------------------------------------------------
// get<I>（GCC: `array` 头的 std::get）；C++98 无右值引用，右值重载不提供。
// ---------------------------------------------------------------------------
template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
inline _Tp &
get(array<_Tp, _Nm> &__arr)
{
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, get_index_out_of_bounds);
	return __arr[_Int];
}

template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
inline const _Tp &
get(const array<_Tp, _Nm> &__arr)
{
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, get_index_out_of_bounds_const);
	return __arr[_Int];
}

} // namespace cxx14

#endif // _CXX14_CONTAINER_ARRAY_HPP
