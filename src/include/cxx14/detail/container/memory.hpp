#ifndef _CXX14_CONTAINER_MEMORY_HPP
#define _CXX14_CONTAINER_MEMORY_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_construct.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2001-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/detail/container/memory.hpp —— 容器支撑层：原始内存与未初始化存储
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - bits/stl_construct.h       （_Construct / _Destroy / addressof）
//   - bits/stl_uninitialized.h   （uninitialized_copy/copy_n/fill/fill_n 及
//                                 __uninitialized_*_a 分配器版本、异常安全）
//   - bits/allocated_ptr.h       （__allocated_ptr 异常安全分配守卫）
//
// C++98 改造约定：
//   - namespace std → cxx14（公共构造/销毁设施在顶层；内部 helper 放
//     cxx14::detail::container，避免与 smart_ptr 兼容层重名）。
//   - C++11 的完美转发 `_Args&&...` → 0~8 元固定重载；转发走
//     cxx14::variadic::construct（引用实参由 construct_param 折叠）。
//   - GCC 的平凡类型快速路径（__is_trivial/__is_trivially_constructible 等）
//     需要内建 trait，按本库纪律不使用内建 trait → **统一走逐元素循环**
//     （语义等价，少量性能差异，文档写明）。
//   - C++17 废弃的 get_temporary_buffer / raw_storage_iterator 不实现。
// ===========================================================================

#include <cstddef>
#include <new>

#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/iterator.hpp>

namespace cxx14
{

// ---------------------------------------------------------------------------
// 1. addressof（GCC: bits/stl_construct.h 用 std::__addressof 的等价物）
// ---------------------------------------------------------------------------
template <typename _Tp>
inline _Tp *
addressof(_Tp &__r) throw()
{
	return reinterpret_cast<_Tp *>(
		&const_cast<char &>(reinterpret_cast<const volatile char &>(__r)));
}

// ---------------------------------------------------------------------------
// 2. 构造/销毁（GCC: bits/stl_construct.h 的 _Construct/_Destroy）
// ---------------------------------------------------------------------------
namespace detail
{
namespace container
{

template <typename _T1>
inline void
_Construct(_T1 *__p)
{
	::new (static_cast<void *>(__p)) _T1();
}

template <typename _T1, typename _T2>
inline void
_Construct(_T1 *__p, const _T2 &__value)
{
	::new (static_cast<void *>(__p)) _T1(__value);
}

template <typename _T1, typename _T2, typename _T3>
inline void
_Construct(_T1 *__p, const _T2 &__v1, const _T3 &__v2)
{
	::new (static_cast<void *>(__p)) _T1(__v1, __v2);
}

template <typename _Tp>
inline void
_Destroy(_Tp *__pointer)
{
	__pointer->~_Tp();
}

} // namespace container
} // namespace detail

// 公共销毁设施（GCC 6.4 只有内部 _Destroy；C++17 的 std::destroy 这里提前
// 提供等价物，容器任务可直接用）。
template <typename _ForwardIterator>
inline void
destroy(_ForwardIterator __first, _ForwardIterator __last)
{
	for (; __first != __last; ++__first)
		detail::container::_Destroy(cxx14::addressof(*__first));
}

template <typename _ForwardIterator, typename _Size>
inline _ForwardIterator
destroy_n(_ForwardIterator __first, _Size __n)
{
	for (; __n > 0; --__n, ++__first)
		detail::container::_Destroy(cxx14::addressof(*__first));
	return __first;
}

// GCC 源码里的 std::_Destroy / std::_Destroy_n（容器改造时名字可直接套用）。
template <typename _ForwardIterator>
inline void
_Destroy(_ForwardIterator __first, _ForwardIterator __last)
{
	cxx14::destroy(__first, __last);
}

template <typename _ForwardIterator, typename _Size>
inline _ForwardIterator
_Destroy_n(_ForwardIterator __first, _Size __n)
{
	return cxx14::destroy_n(__first, __n);
}

// ---------------------------------------------------------------------------
// 3. 未初始化拷贝/填充（GCC: bits/stl_uninitialized.h）
//    异常安全：构造到第 K 个元素抛异常时，销毁已构造的 [result, cur)。
// ---------------------------------------------------------------------------
template <typename _InputIterator, typename _ForwardIterator>
_ForwardIterator
uninitialized_copy(_InputIterator __first, _InputIterator __last,
				   _ForwardIterator __result)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __result;
	try
	{
		for (; __first != __last; ++__first, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(*__first);
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__result, __cur);
		throw;
	}
}

template <typename _InputIterator, typename _Size, typename _ForwardIterator>
_ForwardIterator
uninitialized_copy_n(_InputIterator __first, _Size __n,
					 _ForwardIterator __result)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __result;
	try
	{
		for (; __n > 0; --__n, ++__first, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(*__first);
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__result, __cur);
		throw;
	}
}

template <typename _ForwardIterator, typename _Tp>
void
uninitialized_fill(_ForwardIterator __first, _ForwardIterator __last,
				   const _Tp &__x)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __first;
	try
	{
		for (; __cur != __last; ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(__x);
	}
	catch (...)
	{
		cxx14::destroy(__first, __cur);
		throw;
	}
}

