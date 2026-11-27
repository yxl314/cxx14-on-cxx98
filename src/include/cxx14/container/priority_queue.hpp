#ifndef _CXX14_CONTAINER_PRIORITY_QUEUE_HPP
#define _CXX14_CONTAINER_PRIORITY_QUEUE_HPP 1

// GCC 4.4.7 在 -O2 下对 priority_queue 的 emplace/堆模板内联会产生
// -Wuninitialized 误报（GCC 4.5+ / clang 均无）。仅老编译器上把本头标记为
// system header 屏蔽该误报；其它编译器/其它警告类别不受影响。
#if defined(__GNUC__) && defined(__GNUC_MINOR__) && (__GNUC__ == 4) && (__GNUC_MINOR__ < 5)
# pragma GCC system_header
#endif

// ===========================================================================
// cxx14/container/priority_queue.hpp —— priority_queue（堆适配器）
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_queue.h 的
// priority_queue 段（约 397~632 行）；堆算法来自 detail/container/algorithm.hpp
// （task-22 支撑层，逐函数对照 bits/stl_heap.h 移植）。
//
// C++98 改造约定：
//   - 右值引用 → tag/rvalue；emplace 0~8 元委派容器 emplace_back 后
//     cxx14::push_heap；
//   - 默认 Compare：GCC 用 std::less<value_type>；本库顶层 cxx14::less 由
//     smart_ptr 兼容层提供（含伞头时可见），容器聚合头单独使用时不可见，
//     故默认参数用 cxx14::detail::container::less<value_type>（明确依赖，
//     不依赖 include 顺序，文档 §2 写明）；
//   - 比较运算同上（equal/lexicographical_compare）；
//   - C++14 的 allocator 扩展构造（uses_allocator 转发）不实现（C++98 无
//     分配器传播约定，文档 §3 记录）。
// ===========================================================================

#include <algorithm>	// C++98 标准头：std::swap

#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/container/vector.hpp>

namespace cxx14
{

namespace container_adaptor_detail
{

template <typename _Sequence>
inline bool
__pq_equal(const _Sequence &__x, const _Sequence &__y)
{
	return cxx14::equal(__x.begin(), __x.end(), __y.begin(), __y.end());
}

template <typename _Sequence>
inline bool
__pq_less(const _Sequence &__x, const _Sequence &__y)
{
	return cxx14::lexicographical_compare(__x.begin(), __x.end(),
										  __y.begin(), __y.end());
}

} // namespace container_adaptor_detail

template <typename _Tp, typename _Sequence = cxx14::vector<_Tp>,
		  typename _Compare =
			  cxx14::detail::container::less<typename _Sequence::value_type> >
class priority_queue
{
	typedef typename _Sequence::value_type _Sequence_value_type;
	typedef typename _Sequence::reference _Sequence_reference;

	template <typename _Tp1, typename _Seq1, typename _Cmp1>
	friend bool
	operator==(const priority_queue<_Tp1, _Seq1, _Cmp1> &,
			   const priority_queue<_Tp1, _Seq1, _Cmp1> &);

	template <typename _Tp1, typename _Seq1, typename _Cmp1>
	friend bool
	operator<(const priority_queue<_Tp1, _Seq1, _Cmp1> &,
			  const priority_queue<_Tp1, _Seq1, _Cmp1> &);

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

	/** @brief C++14 priority_queue(const Compare&, const Container&)。 */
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

	void
	pop()
	{
		cxx14::pop_heap(c.begin(), c.end(), comp);
		c.pop_back();
	}

	void
	swap(priority_queue &__pq)
	{
		using std::swap;
		swap(c, __pq.c);
		swap(comp, __pq.comp);
	}
};

template <typename _Tp, typename _Seq, typename _Cmp>
inline bool
operator==(const priority_queue<_Tp, _Seq, _Cmp> &__x,
		   const priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	return container_adaptor_detail::__pq_equal(__x.c, __y.c);
}

template <typename _Tp, typename _Seq, typename _Cmp>
inline bool
operator<(const priority_queue<_Tp, _Seq, _Cmp> &__x,
		  const priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	return container_adaptor_detail::__pq_less(__x.c, __y.c);
}

template <typename _Tp, typename _Seq, typename _Cmp>
inline bool
operator!=(const priority_queue<_Tp, _Seq, _Cmp> &__x,
		   const priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	return !(__x == __y);
}

template <typename _Tp, typename _Seq, typename _Cmp>
inline bool
operator>(const priority_queue<_Tp, _Seq, _Cmp> &__x,
		  const priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	return __y < __x;
}

template <typename _Tp, typename _Seq, typename _Cmp>
inline bool
operator<=(const priority_queue<_Tp, _Seq, _Cmp> &__x,
		   const priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	return !(__y < __x);
}

template <typename _Tp, typename _Seq, typename _Cmp>
inline bool
operator>=(const priority_queue<_Tp, _Seq, _Cmp> &__x,
		   const priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	return !(__x < __y);
}

template <typename _Tp, typename _Seq, typename _Cmp>
inline void
swap(priority_queue<_Tp, _Seq, _Cmp> &__x,
	 priority_queue<_Tp, _Seq, _Cmp> &__y)
{
	__x.swap(__y);
}

} // namespace cxx14

#endif // _CXX14_CONTAINER_PRIORITY_QUEUE_HPP
