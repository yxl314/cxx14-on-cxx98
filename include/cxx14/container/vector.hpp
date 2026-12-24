//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
#ifndef CXX14_CONTAINER_VECTOR_HPP
#define CXX14_CONTAINER_VECTOR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_vector.h>（third_party 只读参考），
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

// cxx14/container/vector.hpp —— vector + vector<bool>（GCC 6.4 源码改造）
//
// 来源（third_party 只读参考，GPLv3 + GCC Runtime Library Exception）：
//   - bits/stl_vector.h     （_Vector_base / vector<_Tp,_Alloc> / 比较运算）
//   - bits/vector.tcc       （vector 的类外成员定义）
//   - bits/stl_bvector.h    （_Bit_reference / _Bit_iterator / vector<bool>）
// （array 见 array.hpp）
//
// C++98 改造约定（与全库一致）：namespace std -> cxx14，类名/成员名/控制流/注释尽量
// 原样保留（便于与 GCC 源逐行对照；见 docs/cxx14差分-02-STL.md 的“GCC 源 -> 保留/
// 改写/跳过”清单）；支撑层复用 cxx14::detail::container::{allocator,
// allocator_traits,__alloc_rebind,__allocated_ptr,uninitialized_*}，迭代器/算法/
// 函数对象复用 cxx14::{iterator_traits,reverse_iterator,distance,copy,fill,...}；
// 右值引用重载 -> cxx14::tag<T> 重载 + cxx14::move/move_if_noexcept；constexpr/
// noexcept/=delete/using 别名/auto/decltype/range-for 全部改写，initializer_list
// 构造/assign/insert 与 C++17 起废弃接口不实现。
//
// C++14 口径（GCC 6.4 参考实现的 C++11 新增接口）逐条落地：const_iterator 形参的
// insert/erase/emplace、resize(n)、shrink_to_fit、cbegin/cend/crbegin/crend、分配器
// 扩展 tag 移动构造、hash<vector<bool>>（DR 1182，见文件尾，分支矩阵见
// docs/cxx14差分-02-STL.md）；emplace/emplace_back 的 0~8 元定长重载把实参直接转发给
// allocator_traits::construct 在目标位置就地构造（快路径与扩容路径均无临时对象，元素
// 自身拷贝 0 次）；中间位置按 GCC 6.4 变参 _M_insert_aux 的语义先构造定长实参临时对象
// 再 move_if_noexcept 搬移/赋值（有 tag 移动入口走移动，否则拷贝），move-only 元素
// （MoveInsertable/MoveAssignable）因此可用。
//
// 已知边界（详见 docs）：emplace/emplace_back 元数上限 8；vector<bool>::emplace(_back)
// 仅支持 0/1 元（GCC 原文 `bool(__args...)` 实际也只对 0/1 元成形）；_RequireInputIter
// 的 SFINAE 形参约束不实现（C++98 无函数模板默认实参），改取 GCC #else 分支的
// __is_integer 整型分派（合法实参行为等价，非法实参由“无候选”变为硬错误）；分配器
// 契约（复用支撑层）：POC-MA 恒 false（移动赋值按运行期 allocator 相等性分派，见
// tag 移动构造/赋值），POC-CA/POC-SW 按分配器嵌套类型探测（未声明回退 false），
// is_always_equal 用 is_empty 近似；C++14 语义下 swap 在 POC-SW=true 时交换分配器
// 实例（_Alloc_traits::_S_on_swap 钩子）；vector<bool> 的 data() 按 GCC 6.4 原文返回
// void（C++17 起该重载删除）。

#include <cstddef>
#include <new>
#include <stdexcept>
#include <limits>
#include <climits>

#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
/* R18：MSVC /W4 的「模板实例化点 / 异常规范」专有告警面（C4702 不可达
 * 代码、C4244 同型转换、C4121 联合体成员对齐、C4290 忽略异常规范）。
 * 这些站点在 GCC/Clang 下无对应告警，且是 MSVC 的模板实例化产物而非库代码
 * 缺陷；按「库头不产生 MSVC 告警」边界，在本头作用域内定点关闭后恢复
 * （宏在非 MSVC 展开为空，公共头不含平台分支）。 */
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

namespace cxx14
{

namespace detail
{
namespace container
{

// 适配层 1：异常设施（GCC: bits/functexcept.h 的 __throw_*）
// 唯一实现见 <detail/error/throw_helpers.hpp>，GCC 内部名
// detail::container::__throw_* 由 <detail/container/throw_helpers.hpp> 统一
// using 转发。

// 适配层 2：allocator 感知的 _Destroy（GCC: bits/stl_construct.h 的
// 3 参 _Destroy；支撑层 memory.hpp 只提供 2 参版本）
template <typename _ForwardIterator, typename _Alloc>
inline void
__vector_destroy(_ForwardIterator __first, _ForwardIterator __last, _Alloc &)
{
	cxx14::destroy(__first, __last);
}

// 适配层 3：移动感知的未初始化搬迁（GCC: bits/stl_uninitialized.h 的
// __vector_uninitialized_move_a / __uninitialized_move_if_noexcept_a）。
// C++98 用 cxx14::move_if_noexcept：有 tag 移动构造 -> tag<T>，否则 const T&。
template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__vector_uninitialized_move_a(_InputIterator __first, _InputIterator __last,
					   _ForwardIterator __result, _Alloc &__alloc)
{
	_ForwardIterator __cur = __result;
	try
	{
		for (; __first != __last; ++__first, ++__cur)
			detail::container::allocator_traits<_Alloc>::construct(
				__alloc, cxx14::addressof(*__cur),
				cxx14::move_if_noexcept(*__first));
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__result, __cur);
		throw;
	}
}

template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_move_if_noexcept_a(_InputIterator __first,
								   _InputIterator __last,
								   _ForwardIterator __result,
								   _Alloc &__alloc)
{
	return detail::container::__vector_uninitialized_move_a(__first, __last, __result,
													 __alloc);
}

// 适配层 4：整数/迭代器分派（GCC: bits/cpp_type_traits.h 的 __is_integer）
template <typename _Tp, bool = cxx14::is_integral<_Tp>::value>
struct __is_integer
{
	typedef cxx14::false_type type;
};

template <typename _Tp>
struct __is_integer<_Tp, true>
{
	typedef cxx14::true_type type;
};

// 适配层 5：逐值交换（GCC 源码里 std::swap 用在此处均为指针/迭代器）
template <typename _Tp>
inline void
__swap_val(_Tp &__a, _Tp &__b)
{
	_Tp __tmp = __a;
	__a = __b;
	__b = __tmp;
}

// 适配层 5b：tag 载体的构造/赋值分派（C++14 右值语义的 C++98 近似）。
//
// C++14 中 `push_back(std::move(x))` 对“有移动构造”的元素类型走移动构造，
// 对“无移动构造但可拷贝”的类型 T&& 绑定到拷贝构造（可观察行为是拷贝）。
// 本库用 tag<T> 载体表达右值，这里按同一规则分派：
//   - T 有 tag 移动构造（move_detail::has_tag_ctor）-> 真正转移；
//   - T 无 tag 移动构造 -> 退化为拷贝（等价 C++14 的拷贝回退）。
//
// 赋值（C++14 `*pos = T(args...)` / `*pos = std::move(v)` 的 C++98 近似）：
//   - T 有 tag 移动赋值（`operator=(const tag<T>&)`）-> 直接 tag 移动赋值；
//   - T 只有 tag 移动构造 -> 先用 tag 构造临时对象，再普通拷贝赋值（要求
//     T 可拷贝赋值；C++14 的中间插入同样要求 MoveAssignable）；
//   - T 无 tag 移动构造 -> 普通拷贝赋值（tag 载体直接解回左值）。
template <typename _Tp>
struct __vector_has_tag_assign
{
	// 注意：比较 `sizeof(test<_Tp>(0)) == sizeof(true_type)` 不可行，
	// 而 cxx14::true_type / false_type 的 sizeof 恒为 1 → value 恒真、false 分支
	// 成为死代码；explicit tag 构造且无 tag 赋值的类型中段 insert 因此硬失败。
	// C++98 无 decltype：用返回类型 sizeof 区分（yes=char[2] / no=char）。
	struct __tag_assign_yes { char _M_pad[2]; };
	struct __tag_assign_no { char _M_pad; };

#if !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER
	/* MSVC 对形参类型里的依赖表达式 SFINAE 会误判（同 move.hpp has_tag_ctor
	   的注释）：改用 trailing return type + decltype，语义等价。 */
	template <typename _Up>
	static auto test(int)
	  -> decltype(*(_Up *)0 = *(const cxx14::tag<_Up> *)0, __tag_assign_yes());

	template <typename _Up>
	static __tag_assign_no test(...);
#else
	template <typename _Up>
	static __tag_assign_yes
	test(char (*)[sizeof(*(_Up *)0 = *(const cxx14::tag<_Up> *)0)]);

	template <typename _Up>
	static __tag_assign_no test(...);
#endif

