#ifndef _CXX14_TUPLE_HPP
#define _CXX14_TUPLE_HPP 1

// cxx14::tuple —— 两元素 tuple 的 C++98 实现。
//
// 存在理由：GCC 6.4 的 unique_ptr 实现用
//     typedef std::tuple<typename _Pointer::type, _Dp> __tuple_type;
//     __tuple_type _M_t;
// 并以 std::get<0>/std::get<1>(_M_t) 访问指针与删除器。C++98 没有 std::tuple，
// 本头提供一个最小等价物，使移植版可以**原样保留** GCC 的这些行，只需把
// std::tuple/std::get 换成 cxx14::tuple/cxx14::get —— 这就是"在 GCC 源码上动刀"
// 而不是重写。
//
// 只实现两元素、只实现 get<0>/get<1> 与 swap；不追求通用性。

#include <cstddef>

namespace cxx14
{

template <typename T1, typename T2>
class tuple;

namespace detail
{

template <int I, typename T1, typename T2>
struct tuple_element_impl;

template <typename T1, typename T2>
struct tuple_element_impl<0, T1, T2>
{
	typedef T1 type;
};

template <typename T1, typename T2>
struct tuple_element_impl<1, T1, T2>
{
	typedef T2 type;
};

template <int I>
struct tuple_access;

template <>
struct tuple_access<0>
{
	template <typename T1, typename T2>
	static T1 &get(tuple<T1, T2> &t);

	template <typename T1, typename T2>
	static const T1 &get(const tuple<T1, T2> &t);
};

template <>
struct tuple_access<1>
{
	template <typename T1, typename T2>
	static T2 &get(tuple<T1, T2> &t);

	template <typename T1, typename T2>
	static const T2 &get(const tuple<T1, T2> &t);
};

} // namespace detail

template <typename T1, typename T2>
class tuple
{
public:
	tuple() : _M_first(), _M_second() {}

	tuple(const T1 &a, const T2 &b) : _M_first(a), _M_second(b) {}

	// 两个成员用 GCC 的 m 前缀命名，便于阅读时和 libstdc++ 的 tuple 对齐。
	T1 _M_first;
	T2 _M_second;
};

namespace detail
{

template <typename T1, typename T2>
T1 &tuple_access<0>::get(tuple<T1, T2> &t)
{
	return t._M_first;
}

template <typename T1, typename T2>
const T1 &tuple_access<0>::get(const tuple<T1, T2> &t)
{
	return t._M_first;
}

template <typename T1, typename T2>
T2 &tuple_access<1>::get(tuple<T1, T2> &t)
{
	return t._M_second;
}

template <typename T1, typename T2>
const T2 &tuple_access<1>::get(const tuple<T1, T2> &t)
{
	return t._M_second;
}

} // namespace detail

template <int I, typename T1, typename T2>
typename detail::tuple_element_impl<I, T1, T2>::type &
get(tuple<T1, T2> &t)
{
	return detail::tuple_access<I>::get(t);
}

template <int I, typename T1, typename T2>
const typename detail::tuple_element_impl<I, T1, T2>::type &
get(const tuple<T1, T2> &t)
{
	return detail::tuple_access<I>::get(t);
}

// GCC 的 unique_ptr::swap 用 std::swap(_M_t, __u._M_t)，这里给同名等价物。
template <typename T1, typename T2>
void swap(tuple<T1, T2> &a, tuple<T1, T2> &b)
{
	T1 tmp1(a._M_first);
	T2 tmp2(a._M_second);
	a._M_first = b._M_first;
	a._M_second = b._M_second;
	b._M_first = tmp1;
	b._M_second = tmp2;
}

} // namespace cxx14

#endif // _CXX14_TUPLE_HPP
