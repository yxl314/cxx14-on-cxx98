//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
#ifndef CXX14_CONTAINER_QUEUE_HPP
#define CXX14_CONTAINER_QUEUE_HPP 1

//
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
//
//

// cxx14/container/queue.hpp —— queue（FIFO 适配器）
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_queue.h 的 queue 段
// （priority_queue 段在 priority_queue.hpp）；保留类名/成员/接口顺序；
// namespace std → cxx14。
//
// C++98 改造约定：同 stack.hpp（tag/rvalue、0~8 元 emplace、比较运算改用
// equal/lexicographical_compare、swap 走 ADL）。queue 的 pop 调容器
// pop_front，默认容器 cxx14::deque；用 vector 等无 pop_front 的容器会编译
// 失败（负向用例固化）。
// 默认构造拆为 queue() + explicit queue(const _Sequence&)（拷贝降级），整体
// 移动另给 tag 载体承接。
// 分配器扩展构造（C++14 [queue.defn]：`(const Alloc&)`、`(const Container&,
// const Alloc&)`、`(const queue&, const Alloc&)`）按 A 类实现：语义与 C++14
// 一致（分配器传入底层容器），并用 C++14 `_Uses<_Alloc>` 的等价约束——仅当
// `uses_allocator<_Sequence, _Alloc>::value` 为真时参与重载（C++98 用默认实参
// SFINAE 表达：1.1.9 起默认实参为类类型 `__adaptor_ctor_pass`，原 `void* = 0`
// 形态会把多余实参 `0`/`nullptr` 吸收进调用，比 C++14/GCC 6.4 宽松）。
// `uses_allocator<queue<_Tp,_Seq>, _Alloc>` 偏特化在本头末尾。
// 逐 #if 映射见 docs/cxx14差分-02-STL.md。

#include <algorithm>	// C++98 标准头：std::swap

#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/adaptor_ctor_pass.hpp>
#include <cxx14/detail/memory/uses_allocator.hpp>	// uses_allocator / enable_if 约束
#include <cxx14/container/deque.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{
namespace adaptor
{

template <typename _Sequence>
inline bool
__queue_equal(const _Sequence &__x, const _Sequence &__y)
{
	return cxx14::equal(__x.begin(), __x.end(), __y.begin(), __y.end());
}

template <typename _Sequence>
inline bool
__queue_less(const _Sequence &__x, const _Sequence &__y)
{
	return cxx14::lexicographical_compare(__x.begin(), __x.end(),
										  __y.begin(), __y.end());
}

} // namespace adaptor
} // namespace container
} // namespace detail

template <typename _Tp, typename _Sequence = cxx14::deque<_Tp> >
class queue
{
	typedef typename _Sequence::value_type _Sequence_value_type;
	typedef typename _Sequence::reference _Sequence_reference;

	template <typename _Tp1, typename _Seq1>
	friend bool
	operator==(const queue<_Tp1, _Seq1> &, const queue<_Tp1, _Seq1> &);

	template <typename _Tp1, typename _Seq1>
	friend bool
	operator<(const queue<_Tp1, _Seq1> &, const queue<_Tp1, _Seq1> &);

  public:
	typedef typename _Sequence::value_type value_type;
	typedef typename _Sequence::reference reference;
	typedef typename _Sequence::const_reference const_reference;
	typedef typename _Sequence::size_type size_type;
	typedef _Sequence container_type;

  protected:
	_Sequence c;

  public:
	queue() : c()
	{
	}

	explicit
	queue(const _Sequence &__c)
		: c(__c)
	{
	}

	queue(const cxx14::tag<queue> &__x)
		: c(cxx14::move(__x.get().c))
	{
	}

	/**
	 * @brief C++14 `queue(const Alloc&)` 的 C++98 形态。
	 *
	 * 分配器传入底层容器（`c(__a)`），与 C++14 [queue.defn] 一致。仅在
	 * `uses_allocator<_Sequence, _Alloc>::value` 为真时参与重载（C++14 的
	 * `_Uses<_Alloc>` 约束；C++98 用**类类型**默认实参 SFINAE 等价实现——
	 * 1.1.9 改为空类 `__adaptor_ctor_pass`，原 `void* = 0` 形态会把多余实参
	 * `0`/`nullptr`/指针常量吸收进调用，比 C++14/GCC 6.4 宽松）。
	 */
	template <typename _Alloc>
	explicit
	queue(const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__a)
	{
	}

