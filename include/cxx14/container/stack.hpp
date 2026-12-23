//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
#ifndef CXX14_CONTAINER_STACK_HPP
#define CXX14_CONTAINER_STACK_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_stack.h>（third_party 只读参考），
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

// cxx14/container/stack.hpp —— stack（LIFO 适配器）
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_stack.h，保留类名/
// 成员/接口顺序；namespace std → cxx14。
// C++98 改造：右值引用参数/构造 → cxx14::tag<T> 载体 + cxx14::move；变参
// emplace → 0~8 元定长重载，委派底层容器 emplace_back；constexpr/noexcept/
// =delete/using/auto/decltype/initializer_list 按库约定改写或不实现，C++17
// 废弃接口不实现；比较运算改为 cxx14::equal / cxx14::lexicographical_compare
// 对 [begin,end) 逐元素比较（与 GCC 用容器 operator==/operator< 语义一致）；
// swap 保留 `using std::swap` 的 ADL 写法。
// C++14 口径：默认构造由 `explicit stack(_Sequence&& = _Sequence())` 拆为
// `stack()` + `explicit stack(const _Sequence&)`（拷贝降级），另给 tag 载体
// 承接整体移动。分配器扩展构造（C++14 [stack.defn]：`(const Alloc&)`、
// `(const Container&, const Alloc&)`、`(const stack&, const Alloc&)`）按 A 类
// 实现：语义与 C++14 一致（分配器传入底层容器），并用 C++14 `_Uses<_Alloc>`
// 的等价约束——仅当 `uses_allocator<_Sequence, _Alloc>::value` 为真时参与
// 重载（C++98 用默认实参 SFINAE 表达：1.1.9 起默认实参为类类型
// `__adaptor_ctor_pass`，原 `void* = 0` 形态会把多余实参 `0`/`nullptr` 吸收
// 进调用，比 C++14/GCC 6.4 宽松）。`uses_allocator<stack<_Tp,_Seq>, _Alloc>`
// 偏特化在本头末尾。

#include <algorithm>	// C++98 标准头：std::swap（成员 swap 的兜底/转发）

#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/adaptor_ctor_pass.hpp>
#include <cxx14/detail/memory/uses_allocator.hpp>	// uses_allocator / enable_if 约束
#include <cxx14/container/deque.hpp>

namespace cxx14
{

// 适配器比较的私有助手（前缀 __stack_ 避免与其它容器头的文件级助手
// 重名；allocator 实参经 ADL 查找时不会二义）。
namespace detail
{
namespace container
{
namespace adaptor
{

template <typename _Sequence>
inline bool
__stack_equal(const _Sequence &__x, const _Sequence &__y)
{
	return cxx14::equal(__x.begin(), __x.end(), __y.begin(), __y.end());
}

template <typename _Sequence>
inline bool
__stack_less(const _Sequence &__x, const _Sequence &__y)
{
	return cxx14::lexicographical_compare(__x.begin(), __x.end(),
										  __y.begin(), __y.end());
}

} // namespace adaptor
} // namespace container
} // namespace detail

template <typename _Tp, typename _Sequence = cxx14::deque<_Tp> >
class stack
{
	typedef typename _Sequence::value_type _Sequence_value_type;
	typedef typename _Sequence::reference _Sequence_reference;
	typedef typename _Sequence::const_reference _Sequence_const_reference;

	template <typename _Tp1, typename _Seq1>
	friend bool
	operator==(const stack<_Tp1, _Seq1> &, const stack<_Tp1, _Seq1> &);

	template <typename _Tp1, typename _Seq1>
	friend bool
	operator<(const stack<_Tp1, _Seq1> &, const stack<_Tp1, _Seq1> &);

  public:
	typedef typename _Sequence::value_type value_type;
	typedef typename _Sequence::reference reference;
	typedef typename _Sequence::const_reference const_reference;
	typedef typename _Sequence::size_type size_type;
	typedef _Sequence container_type;

  protected:
	_Sequence c;

  public:
	/** @brief 默认构造（不实例化底层容器拷贝，支持仅 tag 可移动元素）。 */
	stack() : c()
	{
	}

	/** @brief 由底层容器显式构造（C++14 stack(const Container&)）。 */
	explicit
	stack(const _Sequence &__c)
		: c(__c)
	{
	}

