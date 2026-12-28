// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_ALIGNED_BUFFER_HPP
#define CXX14_DETAIL_ALIGNED_BUFFER_HPP 1

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{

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

}
}

#endif
