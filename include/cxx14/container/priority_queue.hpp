//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
#ifndef CXX14_CONTAINER_PRIORITY_QUEUE_HPP
#define CXX14_CONTAINER_PRIORITY_QUEUE_HPP 1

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

// GCC 4.4.7 在 -O2 下对 priority_queue 的 emplace/堆模板内联会产生
// -Wuninitialized 误报（GCC 4.5+ / clang 均无）。仅老编译器上把本头标记为
// system header 屏蔽该误报；其它编译器/其它警告类别不受影响。
#if CXX14_COMPILER_GNU_BEFORE_4005
# pragma GCC system_header
#endif

// cxx14/container/priority_queue.hpp —— priority_queue（堆适配器）
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_queue.h 的
// priority_queue 段（约 397~632 行）；堆算法来自 detail/container/algorithm.hpp
// （逐函数对照 bits/stl_heap.h 移植）。
//
// C++98 改造约定：
//   - 右值引用 → tag/rvalue；emplace 0~8 元委派容器 emplace_back 后
//     cxx14::push_heap；
//   - 默认 Compare：GCC 用 std::less<value_type>；本库用
//     cxx14::less<value_type>（1.1.9 起 cxx14::less 主模板定义在容器支撑层
//     detail/container/functional.hpp，是唯一实体；detail::container::less /
//     cxx14::container::less 为同一实体别名，默认比较器与 GCC 6.4 同型）；
//   - 分配器扩展构造（C++14 [priority.queue]：`(const Alloc&)`、
//     `(const Compare&, const Alloc&)`、`(const Compare&, const Container&,
//     const Alloc&)`、`(const priority_queue&, const Alloc&)`）按 A 类实现：
//     C++14 `_Uses<_Alloc>` 约束由**类类型**默认实参 SFINAE 等价表达（1.1.9
//     改为空类 `__adaptor_ctor_pass`，原 `void* = 0` 形态会把多余实参
//     `0`/`nullptr` 吸收进调用，比 C++14/GCC 6.4 宽松）；`(Compare,
//     Container, Alloc)` 按 LWG 2537 调 make_heap（GCC 6.4 原文漏调，语义
//     以修正后的 C++14 标准口径为准）。
//
// C++14 口径：GCC 的 `_Sequence&&` 容器移动构造（含默认实参）在 C++98 无对应
// 形态；本头用「默认构造 + (const _Compare&) + (const _Compare&, const
// _Sequence&)」覆盖其调用面（临时容器按拷贝降级，语义可观察等价），整体移动
// 由 tag 载体承担，见容器矩阵文档 §2 风险表。`uses_allocator<priority_queue<
// _Tp,_Sequence,_Compare>, _Alloc>` 偏特化在本头末尾。

#include <algorithm>	// C++98 标准头：std::swap

#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/adaptor_ctor_pass.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/memory/uses_allocator.hpp>	// uses_allocator / enable_if 约束
#include <cxx14/container/vector.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{

