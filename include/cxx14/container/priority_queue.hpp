// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_queue.h>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_PRIORITY_QUEUE_HPP
#define CXX14_CONTAINER_PRIORITY_QUEUE_HPP 1

#if CXX14_COMPILER_GNU_BEFORE_4005
# pragma GCC system_header
#endif

#include <algorithm>

#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/adaptor_ctor_pass.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/memory/uses_allocator.hpp>
#include <cxx14/container/vector.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{

template <typename _Compare>
inline void __pq_swap_compare_adl(_Compare &__a, _Compare &__b, cxx14::true_type)
{
	using ::std::swap;
	swap(__a, __b);
}

template <typename _Compare>
inline void __pq_swap_compare_adl(_Compare &__a, _Compare &__b, cxx14::false_type)
{
	::std::swap(__a, __b);
}

template <typename _Compare>
inline void __pq_swap_compare(_Compare &__a, _Compare &__b)
{
	__pq_swap_compare_adl(
		__a, __b,
		cxx14::integral_constant<
			bool, cxx14::move_detail::has_adl_swap<_Compare>::value>());
}

}
}

template <typename _Tp, typename _Sequence = cxx14::vector<_Tp>,
		  typename _Compare =
			  cxx14::less<typename _Sequence::value_type> >
class priority_queue
{
	typedef typename _Sequence::value_type _Sequence_value_type;
	typedef typename _Sequence::reference _Sequence_reference;

  public:
	typedef typename _Sequence::value_type value_type;
	typedef typename _Sequence::reference reference;
	typedef typename _Sequence::const_reference const_reference;
	typedef typename _Sequence::size_type size_type;
	typedef _Sequence container_type;
	typedef _Compare value_compare;

  protected:
	_Sequence c;
	_Compare comp;

  public:
	priority_queue() : c(), comp()
	{
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	explicit
	priority_queue(const _Compare &__x)
		: c(), comp(__x)
	{
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	explicit
	priority_queue(const _Compare &__x, const _Sequence &__s)
		: c(__s), comp(__x)
	{
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	template <typename _InputIterator>
	priority_queue(_InputIterator __first, _InputIterator __last,
				   const _Compare &__x = _Compare(),
				   const _Sequence &__s = _Sequence())
		: c(__s), comp(__x)
	{
		c.insert(c.end(), __first, __last);
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	priority_queue(const cxx14::tag<priority_queue> &__x)
		: c(cxx14::move(__x.get().c)), comp(__x.get().comp)
	{
	}

	priority_queue &
	operator=(const cxx14::tag<priority_queue> &__x)
	{
		c = cxx14::move(__x.get().c);
		comp = __x.get().comp;
		return *this;
	}

	template <typename _Alloc>
	explicit
	priority_queue(const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__a), comp()
	{
	}

	template <typename _Alloc>
	priority_queue(const _Compare &__x, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__a), comp(__x)
	{
	}

	template <typename _Alloc>
	priority_queue(const _Compare &__x, const _Sequence &__s,
		  const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__s, __a), comp(__x)
	{
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	template <typename _Alloc>
	priority_queue(const priority_queue &__q, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__q.c, __a), comp(__q.comp)
	{
	}

	bool
	empty() const
	{
		return c.empty();
	}

	size_type
	size() const
	{
		return c.size();
	}

	const_reference
	top() const
	{
		return c.front();
	}

	void
	push(const value_type &__x)
	{
		c.push_back(__x);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	void
	push(const cxx14::tag<value_type> &__x)
	{
		c.push_back(__x);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

      void
      emplace()
      {
		c.emplace_back();
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1>
      void
      emplace(const _A1& __a1)
      {
		c.emplace_back(__a1);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1, typename _A2>
      void
      emplace(const _A1& __a1, const _A2& __a2)
      {
		c.emplace_back(__a1, __a2);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1, typename _A2, typename _A3>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
		c.emplace_back(__a1, __a2, __a3);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
		c.emplace_back(__a1, __a2, __a3, __a4);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
		cxx14::push_heap(c.begin(), c.end(), comp);
      }


	template <typename _A1>
	void
	emplace(_A1& __a1)
	{
		c.emplace_back(__a1);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	template <typename _A1, typename _A2>
	void
	emplace(_A1& __a1, _A2& __a2)
	{
		c.emplace_back(__a1, __a2);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	template <typename _A1, typename _A2, typename _A3>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3)
	{
		c.emplace_back(__a1, __a2, __a3);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
	{
		c.emplace_back(__a1, __a2, __a3, __a4);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
		cxx14::push_heap(c.begin(), c.end(), comp);
	}

	void
	pop()
	{
		cxx14::pop_heap(c.begin(), c.end(), comp);
		c.pop_back();
	}

	void
	swap(priority_queue &__pq)
	{
		using ::std::swap;
		swap(c, __pq.c);
		detail::container::__pq_swap_compare(comp, __pq.comp);
	}
};

template <typename _Tp, typename _Seq, typename _Cmp>
inline void
swap(priority_queue<_Tp, _Seq, _Cmp> &__x,
	 priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	__x.swap(__y);
}

namespace detail
{
namespace memory
{

template <typename _Tp, typename _Sequence, typename _Compare, typename _Alloc>
struct uses_allocator<priority_queue<_Tp, _Sequence, _Compare>, _Alloc>
	: uses_allocator<_Sequence, _Alloc>::type
{
};

}
}

}

#endif
