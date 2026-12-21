#ifndef CXX14_CONTAINER_ALLOCATED_PTR_HPP
#define CXX14_CONTAINER_ALLOCATED_PTR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// 许可与来源（派生作品，必须随分发保留）
//
// 本文件改造自 GCC 6.4 libstdc++（GNU ISO C++ Library）对应实现，属
// GCC 6.4 libstdc++ 的衍生作品。版权归 Free Software Foundation, Inc. 所有，
// 按 GNU GPL v3（或更新版本）+ GCC Runtime Library Exception v3.1 授权发布；
// 原文件版权行与许可声明如下（逐字保留）。
//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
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

// cxx14/detail/container/allocated_ptr.hpp —— __allocated_ptr / __allocate_guarded
//
// 来源（GCC 6.4 libstdc++ bits/allocated_ptr.h，C++14 分支，按本库 C++98 口径
// 改造）。这是**唯一**归属：容器支撑层 <detail/container/memory.hpp> 与
// 智能指针控制块（smart_ptr 模块）直接 using 本实体。
//
// C++98 适配：
//   * GCC 的移动构造/移动赋值（= default / = delete）→ C++98 无移动语义；
//     调用点 `auto __guard = std::__allocate_guarded(__a);` 依赖返回值初始化，
//     故提供**接管式拷贝构造**（源对象置空，语义等价于 GCC 的移动），
//     拷贝赋值仍私有未定义（GCC 原文 = delete；调用点改用 reset()）。
//   * `~__allocated_ptr` 的 `_S_deallocate` 走 allocator_traits::deallocate。

#include <cstddef>

#include <cxx14/detail/container/allocator.hpp>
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

// 异常安全分配守卫：分配 1 个元素后若后续构造抛异常，析构时归还。
template <typename _Alloc>
class __allocated_ptr
{
  public:
	typedef typename _Alloc::value_type value_type;
	typedef value_type *pointer;

	// GCC 6.4 bits/allocated_ptr.h:52：接管裸指针的构造为无条件 noexcept
	// （只存两个指针，不调用分配器/元素操作）。A-CONTAINER-1.1.5-005。
	__allocated_ptr(_Alloc &__a, pointer __ptr) CXX14_DETAIL_NOEXCEPT
		: _M_alloc(&__a), _M_ptr(__ptr)
	{
	}

	// 注：GCC 6.4 的 `_Ptr` 模板 ctor（bits/allocated_ptr.h:59-65）**没有**
	// noexcept（_M_ptr 转换可能涉及 pointer_traits::pointer_to），故此处不标；
	// 保持与 GCC 6.4 一致。
	template <typename _Ptr>
	__allocated_ptr(_Alloc &__a, _Ptr __ptr)
		: _M_alloc(&__a), _M_ptr(__ptr)
	{
	}

	// cxx14 适配：GCC 的移动构造 → 接管式拷贝构造（非 GCC 原文；源对象置空）。
	// 只用于 __allocate_guarded 的返回值初始化，等价于 GCC 的移动语义。
	// GCC 6.4 bits/allocated_ptr.h:65 的移动构造为无条件 noexcept；本 C++98
	// 等价物只复制两个指针并把源置空，同样无条件不抛。A-CONTAINER-1.1.5-005。
	__allocated_ptr(const __allocated_ptr &__o) CXX14_DETAIL_NOEXCEPT
		: _M_alloc(__o._M_alloc), _M_ptr(__o._M_ptr)
	{
		const_cast<__allocated_ptr &>(__o)._M_ptr = 0;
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

	void
	reset(value_type *__p = 0)
	{
		if (_M_ptr != 0)
			_S_deallocate(_M_alloc, _M_ptr, 1);
		_M_ptr = __p;
	}

  private:
	// C++98 没有 = delete：用私有未定义声明等价（GCC 原文的删除接口）。
	__allocated_ptr &operator=(const __allocated_ptr &);

	static void
	_S_deallocate(_Alloc *__a, value_type *__p, ::std::size_t __n)
	{
		// cxx14 适配：C++98 分配器契约保证直接 deallocate（非 GCC 原文的
		// allocator_traits 路径）；这样也兼容只有 rebind/allocate/deallocate
		// 的最小 C++98 分配器（如 smart_ptr 测试的 CountingAlloc）。
		__a->deallocate(__p, __n);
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

CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_CONTAINER_ALLOCATED_PTR_HPP
