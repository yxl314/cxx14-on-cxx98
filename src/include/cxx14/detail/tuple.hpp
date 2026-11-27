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
// 成员可为引用类型：构造函数的形参类型与 get() 的返回类型都做了“引用折叠”
// 处理（C++98 的 `const (A&)&`、`T& &` 都是非法写法，GCC 会直接报错而 Clang
// 只是宽进），保证 tuple<int&, ...> 在 GCC 上也能构造与读取。
// 边界：函数类型不能作数据成员；数组成员可声明但 C++ 数组不可复制，无法从
// 数组值构造（这两类不在 tuple 的支持面内）。

#include <cstddef>

namespace cxx14
{

template <typename T1, typename T2>
class tuple;

namespace detail
{

/* 成员构造的形参类型（与 variadic 的 construct_param 同因同治）：
   一般成员用 const&；引用成员必须原样按引用传递（C++98 的 `const (A&)&`
   是非法“引用的引用”，GCC 直接报错）。函数类型不能作数据成员，无需特化；
   数组成员走 `const A&`（数组引用形参）即可。 */
template <typename A>
struct tuple_param
{
	typedef const A& type;
};

template <typename A>
struct tuple_param<A&>
{
	typedef A& type;
};

/* get() 返回类型助手：引用成员不能形成 `T& &`（C++98 非法），要按引用折叠
   语义返回成员本身的引用；const 限定同理（const 作用在引用类型上会被忽略，
   const tuple<T&> 的 get 仍返回 T&，与标准 tuple 的 tuple_element 规则一致）。 */
template <typename A>
struct tuple_ref
{
	typedef A& type;
};

template <typename A>
struct tuple_ref<A&>
{
	typedef A& type;
};

template <typename A>
struct tuple_cref
{
	typedef const A& type;
};

template <typename A>
struct tuple_cref<A&>
{
	typedef A& type;
};

/* swap() 的临时量类型：T1 若是引用成员，`T1 tmp(...)` 会绑成引用而不是拷贝
   值，导致交换语义退化成“同一个对象赋值两次”。这里先去掉引用再取临时量，
   让引用成员按“交换被引用对象的值”工作（C++ 不能重绑引用，标准 tuple 的
   swap 对引用成员也是这个语义）。 */
template <typename A>
struct tuple_value
{
	typedef A type;
};

template <typename A>
struct tuple_value<A&>
{
	typedef A type;
};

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
	static typename tuple_ref<T1>::type get(tuple<T1, T2> &t);

	template <typename T1, typename T2>
	static typename tuple_cref<T1>::type get(const tuple<T1, T2> &t);
};

template <>
struct tuple_access<1>
{
	template <typename T1, typename T2>
	static typename tuple_ref<T2>::type get(tuple<T1, T2> &t);

	template <typename T1, typename T2>
	static typename tuple_cref<T2>::type get(const tuple<T1, T2> &t);
};

} // namespace detail

template <typename T1, typename T2>
class tuple
{
public:
	tuple() : _M_first(), _M_second() {}

	tuple(typename detail::tuple_param<T1>::type a,
	      typename detail::tuple_param<T2>::type b)
	: _M_first(a), _M_second(b)
	{
	}

	// 两个成员用 GCC 的 m 前缀命名，便于阅读时和 libstdc++ 的 tuple 对齐。
	T1 _M_first;
	T2 _M_second;
};

namespace detail
{

template <typename T1, typename T2>
typename tuple_ref<T1>::type tuple_access<0>::get(tuple<T1, T2> &t)
{
	return t._M_first;
}

template <typename T1, typename T2>
typename tuple_cref<T1>::type tuple_access<0>::get(const tuple<T1, T2> &t)
{
	return t._M_first;
}

template <typename T1, typename T2>
typename tuple_ref<T2>::type tuple_access<1>::get(tuple<T1, T2> &t)
{
	return t._M_second;
}

template <typename T1, typename T2>
typename tuple_cref<T2>::type tuple_access<1>::get(const tuple<T1, T2> &t)
{
	return t._M_second;
}

} // namespace detail

template <int I, typename T1, typename T2>
typename detail::tuple_ref<
	typename detail::tuple_element_impl<I, T1, T2>::type>::type
get(tuple<T1, T2> &t)
{
	return detail::tuple_access<I>::get(t);
}

template <int I, typename T1, typename T2>
typename detail::tuple_cref<
	typename detail::tuple_element_impl<I, T1, T2>::type>::type
get(const tuple<T1, T2> &t)
{
	return detail::tuple_access<I>::get(t);
}

// GCC 的 unique_ptr::swap 用 std::swap(_M_t, __u._M_t)，这里给同名等价物。
template <typename T1, typename T2>
void swap(tuple<T1, T2> &a, tuple<T1, T2> &b)
{
	typename detail::tuple_value<T1>::type tmp1(a._M_first);
	typename detail::tuple_value<T2>::type tmp2(a._M_second);
	a._M_first = b._M_first;
	a._M_second = b._M_second;
	b._M_first = tmp1;
	b._M_second = tmp2;
}

} // namespace cxx14

#endif // _CXX14_TUPLE_HPP