	/** C++14 移动构造的载体形态（C++98 无右值引用）。 */
	stack(const cxx14::tag<stack> &__x)
		: c(cxx14::move(__x.get().c))
	{
	}

	/**
	 * @brief C++14 `stack(const Alloc&)` 的 C++98 形态。
	 *
	 * 分配器传入底层容器（`c(__a)`），与 C++14 [stack.defn] 一致。仅在
	 * `uses_allocator<_Sequence, _Alloc>::value` 为真时参与重载（C++14 的
	 * `_Uses<_Alloc>` 约束；C++98 用**类类型**默认实参 SFINAE 等价实现——
	 * 1.1.9 改为空类 `__adaptor_ctor_pass`，原 `void* = 0` 形态会把多余实参
	 * `0`/`nullptr`/指针常量吸收进调用，比 C++14/GCC 6.4 宽松）。
	 */
	template <typename _Alloc>
	explicit
	stack(const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__a)
	{
	}

	/**
	 * @brief C++14 `stack(const Container&, const Alloc&)` 的 C++98 形态。
	 * 底层容器按传入分配器构造副本（`c(__c, __a)`）。
	 */
	template <typename _Alloc>
	stack(const _Sequence &__c, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__c, __a)
	{
	}

	/**
	 * @brief C++14 `stack(const stack&, const Alloc&)` 的 C++98 形态。
	 * 用传入分配器复制底层容器（`c(__q.c, __a)`）。
	 */
	template <typename _Alloc>
	stack(const stack &__q, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__q.c, __a)
	{
	}

	stack &
	operator=(const cxx14::tag<stack> &__x)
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
	top()
	{
		return c.back();
	}

	const_reference
	top() const
	{
		return c.back();
	}

	void
	push(const value_type &__x)
	{
		c.push_back(__x);
	}

	/** C++14 push(T&&) 的载体形态：底层容器 tag 重载完成转移。 */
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
		c.pop_back();
	}

	void
	swap(stack &__s)
	{
		using ::std::swap;
		swap(c, __s.c);
	}
};

template <typename _Tp, typename _Seq>
inline bool
operator==(const stack<_Tp, _Seq> &__x, const stack<_Tp, _Seq> &__y)
{
	return detail::container::adaptor::__stack_equal(__x.c, __y.c);
}

template <typename _Tp, typename _Seq>
inline bool
operator<(const stack<_Tp, _Seq> &__x, const stack<_Tp, _Seq> &__y)
{
	return detail::container::adaptor::__stack_less(__x.c, __y.c);
}

template <typename _Tp, typename _Seq>
inline bool
operator!=(const stack<_Tp, _Seq> &__x, const stack<_Tp, _Seq> &__y)
{
	return !(__x == __y);
}

template <typename _Tp, typename _Seq>
inline bool
operator>(const stack<_Tp, _Seq> &__x, const stack<_Tp, _Seq> &__y)
{
	return __y < __x;
}

template <typename _Tp, typename _Seq>
inline bool
operator<=(const stack<_Tp, _Seq> &__x, const stack<_Tp, _Seq> &__y)
{
	return !(__y < __x);
}

template <typename _Tp, typename _Seq>
inline bool
operator>=(const stack<_Tp, _Seq> &__x, const stack<_Tp, _Seq> &__y)
{
	return !(__x < __y);
}

template <typename _Tp, typename _Seq>
inline void
swap(stack<_Tp, _Seq> &__x, stack<_Tp, _Seq> &__y)
{
	__x.swap(__y);
}

namespace detail
{
namespace memory
{

/// [stack] 23.6.5.1 / [allocator.uses.trait]：stack 的 allocator-aware 构造
/// 由底层容器决定。C++14 原文
/// `struct uses_allocator<stack<_Tp,_Seq>, _Alloc>
///    : public uses_allocator<_Seq, _Alloc>::type { };`
/// （`::type` 即 integral_constant<bool, value>，C++98 下沿用同一形态）。
template <typename _Tp, typename _Seq, typename _Alloc>
struct uses_allocator<stack<_Tp, _Seq>, _Alloc>
	: uses_allocator<_Seq, _Alloc>::type
{
};

} // namespace memory
} // namespace detail

} // namespace cxx14

#endif // CXX14_CONTAINER_STACK_HPP
