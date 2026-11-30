#ifndef _CXX14_CONTAINER_ITERATOR_HPP
#define _CXX14_CONTAINER_ITERATOR_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_iterator.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2001-2016 Free Software Foundation, Inc.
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
// cxx14/detail/container/iterator.hpp —— 容器支撑层：迭代器设施
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - bits/stl_iterator_base_types.h   （5 种 iterator_tag、iterator_traits）
//   - bits/stl_iterator_base_funcs.h   （distance/advance 及 tag 分派）
//   - bits/stl_iterator.h              （reverse_iterator、插入迭代器）
//
// C++98 改造约定：
//   - namespace std → cxx14（本头不落 detail/container：迭代器设施是容器与
//     算法的公共词汇，顶层命名与本库其它模块一致；与 smart_ptr 无重名）。
//   - C++17 废弃的 std::iterator 基类**不实现**（容器自己 typedef 五件套）。
//   - C++11 move_iterator / make_move_iterator 不实现（本库移动语义走
//     tag/rvalue，容器搬迁用 tag 重载；见 docs/容器基础设施.md §4）。
//   - C++14 的 const 迭代器转换（__cpp_lib_null_iterators 等）不实现。
//   - 所有 iterator_category 判定沿用 tag 分派（C++98 无 if constexpr）。
// ===========================================================================

#include <cstddef>

namespace cxx14
{

// ---------------------------------------------------------------------------
// 1. 迭代器标签（GCC: stl_iterator_base_types.h）
// ---------------------------------------------------------------------------
struct input_iterator_tag
{
};
struct output_iterator_tag
{
};
struct forward_iterator_tag : public input_iterator_tag
{
};
struct bidirectional_iterator_tag : public forward_iterator_tag
{
};
struct random_access_iterator_tag : public bidirectional_iterator_tag
{
};

// ---------------------------------------------------------------------------
// 2. iterator_traits（GCC: stl_iterator_base_types.h）
//    指针特化保留；C++17 的 iterator 基类按约定不实现。
// ---------------------------------------------------------------------------
template <typename _Iterator>
struct iterator_traits
{
	typedef typename _Iterator::iterator_category iterator_category;
	typedef typename _Iterator::value_type value_type;
	typedef typename _Iterator::difference_type difference_type;
	typedef typename _Iterator::pointer pointer;
	typedef typename _Iterator::reference reference;
};

template <typename _Tp>
struct iterator_traits<_Tp *>
{
	typedef random_access_iterator_tag iterator_category;
	typedef _Tp value_type;
	typedef std::ptrdiff_t difference_type;
	typedef _Tp *pointer;
	typedef _Tp &reference;
};

template <typename _Tp>
struct iterator_traits<const _Tp *>
{
	typedef random_access_iterator_tag iterator_category;
	typedef _Tp value_type;
	typedef std::ptrdiff_t difference_type;
	typedef const _Tp *pointer;
	typedef const _Tp &reference;
};

// ---------------------------------------------------------------------------
// 3. 类别判定助手（GCC: stl_iterator_base_types.h 的同名 helper）
// ---------------------------------------------------------------------------
template <typename _Iter>
inline typename iterator_traits<_Iter>::iterator_category
__iterator_category(const _Iter &)
{
	return typename iterator_traits<_Iter>::iterator_category();
}

// ---------------------------------------------------------------------------
// 4. distance / advance / next / prev（GCC: stl_iterator_base_funcs.h）
// ---------------------------------------------------------------------------
template <typename _InputIterator>
inline typename iterator_traits<_InputIterator>::difference_type
__distance(_InputIterator __first, _InputIterator __last, input_iterator_tag)
{
	typename iterator_traits<_InputIterator>::difference_type __n = 0;
	while (__first != __last)
	{
		++__first;
		++__n;
	}
	return __n;
}

template <typename _RandomAccessIterator>
inline typename iterator_traits<_RandomAccessIterator>::difference_type
__distance(_RandomAccessIterator __first, _RandomAccessIterator __last,
		   random_access_iterator_tag)
{
	return __last - __first;
}

template <typename _InputIterator>
inline typename iterator_traits<_InputIterator>::difference_type
distance(_InputIterator __first, _InputIterator __last)
{
	typedef typename iterator_traits<_InputIterator>::iterator_category _Category;
	return __distance(__first, __last, _Category());
}

template <typename _InputIterator, typename _Distance>
inline void
__advance(_InputIterator &__i, _Distance __n, input_iterator_tag)
{
	while (__n--)
		++__i;
}

template <typename _BidirectionalIterator, typename _Distance>
inline void
__advance(_BidirectionalIterator &__i, _Distance __n, bidirectional_iterator_tag)
{
	if (__n > 0)
		while (__n--)
			++__i;
	else
		while (__n++)
			--__i;
}

template <typename _RandomAccessIterator, typename _Distance>
inline void
__advance(_RandomAccessIterator &__i, _Distance __n, random_access_iterator_tag)
{
	__i += __n;
}

template <typename _InputIterator, typename _Distance>
inline void
advance(_InputIterator &__i, _Distance __n)
{
	typedef typename iterator_traits<_InputIterator>::iterator_category _Category;
	__advance(__i, __n, _Category());
}

template <typename _InputIterator>
inline _InputIterator
next(_InputIterator __x,
	 typename iterator_traits<_InputIterator>::difference_type __n = 1)
{
	advance(__x, __n);
	return __x;
}

template <typename _BidirectionalIterator>
inline _BidirectionalIterator
prev(_BidirectionalIterator __x,
	 typename iterator_traits<_BidirectionalIterator>::difference_type __n = 1)
{
	advance(__x, -__n);
	return __x;
}

// ---------------------------------------------------------------------------
// 5. reverse_iterator（GCC: stl_iterator.h 的 reverse_iterator，C++11 移除部分）
// ---------------------------------------------------------------------------
template <typename _Iterator>
class reverse_iterator
{
  protected:
	_Iterator current;

