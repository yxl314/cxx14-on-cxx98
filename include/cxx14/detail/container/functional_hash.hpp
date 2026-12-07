#ifndef _CXX14_CONTAINER_FUNCTIONAL_HASH_HPP
#define _CXX14_CONTAINER_FUNCTIONAL_HASH_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/functional_hash.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2007-2016 Free Software Foundation, Inc.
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
// cxx14/detail/container/functional_hash.hpp —— 容器支撑层：hash
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - bits/functional_hash.h （hash 主模板 / __hash_base / 整型、浮点特化）
//   - src/c++11/hash_bytes.cc（_Hash_bytes 的实现；**参考树只有声明**，
//     本头用等价的 FNV-1a 字节哈希重写，见文档 §3）
//
// cxx14::hash 的**唯一实体**（主模板 + 全部显式/偏特化，含 hash<_Tp*> 指针
// 偏特化）：任何需要 hash 的模块（functional/container/tuple/utility/bitset/
// typeindex/algorithm 等）经各自 DAG 到达本头即可获得完整 hash，满足单模块
// 头自足契约（BUG-CXX14-003 修复）。
//
// 历史与修复（BUG-CXX14-003）：旧实现把 `hash<_Tp*>` 偏特化放在
// smart_ptr/unique_ptr.hpp（该头只声明主模板 + 自备指针偏特化以支持
// hash<unique_ptr<...>> 特化），导致只包含 functional/container 等单模块
// 聚合头时 `hash<T*>` 落回主模板、在 `static_cast<std::size_t>(指针)` 处
// 硬错（伞头可用只是因为伞头先包含容器、后包含 smart_ptr）。现把
// `hash<_Tp*>` 收敛到本头，unique_ptr.hpp 只 include 本头，全库单一定义、
// 不再有跨模块重复定义风险，也不再依赖包含顺序（容器先于/后于 smart_ptr
// 均合法）。
//
// C++98 改造约定：
//   - namespace std → cxx14；__hash_base 放 detail::container（顶层
//     cxx14::__hash_base 已被 smart_ptr 兼容层占用）。
//   - C++11 的 noexcept → 去掉；long long/char16_t/char32_t/__int128 特化
//     不提供（C++98 -pedantic 下会告警，且非容器必需）。
//   - FNV-1a 字节哈希对应 GCC 的 _Hash_bytes（GCC 用 Murmur2，跨编译器数值
//     不承诺一致；容器只要求同进程内稳定，doc 说明）。
// ===========================================================================

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace container
{

// GCC: std::__hash_base
template <typename _Result, typename _Arg>
struct __hash_base
{
	typedef _Result result_type;
	typedef _Arg argument_type;
};

// FNV-1a 乘法素数（按 std::size_t 宽度取对应版本）。
//
// 为什么不能直接写 `1099511628211UL`：C++98 没有 long long，而 LLP64 数据模型
// （Windows x64：long 仍是 32 位、指针/size_t 是 64 位）下 unsigned long 只有
// 32 位，放不下 64 位的 FNV 素数，编译器只好退化为扩展类型 unsigned long long，
// -pedantic 下报 -Wlong-long（Windows g++ 16.2 实测 17 处）。这里改用两个能放进
// 32 位的片段在 std::size_t 内拼装，纯 C++98、不依赖扩展整型：
//   - 64 位 size_t：0x100000001B3 = (0x100 << 32) | 0x1B3，即 FNV-1a-64 素数；
//   - 32 位 size_t：64 位素数无法表示，改用 FNV-1a-32 素数 0x01000193（若直接
//     截断会退化成 0x1B3(435)，混合效果极差）。
// 移位拆成两步 (x << 16) << 16，保证 32 位 size_t 上移位量仍小于位宽，不触发
// 未定义行为（高位自然移出）。哈希数值本就不承诺跨位宽一致（见文件头说明），
// 容器只要求同进程内稳定。
inline ::std::size_t
_hash_prime()
{
	return sizeof(::std::size_t) > 4
		? (((static_cast< ::std::size_t>(0x00000100UL) << 16) << 16)
		   | static_cast< ::std::size_t>(0x000001b3UL))
		: static_cast< ::std::size_t>(0x01000193UL);
}

// GCC: std::_Hash_impl / _Hash_bytes（FNV-1a 等价实现）
struct _Hash_impl
{
	static ::std::size_t
	hash(const void *__ptr, ::std::size_t __clength,
		 ::std::size_t __seed = static_cast< ::std::size_t>(0xc70f6907UL))
	{
		const unsigned char *__p = static_cast<const unsigned char *>(__ptr);
		const ::std::size_t __prime = _hash_prime();
		::std::size_t __h = __seed;
		for (::std::size_t __i = 0; __i < __clength; ++__i)
		{
			__h ^= static_cast< ::std::size_t>(__p[__i]);
			__h *= __prime;
		}
		return __h;
	}

	template <typename _Tp>
	static ::std::size_t
	hash(const _Tp &__val)
	{
		return hash(&__val, sizeof(__val));
	}
};

inline ::std::size_t
_hash_bytes(const void *__ptr, ::std::size_t __clength)
{
	return _Hash_impl::hash(__ptr, __clength);
}

} // namespace container
} // namespace detail

