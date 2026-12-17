// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_ALIGNED_BUFFER_HPP
#define CXX14_DETAIL_ALIGNED_BUFFER_HPP 1

// cxx14/detail/platform/support/aligned_buffer.hpp —— 统一对齐存储缓冲区
//
// 库内对齐存储的唯一实现：底层复用规范 cxx14::aligned_storage，向上提供
// _M_addr()/_M_ptr() 访问；move 的载体、哈希节点、smart_ptr 控制块都只做薄封装。
//
// 对齐能力与 aligned_storage 完全一致：1/2/4/8/16/32/64/128/256 对齐桶内（含
// over-aligned）均支持；超范围/非法对齐在实例化 ::type 时由 aligned_storage 主
// 模板（只声明不定义）编译期拒绝，不会静默错位。存储大小/对齐 =
// max(sizeof(T), alignof(T))，不改变任何公开类型的布局。

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{

// aligned_buffer<T>：大小 sizeof(T)、对齐 alignof(T) 的 POD 存储区。
// 用法与 GCC 的 __aligned_buffer 扩展一致：节点/载体只保存本缓冲区，
// 对象由上层 placement new 就地构造、显式析构（缓冲区本身不构造 T）。
template <typename _Tp>
struct aligned_buffer
{
	typedef typename ::cxx14::aligned_storage<
	    sizeof(_Tp), ::cxx14::alignment_of<_Tp>::value>::type _Storage;

	_Storage _M_storage;

	void *
	_M_addr()
	{
		return static_cast<void *>(&_M_storage);
	}

	const void *
	_M_addr() const
	{
		return static_cast<const void *>(&_M_storage);
	}

	_Tp *
	_M_ptr()
	{
		return static_cast<_Tp *>(_M_addr());
	}

	const _Tp *
	_M_ptr() const
	{
		return static_cast<const _Tp *>(_M_addr());
	}
};

} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_ALIGNED_BUFFER_HPP
