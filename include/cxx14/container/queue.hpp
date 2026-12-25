#ifndef CXX14_CONTAINER_QUEUE_HPP
#define CXX14_CONTAINER_QUEUE_HPP 1

#include <algorithm>

#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/adaptor_ctor_pass.hpp>
#include <cxx14/detail/memory/uses_allocator.hpp>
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

}
}
}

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

	template <typename _Alloc>
	queue(const _Sequence &__c, const _Alloc &__a,
		  typename ::cxx14::enable_if<
			  ::cxx14::uses_allocator<_Sequence, _Alloc>::value,
			  ::cxx14::detail::container::__adaptor_ctor_pass>::type
			  = ::cxx14::detail::container::__adaptor_ctor_pass())
		: c(__c, __a)
	{
	}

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

template <typename _Tp, typename _Seq, typename _Alloc>
struct uses_allocator<queue<_Tp, _Seq>, _Alloc>
	: uses_allocator<_Seq, _Alloc>::type
{
};

}
}

}

#endif