// 1.1.9：priority_queue::swap 的比较器交换，按 GCC 6.4 stl_queue.h:600-613 的
// 两阶段无限定 swap 语义（`using std::swap; swap(comp, __pq.comp)`）分派：
//   * 比较器带 ADL 定制 swap（如用户命名空间内 `friend void swap`）→ 无限定
//     调用，定制 swap 必须被调用（C++14 [priority.queue] swap 语义；仅可拷贝
//     不可赋值的 ADL-swappable 比较器也能 swap，与 GCC 6.4 一致）；
//   * 其余（含默认/公开 cxx14::less 与其它 cxx14 命名空间类型）→ ::std::swap，
//     与 GCC 6.4 对 std::less 的解析结果一致。
// 不能直接写无限定 swap：cxx14::less 位于 cxx14 命名空间，ADL 会同时带出
// cxx14::swap 泛型与 std::swap 二义（1.1.9 less 迁入 cxx14 顶层后的回归）。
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

} // namespace container
} // namespace detail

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
	/** @brief 默认构造：空容器 + 默认比较器，堆化为空。 */
	priority_queue() : c(), comp()
	{
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	/** @brief C++14 priority_queue(const Compare&) 的 C++98 形态。 */
	explicit
	priority_queue(const _Compare &__x)
		: c(), comp(__x)
	{
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	/** @brief C++14 priority_queue(const Compare&, const Container&)。
	 *  GCC 6.4 C++14 分支为 `explicit priority_queue(const _Compare&,
	 *  const _Sequence&)`（[priority.queue] 同形）；缺 explicit 会使
	 *  copy-list-init `priority_queue p = {cmp, seq}` 被接受而 C++14 拒绝。 */
	explicit
	priority_queue(const _Compare &__x, const _Sequence &__s)
		: c(__s), comp(__x)
	{
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	/** 迭代器区间构造（C++14 公开面；GCC 6.4 的 C++98 分支同款）。 */
	template <typename _InputIterator>
	priority_queue(_InputIterator __first, _InputIterator __last,
				   const _Compare &__x = _Compare(),
				   const _Sequence &__s = _Sequence())
		: c(__s), comp(__x)
	{
		c.insert(c.end(), __first, __last);
		cxx14::make_heap(c.begin(), c.end(), comp);
	}

	/** C++14 移动构造的载体形态（比较器按值复制，C++98 无移动语义）。 */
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

	/**
	 * @brief C++14 `priority_queue(const Alloc&)` 的 C++98 形态。
	 *
	 * 分配器传入底层容器、比较器默认构造；仅在
	 * `uses_allocator<_Sequence, _Alloc>::value` 为真时参与重载（C++14 的
	 * `_Uses<_Alloc>` 约束；C++98 用**类类型**默认实参 SFINAE 等价实现——
	 * 1.1.9 改为空类 `__adaptor_ctor_pass`，原 `void* = 0` 形态会把多余实参
	 * `0`/`nullptr`/指针常量吸收进调用，比 C++14/GCC 6.4 宽松）。
	 */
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

	/// C++14 `priority_queue(const Compare&, const Alloc&)` 的 C++98 形态。
	template <typename _Alloc>
	priority_queue(const _Compare &__x, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__a), comp(__x)
	{
	}

	/// C++14 `priority_queue(const Compare&, const Container&, const Alloc&)`
	/// 的 C++98 形态；按 LWG 2537 用传入比较器建堆。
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

	/// C++14 `priority_queue(const priority_queue&, const Alloc&)` 的 C++98 形态。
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


	// ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
	// 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
	// 左值引用转发到底层容器 emplace_back；const 左值/临时量仍走 const& 档。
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
		// 1.1.9：cxx14::less 主模板迁入 cxx14 顶层后，未限定的
		// swap(comp, __pq.comp) 会同时通过 ADL 命中 cxx14::swap 泛型，
		// 与 std::swap 二义；改经 __pq_swap_compare 分派：带 ADL 定制
		// swap 的比较器仍走两阶段无限定调用（GCC 6.4 语义），默认
		// cxx14::less 等走 ::std::swap（见契约 §1.5 行 45 / 报告 §3）。
		detail::container::__pq_swap_compare(comp, __pq.comp);
	}
};

// 注意：GCC 6.4 / C++14 不为 priority_queue 提供比较运算符（原文 613 行
// "No equality/comparison operators are provided for priority_queue"）；
// 非成员 swap 是 C++14 选中分支（615~627 行）的公开面，保留如下。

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

/// [priority.queue] 23.6.4.1 / [allocator.uses.trait]：priority_queue 的
/// allocator-aware 构造由底层容器决定。C++14 原文
/// `struct uses_allocator<priority_queue<_Tp,_Sequence,_Compare>, _Alloc>
///    : public uses_allocator<_Sequence, _Alloc>::type { };`
/// （`::type` 即 integral_constant<bool, value>，C++98 下沿用同一形态）。
template <typename _Tp, typename _Sequence, typename _Compare, typename _Alloc>
struct uses_allocator<priority_queue<_Tp, _Sequence, _Compare>, _Alloc>
	: uses_allocator<_Sequence, _Alloc>::type
{
};

} // namespace memory
} // namespace detail

} // namespace cxx14

#endif // CXX14_CONTAINER_PRIORITY_QUEUE_HPP