// ---------------------------------------------------------------------------
// hash 主模板（GCC: primary `hash : __hash_enum<_Tp>` 的 C++98 简化）
//   支持枚举（直接整型转换）与整型（下面另有显式特化）；
//   类类型在实例化 operator() 时编译失败，与 std::hash 主模板“不支持类型”
//   语义一致。
// ---------------------------------------------------------------------------
template <typename _Tp>
struct hash : public detail::container::__hash_base< ::std::size_t, _Tp>
{
	::std::size_t
	operator()(_Tp __val) const
	{
		return static_cast< ::std::size_t>(__val);
	}
};

// GCC: bits/functional_hash.h 的 `hash<_Tp*>` 偏特化（指针直接取地址值）。
// 唯一实体：见文件头「cxx14::hash 的唯一实体」说明（BUG-CXX14-003 修复后
// 从 smart_ptr/unique_ptr.hpp 收口到本头）。
template <typename _Tp>
struct hash<_Tp*> : public detail::container::__hash_base< ::std::size_t, _Tp*>
{
	::std::size_t
	operator()(_Tp* __p) const
	{
		return reinterpret_cast< ::std::size_t>(__p);
	}
};

// GCC: _Cxx_hashtable_define_trivial_hash 一族（整型直接转型）
#define CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(_Tp)                     \
	template <>                                                       \
	struct hash<_Tp> : public detail::container::__hash_base<         \
						  ::std::size_t, _Tp>                          \
	{                                                                 \
		::std::size_t                                                   \
		operator()(_Tp __val) const                                   \
		{                                                             \
			return static_cast< ::std::size_t>(__val);                   \
		}                                                             \
	};

CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(bool)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(signed char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(wchar_t)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(short)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned short)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(int)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned int)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(long)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned long)

#undef CXX14_DETAIL_CONTAINER_TRIVIAL_HASH

// GCC: hash<float>/hash<double>/hash<long double>（0 恒映射到 0，其余字节哈希）
template <>
struct hash<float> : public detail::container::__hash_base< ::std::size_t, float>
{
	::std::size_t
	operator()(float __val) const
	{
		return __val != 0.0f ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<double>
	: public detail::container::__hash_base< ::std::size_t, double>
{
	::std::size_t
	operator()(double __val) const
	{
		return __val != 0.0 ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<long double>
	: public detail::container::__hash_base< ::std::size_t, long double>
{
	::std::size_t
	operator()(long double __val) const
	{
		return __val != 0.0L ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

} // namespace cxx14

#endif // _CXX14_CONTAINER_FUNCTIONAL_HASH_HPP
