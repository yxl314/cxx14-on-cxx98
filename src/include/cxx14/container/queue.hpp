#ifndef _CXX14_CONTAINER_QUEUE_HPP
#define _CXX14_CONTAINER_QUEUE_HPP 1

// ===========================================================================
// cxx14/container/queue.hpp —— queue（FIFO 适配器）
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_queue.h（632 行，
// queue 段；priority_queue 段在 priority_queue.hpp）
// 保留类名/成员/接口顺序；namespace std → cxx14。
//
// C++98 改造约定：同 stack.hpp（tag/rvalue、0~8 元 emplace、比较运算改用
// equal/lexicographical_compare、swap 走 ADL）。queue 的 pop 调容器
// pop_front，默认容器 cxx14::deque；用 vector 等无 pop_front 的容器会编译
// 失败（负向用例固化）。
//
// C++14 口径复核（task-5，2026-11-27）：对照 GCC 6.4 bits/stl_queue.h 的
// queue 段逐 #if 求值 __cplusplus == 201402L，确认本头即 C++14 选中分支的
// C++98 落地（映射逐条见 docs/容器_stack_queue_C++14分支矩阵.md）：
//   - C++14 分支默认构造由 `explicit queue(_Sequence&& = _Sequence())` 提供，
//     本头拆为 `queue()` + `explicit queue(const _Sequence&)`（拷贝降级），并
//     另给 tag 载体承接整体移动；allocator 扩展构造/uses_allocator 跳过；
//   - 移动构造载体、0~8 元 emplace、成员/非成员 swap、六个比较运算符均与
//     C++14 选中分支一致。
// ===========================================================================

#include <algorithm>	// C++98 标准头：std::swap

#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/container/deque.hpp>

namespace cxx14
{

namespace container_adaptor_detail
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

} // namespace container_adaptor_detail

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
	/** @brief 默认构造（不实例化底层容器拷贝）。 */
	queue() : c()
	{
	}

	/** @brief 由底层容器显式构造（C++14 queue(const Container&)）。 */
	explicit
	queue(const _Sequence &__c)
		: c(__c)
	{
	}

	queue(const cxx14::tag<queue> &__x)
		: c(cxx14::move(__x.get().c))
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

	void
	pop()
	{
		c.pop_front();
	}

	void
	swap(queue &__q)
	{
		using std::swap;
		swap(c, __q.c);
	}
};

template <typename _Tp, typename _Seq>
inline bool
operator==(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return container_adaptor_detail::__queue_equal(__x.c, __y.c);
}

template <typename _Tp, typename _Seq>
inline bool
operator<(const queue<_Tp, _Seq> &__x, const queue<_Tp, _Seq> &__y)
{
	return container_adaptor_detail::__queue_less(__x.c, __y.c);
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

} // namespace cxx14

#endif // _CXX14_CONTAINER_QUEUE_HPP