	enum { value = sizeof(test<_Tp>(0)) == sizeof(__tag_assign_yes) };
};

template <typename _Alloc, typename _Tp>
inline void
__vector_construct_tag_impl(_Alloc &__a, _Tp *__p,
			    const cxx14::tag<_Tp> &__x, cxx14::true_type)
{
	allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp>
inline void
__vector_construct_tag_impl(_Alloc &__a, _Tp *__p,
			    const cxx14::tag<_Tp> &__x, cxx14::false_type)
{
	allocator_traits<_Alloc>::construct(__a, __p, __x.get());
}

// 就地构造：tag 载体（T 有 tag 移动构造 -> 转移；否则拷贝）。
template <typename _Alloc, typename _Tp>
inline void
__vector_construct_tag(_Alloc &__a, _Tp *__p, const cxx14::tag<_Tp> &__x)
{
	__vector_construct_tag_impl(
		__a, __p, __x,
		cxx14::integral_constant<bool,
			cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

// 就地构造的实参分派：普通 const T& -> 拷贝构造；tag<T> -> 上面的分派。
template <typename _Alloc, typename _Tp>
inline void
__vector_construct_arg(_Alloc &__a, _Tp *__p, const _Tp &__x)
{
	allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp, typename _Up>
inline void
__vector_construct_arg(_Alloc &__a, _Up *__p, const cxx14::tag<_Tp> &__x)
{
	__vector_construct_tag(__a, __p, __x);
}

template <typename _Tp>
inline void
__vector_assign_tag_impl2(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			  cxx14::true_type)
{
	__dst = _Tp(__src);
}

template <typename _Tp>
inline void
__vector_assign_tag_impl2(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			  cxx14::false_type)
{
	__dst = __src.get();
}

template <typename _Tp>
inline void
__vector_assign_tag_impl(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			 cxx14::true_type)
{
	__dst = __src;
}

template <typename _Tp>
inline void
__vector_assign_tag_impl(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			 cxx14::false_type)
{
	__vector_assign_tag_impl2(
		__dst, __src,
		cxx14::integral_constant<bool,
			cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

template <typename _Tp>
inline void
__vector_assign_arg(_Tp &__dst, const _Tp &__src)
{
	__dst = __src;
}

template <typename _Tp>
inline void
__vector_assign_arg(_Tp &__dst, const cxx14::tag<_Tp> &__src)
{
	__vector_assign_tag_impl(
		__dst, __src,
		cxx14::integral_constant<bool,
			__vector_has_tag_assign<_Tp>::value != 0>());
}

// 插入实参的预构造判据：tag 载体的末尾赋值可能经 T(tag) 构造（有 tag 移动
// 赋值时是直接移动赋值，但两者在 C++98 下无法可靠区分——tag 可隐式转换为 T
// 后落入拷贝赋值），因此凡 tag 实参都先把新值构造到临时对象再搬移；const T&
// 实参的末尾赋值不需要再构造，保持原求值顺序。
template <typename _Tp, typename _Arg>
struct __vector_insert_arg_needs_temp : cxx14::false_type
{
};

template <typename _Tp>
struct __vector_insert_arg_needs_temp<_Tp, cxx14::tag<_Tp> > : cxx14::true_type
{
};

// 适配层 6：__normal_iterator（GCC: bits/stl_iterator.h 的扩展命名空间版本）
// 容器 iterator / const_iterator 的基底；保留 GCC 的随机访问语义。
template <typename _Iterator, typename _Container>
class __normal_iterator
{
  protected:
	_Iterator _M_current;

	typedef cxx14::iterator_traits<_Iterator> _Traits;

  public:
	typedef _Iterator iterator_type;
	typedef typename _Traits::iterator_category iterator_category;
	typedef typename _Traits::value_type value_type;
	typedef typename _Traits::difference_type difference_type;
	typedef typename _Traits::reference reference;
	typedef typename _Traits::pointer pointer;

	// 1.1.10 P0：GCC 6.4 bits/stl_iterator.h:773-778 的 default/explicit 构造
	// 带 _GLIBCXX_CONSTEXPR（C++11+ 即 constexpr），使 vector<int>::iterator
	// 为字面类型；转换构造保持非 constexpr（与 GCC 6.4 一致）。
	CXX14_DETAIL_CONSTEXPR __normal_iterator() : _M_current(_Iterator()) {}

	CXX14_DETAIL_CONSTEXPR explicit __normal_iterator(const _Iterator &__i)
		: _M_current(__i)
	{
	}

	// 允许 iterator -> const_iterator 的隐式转换（GCC 同名转换构造）。
	template <typename _Iter>
	__normal_iterator(const __normal_iterator<_Iter, _Container> &__i)
		: _M_current(__i.base())
	{
	}

	reference operator*() const { return *_M_current; }

	pointer operator->() const { return _M_current; }

	__normal_iterator &operator++()
	{
		++_M_current;
		return *this;
	}

	__normal_iterator operator++(int) { return __normal_iterator(_M_current++); }

	__normal_iterator &operator--()
	{
		--_M_current;
		return *this;
	}

	__normal_iterator operator--(int) { return __normal_iterator(_M_current--); }

	reference operator[](difference_type __n) const { return _M_current[__n]; }

	__normal_iterator &operator+=(difference_type __n)
	{
		_M_current += __n;
		return *this;
	}

	__normal_iterator operator+(difference_type __n) const
	{
		return __normal_iterator(_M_current + __n);
	}

	__normal_iterator &operator-=(difference_type __n)
	{
		_M_current -= __n;
		return *this;
	}

	__normal_iterator operator-(difference_type __n) const
	{
		return __normal_iterator(_M_current - __n);
	}

	const _Iterator &base() const { return _M_current; }

	// const_iterator 版：把底层 const 指针改回可写指针（GCC 的 _M_const_cast）。
	__normal_iterator<_Iterator, _Container>
	_M_const_cast() const
	{
		return *this;
	}
};

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator==(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __lhs.base() == __rhs.base();
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator!=(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return !(__lhs == __rhs);
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator<(const __normal_iterator<_IteratorL, _Container> &__lhs,
		  const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __lhs.base() < __rhs.base();
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator>(const __normal_iterator<_IteratorL, _Container> &__lhs,
		  const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __rhs < __lhs;
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator<=(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return !(__rhs < __lhs);
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator>=(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return !(__lhs < __rhs);
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline typename __normal_iterator<_IteratorL, _Container>::difference_type
operator-(const __normal_iterator<_IteratorL, _Container> &__lhs,
		  const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __lhs.base() - __rhs.base();
}

template <typename _Iterator, typename _Container>
inline __normal_iterator<_Iterator, _Container>
operator+(typename __normal_iterator<_Iterator, _Container>::difference_type __n,
		  const __normal_iterator<_Iterator, _Container> &__i)
{
	return __normal_iterator<_Iterator, _Container>(__i.base() + __n);
}

// const_iterator 的 _M_const_cast 需要把 const 指针改为可写指针。
template <typename _Tp, typename _Container>
class __normal_iterator<const _Tp *, _Container>
{
  protected:
	const _Tp *_M_current;

	typedef cxx14::iterator_traits<const _Tp *> _Traits;

  public:
	typedef const _Tp *iterator_type;
	typedef typename _Traits::iterator_category iterator_category;
	typedef typename _Traits::value_type value_type;
	typedef typename _Traits::difference_type difference_type;
	typedef typename _Traits::reference reference;
	typedef typename _Traits::pointer pointer;

	// 1.1.10 P0：与主模板一致，const 指针特化的 default/explicit 构造为
	// constexpr（GCC 6.4 __normal_iterator 单一类模板，const_iterator 同享）。
	CXX14_DETAIL_CONSTEXPR __normal_iterator() : _M_current(0) {}

	CXX14_DETAIL_CONSTEXPR explicit __normal_iterator(const _Tp *__i)
		: _M_current(__i)
	{
	}

	// iterator -> const_iterator 的隐式转换。
	__normal_iterator(const __normal_iterator<_Tp *, _Container> &__i)
		: _M_current(__i.base())
	{
	}

	reference operator*() const { return *_M_current; }
	pointer operator->() const { return _M_current; }

	__normal_iterator &operator++()
	{
		++_M_current;
		return *this;
	}
	__normal_iterator operator++(int)
	{
		return __normal_iterator(_M_current++);
	}
	__normal_iterator &operator--()
	{
		--_M_current;
		return *this;
	}
	__normal_iterator operator--(int)
	{
		return __normal_iterator(_M_current--);
	}
	reference operator[](difference_type __n) const { return _M_current[__n]; }
	__normal_iterator &operator+=(difference_type __n)
	{
		_M_current += __n;
		return *this;
	}
	__normal_iterator operator+(difference_type __n) const
	{
		return __normal_iterator(_M_current + __n);
	}
	__normal_iterator &operator-=(difference_type __n)
	{
		_M_current -= __n;
		return *this;
	}
	__normal_iterator operator-(difference_type __n) const
	{
		return __normal_iterator(_M_current - __n);
	}
	const _Tp *base() const { return _M_current; }

	// 转回 iterator（容器内部 erase/insert 需要）。
	__normal_iterator<_Tp *, _Container> _M_const_cast() const
	{
		return __normal_iterator<_Tp *, _Container>(
			const_cast<_Tp *>(_M_current));
	}
};

// 适配层 7：shrink_to_fit 的通用实现（GCC 用 std::__shrink_to_fit_aux）
// 思路：用移动构造接管本对象存储到临时 vector，再 swap 回来，得到
// size()==capacity() 的紧凑存储。
// GCC 的 __shrink_to_fit_aux 用 __make_move_if_noexcept_iterator 区间构造
// 临时容器再 swap；C++98 用「reserve(size) + 逐元素 move_if_noexcept 追加」
// 复刻同一语义：临时容器容量恰为 size()，异常时原容器不受影响。
template <typename _Vector>
inline bool
__vector_shrink_to_fit(_Vector &__v)
{
	if (__v.capacity() == __v.size())
		return false;
	try
	{
		_Vector __tmp(__v.get_allocator());
		__tmp.reserve(__v.size());
		for (::std::size_t __i = 0; __i < __v.size(); ++__i)
			__tmp.push_back(cxx14::move_if_noexcept(__v[__i]));
		__tmp.swap(__v);
		return true;
	}
	catch (...)
	{
		return false;
	}
}

// 适配层 8：_Bit_type / 位迭代器需要的辅助（stl_bvector.h 原文使用
// std::iterator 基类；C++98 下改为直接给五件套）

} // namespace container
} // namespace detail

// ===================== GCC stl_vector.h 正文（改造）=====================

  /// See bits/stl_deque.h's _Deque_base for an explanation.
  template<typename _Tp, typename _Alloc>
    struct _Vector_base
    {
      typedef typename detail::container::__alloc_rebind<_Alloc, _Tp>::type _Tp_alloc_type;
      typedef typename detail::container::allocator_traits<_Tp_alloc_type>::pointer
       	pointer;

      struct _Vector_impl
      : public _Tp_alloc_type
      {
	pointer _M_start;
	pointer _M_finish;
	pointer _M_end_of_storage;

	_Vector_impl()
	: _Tp_alloc_type(), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	_Vector_impl(_Tp_alloc_type const& __a) CXX14_DETAIL_NOEXCEPT
	: _Tp_alloc_type(__a), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	void _M_swap_data(_Vector_impl& __x) CXX14_DETAIL_NOEXCEPT
	{
	  detail::container::__swap_val(_M_start, __x._M_start);
	  detail::container::__swap_val(_M_finish, __x._M_finish);
	  detail::container::__swap_val(_M_end_of_storage, __x._M_end_of_storage);
	}
      };

    public:
      typedef _Alloc allocator_type;

      _Tp_alloc_type&
      _M_get_Tp_allocator() CXX14_DETAIL_NOEXCEPT
      { return *static_cast<_Tp_alloc_type*>(&this->_M_impl); }

      const _Tp_alloc_type&
      _M_get_Tp_allocator() const CXX14_DETAIL_NOEXCEPT
      { return *static_cast<const _Tp_alloc_type*>(&this->_M_impl); }

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(_M_get_Tp_allocator()); }

      _Vector_base()
      : _M_impl() { }

      _Vector_base(const allocator_type& __a) CXX14_DETAIL_NOEXCEPT
      : _M_impl(__a) { }

      _Vector_base(::std::size_t __n)
      : _M_impl()
      { _M_create_storage(__n); }

      _Vector_base(::std::size_t __n, const allocator_type& __a)
      : _M_impl(__a)
      { _M_create_storage(__n); }

      ~_Vector_base() CXX14_DETAIL_NOEXCEPT
      { _M_deallocate(this->_M_impl._M_start, this->_M_impl._M_end_of_storage
		      - this->_M_impl._M_start); }

    public:
      _Vector_impl _M_impl;

      pointer
      _M_allocate(::std::size_t __n)
      {
	typedef detail::container::allocator_traits<_Tp_alloc_type> _Tr;
	return __n != 0 ? _Tr::allocate(_M_impl, __n) : pointer();
      }

      void
      _M_deallocate(pointer __p, ::std::size_t __n)
      {
	typedef detail::container::allocator_traits<_Tp_alloc_type> _Tr;
	if (__p)
	  _Tr::deallocate(_M_impl, __p, __n);
      }

    private:
      void
      _M_create_storage(::std::size_t __n)
      {
	this->_M_impl._M_start = this->_M_allocate(__n);
	this->_M_impl._M_finish = this->_M_impl._M_start;
	this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __n;
      }
    };

  /**
   *  @brief A standard container which offers fixed time access to
   *  individual elements in any order.
   *
   *  @ingroup sequences
   *
   *  @tparam _Tp  Type of element.
   *  @tparam _Alloc  Allocator type, defaults to allocator<_Tp>.
   *
   *  Meets the requirements of a <a href="tables.html#65">container</a>, a
   *  <a href="tables.html#66">reversible container</a>, and a
   *  <a href="tables.html#67">sequence</a>, including the
   *  <a href="tables.html#68">optional sequence requirements</a> with the
   *  %exception of @c push_front and @c pop_front.
   *
   *  In some terminology a %vector can be described as a dynamic
   *  C-style array, it offers fast and efficient access to individual
   *  elements in any order and saves the user from worrying about
   *  memory and size allocation.  Subscripting ( @c [] ) access is
   *  also provided as with C-style arrays.
  */
  template<typename _Tp, typename _Alloc = detail::container::allocator<_Tp> >
    class vector : protected _Vector_base<_Tp, _Alloc>
    {
      // Concept requirements.
      typedef typename _Alloc::value_type                _Alloc_value_type;

      typedef _Vector_base<_Tp, _Alloc>			 _Base;
      typedef typename _Base::_Tp_alloc_type		 _Tp_alloc_type;
      typedef detail::container::allocator_traits<_Tp_alloc_type>  _Alloc_traits;

    public:
      typedef _Tp					 value_type;
      typedef typename _Base::pointer                    pointer;
      typedef typename _Alloc_traits::const_pointer      const_pointer;
      typedef value_type& reference;
      typedef const value_type& const_reference;
      typedef detail::container::__normal_iterator<pointer, vector> iterator;
      typedef detail::container::__normal_iterator<const_pointer, vector>
      const_iterator;
      typedef cxx14::reverse_iterator<const_iterator>  const_reverse_iterator;
      typedef cxx14::reverse_iterator<iterator>		 reverse_iterator;
      typedef ::std::size_t					 size_type;
      typedef ::std::ptrdiff_t					 difference_type;
      typedef _Alloc                        		 allocator_type;

    protected:
      using _Base::_M_allocate;
      using _Base::_M_deallocate;
      using _Base::_M_impl;
      using _Base::_M_get_Tp_allocator;

    public:
      // [23.2.4.1] construct/copy/destroy
      // (assign() and get_allocator() are also listed in this section)

      /**
       *  @brief  Creates a %vector with no elements.
       */
      vector()
      : _Base() { }

      /**
       *  @brief  Creates a %vector with no elements.
       *  @param  __a  An allocator object.
       */
      explicit
      vector(const allocator_type& __a) CXX14_DETAIL_NOEXCEPT
      : _Base(__a) { }
      // ---- cxx14 适配：C++14 新增的接口（GCC 原文属 C++11 新增块）----

      /** @brief 构造 n 个值初始化的元素（GCC 6.4 C++11 接口的 C++98 改造）。 */
      explicit
      vector(size_type __n)
      : _Base(__n)
      { _M_default_initialize(__n); }

      // 与 GCC 6.4 C++14 分支一致：`explicit vector(size_type, const allocator_type&
      // = allocator_type())`（本库把带默认 allocator 的单参形态拆成上面的
      // `explicit vector(size_type)` 与本重载；两者都必须 explicit —— 否则
      // copy-list-init `vector<int> v = {3, alloc}` 会隐式选中本重载，而 C++14 拒绝）。
      explicit
      vector(size_type __n, const allocator_type& __a)
      : _Base(__n, __a)
      { _M_default_initialize(__n); }

      /** @brief 分配器扩展拷贝构造（GCC 6.4 C++11 接口）。 */
      vector(const vector& __x, const allocator_type& __a)
      : _Base(__x.size(), __a)
      {
	this->_M_impl._M_finish =
	  detail::container::__uninitialized_copy_a(__x.begin(), __x.end(),
						   this->_M_impl._M_start,
						   _M_get_Tp_allocator());
      }

      /** @brief 移动构造（C++14 vector(vector&&) 的 tag 形态：窃取存储）。 */
      vector(const cxx14::tag<vector>& __x) CXX14_DETAIL_NOEXCEPT
      : _Base(__x.get()._M_get_Tp_allocator())
      {
	this->_M_impl._M_swap_data(__x.get()._M_impl);
      }

      /** @brief 分配器扩展移动构造（C++14
       *  vector(vector&&, const allocator_type&) 的 tag 形态）。
       *
       *  C++14 [vector.cons] 语义：allocator 相等 → O(1) 窃取源存储（源变
       *  空）；allocator 不等 → 用**传入的** `__a` 分配新存储并把源元素
       *  逐个 move_if_noexcept 过去，随后清空源（各自正确释放，禁止跨
       *  allocator deallocate 的 UB）。判据是运行期 allocator 相等性，
       *  不是编译期 is_always_equal 近似。 */
      vector(const cxx14::tag<vector>& __x, const allocator_type& __a)
      : _Base(__a)
      {
	if (this->_M_get_Tp_allocator()
	    == __x.get()._M_get_Tp_allocator())
	  this->_M_impl._M_swap_data(__x.get()._M_impl);
	else
	  {
	    const size_type __n = __x.get().size();
	    pointer __tmp = this->_M_allocate(__n);
	    pointer __tmp_finish;
	    try
	      {
		__tmp_finish
		  = detail::container::__uninitialized_move_if_noexcept_a(
		      __x.get().begin(), __x.get().end(), __tmp,
		      this->_M_get_Tp_allocator());
	      }
	    catch (...)
	      {
		// 新存储里的元素已由 helper 销毁，这里只释放存储；本对象的
		// `_M_impl` 尚未写入，_Vector_base 的析构不会二次释放。
		this->_M_deallocate(__tmp, __n);
		throw;
	      }
	    this->_M_impl._M_start = __tmp;
	    this->_M_impl._M_finish = __tmp_finish;
	    this->_M_impl._M_end_of_storage = __tmp + __n;
	    __x.get().clear();
	  }
      }

      /** @brief 移动赋值（C++14 operator=(vector&&) 的 tag 形态）。
       *  C++14 语义：`__move_storage = POCMA || is_always_equal`。
       *  本库分配器简化契约下 POCMA/is_always_equal 为不传播/不恒等近似
       *  （恒 false / is_empty），故按运行期 allocator 相等性分派：
       *  相等 → O(1) 窃取存储；不等 → 逐元素 move_if_noexcept 到**自身
       *  allocator** 的新存储并清空源（各自正确释放，避免跨 allocator
       *  deallocate 的 UB）。 */
      vector&
      operator=(const cxx14::tag<vector>& __x)
      {
	if (this != &__x.get())
	  {
	    if (this->_M_get_Tp_allocator()
		== __x.get()._M_get_Tp_allocator())
	      {
		_M_erase_at_end(this->_M_impl._M_start);
		_M_deallocate(this->_M_impl._M_start,
			      this->_M_impl._M_end_of_storage
			      - this->_M_impl._M_start);
		this->_M_impl._M_start = 0;
		this->_M_impl._M_finish = 0;
		this->_M_impl._M_end_of_storage = 0;
		this->_M_impl._M_swap_data(__x.get()._M_impl);
	      }
	    else
	      {
		_M_erase_at_end(this->_M_impl._M_start);
		this->reserve(__x.get().size());
		for (iterator __i = __x.get().begin();
		     __i != __x.get().end(); ++__i)
		  this->push_back(cxx14::move_if_noexcept(*__i));
		__x.get().clear();
	      }
	  }
	return *this;
      }

    protected:
      // emplace 慢路径的“就地构造器”（0~8 元定长）。
      //
      // GCC 6.4 的变参 emplace_back 慢路径把 std::forward 后的实参直接交给
      // _M_emplace_back_aux/_M_insert_aux 在目标位置就地构造；C++98 没有变参
      // 模板，这里用一组“构造器”对象携带定长实参，扩容 helper 在新存储上
      // 调用它，等价于把实参原样转发给 allocator_traits::construct。
      struct _Emplace_ctor0
      {
	vector *_M_v;
	explicit _Emplace_ctor0(vector *__v) : _M_v(__v) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p); }
      };
      template <typename _A1>
      struct _Emplace_ctor1
      {
	vector *_M_v;
	_A1 _M_a1;
	_Emplace_ctor1(vector *__v, _A1 __a1) : _M_v(__v), _M_a1(__a1) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1); }
      };
      template <typename _A1, typename _A2>
      struct _Emplace_ctor2
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_Emplace_ctor2(vector *__v, _A1 __a1, _A2 __a2)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2); }
      };
      template <typename _A1, typename _A2, typename _A3>
      struct _Emplace_ctor3
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_Emplace_ctor3(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3); }
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4>
      struct _Emplace_ctor4
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_Emplace_ctor4(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5>
      struct _Emplace_ctor5
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_Emplace_ctor5(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6>
      struct _Emplace_ctor6
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_A6 _M_a6;
	_Emplace_ctor6(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5,
		       _A6 __a6)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5), _M_a6(__a6) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5, _M_a6);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7>
      struct _Emplace_ctor7
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_A6 _M_a6;
	_A7 _M_a7;
	_Emplace_ctor7(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5,
		       _A6 __a6, _A7 __a7)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5, _M_a6, _M_a7);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7, typename _A8>
      struct _Emplace_ctor8
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_A6 _M_a6;
	_A7 _M_a7;
	_A8 _M_a8;
	_Emplace_ctor8(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5,
		       _A6 __a6, _A7 __a7, _A8 __a8)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5), _M_a6(__a6), _M_a7(__a7), _M_a8(__a8) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5, _M_a6, _M_a7, _M_a8);
	}
      };
      // tag 超转载体的构造器（push_back(tag) 的扩容路径）。
      struct _Emplace_ctor_tag
      {
	vector *_M_v;
	const cxx14::tag<value_type> &_M_x;
	_Emplace_ctor_tag(vector *__v, const cxx14::tag<value_type> &__x)
	: _M_v(__v), _M_x(__x) { }
	void operator()(pointer __p) const
	{
	  detail::container::__vector_construct_tag<_Tp_alloc_type>(
	      _M_v->_M_impl, __p, _M_x);
	}
      };

    public:
      /** @brief 追加一个 tag 标记的右值（C++14 push_back(value_type&&) 改造）。 */
      void
      push_back(const cxx14::tag<value_type>& __x)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    detail::container::__vector_construct_tag<_Tp_alloc_type>(
		this->_M_impl, this->_M_impl._M_finish, __x);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor_tag(this, __x));
      }

      /** @brief 默认构造尾插（C++14 emplace_back 的 0 元形态）。 */
      void
      emplace_back()
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor0(this));
      }

      /** @brief emplace_back 的定长重载（0~8 元，利用 variadic::construct）。
       *  容量充足时在 finish 处就地构造（0 次元素自身拷贝，与 C++14
       *  std 一致）；容量不足时由 _M_emplace_back_aux_ctor 在新存储上就地
       *  构造新元素，也不再“先构造临时对象再 move_if_noexcept 迁入”。 */
      template <typename _A1>
      void emplace_back(const _A1& __a1)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor1<const _A1&>(this, __a1));
      }
      template <typename _A1, typename _A2>
      void emplace_back(const _A1& __a1, const _A2& __a2)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor2<const _A1&, const _A2&>(this, __a1, __a2));
      }
      template <typename _A1, typename _A2, typename _A3>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor3<const _A1&, const _A2&, const _A3&>(this, __a1, __a2, __a3));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor4<const _A1&, const _A2&, const _A3&, const _A4&>(this, __a1, __a2, __a3, __a4));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor5<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&>(this, __a1, __a2, __a3,
						      __a4, __a5));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor6<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&>(
		  this, __a1, __a2, __a3, __a4, __a5, __a6));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5, const _A6& __a6,
			const _A7& __a7)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor7<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&>(
		  this, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7, typename _A8>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5, const _A6& __a6,
			const _A7& __a7, const _A8& __a8)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7,
				     __a8);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor8<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&, const _A8&>(
		  this, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
      }


      // ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
      // 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
      // 左值引用原样交给元素构造（快路径/扩容路径都不额外拷贝）；const 左值/
      // 临时量仍走 const& 档。
      template <typename _A1>
      void emplace_back(_A1& __a1)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor1<_A1&>(this, __a1));
      }

      template <typename _A1, typename _A2>
      void emplace_back(_A1& __a1, _A2& __a2)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor2<_A1&, _A2&>(this, __a1, __a2));
      }

      template <typename _A1, typename _A2, typename _A3>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor3<_A1&, _A2&, _A3&>(this, __a1, __a2, __a3));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor4<_A1&, _A2&, _A3&, _A4&>(this, __a1, __a2, __a3, __a4));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor5<_A1&, _A2&, _A3&, _A4&, _A5&>(this, __a1, __a2, __a3, __a4, __a5));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor6<_A1&, _A2&, _A3&, _A4&, _A5&, _A6&>(this, __a1, __a2, __a3, __a4, __a5, __a6));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor7<_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&>(this, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor8<_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&>(this, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
      }

      template <typename _A1>
      iterator emplace(const_iterator __position, _A1& __a1)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1);
	else
	  {
	    _Tp __tmp(__a1);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2);
	else
	  {
	    _Tp __tmp(__a1, __a2);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      /** @brief emplace 的定长重载（0~8 元，返回指向新元素的迭代器）。
       *  末尾位置复用 emplace_back 的就地构造（快路径 0 次元素拷贝，
       *  扩容路径由构造器直接在新存储构造）。中间位置按 GCC 6.4 变参
       *  _M_insert_aux 的语义：先用实参构造一个临时对象，再按
       *  move_if_noexcept 分派逆序搬移 + 赋值（tag 类型走移动，无 tag 移动
       *  入口的类型退化为拷贝）。 */
      iterator
      emplace(const_iterator __position)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back();
	else
	  {
	    _Tp __tmp = _Tp();
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1>
      iterator emplace(const_iterator __position, const _A1& __a1)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1);
	else
	  {
	    _Tp __tmp(__a1);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2);
	else
	  {
	    _Tp __tmp(__a1, __a2);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,
		       const _A6& __a6)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,
		       const _A6& __a6, const _A7& __a7)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7, typename _A8>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,
		       const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }


      /** @brief C++14 resize(size_type)（值初始化新增元素）。 */
      void
      resize(size_type __new_size)
      {
	if (__new_size > size())
	  _M_default_append(__new_size - size());
	else if (__new_size < size())
	  _M_erase_at_end(this->_M_impl._M_start + __new_size);
      }

      // ---- C++98 iterator 形参的 insert（GCC 原文签名）+ C++14 tag 载体 ----

      /** @brief C++14 insert(iterator, value_type&&) 的 C++98 载体形态。
       *  C++98 的 insert(iterator, const value_type&) 与
       *  C++14 的 insert(const_iterator, const tag<value_type>&) 对
       *  (iterator, tag<T>) 实参各胜一项 -> 二义；补一个精确实参重载。 */
      iterator
      insert(iterator __position, const cxx14::tag<value_type>& __x)
      { return insert(const_iterator(__position), __x); }

      // ---- const_iterator 形态的 insert/erase（C++14 签名）----

      iterator
      insert(const_iterator __position, const value_type& __x)
      { return insert(__position._M_const_cast(), __x); }

      iterator
      insert(const_iterator __position, const cxx14::tag<value_type>& __x);

      /** C++14 insert(const_iterator, size_type, const value_type&)：
          返回指向首个插入元素的迭代器（C++11 起语义）。 */
      iterator
      insert(const_iterator __position, size_type __n, const value_type& __x)
      { return insert(__position._M_const_cast(), __n, __x); }

      /** C++14 insert(const_iterator, first, last)：返回指向首个插入元素的
          迭代器。 */
      template <typename _InputIterator>
      iterator
      insert(const_iterator __position, _InputIterator __first,
	     _InputIterator __last)
      { return insert(__position._M_const_cast(), __first, __last); }

      iterator
      erase(const_iterator __position)
      { return _M_erase(__position._M_const_cast()); }

      iterator
      erase(const_iterator __first, const_iterator __last)
      { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

      /**
       *  @brief  Creates a %vector with copies of an exemplar element.
       *  @param  __n  The number of elements to initially create.
       *  @param  __value  An element to copy.
       *  @param  __a  An allocator.
       *
       *  This constructor fills the %vector with @a __n copies of @a __value.
       */
      // 非 explicit：C++14 标准 [vector.cons] 与 GCC 6.4 C++14 分支的
      // `vector(size_type, const value_type&, const allocator_type& = ...)`
      // 均为非 explicit（GCC 仅 C++98 分支标 explicit）。单参 `vector(n)` 的
      // 拒绝由上面的 `explicit vector(size_type)` 负责；本重载带必需的第二参
      // value，不会成为单参隐式转换。显式标 explicit 会把 C++14 合法的
      // `vector<T> v = {n, value, alloc}`（及 vector<bool> 同形）误拒。
      vector(size_type __n, const value_type& __value,
	     const allocator_type& __a = allocator_type())
      : _Base(__n, __a)
      { _M_fill_initialize(__n, __value); }

      /**
       *  @brief  %Vector copy constructor.
       *  @param  __x  A %vector of identical element and allocator types.
       *
       *  The newly-created %vector uses a copy of the allocation
       *  object used by @a __x.  All the elements of @a __x are copied,
       *  but any extra memory in
       *  @a __x (for fast expansion) will not be copied.
       */
      vector(const vector& __x)
      : _Base(__x.size(),
        detail::container::allocator_traits<_Tp_alloc_type>::select_on_container_copy_construction(__x._M_get_Tp_allocator()))
      { this->_M_impl._M_finish =
	  detail::container::__uninitialized_copy_a(__x.begin(), __x.end(),
				      this->_M_impl._M_start,
				      _M_get_Tp_allocator());
      }

      /**
       *  @brief  Builds a %vector from a range.
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @param  __a  An allocator.
       *
       *  Create a %vector consisting of copies of the elements from
       *  [first,last).
       *
       *  If the iterators are forward, bidirectional, or
       *  random-access, then this will call the elements' copy
       *  constructor N times (where N is distance(first,last)) and do
       *  no memory reallocation.  But if only input iterators are
       *  used, then this will do at most 2N calls to the copy
       *  constructor, and logN memory reallocations.
       */
      template<typename _InputIterator>
        vector(_InputIterator __first, _InputIterator __last,
	       const allocator_type& __a = allocator_type())
	: _Base(__a)
        {
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	  _M_initialize_dispatch(__first, __last, _Integral());
	}

      /**
       *  The dtor only erases the elements, and note that if the
       *  elements themselves are pointers, the pointed-to memory is
       *  not touched in any way.  Managing the pointer is the user's
       *  responsibility.
       */
      ~vector() CXX14_DETAIL_NOEXCEPT
      { detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
		      _M_get_Tp_allocator()); }

      /**
       *  @brief  %Vector assignment operator.
       *  @param  __x  A %vector of identical element and allocator types.
       *
       *  All the elements of @a __x are copied, but any extra memory in
       *  @a __x (for fast expansion) will not be copied.  Unlike the
       *  copy constructor, the allocator object is not copied.
       */
      vector&
      operator=(const vector& __x);

      /**
       *  @brief  Assigns a given value to a %vector.
       *  @param  __n  Number of elements to be assigned.
       *  @param  __val  Value to be assigned.
       *
       *  This function fills a %vector with @a __n copies of the given
       *  value.  Note that the assignment completely changes the
       *  %vector and that the resulting %vector's size is the same as
       *  the number of elements assigned.  Old data may be lost.
       */
      void
      assign(size_type __n, const value_type& __val)
      { _M_fill_assign(__n, __val); }

      /**
       *  @brief  Assigns a range to a %vector.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *
       *  This function fills a %vector with copies of the elements in the
       *  range [__first,__last).
       *
       *  Note that the assignment completely changes the %vector and
       *  that the resulting %vector's size is the same as the number
       *  of elements assigned.  Old data may be lost.
       */
      template<typename _InputIterator>
        void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	  _M_assign_dispatch(__first, __last, _Integral());
	}

      /// Get a copy of the memory allocation object.
      using _Base::get_allocator;

      // iterators
      /**
       *  Returns a read/write iterator that points to the first
       *  element in the %vector.  Iteration is done in ordinary
       *  element order.
       */
      iterator
      begin() CXX14_DETAIL_NOEXCEPT
      { return iterator(this->_M_impl._M_start); }

      /**
       *  Returns a read-only (constant) iterator that points to the
       *  first element in the %vector.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_start); }

      /**
       *  Returns a read/write iterator that points one past the last
       *  element in the %vector.  Iteration is done in ordinary
       *  element order.
       */
      iterator
      end() CXX14_DETAIL_NOEXCEPT
      { return iterator(this->_M_impl._M_finish); }

      /**
       *  Returns a read-only (constant) iterator that points one past
       *  the last element in the %vector.  Iteration is done in
       *  ordinary element order.
       */
      const_iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_finish); }

      /**
       *  Returns a read/write reverse iterator that points to the
       *  last element in the %vector.  Iteration is done in reverse
       *  element order.
       */
      reverse_iterator
      rbegin() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(end()); }

      /**
       *  Returns a read-only (constant) reverse iterator that points
       *  to the last element in the %vector.  Iteration is done in
       *  reverse element order.
       */
      const_reverse_iterator
      rbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(end()); }

      /**
       *  Returns a read/write reverse iterator that points to one
       *  before the first element in the %vector.  Iteration is done
       *  in reverse element order.
       */
      reverse_iterator
      rend() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(begin()); }

      /**
       *  Returns a read-only (constant) reverse iterator that points
       *  to one before the first element in the %vector.  Iteration
       *  is done in reverse element order.
       */
      const_reverse_iterator
      rend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(begin()); }

      /**
       *  Returns a read-only (constant) iterator that points to the
       *  first element in the %vector.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      cbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_start); }

      /**
       *  Returns a read-only (constant) iterator that points one past
       *  the last element in the %vector.  Iteration is done in
       *  ordinary element order.
       */
      const_iterator
      cend() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_finish); }

      /**
       *  Returns a read-only (constant) reverse iterator that points
       *  to the last element in the %vector.  Iteration is done in
       *  reverse element order.
       */
      const_reverse_iterator
      crbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(end()); }

      /**
       *  Returns a read-only (constant) reverse iterator that points
       *  to one before the first element in the %vector.  Iteration
       *  is done in reverse element order.
       */
      const_reverse_iterator
      crend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(begin()); }

      // [23.2.4.2] capacity
      /**  Returns the number of elements in the %vector.  */
      size_type
      size() const CXX14_DETAIL_NOEXCEPT
      { return size_type(this->_M_impl._M_finish - this->_M_impl._M_start); }

      /**  Returns the size() of the largest possible %vector.  */
      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _Alloc_traits::max_size(_M_get_Tp_allocator()); }

      /**
       *  @brief  Resizes the %vector to the specified number of elements.
       *  @param  __new_size  Number of elements the %vector should contain.
       *  @param  __x  Data with which new elements should be populated.
       *
       *  This function will %resize the %vector to the specified
       *  number of elements.  If the number is smaller than the
       *  %vector's current size the %vector is truncated, otherwise
       *  the %vector is extended and new elements are populated with
       *  given data.
       */
      void
      resize(size_type __new_size, const value_type& __x)
      {
	if (__new_size > size())
	  insert(end(), __new_size - size(), __x);
	else if (__new_size < size())
	  _M_erase_at_end(this->_M_impl._M_start + __new_size);
      }

      /**  A non-binding request to reduce capacity() to size().  */
      void
      shrink_to_fit()
      { _M_shrink_to_fit(); }

      /**
       *  Returns the total number of elements that the %vector can
       *  hold before needing to allocate more memory.
       */
      size_type
      capacity() const CXX14_DETAIL_NOEXCEPT
      { return size_type(this->_M_impl._M_end_of_storage
			 - this->_M_impl._M_start); }

      /**
       *  Returns true if the %vector is empty.  (Thus begin() would
       *  equal end().)
       */
      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return begin() == end(); }

      /**
       *  @brief  Attempt to preallocate enough memory for specified number of
       *          elements.
       *  @param  __n  Number of elements required.
       *  @throw  std::length_error  If @a n exceeds @c max_size().
       *
       *  This function attempts to reserve enough memory for the
       *  %vector to hold the specified number of elements.  If the
       *  number requested is more than max_size(), length_error is
       *  thrown.
       *
       *  The advantage of this function is that if optimal code is a
       *  necessity and the user can determine the number of elements
       *  that will be required, the user can reserve the memory in
       *  %advance, and thus prevent a possible reallocation of memory
       *  and copying of %vector data.
       */
      void
      reserve(size_type __n);

      // element access
      /**
       *  @brief  Subscript access to the data contained in the %vector.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read/write reference to data.
       *
       *  This operator allows for easy, array-style, data access.
       *  Note that data access with this operator is unchecked and
       *  out_of_range lookups are not defined. (For checked lookups
       *  see at().)
       */
      reference
      operator[](size_type __n) CXX14_DETAIL_NOEXCEPT
      { return *(this->_M_impl._M_start + __n); }

      /**
       *  @brief  Subscript access to the data contained in the %vector.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read-only (constant) reference to data.
       *
       *  This operator allows for easy, array-style, data access.
       *  Note that data access with this operator is unchecked and
       *  out_of_range lookups are not defined. (For checked lookups
       *  see at().)
       */
      const_reference
      operator[](size_type __n) const CXX14_DETAIL_NOEXCEPT
      { return *(this->_M_impl._M_start + __n); }

    protected:
      /// Safety check used only from at().
      void
      _M_range_check(size_type __n) const
      {
	if (__n >= this->size())
	  detail::container::__throw_out_of_range("vector range check");
      }

    public:
      /**
       *  @brief  Provides access to the data contained in the %vector.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read/write reference to data.
       *  @throw  std::out_of_range  If @a __n is an invalid index.
       *
       *  This function provides for safer data access.  The parameter
       *  is first checked that it is in the range of the vector.  The
       *  function throws out_of_range if the check fails.
       */
      reference
      at(size_type __n)
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      /**
       *  @brief  Provides access to the data contained in the %vector.
       *  @param __n The index of the element for which data should be
       *  accessed.
       *  @return  Read-only (constant) reference to data.
       *  @throw  std::out_of_range  If @a __n is an invalid index.
       *
       *  This function provides for safer data access.  The parameter
       *  is first checked that it is in the range of the vector.  The
       *  function throws out_of_range if the check fails.
       */
      const_reference
      at(size_type __n) const
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      /**
       *  Returns a read/write reference to the data at the first
       *  element of the %vector.
       */
      reference
      front() CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      /**
       *  Returns a read-only (constant) reference to the data at the first
       *  element of the %vector.
       */
      const_reference
      front() const CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      /**
       *  Returns a read/write reference to the data at the last
       *  element of the %vector.
       */
      reference
      back() CXX14_DETAIL_NOEXCEPT
      { return *(end() - 1); }

      /**
       *  Returns a read-only (constant) reference to the data at the
       *  last element of the %vector.
       */
      const_reference
      back() const CXX14_DETAIL_NOEXCEPT
      { return *(end() - 1); }

      // LWG 缺陷
      // DR 464. Suggestion for new member functions in standard containers.
      // data access
      /**
       *   Returns a pointer such that [data(), data() + size()) is a valid
       *   range.  For a non-empty %vector, data() == &front().
       */
      pointer
      data() CXX14_DETAIL_NOEXCEPT
      { return _M_data_ptr(this->_M_impl._M_start); }

      const_pointer
      data() const CXX14_DETAIL_NOEXCEPT
      { return _M_data_ptr(this->_M_impl._M_start); }

      // [23.2.4.3] modifiers
      /**
       *  @brief  Add data to the end of the %vector.
       *  @param  __x  Data to be added.
       *
       *  This is a typical stack operation.  The function creates an
       *  element at the end of the %vector and assigns the given data
       *  to it.  Due to the nature of a %vector this operation can be
       *  done in constant time if the %vector has preallocated space
       *  available.
       */
      void
      push_back(const value_type& __x)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
	                             __x);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_insert_aux(end(), __x);
      }

      /**
       *  @brief  Removes last element.
       *
       *  This is a typical stack operation. It shrinks the %vector by one.
       *
       *  Note that no data is returned, and if the last element's
       *  data is needed, it should be retrieved before pop_back() is
       *  called.
       */
      void
      pop_back() CXX14_DETAIL_NOEXCEPT
      {
	--this->_M_impl._M_finish;
	_Alloc_traits::destroy(this->_M_impl, this->_M_impl._M_finish);
      }

      /**
       *  @brief  Inserts given value into %vector before specified iterator.
       *  @param  __position  An iterator into the %vector.
       *  @param  __x  Data to be inserted.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert a copy of the given value before
       *  the specified location.  Note that this kind of operation
       *  could be expensive for a %vector and if it is frequently
       *  used the user should consider using std::list.
       */
      iterator
      insert(iterator __position, const value_type& __x);

      /**
       *  @brief  Inserts a number of copies of given data into the %vector.
       *  @param  __position  An iterator into the %vector.
       *  @param  __n  Number of elements to be inserted.
       *  @param  __x  Data to be inserted.
       *
       *  This function will insert a specified number of copies of
       *  the given data before the location specified by @a position.
       *
       *  Note that this kind of operation could be expensive for a
       *  %vector and if it is frequently used the user should
       *  consider using std::list.
       */
      iterator
      insert(iterator __position, size_type __n, const value_type& __x)
      {
	// C++11 起：insert(p,n,x) 返回指向首个插入元素的迭代器。
	size_type __offset = __position - begin();
	_M_fill_insert(__position, __n, __x);
	return begin() + __offset;
      }

      /**
       *  @brief  Inserts a range into the %vector.
       *  @param  __position  An iterator into the %vector.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *
       *  This function will insert copies of the data in the range
       *  [__first,__last) into the %vector before the location specified
       *  by @a pos.
       *
       *  Note that this kind of operation could be expensive for a
       *  %vector and if it is frequently used the user should
       *  consider using std::list.
       */
      template<typename _InputIterator>
        iterator
        insert(iterator __position, _InputIterator __first,
	       _InputIterator __last)
        {
	  // C++11 起：insert(p,first,last) 返回指向首个插入元素的迭代器。
	  size_type __offset = __position - begin();
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	  _M_insert_dispatch(__position, __first, __last, _Integral());
	  return begin() + __offset;
	}

      /**
       *  @brief  Remove element at given position.
       *  @param  __position  Iterator pointing to element to be erased.
       *  @return  An iterator pointing to the next element (or end()).
       *
       *  This function will erase the element at the given position and thus
       *  shorten the %vector by one.
       *
       *  Note This operation could be expensive and if it is
       *  frequently used the user should consider using std::list.
       *  The user is also cautioned that this function only erases
       *  the element, and that if the element is itself a pointer,
       *  the pointed-to memory is not touched in any way.  Managing
       *  the pointer is the user's responsibility.
       */
      iterator
      erase(iterator __position)
      { return _M_erase(__position); }

      /**
       *  @brief  Remove a range of elements.
       *  @param  __first  Iterator pointing to the first element to be erased.
       *  @param  __last  Iterator pointing to one past the last element to be
       *                  erased.
       *  @return  An iterator pointing to the element pointed to by @a __last
       *           prior to erasing (or end()).
       *
       *  This function will erase the elements in the range
       *  [__first,__last) and shorten the %vector accordingly.
       *
       *  Note This operation could be expensive and if it is
       *  frequently used the user should consider using std::list.
       *  The user is also cautioned that this function only erases
       *  the elements, and that if the elements themselves are
       *  pointers, the pointed-to memory is not touched in any way.
       *  Managing the pointer is the user's responsibility.
       */
      iterator
      erase(iterator __first, iterator __last)
      { return _M_erase(__first, __last); }

      /**
       *  @brief  Swaps data with another %vector.
       *  @param  __x  A %vector of the same element and allocator types.
       *
       *  This exchanges the elements between two vectors in constant time.
       *  (Three pointers, so it should be quite fast.)
       *  Note that the global std::swap() function is specialized such that
       *  std::swap(v1,v2) will feed to this function.
       */
      void
      swap(vector& __x) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_impl._M_swap_data(__x._M_impl);
	// C++14 _Alloc_traits::_S_on_swap：POC-SW=true 时交换分配器实例
	// （分配器交换按标准不抛，故本函数维持 CXX14_DETAIL_NOEXCEPT）。
	detail::container::__alloc_on_swap(this->_M_get_Tp_allocator(),
					   __x._M_get_Tp_allocator());
      }

      /**
       *  Erases all the elements.  Note that this function only erases the
       *  elements, and that if the elements themselves are pointers, the
       *  pointed-to memory is not touched in any way.  Managing the pointer is
       *  the user's responsibility.
       */
      void
      clear() CXX14_DETAIL_NOEXCEPT
      { _M_erase_at_end(this->_M_impl._M_start); }

    protected:
      /**
       *  Memory expansion handler.  Uses the member allocation function to
       *  obtain @a n bytes of memory, and then copies [first,last) into it.
       */
      template<typename _ForwardIterator>
        pointer
        _M_allocate_and_copy(size_type __n,
			     _ForwardIterator __first, _ForwardIterator __last)
        {
	  pointer __result = this->_M_allocate(__n);
	  try
	    {
	      detail::container::__uninitialized_copy_a(__first, __last, __result,
					  _M_get_Tp_allocator());
	      return __result;
	    }
	  catch(...)
	    {
	      _M_deallocate(__result, __n);
	      throw;
	    }
	}

      // Internal constructor functions follow.

      // Called by the range constructor to implement [23.1.1]/9

      // LWG 缺陷
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_initialize_dispatch(_Integer __n, _Integer __value, cxx14::true_type)
        {
	  this->_M_impl._M_start = _M_allocate(static_cast<size_type>(__n));
	  this->_M_impl._M_end_of_storage =
	    this->_M_impl._M_start + static_cast<size_type>(__n);
	  _M_fill_initialize(static_cast<size_type>(__n), __value);
	}

      // Called by the range constructor to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			       cxx14::false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_range_initialize(__first, __last, _IterCategory());
	}

      // Called by the second initialize_dispatch above
      template<typename _InputIterator>
        void
        _M_range_initialize(_InputIterator __first,
			    _InputIterator __last, cxx14::input_iterator_tag)
        {
	  for (; __first != __last; ++__first)
	    push_back(*__first);
	}

      // Called by the second initialize_dispatch above
      template<typename _ForwardIterator>
        void
        _M_range_initialize(_ForwardIterator __first,
			    _ForwardIterator __last, cxx14::forward_iterator_tag)
        {
	  const size_type __n = cxx14::distance(__first, __last);
	  this->_M_impl._M_start = this->_M_allocate(__n);
	  this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __n;
	  this->_M_impl._M_finish =
	    detail::container::__uninitialized_copy_a(__first, __last,
					this->_M_impl._M_start,
					_M_get_Tp_allocator());
	}

      // Called by the first initialize_dispatch above and by the
      // vector(n,value,a) constructor.
      void
      _M_fill_initialize(size_type __n, const value_type& __value)
      {
	this->_M_impl._M_finish =
	  detail::container::__uninitialized_fill_n_a(this->_M_impl._M_start, __n, __value,
					_M_get_Tp_allocator());
      }

      // Called by the vector(n) constructor.
      void
      _M_default_initialize(size_type __n)
      {
	this->_M_impl._M_finish =
	  detail::container::__uninitialized_default_n_a(this->_M_impl._M_start, __n,
					   _M_get_Tp_allocator());
      }

      // Internal assign functions follow.  The *_aux functions do the actual
      // assignment work for the range versions.

      // Called by the range assign to implement [23.1.1]/9

      // LWG 缺陷
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_assign_dispatch(_Integer __n, _Integer __val, cxx14::true_type)
        { _M_fill_assign(__n, __val); }

      // Called by the range assign to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			   cxx14::false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_assign_aux(__first, __last, _IterCategory());
	}

      // Called by the second assign_dispatch above
      template<typename _InputIterator>
        void
        _M_assign_aux(_InputIterator __first, _InputIterator __last,
		      cxx14::input_iterator_tag);

      // Called by the second assign_dispatch above
      template<typename _ForwardIterator>
        void
        _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		      cxx14::forward_iterator_tag);

      // Called by assign(n,t), and the range assign when it turns out
      // to be the same thing.
      void
      _M_fill_assign(size_type __n, const value_type& __val);

      // Internal insert functions follow.

      // Called by the range insert to implement [23.1.1]/9

      // LWG 缺陷
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_insert_dispatch(iterator __pos, _Integer __n, _Integer __val,
			   cxx14::true_type)
        { _M_fill_insert(__pos, __n, __val); }

      // Called by the range insert to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_insert_dispatch(iterator __pos, _InputIterator __first,
			   _InputIterator __last, cxx14::false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_range_insert(__pos, __first, __last, _IterCategory());
	}

      // Called by the second insert_dispatch above
      template<typename _InputIterator>
        void
        _M_range_insert(iterator __pos, _InputIterator __first,
			_InputIterator __last, cxx14::input_iterator_tag);

      // Called by the second insert_dispatch above
      template<typename _ForwardIterator>
        void
        _M_range_insert(iterator __pos, _ForwardIterator __first,
			_ForwardIterator __last, cxx14::forward_iterator_tag);

      // Called by insert(p,n,x), and the range insert when it turns out to be
      // the same thing.
      void
      _M_fill_insert(iterator __pos, size_type __n, const value_type& __x);

      // Called by resize(n).
      void
      _M_default_append(size_type __n);

      bool
      _M_shrink_to_fit();
      template <typename _Arg>
      void _M_insert_aux_arg(iterator __position, const _Arg& __arg);

      // _M_insert_aux_arg 的原地插入（有备容量）分支：按是否需要先把新值
      // 构造到临时对象分派（见 __vector_insert_arg_needs_temp）。
      template <typename _Arg>
      void _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
				   cxx14::false_type);

      template <typename _Arg>
      void _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
				   cxx14::true_type);

      // emplace_back 的扩容路径（_Ctor 携带定长实参，在新存储上就地
      // 构造新元素）。
      template <typename _Ctor>
      void _M_emplace_back_aux_ctor(const _Ctor& __ctor);

      // Called by insert(p,x)
      void
      _M_insert_aux(iterator __position, const value_type& __x);

      // 两个插入入口（_M_insert_aux / _M_insert_aux_arg）共用
      // 扩容-搬移-回滚与原地腾位 helper；差异只保留“构造/赋值新元素”。
      template<typename _Arg>
      void
      _M_realloc_insert(iterator __position, const _Arg& __arg);

      void
      _M_insert_aux_grow_one();

      void
      _M_insert_aux_shift_right(iterator __position);

      // Called by the latter.
      size_type
      _M_check_len(size_type __n, const char* __s) const
      {
	if (max_size() - size() < __n)
	  detail::container::__throw_length_error((__s));

	const size_type __len = size() + (cxx14::max)(size(), __n);
	return (__len < size() || __len > max_size()) ? max_size() : __len;
      }

      // Internal erase functions follow.

      // Called by erase(q1,q2), clear(), resize(), _M_fill_assign,
      // _M_assign_aux.
      void
      _M_erase_at_end(pointer __pos) CXX14_DETAIL_NOEXCEPT
      {
	detail::container::__vector_destroy(__pos, this->_M_impl._M_finish, _M_get_Tp_allocator());
	this->_M_impl._M_finish = __pos;
      }

      iterator
      _M_erase(iterator __position);

      iterator
      _M_erase(iterator __first, iterator __last);

      template<typename _Ptr>
	_Ptr
	_M_data_ptr(_Ptr __ptr) const
	{ return __ptr; }
    };

  /**
   *  @brief  Vector equality comparison.
   *  @param  __x  A %vector.
   *  @param  __y  A %vector of the same type as @a __x.
   *  @return  True iff the size and elements of the vectors are equal.
   *
   *  This is an equivalence relation.  It is linear in the size of the
   *  vectors.  Vectors are considered equivalent if their sizes are equal,
   *  and if corresponding elements compare equal.
  */
  template<typename _Tp, typename _Alloc>
    inline bool
    operator==(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return (__x.size() == __y.size()
	      && cxx14::equal(__x.begin(), __x.end(), __y.begin())); }

  /**
   *  @brief  Vector ordering relation.
   *  @param  __x  A %vector.
   *  @param  __y  A %vector of the same type as @a __x.
   *  @return  True iff @a __x is lexicographically less than @a __y.
   *
   *  This is a total ordering relation.  It is linear in the size of the
   *  vectors.  The elements must be comparable with @c <.
   *
   *  See cxx14::lexicographical_compare() for how the determination is made.
  */
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					  __y.begin(), __y.end()); }

  /// Based on operator==
  template<typename _Tp, typename _Alloc>
    inline bool
    operator!=(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return !(__x == __y); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return __y < __x; }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<=(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return !(__y < __x); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>=(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return !(__x < __y); }

  /// See std::vector::swap().
  template<typename _Tp, typename _Alloc>
    inline void
    swap(vector<_Tp, _Alloc>& __x, vector<_Tp, _Alloc>& __y)

    { __x.swap(__y); }

  typedef unsigned long _Bit_type;
  enum { _S_word_bit = int(CHAR_BIT * sizeof(_Bit_type)) };

  struct _Bit_reference
  {
    _Bit_type * _M_p;
    _Bit_type _M_mask;

    _Bit_reference(_Bit_type * __x, _Bit_type __y)
    : _M_p(__x), _M_mask(__y) { }

    _Bit_reference() CXX14_DETAIL_NOEXCEPT : _M_p(0), _M_mask(0) { }

    // 拷贝构造：保持**平凡（trivial）**，与 C++14 std::_Bit_reference 一致
    // （GCC 6.4：隐式拷贝构造，is_trivially_copy_constructible = 1）。
    //   * C++11+：本类有用户提供的拷贝赋值（operator=(const _Bit_reference&)），
    //     C++11 起隐式生成拷贝构造被弃用（clang++ -Wdeprecated-copy-with-user-
    //     provided-copy）；用 = default 显式默认化，既消除告警又保持平凡。
    //   * C++98：不声明拷贝构造 → 隐式成员逐位拷贝，天然平凡；
    //     显式写出非平凡定义会破坏 triviality（1.1.1 P1 登记，1.1.3 修复）。
    // 按位代理只拷贝位指针 + 掩码，不复制被指定位的值 —— 与隐式成员语义一致。
#if CXX14_TT_CXX11
    _Bit_reference(const _Bit_reference&) = default;
#endif

    operator bool() const CXX14_DETAIL_NOEXCEPT
    { return !!(*_M_p & _M_mask); }

    _Bit_reference&
    operator=(bool __x) CXX14_DETAIL_NOEXCEPT
    {
      if (__x)
	*_M_p |= _M_mask;
      else
	*_M_p &= ~_M_mask;
      return *this;
    }

    _Bit_reference&
    operator=(const _Bit_reference& __x) CXX14_DETAIL_NOEXCEPT
    { return *this = bool(__x); }

    bool
    operator==(const _Bit_reference& __x) const
    { return bool(*this) == bool(__x); }

    bool
    operator<(const _Bit_reference& __x) const
    { return !bool(*this) && bool(__x); }

    void
    flip() CXX14_DETAIL_NOEXCEPT
    { *_M_p ^= _M_mask; }
  };

  struct _Bit_iterator_base
  {
    // GCC 6.4 原文为 `: public std::iterator<random_access_iterator_tag, bool>`。
    // std::iterator 基类在 C++17 起被弃用（-Wdeprecated-declarations），且其
    // 提供的五件套可直接写出；这里显式给出，语义与继承 std::iterator 完全一致
    // （_Bit_iterator / _Bit_const_iterator 会各自覆盖 pointer/reference）。
    typedef cxx14::random_access_iterator_tag iterator_category;
    typedef bool                              value_type;
    typedef ::std::ptrdiff_t                    difference_type;
    typedef bool*                             pointer;
    typedef bool&                             reference;

    _Bit_type * _M_p;
    unsigned int _M_offset;

    _Bit_iterator_base(_Bit_type * __x, unsigned int __y)
    : _M_p(__x), _M_offset(__y) { }

    void
    _M_bump_up()
    {
      if (_M_offset++ == int(_S_word_bit) - 1)
	{
	  _M_offset = 0;
	  ++_M_p;
	}
    }

    void
    _M_bump_down()
    {
      if (_M_offset-- == 0)
	{
	  _M_offset = int(_S_word_bit) - 1;
	  --_M_p;
	}
    }

    void
    _M_incr(::std::ptrdiff_t __i)
    {
      difference_type __n = __i + _M_offset;
      _M_p += __n / int(_S_word_bit);
      __n = __n % int(_S_word_bit);
      if (__n < 0)
	{
	  __n += int(_S_word_bit);
	  --_M_p;
	}
      _M_offset = static_cast<unsigned int>(__n);
    }

    bool
    operator==(const _Bit_iterator_base& __i) const
    { return _M_p == __i._M_p && _M_offset == __i._M_offset; }

    bool
    operator<(const _Bit_iterator_base& __i) const
    {
      return _M_p < __i._M_p
	     || (_M_p == __i._M_p && _M_offset < __i._M_offset);
    }

    bool
    operator!=(const _Bit_iterator_base& __i) const
    { return !(*this == __i); }

    bool
    operator>(const _Bit_iterator_base& __i) const
    { return __i < *this; }

    bool
    operator<=(const _Bit_iterator_base& __i) const
    { return !(__i < *this); }

    bool
    operator>=(const _Bit_iterator_base& __i) const
    { return !(*this < __i); }
  };

  inline ::std::ptrdiff_t
  operator-(const _Bit_iterator_base& __x, const _Bit_iterator_base& __y)
  {
    return (int(_S_word_bit) * (__x._M_p - __y._M_p)
	    + __x._M_offset - __y._M_offset);
  }

  struct _Bit_iterator : public _Bit_iterator_base
  {
    typedef _Bit_reference  reference;
    typedef _Bit_reference* pointer;
    typedef _Bit_iterator   iterator;

    _Bit_iterator() : _Bit_iterator_base(0, 0) { }

    _Bit_iterator(_Bit_type * __x, unsigned int __y)
    : _Bit_iterator_base(__x, __y) { }

    iterator
    _M_const_cast() const
    { return *this; }

    reference
    operator*() const
    { return reference(_M_p, 1UL << _M_offset); }

    iterator&
    operator++()
    {
      _M_bump_up();
      return *this;
    }

    iterator
    operator++(int)
    {
      iterator __tmp = *this;
      _M_bump_up();
      return __tmp;
    }

    iterator&
    operator--()
    {
      _M_bump_down();
      return *this;
    }

    iterator
    operator--(int)
    {
      iterator __tmp = *this;
      _M_bump_down();
      return __tmp;
    }

    iterator&
    operator+=(difference_type __i)
    {
      _M_incr(__i);
      return *this;
    }

    iterator&
    operator-=(difference_type __i)
    {
      *this += -__i;
      return *this;
    }

    iterator
    operator+(difference_type __i) const
    {
      iterator __tmp = *this;
      return __tmp += __i;
    }

    iterator
    operator-(difference_type __i) const
    {
      iterator __tmp = *this;
      return __tmp -= __i;
    }

    reference
    operator[](difference_type __i) const
    { return *(*this + __i); }
  };

  inline _Bit_iterator
  operator+(::std::ptrdiff_t __n, const _Bit_iterator& __x)
  { return __x + __n; }

  struct _Bit_const_iterator : public _Bit_iterator_base
  {
    typedef bool                 reference;
    typedef bool                 const_reference;
    typedef const bool*          pointer;
    typedef _Bit_const_iterator  const_iterator;

    _Bit_const_iterator() : _Bit_iterator_base(0, 0) { }

    _Bit_const_iterator(_Bit_type * __x, unsigned int __y)
    : _Bit_iterator_base(__x, __y) { }

    _Bit_const_iterator(const _Bit_iterator& __x)
    : _Bit_iterator_base(__x._M_p, __x._M_offset) { }

    _Bit_iterator
    _M_const_cast() const
    { return _Bit_iterator(_M_p, _M_offset); }

    const_reference
    operator*() const
    { return _Bit_reference(_M_p, 1UL << _M_offset); }

    const_iterator&
    operator++()
    {
      _M_bump_up();
      return *this;
    }

    const_iterator
    operator++(int)
    {
      const_iterator __tmp = *this;
      _M_bump_up();
      return __tmp;
    }

    const_iterator&
    operator--()
    {
      _M_bump_down();
      return *this;
    }

    const_iterator
    operator--(int)
    {
      const_iterator __tmp = *this;
      _M_bump_down();
      return __tmp;
    }

    const_iterator&
    operator+=(difference_type __i)
    {
      _M_incr(__i);
      return *this;
    }

    const_iterator&
    operator-=(difference_type __i)
    {
      *this += -__i;
      return *this;
    }

    const_iterator
    operator+(difference_type __i) const
    {
      const_iterator __tmp = *this;
      return __tmp += __i;
    }

    const_iterator
    operator-(difference_type __i) const
    {
      const_iterator __tmp = *this;
      return __tmp -= __i;
    }

    const_reference
    operator[](difference_type __i) const
    { return *(*this + __i); }
  };

  inline _Bit_const_iterator
  operator+(::std::ptrdiff_t __n, const _Bit_const_iterator& __x)
  { return __x + __n; }

  inline void
  __fill_bvector(_Bit_iterator __first, _Bit_iterator __last, bool __x)
  {
    for (; __first != __last; ++__first)
      *__first = __x;
  }

  inline void
  fill(_Bit_iterator __first, _Bit_iterator __last, const bool& __x)
  {
    if (__first._M_p != __last._M_p)
      {
	cxx14::fill(__first._M_p + 1, __last._M_p, __x ? ~0 : 0);
	__fill_bvector(__first, _Bit_iterator(__first._M_p + 1, 0), __x);
	__fill_bvector(_Bit_iterator(__last._M_p, 0), __last, __x);
      }
    else
      __fill_bvector(__first, __last, __x);
  }

  template<typename _Alloc>
    struct _Bvector_base
    {
      typedef typename detail::container::__alloc_rebind<_Alloc, _Bit_type>::type _Bit_alloc_type;
      typedef typename detail::container::allocator_traits<_Bit_alloc_type>
	_Bit_alloc_traits;
      typedef typename _Bit_alloc_traits::pointer _Bit_pointer;

      struct _Bvector_impl
      : public _Bit_alloc_type
      {
	_Bit_iterator 	_M_start;
	_Bit_iterator 	_M_finish;
	_Bit_pointer 	_M_end_of_storage;

	_Bvector_impl()
	: _Bit_alloc_type(), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	_Bvector_impl(const _Bit_alloc_type& __a)
	: _Bit_alloc_type(__a), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	_Bit_type*
	_M_end_addr() const CXX14_DETAIL_NOEXCEPT
	{
	  if (_M_end_of_storage)
	    return cxx14::addressof(_M_end_of_storage[-1]) + 1;
	  return 0;
	}
      };

    public:
      typedef _Alloc allocator_type;

      _Bit_alloc_type&
      _M_get_Bit_allocator() CXX14_DETAIL_NOEXCEPT
      { return *static_cast<_Bit_alloc_type*>(&this->_M_impl); }

      const _Bit_alloc_type&
      _M_get_Bit_allocator() const CXX14_DETAIL_NOEXCEPT
      { return *static_cast<const _Bit_alloc_type*>(&this->_M_impl); }

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(_M_get_Bit_allocator()); }

      _Bvector_base()
      : _M_impl() { }

      _Bvector_base(const allocator_type& __a)
      : _M_impl(__a) { }

      ~_Bvector_base()
      { this->_M_deallocate(); }

    protected:
      _Bvector_impl _M_impl;

      _Bit_pointer
      _M_allocate(::std::size_t __n)
      { return _Bit_alloc_traits::allocate(_M_impl, _S_nword(__n)); }

      void
      _M_deallocate()
      {
	if (_M_impl._M_start._M_p)
	  {
	    const ::std::size_t __n = _M_impl._M_end_addr() - _M_impl._M_start._M_p;
	    _Bit_alloc_traits::deallocate(_M_impl,
					  _M_impl._M_end_of_storage - __n,
					  __n);
	  }
      }

      static ::std::size_t
      _S_nword(::std::size_t __n)
      { return (__n + int(_S_word_bit) - 1) / int(_S_word_bit); }
    };

  /**
   *  @brief  A specialization of vector for booleans which offers fixed time
   *  access to individual elements in any order.
   *
   *  @ingroup sequences
   *
   *  @tparam _Alloc  Allocator type.
   *
   *  Note that vector<bool> does not actually meet the requirements for being
   *  a container.  This is because the reference and pointer types are not
   *  really references and pointers to bool.  See DR96 for details.  @see
   *  vector for function documentation.
   *
   *  In some terminology a %vector can be described as a dynamic
   *  C-style array, it offers fast and efficient access to individual
   *  elements in any order and saves the user from worrying about
   *  memory and size allocation.  Subscripting ( @c [] ) access is
   *  also provided as with C-style arrays.
  */