  public:
	typedef typename iterator_traits<_Iterator>::iterator_category iterator_category;
	typedef typename iterator_traits<_Iterator>::value_type value_type;
	typedef typename iterator_traits<_Iterator>::difference_type difference_type;
	typedef typename iterator_traits<_Iterator>::pointer pointer;
	typedef typename iterator_traits<_Iterator>::reference reference;

	typedef _Iterator iterator_type;
	typedef reverse_iterator<_Iterator> _Self;

	reverse_iterator() : current() {}

	explicit reverse_iterator(iterator_type __x) : current(__x) {}

	reverse_iterator(const _Self &__x) : current(__x.current) {}

	template <typename _Iter>
	reverse_iterator(const reverse_iterator<_Iter> &__x) : current(__x.base())
	{
	}

	iterator_type
	base() const
	{
		return current;
	}

	reference
	operator*() const
	{
		_Iterator __tmp = current;
		return *--__tmp;
	}

	pointer
	operator->() const
	{
		return &(operator*());
	}

	_Self &
	operator++()
	{
		--current;
		return *this;
	}

	_Self
	operator++(int)
	{
		_Self __tmp = *this;
		--current;
		return __tmp;
	}

	_Self &
	operator--()
	{
		++current;
		return *this;
	}

	_Self
	operator--(int)
	{
		_Self __tmp = *this;
		++current;
		return __tmp;
	}

	_Self
	operator+(difference_type __n) const
	{
		return _Self(current - __n);
	}

	_Self &
	operator+=(difference_type __n)
	{
		current -= __n;
		return *this;
	}

	_Self
	operator-(difference_type __n) const
	{
		return _Self(current + __n);
	}

	_Self &
	operator-=(difference_type __n)
	{
		current += __n;
		return *this;
	}

