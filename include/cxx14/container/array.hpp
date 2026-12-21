//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入（C 类）；透明比较器查找需比较器自带
//      `is_transparent`（SFINAE，见有序关联容器）；
//   4) 1.1.6 constexpr：按 N4140 [array.overview]/[array.special] 与 GCC 6.4 基线，
//      仅 size/max_size/empty、const operator[]/at/front/back 与 get(array&)/
//      get(const array&) 标 CXX14_DETAIL_CONSTEXPR（C++14 模式真实 constexpr；
//      begin/end/data 与非 const 访问器在 C++14 标准中不是 constexpr，不标注）。
//      get(array&&) 的 tag 载体（B 类）因 tag 构造/解引用不模拟 constexpr，
//      不标 constexpr（见 1.1.6 container 报告 P1/B）。
#ifndef CXX14_CONTAINER_ARRAY_HPP
#define CXX14_CONTAINER_ARRAY_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

//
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
//
//

// cxx14/container/array.hpp —— array 定长容器（GCC 6.4 <array> 改造）。
//
// 来源（third_party 只读参考，GPLv3 + GCC Runtime Library Exception）：
//   - `array`（GCC 6.4 参考树把 array 定义在顶层头里；原 bits/stl_array.h 未收录）。
// 保留 GCC 类结构/成员/控制流。C++98 改造约定：
//   - namespace std → cxx14；__array_traits → detail::container::__array_traits。
//   - 保持聚合语义：array 不能有用户构造函数，`array<int,3> a = {{1,2,3}};` 必须可用。
//   - constexpr/noexcept/decltype/using 全部改写；__throw_*_fmt → __throw_out_of_range。
//   - tuple 接口：tuple_size/tuple_element 复用 variadic::typelist 主模板并在本头追加
//     array 偏特化；get 提供左值/const 左值重载，C++14 右值重载（get(array&&)）
//     以 tag<元素> 载体近似（1.1.2 ref 轮次，B：调用点写 cxx14::move(arr)）。
//   - C++20 to_array 不实现。
// 复杂度：size/max_size/empty 常量；at 越界抛异常；其余 O(1)（fill/swap 为 O(N)）。

#include <cstddef>
#include <new>
#include <stdexcept>

#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>   // cxx14::tag（右值 get 的 C++98 载体）

namespace cxx14
{

namespace detail
{
namespace container
{

// 异常助手唯一实现见 <detail/error/throw_helpers.hpp>；GCC 内部名
// detail::container::__throw_* 由 <detail/container/throw_helpers.hpp> 统一 using 转发。

// __array_traits（GCC: `array` 头里的 std::__array_traits）
// 零长数组是标准强制要求的支持：N==0 时用空结构体表示元素数组。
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
		// N==0 时任何下标都是越界；与 GCC 原文一致，返回一个“不可解引用”
		// 的引用（标准规定 N==0 时 data() 返回的指针不可解引用）。
		return *static_cast<_Tp *>(0);
	}

	static CXX14_DETAIL_CONSTEXPR _Tp *_S_ptr(const _Type &)
	{
		return 0;
	}
};

} // namespace container
} // namespace detail

// array 本体（GCC: `array` 头的 std::array；保持聚合语义，不写用户构造函数）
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

	// Capacity.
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

	// Element access.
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

// 比较运算符（GCC: `array` 头）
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

// swap（GCC: `array` 头）
template <typename _Tp, ::std::size_t _Nm>
inline void
swap(array<_Tp, _Nm> &__lhs, array<_Tp, _Nm> &__rhs)
{
	__lhs.swap(__rhs);
}

// tuple 接口：tuple_size / tuple_element 偏特化（复用 variadic 主模板）
template <typename _Tp, ::std::size_t _Nm>
struct tuple_size<cxx14::array<_Tp, _Nm> >
	: public integral_constant< ::std::size_t, _Nm>
{
};

template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
struct tuple_element<_Int, cxx14::array<_Tp, _Nm> >
{
	/* 1.0.3 公开面收缩（extra-audit L11）：编译期诊断类域 typedef 是内部
	 * 实现细节，放 private；标准公开成员 type 仍在 public。 */
private:
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm,
					_tuple_element_index_out_of_bounds);
public:
	typedef _Tp type;
};

// get<I>（GCC: `array` 头的 std::get）。C++14 的三个重载：
//   get(array&) / get(const array&) 直接对应（两者在 C++14 均为 constexpr）；
//   get(array&&)（右值重载）无 C++98 语言形态，用 tag<元素> 载体近似（1.1.2）：
//   调用点写 cxx14::get<I>(cxx14::move(__arr))，返回 tag<元素>（元素仍绑定原
//   数组元素，可经 .get() 写穿/取用，也可直接送入移动入口，不复制元素）。
//   与 utility 的 get<I>(const tag<pair>&) 同一载体约定（B 类边界）。
//   载体路径不可参与常量表达式（tag 构造/解引用非 constexpr，move 模块
//   明文不模拟 constexpr），故不标 CXX14_DETAIL_CONSTEXPR；标准
//   get(array&&) 的常量求值能力登记为 B 类差异。
//   C++14 [array.tuple] 三个重载均 `noexcept`（GCC 6.4 :280-298 一致），本库
//   统一用 CXX14_DETAIL_NOEXCEPT 标注（1.1.6 补 1.1.5 族遗漏：1.1.5 的
//   array noexcept 审计只覆盖成员观察器/访问器，未含 get；见 1.1.6 报告）。
//   实现上 get(array&) 直取 _AT_Type::_S_ref（与 GCC 6.4 一致）：C++14 的
//   非 const operator[] 不是 constexpr，若经 __arr[_Int] 转发则 get(array&)
//   在常量表达式中不可用。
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

// C++14 get(array&&) 的 C++98 载体（1.1.2 ref 限定轮次）。
// 右值数组的元素在 C++14 是 xvalue（T&&）；C++98 无右值引用，按本库移动载体
// 约定交付 tag<T>（只是给元素左值打移动标记，不复制元素），与
// cxx14::get<I>(const tag<pair>&) 语义同构。const 右值数组（const array&&）
// 在 GCC 6.4 C++14 参考实现中绑定 const& 重载，故无需单独载体。
template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
inline tag<_Tp>
get(const tag<array<_Tp, _Nm> > &__arr) CXX14_DETAIL_NOEXCEPT
{
	CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, get_index_out_of_bounds);
	return tag<_Tp>(__arr.get()[_Int]);
}

} // namespace cxx14

#endif // CXX14_CONTAINER_ARRAY_HPP