template <typename _ForwardIterator, typename _Size, typename _Tp>
_ForwardIterator
uninitialized_fill_n(_ForwardIterator __first, _Size __n, const _Tp &__x)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(__x);
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__first, __cur);
		throw;
	}
}

// 默认值初始化填充（GCC: __uninitialized_default_n_a 的等价物；C++98 无
// value-initialization 差异，直接 T()）。
template <typename _ForwardIterator, typename _Size>
_ForwardIterator
uninitialized_default_n(_ForwardIterator __first, _Size __n)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur))) _ValueType();
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__first, __cur);
		throw;
	}
}

// ---------------------------------------------------------------------------
// 4. 分配器版本（GCC: stl_uninitialized.h 的 __uninitialized_*_a）
//    简化契约：构造统一走 allocator_traits::construct；destroy 统一走
//    allocator_traits::destroy（容器传入的分配器不参与钩子探测）。
// ---------------------------------------------------------------------------
namespace detail
{
namespace container
{

template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_copy_a(_InputIterator __first, _InputIterator __last,
					   _ForwardIterator __result, _Alloc &__alloc)
{
	_ForwardIterator __cur = __result;
	try
	{
		for (; __first != __last; ++__first, ++__cur)
			allocator_traits<_Alloc>::construct(__alloc,
												cxx14::addressof(*__cur),
												*__first);
		return __cur;
	}
	catch (...)
	{
		for (_ForwardIterator __i = __result; __i != __cur; ++__i)
			allocator_traits<_Alloc>::destroy(__alloc,
											  cxx14::addressof(*__i));
		throw;
	}
}

template <typename _ForwardIterator, typename _Size, typename _Alloc>
_ForwardIterator
__uninitialized_default_n_a(_ForwardIterator __first, _Size __n,
							_Alloc &__alloc)
{
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			allocator_traits<_Alloc>::construct(__alloc,
												cxx14::addressof(*__cur));
		return __cur;
	}
	catch (...)
	{
		for (_ForwardIterator __i = __first; __i != __cur; ++__i)
			allocator_traits<_Alloc>::destroy(__alloc,
											  cxx14::addressof(*__i));
		throw;
	}
}

template <typename _ForwardIterator, typename _Size, typename _Tp,
		  typename _Alloc>
_ForwardIterator
__uninitialized_fill_n_a(_ForwardIterator __first, _Size __n, const _Tp &__x,
						 _Alloc &__alloc)
{
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			allocator_traits<_Alloc>::construct(__alloc,
												cxx14::addressof(*__cur),
												__x);
		return __cur;
	}
	catch (...)
	{
		for (_ForwardIterator __i = __first; __i != __cur; ++__i)
			allocator_traits<_Alloc>::destroy(__alloc,
											  cxx14::addressof(*__i));
		throw;
	}
}

// ---------------------------------------------------------------------------
// 5. __allocated_ptr（GCC: bits/allocated_ptr.h）
//    异常安全分配守卫：分配 1 个元素后若后续构造抛异常，析构时归还。
// ---------------------------------------------------------------------------
template <typename _Alloc>
class __allocated_ptr
{
  public:
	typedef typename _Alloc::value_type value_type;
	typedef value_type *pointer;

	__allocated_ptr(_Alloc &__a, pointer __ptr)
		: _M_alloc(&__a), _M_ptr(__ptr)
	{
	}

	template <typename _Ptr>
	__allocated_ptr(_Alloc &__a, _Ptr __ptr)
		: _M_alloc(&__a), _M_ptr(__ptr)
	{
	}

	~__allocated_ptr()
	{
		if (_M_ptr != 0)
			_S_deallocate(_M_alloc, _M_ptr, 1);
	}

	value_type *
	get() const
	{
		return _M_ptr;
	}

	value_type *
	release()
	{
		value_type *__ptr = _M_ptr;
		_M_ptr = 0;
		return __ptr;
	}

	void reset(value_type *__p = 0)
	{
		if (_M_ptr != 0)
			_S_deallocate(_M_alloc, _M_ptr, 1);
		_M_ptr = __p;
	}

  private:
	// C++98 没有 = delete：用私有未定义声明等价（GCC 原文的删除接口）。
	__allocated_ptr(const __allocated_ptr &);
	__allocated_ptr &operator=(const __allocated_ptr &);

	static void
	_S_deallocate(_Alloc *__a, value_type *__p, std::size_t __n)
	{
		allocator_traits<_Alloc>::deallocate(*__a, __p, __n);
	}

	_Alloc *_M_alloc;
	value_type *_M_ptr;
};

template <typename _Alloc>
inline __allocated_ptr<_Alloc>
__allocate_guarded(_Alloc &__a)
{
	return __allocated_ptr<_Alloc>(__a, __a.allocate(1));
}

} // namespace container
} // namespace detail

} // namespace cxx14

#endif // _CXX14_CONTAINER_MEMORY_HPP