	reference
	operator[](difference_type __n) const
	{
		return *(*this + __n);
	}
};

template <typename _Iterator1, typename _Iterator2>
inline bool
operator==(const reverse_iterator<_Iterator1> &__x,
		   const reverse_iterator<_Iterator2> &__y)
{
	return __x.base() == __y.base();
}

template <typename _Iterator1, typename _Iterator2>
inline bool
operator<(const reverse_iterator<_Iterator1> &__x,
		  const reverse_iterator<_Iterator2> &__y)
{
	return __y.base() < __x.base();
}

template <typename _Iterator1, typename _Iterator2>
inline bool
operator!=(const reverse_iterator<_Iterator1> &__x,
		   const reverse_iterator<_Iterator2> &__y)
{
	return !(__x == __y);
}

template <typename _Iterator1, typename _Iterator2>
inline bool
operator>(const reverse_iterator<_Iterator1> &__x,
		  const reverse_iterator<_Iterator2> &__y)
{
	return __y < __x;
}

template <typename _Iterator1, typename _Iterator2>
inline bool
operator<=(const reverse_iterator<_Iterator1> &__x,
		   const reverse_iterator<_Iterator2> &__y)
{
	return !(__y < __x);
}

template <typename _Iterator1, typename _Iterator2>
inline bool
operator>=(const reverse_iterator<_Iterator1> &__x,
		   const reverse_iterator<_Iterator2> &__y)
{
	return !(__x < __y);
}

template <typename _Iterator1, typename _Iterator2>
inline typename reverse_iterator<_Iterator1>::difference_type
operator-(const reverse_iterator<_Iterator1> &__x,
		  const reverse_iterator<_Iterator2> &__y)
{
	return __y.base() - __x.base();
}

template <typename _Iterator>
inline reverse_iterator<_Iterator>
operator+(typename reverse_iterator<_Iterator>::difference_type __n,
		  const reverse_iterator<_Iterator> &__x)
{
	return reverse_iterator<_Iterator>(__x.base() - __n);
}

template <typename _Iterator>
inline reverse_iterator<_Iterator>
make_reverse_iterator(_Iterator __i)
{
	return reverse_iterator<_Iterator>(__i);
}

// ---------------------------------------------------------------------------
// 6. 插入迭代器（GCC: stl_iterator.h 的 insert_iterator 一族）
// ---------------------------------------------------------------------------
template <typename _Container>
class back_insert_iterator
{
  protected:
	_Container *container;

  public:
	typedef output_iterator_tag iterator_category;
	typedef void value_type;
	typedef void difference_type;
	typedef void pointer;
	typedef void reference;

	explicit back_insert_iterator(_Container &__x) : container(&__x) {}

	back_insert_iterator &
	operator=(const typename _Container::value_type &__value)
	{
		container->push_back(__value);
		return *this;
	}

	back_insert_iterator &operator*() { return *this; }
	back_insert_iterator &operator++() { return *this; }
	back_insert_iterator operator++(int) { return *this; }
};

template <typename _Container>
inline back_insert_iterator<_Container>
back_inserter(_Container &__x)
{
	return back_insert_iterator<_Container>(__x);
}

template <typename _Container>
class front_insert_iterator
{
  protected:
	_Container *container;

  public:
	typedef output_iterator_tag iterator_category;
	typedef void value_type;
	typedef void difference_type;
	typedef void pointer;
	typedef void reference;

	explicit front_insert_iterator(_Container &__x) : container(&__x) {}

	front_insert_iterator &
	operator=(const typename _Container::value_type &__value)
	{
		container->push_front(__value);
		return *this;
	}

	front_insert_iterator &operator*() { return *this; }
	front_insert_iterator &operator++() { return *this; }
	front_insert_iterator operator++(int) { return *this; }
};

template <typename _Container>
inline front_insert_iterator<_Container>
front_inserter(_Container &__x)
{
	return front_insert_iterator<_Container>(__x);
}

template <typename _Container>
class insert_iterator
{
  protected:
	_Container *container;
	typename _Container::iterator iter;

  public:
	typedef output_iterator_tag iterator_category;
	typedef void value_type;
	typedef void difference_type;
	typedef void pointer;
	typedef void reference;

	insert_iterator(_Container &__x, typename _Container::iterator __i)
		: container(&__x), iter(__i)
	{
	}

	insert_iterator &
	operator=(const typename _Container::value_type &__value)
	{
		iter = container->insert(iter, __value);
		++iter;
		return *this;
	}

	insert_iterator &operator*() { return *this; }
	insert_iterator &operator++() { return *this; }
	insert_iterator &operator++(int) { return *this; }
};

template <typename _Container, typename _Iterator>
inline insert_iterator<_Container>
inserter(_Container &__x, _Iterator __i)
{
	return insert_iterator<_Container>(__x,
									   typename _Container::iterator(__i));
}

} // namespace cxx14

#endif // _CXX14_CONTAINER_ITERATOR_HPP