	/**
	 * @brief C++14 `queue(const Container&, const Alloc&)` 的 C++98 形态。
	 * 底层容器按传入分配器构造副本（`c(__c, __a)`）。
	 */
	template <typename _Alloc>
	queue(const _Sequence &__c, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__c, __a)
	{
	}

	/**
	 * @brief C++14 `queue(const queue&, const Alloc&)` 的 C++98 形态。
	 * 用传入分配器复制底层容器（`c(__q.c, __a)`）。
	 */
	template <typename _Alloc>
	queue(const queue &__q, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__q.c, __a)
	{
	}

	queue &
	operator=(const cxx14::tag<queue> &__x)
	{
		c = cxx14::move(__x.get().c);
		return *this;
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

	reference
	front()
	{
		return c.front();
	}

	const_reference
	front() const
	{
		return c.front();
	}

	reference
	back()
	{
		return c.back();
	}

	const_reference
	back() const
	{
		return c.back();
	}

	void
	push(const value_type &__x)
	{
		c.push_back(__x);
	}

	void
	push(const cxx14::tag<value_type> &__x)
	{
		c.push_back(__x);
	}

      void
      emplace()
      {
		c.emplace_back();
      }

      template <typename _A1>
      void
      emplace(const _A1& __a1)
      {
		c.emplace_back(__a1);
      }

      template <typename _A1, typename _A2>
      void
      emplace(const _A1& __a1, const _A2& __a2)
      {
		c.emplace_back(__a1, __a2);
      }

      template <typename _A1, typename _A2, typename _A3>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
		c.emplace_back(__a1, __a2, __a3);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
		c.emplace_back(__a1, __a2, __a3, __a4);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
      }


	// ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
	// 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
	// 左值引用转发到底层容器 emplace_back；const 左值/临时量仍走 const& 档。
	template <typename _A1>
	void
	emplace(_A1& __a1)
	{
		c.emplace_back(__a1);
	}

	template <typename _A1, typename _A2>
	void
	emplace(_A1& __a1, _A2& __a2)
	{
		c.emplace_back(__a1, __a2);
	}

	template <typename _A1, typename _A2, typename _A3>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3)
	{
		c.emplace_back(__a1, __a2, __a3);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
	{
		c.emplace_back(__a1, __a2, __a3, __a4);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
	void
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
	{
		c.emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	}

	void
	pop()
	{
		c.pop_front();
	}

	void
	swap(queue &__q)
	{
		using ::std::swap;
		swap(c, __q.c);
	}
};

template <typename _Tp, typename _Seq>
inline bool
operator==(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return detail::container::adaptor::__queue_equal(__x.c, __y.c);
}

template <typename _Tp, typename _Seq>
inline bool
operator<(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return detail::container::adaptor::__queue_less(__x.c, __y.c);
}

template <typename _Tp, typename _Seq>
inline bool
operator!=(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return !(__x == __y);
}

template <typename _Tp, typename _Seq>
inline bool
operator>(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return __y < __x;
}

template <typename _Tp, typename _Seq>
inline bool
operator<=(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return !(__y < __x);
}

template <typename _Tp, typename _Seq>
inline bool
operator>=(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return !(__x < __y);
}

template <typename _Tp, typename _Seq>
inline void
swap(queue<_Tp, _Seq> &__x, queue<_Tp, _Seq> &__y)
{
	__x.swap(__y);
}

namespace detail
{
namespace memory
{

/// [queue] 23.6.3.1 / [allocator.uses.trait]：queue 的 allocator-aware 构造
/// 由底层容器决定。C++14 原文
/// `struct uses_allocator<queue<_Tp,_Seq>, _Alloc>
///    : public uses_allocator<_Seq, _Alloc>::type { };`
/// （`::type` 即 integral_constant<bool, value>，C++98 下沿用同一形态）。
template <typename _Tp, typename _Seq, typename _Alloc>
struct uses_allocator<queue<_Tp, _Seq>, _Alloc>
	: uses_allocator<_Seq, _Alloc>::type
{
};

} // namespace memory
} // namespace detail

} // namespace cxx14

#endif // CXX14_CONTAINER_QUEUE_HPP