template<typename _Alloc>
  class vector<bool, _Alloc> : protected _Bvector_base<_Alloc>
  {
    typedef _Bvector_base<_Alloc>			 _Base;
    typedef typename _Base::_Bit_pointer		 _Bit_pointer;
    typedef typename _Base::_Bit_alloc_traits		 _Bit_alloc_traits;

    // GCC 6.4 stl_bvector.h 同位置（C++11 分支）：hash<vector<bool>> 特化
    // 需要访问 _M_impl 做整字字节哈希。
    template<typename> friend struct hash;

  public:
    typedef bool                                         value_type;
    typedef ::std::size_t                                       size_type;
    typedef ::std::ptrdiff_t                                    difference_type;
    typedef _Bit_reference                               reference;
    typedef bool                                         const_reference;
    typedef _Bit_reference*                              pointer;
    typedef const bool*                                  const_pointer;
    typedef _Bit_iterator                                iterator;
    typedef _Bit_const_iterator                          const_iterator;
    typedef cxx14::reverse_iterator<const_iterator>        const_reverse_iterator;
    typedef cxx14::reverse_iterator<iterator>              reverse_iterator;
    typedef _Alloc                        		 allocator_type;

    allocator_type get_allocator() const CXX14_DETAIL_NOEXCEPT
    { return _Base::get_allocator(); }

  protected:
    using _Base::_M_allocate;
    using _Base::_M_deallocate;
    using _Base::_S_nword;
    using _Base::_M_get_Bit_allocator;

  public:
    vector()
    : _Base() { }

    explicit
    vector(const allocator_type& __a)
    : _Base(__a) { }
      // ---- cxx14 适配：C++14 接口（GCC 原在 C++11 块）----
      // GCC 6.4 C++11 分支：
      //   explicit vector(size_type __n, const allocator_type& __a = allocator_type())
      //   : vector(__n, false, __a) { }
      // 即 (n) 构造是「值插入 n 个 false」，必须把整字清零；_M_initialize 本身
      // 只分配不初始化（GCC 原文如此），漏掉清零会读到未初始化位（UB）。
      // C++98 无委托构造，故在两处构造体内各自补 GCC 委托目标里的 fill。
      explicit
      vector(size_type __n)
      : _Base()
      {
	_M_initialize(__n);
	cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), _Bit_type(0));
      }

      // 与 GCC 6.4 C++14 分支一致：n+allocator 形态必须 explicit（见主模板同名说明）。
      explicit
      vector(size_type __n, const allocator_type& __a)
      : _Base(__a)
      {
	_M_initialize(__n);
	cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), _Bit_type(0));
      }

      template <typename _A1>
      void emplace_back(const _A1& __a1)
      { push_back(bool(__a1)); }

      // B8：非 const 左值实参版本（bool 元素无引用成员语义，仍按值位写入；
      // 与 const& 档并存，非常量左值优先绑定）。
      template <typename _A1>
      void emplace_back(_A1& __a1)
      { push_back(bool(__a1)); }

      void emplace_back()
      { push_back(false); }

      void
      resize(size_type __new_size)
      {
	if (__new_size > size())
	  insert(end(), __new_size - size(), false);
	else if (__new_size < size())
	  _M_erase_at_end(begin() + __new_size);
      }

      vector(const cxx14::tag<vector>& __x) CXX14_DETAIL_NOEXCEPT
      : _Base(__x.get()._M_get_Bit_allocator())
      {
	this->_M_impl._M_start = __x.get()._M_impl._M_start;
	this->_M_impl._M_finish = __x.get()._M_impl._M_finish;
	this->_M_impl._M_end_of_storage = __x.get()._M_impl._M_end_of_storage;
	__x.get()._M_impl._M_start = iterator();
	__x.get()._M_impl._M_finish = iterator();
	__x.get()._M_impl._M_end_of_storage = 0;
      }

      // 分配器扩展移动构造（C++14 vector(vector&&, const allocator_type&)
      // 的 tag 形态）。C++14 [vector.cons]：allocator 相等 → O(1) 窃取位图；
      // 不等 → 用传入的 __a 分配位图并复制位（vector<bool> 无元素级 move
      // 语义），随后清空源。判据=运行期 allocator 相等性。
      vector(const cxx14::tag<vector>& __x, const allocator_type& __a)
      : _Base(__a)
      {
	if (this->_M_get_Bit_allocator()
	    == __x.get()._M_get_Bit_allocator())
	  {
	    this->_M_impl._M_start = __x.get()._M_impl._M_start;
	    this->_M_impl._M_finish = __x.get()._M_impl._M_finish;
	    this->_M_impl._M_end_of_storage
	      = __x.get()._M_impl._M_end_of_storage;
	    __x.get()._M_impl._M_start = iterator();
	    __x.get()._M_impl._M_finish = iterator();
	    __x.get()._M_impl._M_end_of_storage = 0;
	  }
	else
	  {
	    _M_initialize(__x.get().size());
	    _M_copy_aligned(__x.get().begin(), __x.get().end(),
			    this->_M_impl._M_start);
	    __x.get().clear();
	  }
      }

      vector&
      operator=(const cxx14::tag<vector>& __x)
      {
	if (this != &__x.get())
	  {
	    if (this->_M_get_Bit_allocator()
		== __x.get()._M_get_Bit_allocator())
	      {
		_M_deallocate();
		this->_M_impl._M_start = __x.get()._M_impl._M_start;
		this->_M_impl._M_finish = __x.get()._M_impl._M_finish;
		this->_M_impl._M_end_of_storage
		  = __x.get()._M_impl._M_end_of_storage;
		__x.get()._M_impl._M_start = iterator();
		__x.get()._M_impl._M_finish = iterator();
		__x.get()._M_impl._M_end_of_storage = 0;
	      }
	    else
	      {
		// vector<bool> 元素为 bit 代理，无 move 语义：逐元素拷贝到
		// 自身 allocator 存储后清空源。
		this->assign(__x.get().begin(), __x.get().end());
		__x.get().clear();
	      }
	  }
	return *this;
      }

      vector(const vector& __x, const allocator_type& __a)
      : _Base(__a)
      {
	this->_M_initialize(__x.size());
	cxx14::copy(__x.begin(), __x.end(), begin());
      }

    // 非 explicit：GCC 6.4 C++14 分支/标准中 fill 构造非 explicit（见主模板说明）。
    vector(size_type __n, const bool& __value,
	   const allocator_type& __a = allocator_type())
    : _Base(__a)
    {
      _M_initialize(__n);
      cxx14::fill(this->_M_impl._M_start._M_p, this->_M_impl._M_end_addr(),
		__value ? ~0 : 0);
    }

    vector(const vector& __x)
    : _Base(_Bit_alloc_traits::select_on_container_copy_construction(__x._M_get_Bit_allocator()))
    {
      _M_initialize(__x.size());
      _M_copy_aligned(__x.begin(), __x.end(), this->_M_impl._M_start);
    }

    template<typename _InputIterator>
      vector(_InputIterator __first, _InputIterator __last,
	     const allocator_type& __a = allocator_type())
      : _Base(__a)
      {
	typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	_M_initialize_dispatch(__first, __last, _Integral());
      }

    ~vector() CXX14_DETAIL_NOEXCEPT { }

    vector&
    operator=(const vector& __x)
    {
      if (&__x == this)
	return *this;
      // [container.requirements.general]/9：POC-CA=true 时传播分配器实例；
      // 实例不等时旧位图只能由旧实例释放，先按源实例构造副本再接管。
      typedef detail::container::__alloc_traits<
	  typename _Base::_Bit_alloc_type> _Prop_traits;
      if (_Prop_traits::_S_propagate_on_copy_assign())
	{
	  if (!_Prop_traits::_S_always_equal()
	      && _M_get_Bit_allocator() != __x._M_get_Bit_allocator())
	    {
	      vector __tmp(__x, __x.get_allocator());
	      this->_M_deallocate();
	      this->_M_impl._M_start = iterator();
	      this->_M_impl._M_finish = iterator();
	      this->_M_impl._M_end_of_storage = _Bit_pointer();
	      _Prop_traits::_S_on_copy(_M_get_Bit_allocator(),
				       __x._M_get_Bit_allocator());
	      this->_M_impl._M_start = __tmp._M_impl._M_start;
	      this->_M_impl._M_finish = __tmp._M_impl._M_finish;
	      this->_M_impl._M_end_of_storage
		= __tmp._M_impl._M_end_of_storage;
	      __tmp._M_impl._M_start = iterator();
	      __tmp._M_impl._M_finish = iterator();
	      __tmp._M_impl._M_end_of_storage = _Bit_pointer();
	      return *this;
	    }
	  _Prop_traits::_S_on_copy(_M_get_Bit_allocator(),
				   __x._M_get_Bit_allocator());
	}
      if (__x.size() > capacity())
	{
	  this->_M_deallocate();
	  _M_initialize(__x.size());
	}
      this->_M_impl._M_finish = _M_copy_aligned(__x.begin(), __x.end(),
						begin());
      return *this;
    }

    // assign(), a generalized assignment member function.  Two
    // versions: one that takes a count, and one that takes a range.
    // The range version is a member template, so we dispatch on whether
    // or not the type is an integer.
    void
    assign(size_type __n, const bool& __x)
    { _M_fill_assign(__n, __x); }

    template<typename _InputIterator>
      void
      assign(_InputIterator __first, _InputIterator __last)
      {
	typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	_M_assign_dispatch(__first, __last, _Integral());
      }

    iterator
    begin() CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_start; }

    const_iterator
    begin() const CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_start; }

    iterator
    end() CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_finish; }

    const_iterator
    end() const CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_finish; }

    reverse_iterator
    rbegin() CXX14_DETAIL_NOEXCEPT
    { return reverse_iterator(end()); }

    const_reverse_iterator
    rbegin() const CXX14_DETAIL_NOEXCEPT
    { return const_reverse_iterator(end()); }

    reverse_iterator
    rend() CXX14_DETAIL_NOEXCEPT
    { return reverse_iterator(begin()); }

    const_reverse_iterator
    rend() const CXX14_DETAIL_NOEXCEPT
    { return const_reverse_iterator(begin()); }

    const_iterator
    cbegin() const CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_start; }

    const_iterator
    cend() const CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_finish; }

    const_reverse_iterator
    crbegin() const CXX14_DETAIL_NOEXCEPT
    { return const_reverse_iterator(end()); }

    const_reverse_iterator
    crend() const CXX14_DETAIL_NOEXCEPT
    { return const_reverse_iterator(begin()); }

    size_type
    size() const CXX14_DETAIL_NOEXCEPT
    { return size_type(end() - begin()); }

    size_type
    max_size() const CXX14_DETAIL_NOEXCEPT
    {
      const size_type __isize =
	(::std::numeric_limits<difference_type>::max)()
	- int(_S_word_bit) + 1;
      const size_type __asize
	= _Bit_alloc_traits::max_size(_M_get_Bit_allocator());
      return (__asize <= __isize / int(_S_word_bit)
	      ? __asize * int(_S_word_bit) : __isize);
    }

    size_type
    capacity() const CXX14_DETAIL_NOEXCEPT
    { return size_type(const_iterator(this->_M_impl._M_end_addr(), 0)
		       - begin()); }

    bool
    empty() const CXX14_DETAIL_NOEXCEPT
    { return begin() == end(); }

    reference
    operator[](size_type __n)
    {
      return *iterator(this->_M_impl._M_start._M_p
		       + __n / int(_S_word_bit), __n % int(_S_word_bit));
    }

    const_reference
    operator[](size_type __n) const
    {
      return *const_iterator(this->_M_impl._M_start._M_p
			     + __n / int(_S_word_bit), __n % int(_S_word_bit));
    }

  protected:
    void
    _M_range_check(size_type __n) const
    {
      if (__n >= this->size())
	detail::container::__throw_out_of_range("vector range check");
    }

  public:
    reference
    at(size_type __n)
    { _M_range_check(__n); return (*this)[__n]; }

    const_reference
    at(size_type __n) const
    { _M_range_check(__n); return (*this)[__n]; }

    void
    reserve(size_type __n)
    {
      if (__n > max_size())
	detail::container::__throw_length_error(("vector::reserve"));
      if (capacity() < __n)
	_M_reallocate(__n);
    }

    reference
    front()
    { return *begin(); }

    const_reference
    front() const
    { return *begin(); }

    reference
    back()
    { return *(end() - 1); }

    const_reference
    back() const
    { return *(end() - 1); }

    // LWG 缺陷
    // DR 464. Suggestion for new member functions in standard containers.
    // N.B. DR 464 says nothing about vector<bool> but we need something
    // here due to the way we are implementing DR 464 in the debug-mode
    // vector class.
    void
    data() CXX14_DETAIL_NOEXCEPT { }

    void
    push_back(bool __x)
    {
      if (this->_M_impl._M_finish._M_p != this->_M_impl._M_end_addr())
        *this->_M_impl._M_finish++ = __x;
      else
        _M_insert_aux(end(), __x);
    }

    void
    swap(vector& __x) CXX14_DETAIL_NOEXCEPT
    {
      detail::container::__swap_val(this->_M_impl._M_start, __x._M_impl._M_start);
      detail::container::__swap_val(this->_M_impl._M_finish, __x._M_impl._M_finish);
      detail::container::__swap_val(this->_M_impl._M_end_of_storage,
		__x._M_impl._M_end_of_storage);
      // C++14 _Bit_alloc_traits::_S_on_swap。
      detail::container::__alloc_on_swap(this->_M_get_Bit_allocator(),
					 __x._M_get_Bit_allocator());
    }

    // [23.2.5]/1, third-to-last entry in synopsis listing
    static void
    swap(reference __x, reference __y) CXX14_DETAIL_NOEXCEPT
    {
      bool __tmp = __x;
      __x = __y;
      __y = __tmp;
    }

    iterator
    insert(iterator __position, const bool& __x = bool())
    {
      const difference_type __n = __position - begin();
      if (this->_M_impl._M_finish._M_p != this->_M_impl._M_end_addr()
	  && __position == end())
        *this->_M_impl._M_finish++ = __x;
      else
        _M_insert_aux(__position._M_const_cast(), __x);
      return begin() + __n;
    }

    // C++14 const_iterator 形态（GCC 6.4 stl_bvector.h C++11 分支签名）：
    // 单元素 insert 两版都返回 iterator；区间/计数 insert 在 C++14 返回
    // iterator（C++98 回退是 void），这里统一为 iterator 并同时提供
    // iterator / const_iterator 形参（后者供 cbegin() 等const形态调用）。
    iterator
    insert(const_iterator __position, const bool& __x = bool())
    { return insert(__position._M_const_cast(), __x); }

    template<typename _InputIterator>
      iterator
      insert(iterator __position,
	     _InputIterator __first, _InputIterator __last)
      {
	const difference_type __n = __position - begin();
	typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	_M_insert_dispatch(__position, __first, __last, _Integral());
	return begin() + __n;
      }

    template<typename _InputIterator>
      iterator
      insert(const_iterator __position,
	     _InputIterator __first, _InputIterator __last)
      {
	const difference_type __n = __position - cbegin();
	insert(__position._M_const_cast(), __first, __last);
	return begin() + __n;
      }

    iterator
    insert(iterator __position, size_type __n, const bool& __x)
    {
      const difference_type __n_off = __position - begin();
      _M_fill_insert(__position, __n, __x);
      return begin() + __n_off;
    }

    iterator
    insert(const_iterator __position, size_type __n, const bool& __x)
    { return insert(__position._M_const_cast(), __n, __x); }

    // C++14 emplace/emplace_back（GCC 原文 `bool(__args...)` 实际只对 0/1
    // 元成形；C++14 口径下 emplace 额外返回 iterator）。
    iterator
    emplace(const_iterator __position)
    { return insert(__position, false); }

    template <typename _A1>
    iterator
    emplace(const_iterator __position, const _A1& __a1)
    { return insert(__position, bool(__a1)); }

    // B8：非 const 左值实参版本（与 const& 档并存）。
    template <typename _A1>
    iterator
    emplace(const_iterator __position, _A1& __a1)
    { return insert(__position, bool(__a1)); }

    void
    pop_back()
    { --this->_M_impl._M_finish; }

    iterator
    erase(iterator __position)
    { return _M_erase(__position._M_const_cast()); }

    iterator
    erase(iterator __first, iterator __last)
    { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

    iterator
    erase(const_iterator __position)
    { return _M_erase(__position._M_const_cast()); }

    iterator
    erase(const_iterator __first, const_iterator __last)
    { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

    void
    resize(size_type __new_size, bool __x)
    {
      if (__new_size < size())
        _M_erase_at_end(begin() + difference_type(__new_size));
      else
        insert(end(), __new_size - size(), __x);
    }

    void
    shrink_to_fit()
    { _M_shrink_to_fit(); }

    void
    flip() CXX14_DETAIL_NOEXCEPT
    {
      _Bit_type * const __end = this->_M_impl._M_end_addr();
      for (_Bit_type * __p = this->_M_impl._M_start._M_p; __p != __end; ++__p)
        *__p = ~*__p;
    }

    void
    clear() CXX14_DETAIL_NOEXCEPT
    { _M_erase_at_end(begin()); }

  protected:
    // Precondition: __first._M_offset == 0 && __result._M_offset == 0.
    iterator
    _M_copy_aligned(const_iterator __first, const_iterator __last,
		    iterator __result)
    {
      _Bit_type* __q = cxx14::copy(__first._M_p, __last._M_p, __result._M_p);
      return cxx14::copy(const_iterator(__last._M_p, 0), __last,
		       iterator(__q, 0));
    }

    void
    _M_initialize(size_type __n)
    {
      _Bit_pointer __q = this->_M_allocate(__n);
      this->_M_impl._M_end_of_storage = __q + _S_nword(__n);
      this->_M_impl._M_start = iterator(cxx14::addressof(*__q), 0);
      this->_M_impl._M_finish = this->_M_impl._M_start + difference_type(__n);
    }

    void
    _M_reallocate(size_type __n);

    bool
    _M_shrink_to_fit();

    // Check whether it's an integral type.  If so, it's not an iterator.

    // LWG 缺陷
    // 438. Ambiguity in the "do the right thing" clause
    template<typename _Integer>
      void
      _M_initialize_dispatch(_Integer __n, _Integer __x, cxx14::true_type)
      {
	_M_initialize(static_cast<size_type>(__n));
	cxx14::fill(this->_M_impl._M_start._M_p,
		  this->_M_impl._M_end_addr(), __x ? ~0 : 0);
      }

    template<typename _InputIterator>
      void
      _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			     cxx14::false_type)
      { _M_initialize_range(__first, __last,
			    cxx14::__iterator_category(__first)); }

    template<typename _InputIterator>
      void
      _M_initialize_range(_InputIterator __first, _InputIterator __last,
			  cxx14::input_iterator_tag)
      {
	for (; __first != __last; ++__first)
	  push_back(*__first);
      }

    template<typename _ForwardIterator>
      void
      _M_initialize_range(_ForwardIterator __first, _ForwardIterator __last,
			  cxx14::forward_iterator_tag)
      {
	const size_type __n = cxx14::distance(__first, __last);
	_M_initialize(__n);
	cxx14::copy(__first, __last, this->_M_impl._M_start);
      }

    // LWG 缺陷
    // 438. Ambiguity in the "do the right thing" clause
    template<typename _Integer>
      void
      _M_assign_dispatch(_Integer __n, _Integer __val, cxx14::true_type)
      { _M_fill_assign(__n, __val); }

    template<class _InputIterator>
      void
      _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			 cxx14::false_type)
      { _M_assign_aux(__first, __last, cxx14::__iterator_category(__first)); }

    void
    _M_fill_assign(::std::size_t __n, bool __x)
    {
      if (__n > size())
	{
	  cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), __x ? ~0 : 0);
	  insert(end(), __n - size(), __x);
	}
      else
	{
	  _M_erase_at_end(begin() + __n);
	  cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), __x ? ~0 : 0);
	}
    }

    template<typename _InputIterator>
      void
      _M_assign_aux(_InputIterator __first, _InputIterator __last,
		    cxx14::input_iterator_tag)
      {
	iterator __cur = begin();
	for (; __first != __last && __cur != end(); ++__cur, ++__first)
	  *__cur = *__first;
	if (__first == __last)
	  _M_erase_at_end(__cur);
	else
	  insert(end(), __first, __last);
      }

    template<typename _ForwardIterator>
      void
      _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		    cxx14::forward_iterator_tag)
      {
	const size_type __len = cxx14::distance(__first, __last);
	if (__len < size())
	  _M_erase_at_end(cxx14::copy(__first, __last, begin()));
	else
	  {
	    _ForwardIterator __mid = __first;
	    cxx14::advance(__mid, size());
	    cxx14::copy(__first, __mid, begin());
	    insert(end(), __mid, __last);
	  }
      }

    // Check whether it's an integral type.  If so, it's not an iterator.

    // LWG 缺陷
    // 438. Ambiguity in the "do the right thing" clause
    template<typename _Integer>
      void
      _M_insert_dispatch(iterator __pos, _Integer __n, _Integer __x,
			 cxx14::true_type)
      { _M_fill_insert(__pos, __n, __x); }

    template<typename _InputIterator>
      void
      _M_insert_dispatch(iterator __pos,
			 _InputIterator __first, _InputIterator __last,
			 cxx14::false_type)
      { _M_insert_range(__pos, __first, __last,
			cxx14::__iterator_category(__first)); }

    void
    _M_fill_insert(iterator __position, size_type __n, bool __x);

    template<typename _InputIterator>
      void
      _M_insert_range(iterator __pos, _InputIterator __first,
		      _InputIterator __last, cxx14::input_iterator_tag)
      {
	for (; __first != __last; ++__first)
	  {
	    __pos = insert(__pos, *__first);
	    ++__pos;
	  }
      }

    template<typename _ForwardIterator>
      void
      _M_insert_range(iterator __position, _ForwardIterator __first,
		      _ForwardIterator __last, cxx14::forward_iterator_tag);

    void
    _M_insert_aux(iterator __position, bool __x);

    size_type
    _M_check_len(size_type __n, const char* __s) const
    {
      if (max_size() - size() < __n)
	detail::container::__throw_length_error((__s));

      const size_type __len = size() + (cxx14::max)(size(), __n);
      return (__len < size() || __len > max_size()) ? max_size() : __len;
    }

    void
    _M_erase_at_end(iterator __pos)
    { this->_M_impl._M_finish = __pos; }

    iterator
    _M_erase(iterator __pos);

    iterator
    _M_erase(iterator __first, iterator __last);
  };
  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    reserve(size_type __n)
    {
      if (__n > this->max_size())
	detail::container::__throw_length_error(("vector::reserve"));
      if (this->capacity() < __n)
	{
	  // 扩容搬移必须 move-aware：若用 _M_allocate_and_copy
	  // （__uninitialized_copy_a 拷贝构造），对 move-only 元素（如 unique_ptr）
	  // 会硬编译失败；C++14 标准 [vector.capacity]/reserve 要求元素按
	  // MoveInsertable 搬移。
	  // 与 _M_realloc_insert 同一语义：move_if_noexcept（有 tag 移动构造
	  // -> 真移动；否则退化为拷贝，copy-only 类型语义不变）。
	  pointer __tmp = _M_allocate(__n);
	  pointer __tmp_finish;
	  try
	    {
	      __tmp_finish
		= detail::container::__uninitialized_move_if_noexcept_a
		(this->_M_impl._M_start, this->_M_impl._M_finish,
		 __tmp, _M_get_Tp_allocator());
	    }
	  catch(...)
	    {
	      // __uninitialized_move_if_noexcept_a 已销毁其成功构造的新元素，
	      // 这里只需释放新存储；旧存储与旧元素保持原样（强异常保证）。
	      _M_deallocate(__tmp, __n);
	      throw;
	    }
	  detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			_M_get_Tp_allocator());
	  _M_deallocate(this->_M_impl._M_start,
			this->_M_impl._M_end_of_storage
			- this->_M_impl._M_start);
	  this->_M_impl._M_start = __tmp;
	  this->_M_impl._M_finish = __tmp_finish;
	  this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __n;
	}
    }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    insert(iterator __position, const value_type& __x)
    {
      const size_type __n = __position - begin();
      if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage
	  && __position == end())
	{
	  _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish, __x);
	  ++this->_M_impl._M_finish;
	}
      else
	{
	    _M_insert_aux(__position, __x);
	}
      return iterator(this->_M_impl._M_start + __n);
    }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    _M_erase(iterator __position)
    {
      // GCC: move3 宏(__position + 1, end(), __position)。C++98 适配：
      // 逐元素 move_if_noexcept 赋值（tag 移动赋值优先，否则拷贝），使
      // move-only 元素的 erase 可用。
      for (iterator __first = __position + 1, __result = __position;
	   __first != end(); ++__first, ++__result)
	detail::container::__vector_assign_arg(
	    *__result, cxx14::move_if_noexcept(*__first));
      --this->_M_impl._M_finish;
      _Alloc_traits::destroy(this->_M_impl, this->_M_impl._M_finish);
      return __position;
    }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    _M_erase(iterator __first, iterator __last)
    {
      if (__first != __last)
	{
	  // GCC: move3 宏(__last, end(), __first)。逐元素 move_if_noexcept
	  // 赋值（move-only 元素的区间 erase 由此可用）。
	  for (iterator __i = __last, __result = __first; __i != end();
	       ++__i, ++__result)
	    detail::container::__vector_assign_arg(
		*__result, cxx14::move_if_noexcept(*__i));
	  _M_erase_at_end(__first.base() + (end() - __last));
	}
      return __first;
    }

  template<typename _Tp, typename _Alloc>
    vector<_Tp, _Alloc>&
    vector<_Tp, _Alloc>::
    operator=(const vector<_Tp, _Alloc>& __x)
    {
      if (&__x != this)
	{
	  // [container.requirements.general]/9：POC-CA=true 时拷贝赋值传播分配器
	  // 实例。实例不等时旧存储只能由旧实例释放：先按源实例构造完整副本，再
	  // 析构/释放旧存储，最后传播实例并接管新块（拷贝抛异常时容器不变）。
	  typedef detail::container::__alloc_traits<_Tp_alloc_type>
	    _Prop_traits;
	  const size_type __xlen = __x.size();
	  if (_Prop_traits::_S_propagate_on_copy_assign())
	    {
	      if (!_Prop_traits::_S_always_equal()
		  && _M_get_Tp_allocator() != __x._M_get_Tp_allocator())
		{
		  _Tp_alloc_type __new_alloc(__x._M_get_Tp_allocator());
		  pointer __tmp = pointer();
		  if (__xlen != 0)
		    __tmp = _Alloc_traits::allocate(__new_alloc, __xlen);
		  try
		    {
		      detail::container::__uninitialized_copy_a(
			  __x.begin(), __x.end(), __tmp, __new_alloc);
		    }
		  catch(...)
		    {
		      if (__tmp != pointer())
			_Alloc_traits::deallocate(__new_alloc, __tmp, __xlen);
		      throw;
		    }
		  detail::container::__vector_destroy(
		      this->_M_impl._M_start, this->_M_impl._M_finish,
		      _M_get_Tp_allocator());
		  _M_deallocate(this->_M_impl._M_start,
				this->_M_impl._M_end_of_storage
				- this->_M_impl._M_start);
		  this->_M_impl._M_start = pointer();
		  this->_M_impl._M_finish = pointer();
		  this->_M_impl._M_end_of_storage = pointer();
		  try
		    {
		      _Prop_traits::_S_on_copy(_M_get_Tp_allocator(),
					       __x._M_get_Tp_allocator());
		    }
		  catch(...)
		    {
		      if (__tmp != pointer())
			_Alloc_traits::deallocate(__new_alloc, __tmp, __xlen);
		      throw;
		    }
		  this->_M_impl._M_start = __tmp;
		  this->_M_impl._M_finish = __tmp + __xlen;
		  this->_M_impl._M_end_of_storage = __tmp + __xlen;
		  return *this;
		}
	      _Prop_traits::_S_on_copy(_M_get_Tp_allocator(),
				       __x._M_get_Tp_allocator());
	    }
	  if (__xlen > capacity())
	    {
	      pointer __tmp = _M_allocate_and_copy(__xlen, __x.begin(),
						   __x.end());
	      detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			    _M_get_Tp_allocator());
	      _M_deallocate(this->_M_impl._M_start,
			    this->_M_impl._M_end_of_storage
			    - this->_M_impl._M_start);
	      this->_M_impl._M_start = __tmp;
	      this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __xlen;
	    }
	  else if (size() >= __xlen)
	    {
	      detail::container::__vector_destroy(cxx14::copy(__x.begin(), __x.end(), begin()),
			    end(), _M_get_Tp_allocator());
	    }
	  else
	    {
	      cxx14::copy(__x._M_impl._M_start, __x._M_impl._M_start + size(),
			this->_M_impl._M_start);
	      detail::container::__uninitialized_copy_a(__x._M_impl._M_start + size(),
					  __x._M_impl._M_finish,
					  this->_M_impl._M_finish,
					  _M_get_Tp_allocator());
	    }
	  this->_M_impl._M_finish = this->_M_impl._M_start + __xlen;
	}
      return *this;
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_fill_assign(::std::size_t __n, const value_type& __val)
    {
      if (__n > capacity())
	{
	  vector __tmp(__n, __val, _M_get_Tp_allocator());
	  __tmp._M_impl._M_swap_data(this->_M_impl);
	}
      else if (__n > size())
	{
	  cxx14::fill(begin(), end(), __val);
	  this->_M_impl._M_finish =
	    detail::container::__uninitialized_fill_n_a(this->_M_impl._M_finish,
					  __n - size(), __val,
					  _M_get_Tp_allocator());
	}
      else
        _M_erase_at_end(cxx14::fill_n(this->_M_impl._M_start, __n, __val));
    }

  template<typename _Tp, typename _Alloc>
    template<typename _InputIterator>
      void
      vector<_Tp, _Alloc>::
      _M_assign_aux(_InputIterator __first, _InputIterator __last,
		    cxx14::input_iterator_tag)
      {
	pointer __cur(this->_M_impl._M_start);
	for (; __first != __last && __cur != this->_M_impl._M_finish;
	     ++__cur, ++__first)
	  *__cur = *__first;
	if (__first == __last)
	  _M_erase_at_end(__cur);
	else
	  insert(end(), __first, __last);
      }

  template<typename _Tp, typename _Alloc>
    template<typename _ForwardIterator>
      void
      vector<_Tp, _Alloc>::
      _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		    cxx14::forward_iterator_tag)
      {
	const size_type __len = cxx14::distance(__first, __last);

	if (__len > capacity())
	  {
	    pointer __tmp(_M_allocate_and_copy(__len, __first, __last));
	    detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			  _M_get_Tp_allocator());
	    _M_deallocate(this->_M_impl._M_start,
			  this->_M_impl._M_end_of_storage
			  - this->_M_impl._M_start);
	    this->_M_impl._M_start = __tmp;
	    this->_M_impl._M_finish = this->_M_impl._M_start + __len;
	    this->_M_impl._M_end_of_storage = this->_M_impl._M_finish;
	  }
	else if (size() >= __len)
	  _M_erase_at_end(cxx14::copy(__first, __last, this->_M_impl._M_start));
	else
	  {
	    _ForwardIterator __mid = __first;
	    cxx14::advance(__mid, size());
	    cxx14::copy(__first, __mid, this->_M_impl._M_start);
	    this->_M_impl._M_finish =
	      detail::container::__uninitialized_copy_a(__mid, __last,
					  this->_M_impl._M_finish,
					  _M_get_Tp_allocator());
	  }
      }

  // cxx14 适配：_M_insert_aux / _M_insert_aux_arg 共用的
  // 扩容-搬移-回滚 helper。
  //
  // 两个入口的差异只有“如何构造/赋值新元素”：
  //   _M_insert_aux      构造/赋值 const value_type&（拷贝语义）
  //   _M_insert_aux_arg  构造/__assign_arg 定长实参（C++98 无变参模板的
  //                      emplace/tag 入口）
  // 其余（_M_check_len、分配、搬移前后段、catch 回滚、替换存储）逐字共用，
  // 保持完全相同的求值顺序与异常语义。

  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_realloc_insert(iterator __position, const _Arg& __arg)
      {
	const size_type __len =
	  _M_check_len(size_type(1), "vector::_M_insert_aux");
	const size_type __elems_before = __position - begin();
	pointer __new_start(this->_M_allocate(__len));
	pointer __new_finish(__new_start);
	try
	  {
	    // The order of the three operations is dictated by the C++0x
	    // case, where the moves could alter a new element belonging
	    // to the existing vector.  This is an issue only for callers
	    // taking the element by const lvalue ref (see 23.1/13).
	    // cxx14 适配：__arg 是 value_type 或 tag<value_type>，由
	    // __vector_construct_arg 分派（tag -> tag 构造，否则拷贝构造）。
	    detail::container::__vector_construct_arg<_Tp_alloc_type>(
		this->_M_impl, __new_start + __elems_before, __arg);
	    __new_finish = pointer();

	    __new_finish
	      = detail::container::__uninitialized_move_if_noexcept_a
	      (this->_M_impl._M_start, __position.base(),
	       __new_start, _M_get_Tp_allocator());

	    ++__new_finish;

	    __new_finish
	      = detail::container::__uninitialized_move_if_noexcept_a
	      (__position.base(), this->_M_impl._M_finish,
	       __new_finish, _M_get_Tp_allocator());
	  }
	catch(...)
	  {
	    if (!__new_finish)
	      _Alloc_traits::destroy(this->_M_impl,
				     __new_start + __elems_before);
	    else
	      detail::container::__vector_destroy(__new_start, __new_finish, _M_get_Tp_allocator());
	    _M_deallocate(__new_start, __len);
	    throw;
	  }
	detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
					    _M_get_Tp_allocator());
	_M_deallocate(this->_M_impl._M_start,
		      this->_M_impl._M_end_of_storage
		      - this->_M_impl._M_start);
	this->_M_impl._M_start = __new_start;
	this->_M_impl._M_finish = __new_finish;
	this->_M_impl._M_end_of_storage = __new_start + __len;
      }

  // 原地插入第一步：把最后一个元素搬到 finish（为新元素腾位）。
  // 单独成函数是为了让 _M_insert_aux 保持“先搬末尾、再拷贝实参”的顺序：
  // 实参可能引用本容器元素（insert(p, v[i])），拷贝必须发生在右移之前。
  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_insert_aux_grow_one()
    {
      // GCC 原文此处是 move 宏(*(_M_finish-1))（C++11 std::move）。
      // C++98 适配：类型有 tag 移动构造时 move_if_noexcept 返回 tag<T>
      // （走 tag 构造），否则返回 const T&（退化为拷贝）——与库内其它
      // 搬运路径（__uninitialized_move_if_noexcept_a 等）同一语义。
      _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
			       cxx14::move_if_noexcept(
				 *(this->_M_impl._M_finish - 1)));
      ++this->_M_impl._M_finish;
    }

  // 原地插入第二步：把 [position, finish-2] 右移到 [position+1, finish-1]。
  // GCC 原文为 move_backward 宏（C++11 std::move_backward）。C++98
  // 适配：逐元素 move_if_noexcept 赋值，从后往前处理保证重叠区间安全；
  // 有 tag 移动赋值的元素真正搬移（只要求 MoveAssignable，move-only 中间
  // insert 由此可用），无 tag 移动入口的类型退化为拷贝。
  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_insert_aux_shift_right(iterator __position)
    {
      pointer __last = this->_M_impl._M_finish - 2;
      pointer __result = this->_M_impl._M_finish - 1;
      while (__last != __position.base())
	{
	  --__last;
	  --__result;
	  detail::container::__vector_assign_arg(
	      *__result, cxx14::move_if_noexcept(*__last));
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_insert_aux(iterator __position, const _Tp& __x)
    {
      if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	{
	  // 先拷贝新值再搬移：拷贝构造抛异常时尾部元素标记/已有元素都未被
	  // 改动（强异常保证，[vector.modifiers]/1）；且实参可能引用本容器
	  // 元素（insert(p, v[i])），拷贝必须发生在右移之前。
	  _Tp __x_copy = __x;
	  _M_insert_aux_grow_one();
	  _M_insert_aux_shift_right(__position);
	  *__position = __x_copy;
	}
      else
	_M_realloc_insert(__position, __x);
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_fill_insert(iterator __position, size_type __n, const value_type& __x)
    {
      if (__n != 0)
	{
	  if (size_type(this->_M_impl._M_end_of_storage
			- this->_M_impl._M_finish) >= __n)
	    {
	      value_type __x_copy = __x;
	      const size_type __elems_after = end() - __position;
	      pointer __old_finish(this->_M_impl._M_finish);
	      if (__elems_after > __n)
		{
		  detail::container::__vector_uninitialized_move_a(this->_M_impl._M_finish - __n,
					      this->_M_impl._M_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish += __n;
		  cxx14::copy_backward(__position.base(),
					  __old_finish - __n, __old_finish);
		  cxx14::fill(__position.base(), __position.base() + __n,
			    __x_copy);
		}
	      else
		{
		  this->_M_impl._M_finish =
		    detail::container::__uninitialized_fill_n_a(this->_M_impl._M_finish,
						  __n - __elems_after,
						  __x_copy,
						  _M_get_Tp_allocator());
		  detail::container::__vector_uninitialized_move_a(__position.base(), __old_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish += __elems_after;
		  cxx14::fill(__position.base(), __old_finish, __x_copy);
		}
	    }
	  else
	    {
	      const size_type __len =
		_M_check_len(__n, "vector::_M_fill_insert");
	      const size_type __elems_before = __position - begin();
	      pointer __new_start(this->_M_allocate(__len));
	      pointer __new_finish(__new_start);
	      try
		{
		  // See _M_insert_aux above.
		  detail::container::__uninitialized_fill_n_a(__new_start + __elems_before,
						__n, __x,
						_M_get_Tp_allocator());
		  __new_finish = pointer();

		  __new_finish
		    = detail::container::__uninitialized_move_if_noexcept_a
		    (this->_M_impl._M_start, __position.base(),
		     __new_start, _M_get_Tp_allocator());

		  __new_finish += __n;

		  __new_finish
		    = detail::container::__uninitialized_move_if_noexcept_a
		    (__position.base(), this->_M_impl._M_finish,
		     __new_finish, _M_get_Tp_allocator());
		}
	      catch(...)
		{
		  if (!__new_finish)
		    detail::container::__vector_destroy(__new_start + __elems_before,
				  __new_start + __elems_before + __n,
				  _M_get_Tp_allocator());
		  else
		    detail::container::__vector_destroy(__new_start, __new_finish,
				  _M_get_Tp_allocator());
		  _M_deallocate(__new_start, __len);
		  throw;
		}
	      detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			    _M_get_Tp_allocator());
	      _M_deallocate(this->_M_impl._M_start,
			    this->_M_impl._M_end_of_storage
			    - this->_M_impl._M_start);
	      this->_M_impl._M_start = __new_start;
	      this->_M_impl._M_finish = __new_finish;
	      this->_M_impl._M_end_of_storage = __new_start + __len;
	    }
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_default_append(size_type __n)
    {
      if (__n != 0)
	{
	  if (size_type(this->_M_impl._M_end_of_storage
			- this->_M_impl._M_finish) >= __n)
	    {
	      this->_M_impl._M_finish =
		detail::container::__uninitialized_default_n_a(this->_M_impl._M_finish,
						 __n, _M_get_Tp_allocator());
	    }
	  else
	    {
	      const size_type __len =
		_M_check_len(__n, "vector::_M_default_append");
	      pointer __new_start(this->_M_allocate(__len));
	      pointer __new_finish(__new_start);
	      try
		{
		  __new_finish
		    = detail::container::__uninitialized_move_if_noexcept_a
		    (this->_M_impl._M_start, this->_M_impl._M_finish,
		     __new_start, _M_get_Tp_allocator());
		  __new_finish =
		    detail::container::__uninitialized_default_n_a(__new_finish, __n,
						     _M_get_Tp_allocator());
		}
	      catch(...)
		{
		  detail::container::__vector_destroy(__new_start, __new_finish,
				_M_get_Tp_allocator());
		  _M_deallocate(__new_start, __len);
		  throw;
		}
	      detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			    _M_get_Tp_allocator());
	      _M_deallocate(this->_M_impl._M_start,
			    this->_M_impl._M_end_of_storage
			    - this->_M_impl._M_start);
	      this->_M_impl._M_start = __new_start;
	      this->_M_impl._M_finish = __new_finish;
	      this->_M_impl._M_end_of_storage = __new_start + __len;
	    }
	}
    }

  template<typename _Tp, typename _Alloc>
    bool
    vector<_Tp, _Alloc>::
    _M_shrink_to_fit()
    {
      if (capacity() == size())
	return false;
      return detail::container::__vector_shrink_to_fit(*this);
    }

  template<typename _Tp, typename _Alloc>
    template<typename _InputIterator>
      void
      vector<_Tp, _Alloc>::
      _M_range_insert(iterator __pos, _InputIterator __first,
		      _InputIterator __last, cxx14::input_iterator_tag)
      {
	for (; __first != __last; ++__first)
	  {
	    __pos = insert(__pos, *__first);
	    ++__pos;
	  }
      }

  template<typename _Tp, typename _Alloc>
    template<typename _ForwardIterator>
      void
      vector<_Tp, _Alloc>::
      _M_range_insert(iterator __position, _ForwardIterator __first,
		      _ForwardIterator __last, cxx14::forward_iterator_tag)
      {
	if (__first != __last)
	  {
	    const size_type __n = cxx14::distance(__first, __last);
	    if (size_type(this->_M_impl._M_end_of_storage
			  - this->_M_impl._M_finish) >= __n)
	      {
		const size_type __elems_after = end() - __position;
		pointer __old_finish(this->_M_impl._M_finish);
		if (__elems_after > __n)
		  {
		    detail::container::__vector_uninitialized_move_a(this->_M_impl._M_finish - __n,
						this->_M_impl._M_finish,
						this->_M_impl._M_finish,
						_M_get_Tp_allocator());
		    this->_M_impl._M_finish += __n;
		    cxx14::copy_backward(__position.base(),
					    __old_finish - __n, __old_finish);
		    cxx14::copy(__first, __last, __position);
		  }
		else
		  {
		    _ForwardIterator __mid = __first;
		    cxx14::advance(__mid, __elems_after);
		    detail::container::__uninitialized_copy_a(__mid, __last,
						this->_M_impl._M_finish,
						_M_get_Tp_allocator());
		    this->_M_impl._M_finish += __n - __elems_after;
		    detail::container::__vector_uninitialized_move_a(__position.base(),
						__old_finish,
						this->_M_impl._M_finish,
						_M_get_Tp_allocator());
		    this->_M_impl._M_finish += __elems_after;
		    cxx14::copy(__first, __mid, __position);
		  }
	      }
	    else
	      {
		const size_type __len =
		  _M_check_len(__n, "vector::_M_range_insert");
		pointer __new_start(this->_M_allocate(__len));
		pointer __new_finish(__new_start);
		try
		  {
		    __new_finish
		      = detail::container::__uninitialized_move_if_noexcept_a
		      (this->_M_impl._M_start, __position.base(),
		       __new_start, _M_get_Tp_allocator());
		    __new_finish
		      = detail::container::__uninitialized_copy_a(__first, __last,
						    __new_finish,
						    _M_get_Tp_allocator());
		    __new_finish
		      = detail::container::__uninitialized_move_if_noexcept_a
		      (__position.base(), this->_M_impl._M_finish,
		       __new_finish, _M_get_Tp_allocator());
		  }
		catch(...)
		  {
		    detail::container::__vector_destroy(__new_start, __new_finish,
				  _M_get_Tp_allocator());
		    _M_deallocate(__new_start, __len);
		    throw;
		  }
		detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			      _M_get_Tp_allocator());
		_M_deallocate(this->_M_impl._M_start,
			      this->_M_impl._M_end_of_storage
			      - this->_M_impl._M_start);
		this->_M_impl._M_start = __new_start;
		this->_M_impl._M_finish = __new_finish;
		this->_M_impl._M_end_of_storage = __new_start + __len;
	      }
	  }
      }

  // vector<bool>
  template<typename _Alloc>
    void
    vector<bool, _Alloc>::
    _M_reallocate(size_type __n)
    {
      _Bit_pointer __q = this->_M_allocate(__n);
      iterator __start(cxx14::addressof(*__q), 0);
      this->_M_impl._M_finish = _M_copy_aligned(begin(), end(), __start);
      this->_M_deallocate();
      this->_M_impl._M_start = __start;
      this->_M_impl._M_end_of_storage = __q + _S_nword(__n);
    }

  template<typename _Alloc>
    void
    vector<bool, _Alloc>::
    _M_fill_insert(iterator __position, size_type __n, bool __x)
    {
      if (__n == 0)
	return;
      if (capacity() - size() >= __n)
	{
	  cxx14::copy_backward(__position, end(),
			     this->_M_impl._M_finish + difference_type(__n));
	  cxx14::fill(__position, __position + difference_type(__n), __x);
	  this->_M_impl._M_finish += difference_type(__n);
	}
      else
	{
	  const size_type __len =
	    _M_check_len(__n, "vector<bool>::_M_fill_insert");
	  _Bit_pointer __q = this->_M_allocate(__len);
	  iterator __start(cxx14::addressof(*__q), 0);
	  iterator __i = _M_copy_aligned(begin(), __position, __start);
	  cxx14::fill(__i, __i + difference_type(__n), __x);
	  this->_M_impl._M_finish = cxx14::copy(__position, end(),
					      __i + difference_type(__n));
	  this->_M_deallocate();
	  this->_M_impl._M_end_of_storage = __q + _S_nword(__len);
	  this->_M_impl._M_start = __start;
	}
    }

  template<typename _Alloc>
    template<typename _ForwardIterator>
      void
      vector<bool, _Alloc>::
      _M_insert_range(iterator __position, _ForwardIterator __first,
		      _ForwardIterator __last, cxx14::forward_iterator_tag)
      {
	if (__first != __last)
	  {
	    size_type __n = cxx14::distance(__first, __last);
	    if (capacity() - size() >= __n)
	      {
		cxx14::copy_backward(__position, end(),
				   this->_M_impl._M_finish
				   + difference_type(__n));
		cxx14::copy(__first, __last, __position);
		this->_M_impl._M_finish += difference_type(__n);
	      }
	    else
	      {
		const size_type __len =
		  _M_check_len(__n, "vector<bool>::_M_insert_range");
		_Bit_pointer __q = this->_M_allocate(__len);
		iterator __start(cxx14::addressof(*__q), 0);
		iterator __i = _M_copy_aligned(begin(), __position, __start);
		__i = cxx14::copy(__first, __last, __i);
		this->_M_impl._M_finish = cxx14::copy(__position, end(), __i);
		this->_M_deallocate();
		this->_M_impl._M_end_of_storage = __q + _S_nword(__len);
		this->_M_impl._M_start = __start;
	      }
	  }
      }

  template<typename _Alloc>
    void
    vector<bool, _Alloc>::
    _M_insert_aux(iterator __position, bool __x)
    {
      if (this->_M_impl._M_finish._M_p != this->_M_impl._M_end_addr())
	{
	  cxx14::copy_backward(__position, this->_M_impl._M_finish,
			     this->_M_impl._M_finish + 1);
	  *__position = __x;
	  ++this->_M_impl._M_finish;
	}
      else
	{
	  const size_type __len =
	    _M_check_len(size_type(1), "vector<bool>::_M_insert_aux");
	  _Bit_pointer __q = this->_M_allocate(__len);
	  iterator __start(cxx14::addressof(*__q), 0);
	  iterator __i = _M_copy_aligned(begin(), __position, __start);
	  *__i++ = __x;
	  this->_M_impl._M_finish = cxx14::copy(__position, end(), __i);
	  this->_M_deallocate();
	  this->_M_impl._M_end_of_storage = __q + _S_nword(__len);
	  this->_M_impl._M_start = __start;
	}
    }

  template<typename _Alloc>
    typename vector<bool, _Alloc>::iterator
    vector<bool, _Alloc>::
    _M_erase(iterator __position)
    {
      if (__position + 1 != end())
        cxx14::copy(__position + 1, end(), __position);
      --this->_M_impl._M_finish;
      return __position;
    }

  template<typename _Alloc>
    typename vector<bool, _Alloc>::iterator
    vector<bool, _Alloc>::
    _M_erase(iterator __first, iterator __last)
    {
      if (__first != __last)
	_M_erase_at_end(cxx14::copy(__last, end(), __first));
      return __first;
    }

  template<typename _Alloc>
    bool
    vector<bool, _Alloc>::
    _M_shrink_to_fit()
    {
      if (capacity() - size() < int(_S_word_bit))
	return false;
      try
	{
	  _M_reallocate(size());
	  return true;
	}
      catch(...)
	{ return false; }
    }

// cxx14 适配：GCC 变参 / 右值引用接口的定长 + tag 形态实现

  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_insert_aux_arg(iterator __position, const _Arg& __arg)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  _M_insert_aux_arg_spare(
	      __position, __arg,
	      cxx14::integral_constant<
		  bool,
		  detail::container::
		      __vector_insert_arg_needs_temp<_Tp, _Arg>::value>());
	else
	  _M_realloc_insert(__position, __arg);
      }

  // 原地插入（有备容量）普通路径：末尾赋值不需要再构造新值，保持原顺序。
  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
			      cxx14::false_type)
      {
	_M_insert_aux_grow_one();
	_M_insert_aux_shift_right(__position);
	detail::container::__vector_assign_arg(*__position, __arg);
      }

  // 原地插入（有备容量）tag 载体路径：末尾赋值可能经 T(tag) 构造（可能抛
  // 异常），先把新值构造到临时对象；构造抛异常时容器 size/布局/元素值均不变
  // （强异常保证）。
  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
			      cxx14::true_type)
      {
	cxx14::move_detail::aligned_buffer<_Tp> __buf;
	_Tp* __tmp = __buf._M_ptr();
	detail::container::__vector_construct_arg<_Tp_alloc_type>(
	    this->_M_impl, __tmp, __arg);
	try
	  {
	    _M_insert_aux_grow_one();
	    _M_insert_aux_shift_right(__position);
	    detail::container::__vector_assign_arg(
		*__position, cxx14::tag<_Tp>(*__tmp));
	  }
	catch(...)
	  {
	    _Alloc_traits::destroy(this->_M_impl, __tmp);
	    throw;
	  }
	_Alloc_traits::destroy(this->_M_impl, __tmp);
      }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    insert(const_iterator __position, const cxx14::tag<value_type>& __x)
    {
      const size_type __n = __position - cbegin();
      if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage
	  && __position == end())
	{
	  detail::container::__vector_construct_tag<_Tp_alloc_type>(
	      this->_M_impl, this->_M_impl._M_finish, __x);
	  ++this->_M_impl._M_finish;
	}
      else
	_M_insert_aux_arg(__position._M_const_cast(), __x);
      return iterator(this->_M_impl._M_start + __n);
    }

  // emplace_back 扩容路径（GCC vector.tcc 的 _M_emplace_back_aux 变参
  // 形态）。新元素由 __ctor 在新存储上就地构造（不经过临时对象），随后把旧
  // 元素 move_if_noexcept 搬入；构造新元素抛异常时回滚新块（强保证）。
  template<typename _Tp, typename _Alloc>
    template<typename _Ctor>
      void
      vector<_Tp, _Alloc>::
      _M_emplace_back_aux_ctor(const _Ctor& __ctor)
      {
	const size_type __len =
	  _M_check_len(size_type(1), "vector::_M_emplace_back_aux");
	pointer __new_start(this->_M_allocate(__len));
	pointer __new_finish(__new_start);
	try
	  {
	    __ctor(__new_start + size());
	    __new_finish = pointer();

	    __new_finish
	      = detail::container::__uninitialized_move_if_noexcept_a
	      (this->_M_impl._M_start, this->_M_impl._M_finish,
	       __new_start, _M_get_Tp_allocator());

	    ++__new_finish;
	  }
	catch (...)
	  {
	    if (!__new_finish)
	      _Alloc_traits::destroy(this->_M_impl, __new_start + size());
	    else
	      detail::container::__vector_destroy(__new_start, __new_finish,
					  _M_get_Tp_allocator());
	    _M_deallocate(__new_start, __len);
	    throw;
	  }
	detail::container::__vector_destroy(this->_M_impl._M_start,
				    this->_M_impl._M_finish,
				    _M_get_Tp_allocator());
	_M_deallocate(this->_M_impl._M_start,
		      this->_M_impl._M_end_of_storage
		      - this->_M_impl._M_start);
	this->_M_impl._M_start = __new_start;
	this->_M_impl._M_finish = __new_finish;
	this->_M_impl._M_end_of_storage = __new_start + __len;
      }

  // GCC: stl_bvector.h 尾部（C++11 分支）+ vector.tcc 尾部（C++11 分支）的
  // std::hash<vector<bool>> 特化。DR 1182 起它是标准库的一部分，C++14 口径下
  // 该分支被选中，故用 cxx14 的 hash 支撑设施落地：
  //   声明 -> cxx14::hash 偏特化（与 GCC 相同继承 __hash_base）；
  //   定义 -> 对完整 _Bit_type 字按字节哈希，尾部不完整字先屏蔽高位再哈希。
  // 数值：本库 _Hash_impl 为 FNV-1a（GCC 用 murmur2），跨实现数值不承诺一致，
  // 只要求同进程内稳定/相等内容等值（文档 §4 记录）。
  template<typename _Alloc>
    struct hash< vector<bool, _Alloc> >
    : public detail::container::__hash_base< ::std::size_t, vector<bool, _Alloc> >
    {
      ::std::size_t
      operator()(const vector<bool, _Alloc>& __b) const CXX14_DETAIL_NOEXCEPT;
    };

  template<typename _Alloc>
    ::std::size_t
    hash< vector<bool, _Alloc> >::
    operator()(const vector<bool, _Alloc>& __b) const CXX14_DETAIL_NOEXCEPT
    {
      ::std::size_t __hash = 0;
      const ::std::size_t __words = __b.size() / _S_word_bit;
      if (__words)
	{
	  const ::std::size_t __clength = __words * sizeof(_Bit_type);
	  __hash = detail::container::_Hash_impl::hash(__b._M_impl._M_start._M_p,
						       __clength);
	}

      const ::std::size_t __extrabits = __b.size() % _S_word_bit;
      if (__extrabits)
	{
	  _Bit_type __hiword = *__b._M_impl._M_finish._M_p;
	  __hiword &= ~((~static_cast<_Bit_type>(0)) << __extrabits);

	  const ::std::size_t __clength
	    = (__extrabits + CHAR_BIT - 1) / CHAR_BIT;
	  if (__words)
	    __hash = detail::container::_Hash_impl::hash(&__hiword, __clength,
							 __hash);
	  else
	    __hash = detail::container::_Hash_impl::hash(&__hiword, __clength);
	}

      return __hash;
    }

} // namespace cxx14

CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_CONTAINER_VECTOR_HPP
