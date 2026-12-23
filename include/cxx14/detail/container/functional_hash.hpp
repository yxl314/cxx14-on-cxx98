#ifndef CXX14_CONTAINER_FUNCTIONAL_HASH_HPP
#define CXX14_CONTAINER_FUNCTIONAL_HASH_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/attributes.hpp>

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/functional_hash.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2007-2016 Free Software Foundation, Inc.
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

// cxx14/detail/container/functional_hash.hpp —— 容器支撑层：hash
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/functional_hash.h
// （hash 主模板 / __hash_base / 整型、浮点特化）；_Hash_bytes 的实现参考树只有
// 声明，本头用等价的 FNV-1a 字节哈希重写（见文档 §3）。
//
// cxx14::hash 的**唯一实体**（主模板 + 全部显式/偏特化，含 hash<_Tp*> 指针
// 偏特化）：任何需要 hash 的模块（functional/container/tuple/utility/bitset/
// typeindex/algorithm 等）经各自 DAG 到达本头即可获得完整 hash，满足单模块
// 头自足契约。unique_ptr.hpp 只 include 本头，全库单一定义、不依赖包含顺序。
//
// C++98 改造约定：
//   - namespace std → cxx14；__hash_base 放 detail::container（顶层
//     cxx14::__hash_base 已被 smart_ptr 兼容层占用）。
//   - 无条件 noexcept 以 C++98 `CXX14_DETAIL_NOEXCEPT` 表达（1.1.5）：hash 主模板的枚举/
//     整型路径（`__hash_primary`）、`hash<_Tp*>`、11 个整型特化、float/double/
//     long double 的 `operator()` 均对齐 GCC 6.4 bits/functional_hash.h
//     （75/93/103/212/224/237 行）；_Hash_impl 等辅助函数按 GCC 保持无规范。
//     long long/char16_t/char32_t/__int128 特化不提供（C++98 -pedantic 下会
//     告警，且非容器必需；C++14 档 long long 由 __hash_primary 整型路径承接）。
//   - FNV-1a 字节哈希对应 GCC 的 _Hash_bytes（GCC 用 Murmur2，跨编译器数值
//     不承诺一致；容器只要求同进程内稳定，doc 说明）。

#include <cstddef>

/* 主模板可用域判定（枚举/整型）复用 type_traits 的 is_enum/is_integral：
   本库的 hash 主模板承接“C++14 std 由显式特化提供的整型”（C++98 无法拼写的
   long long/unsigned long long，以及 C++11 标准档的 char16_t/char32_t 等），
   并按 std 主模板 `hash : __hash_enum<_Tp>` 的 SFINAE 语义把非枚举/非整型类
   类型排除在可调用面之外。type_traits 是低层叶子模块（只依赖平台层），
   detail/container 下多个支撑头复用它是既有模式（memory.hpp/hashtable.hpp 等同）。 */
#include <cxx14/type_traits/type_traits.hpp>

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
// 32 位，放不下 64 位 FNV 素数，编译器只好退化为扩展类型 unsigned long long，
// -pedantic 下报 -Wlong-long。这里改用两个能放进 32 位的片段在 std::size_t 内
// 拼装，纯 C++98、不依赖扩展整型：
//   - 64 位 size_t：0x100000001B3 = (0x100 << 32) | 0x1B3，即 FNV-1a-64 素数；
//   - 32 位 size_t：64 位素数无法表示，改用 FNV-1a-32 素数 0x01000193（若直接
//     截断会退化成 0x1B3(435)，混合效果极差）。
// 移位拆成两步 (x << 16) << 16，保证 32 位 size_t 上移位量仍小于位宽，不触发
// 未定义行为（高位自然移出）。哈希数值本就不承诺跨位宽一致，容器只要求同进程
// 内稳定。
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

// hash 主模板（GCC: primary `hash : __hash_enum<_Tp>` 的 C++98 等价）
//
// std 语义（GCC 6.4 bits/functional_hash.h:55-98）：主模板经 `__hash_enum<_Tp>`
// 只对**枚举**提供 operator() 与 result_type/argument_type；非枚举类型由
// `__hash_enum<_Tp,false>` 私有移动构造/析构 SFINAE-毒化（无可调用
// operator()、无成员 typedef、不可默认构造/拷贝/析构）；整型由
// `_Cxx_hashtable_define_trivial_hash` 一族**非 cv 显式特化**提供
// （`hash<const int>` 不是启用类型）。
//
// 本库落地（1.1.9 声明/链接修正）：
//   - 枚举/整型（含 C++98 下无法拼写的 long long/unsigned long long，构造成
//     员/参数可写但类型由平台层别名给出）由 __hash_primary<T, true> 提供
//     operator()，结果 == static_cast<size_t>(值)，与 std 显式特化同值；
//   - **P0-1**：`result_type`/`argument_type` 只由启用分支
//     `__hash_primary<T, true>` 继承；禁用主模板不得泄漏这两个 typedef
//     （GCC 6.4 主模板仅 `: __hash_enum<T>`，非枚举分支无基类）。
//   - **P0-2**：cv 限定整型（`const int`/`volatile int`/`const long long`）
//     不得进入启用分支。GCC 6.4 的整型启用面来自 `hash<int>` 等非 cv 显式
//     特化，主模板本身只认枚举；本库 `is_integral<const int>` 为真，故显式
//     排除 cv（`is_enum` 保持 GCC 口径：`hash<const E>` 仍启用）。
//   - **P0-3**：禁用主模板镜像 GCC 6.4 `__hash_enum<T,false>` 的私有声明面
//     （私有移动构造 + 私有析构 → 不可默认构造/拷贝/析构、非平凡可拷贝）；
//     C++98 无右值引用，私有形参退化为 `__hash_primary&`（负向用例已锁）；
//     `__hash_base` 继承在 `__hash_primary<T,true>` 内，不进入禁用分支。
namespace detail
{
namespace container
{
// 启用域判定：GCC 4.4.7（centos6 严格 C++98）对模板默认实参中的
// `A || (B && C && D)` 报 -Wparentheses（-Werror 下致命，且报错行落在
// `hash` 定义处）；把表达式移入类模板静态成员后，GCC 4.4.7 / clang 3.4.2 /
// 现代编译器均无警告，判定结果不变。
template <typename _Tp>
struct __hash_enabled
{
	static const bool value =
		(::cxx14::is_enum<_Tp>::value
		 || (::cxx14::is_integral<_Tp>::value
		     && !::cxx14::is_const<_Tp>::value
		     && !::cxx14::is_volatile<_Tp>::value));
};

template <typename _Tp,
          bool = __hash_enabled<_Tp>::value>
struct __hash_primary
{
private:
#if CXX14_TT_CXX11
	// GCC 6.4 bits/functional_hash.h:57-63：私有而非 =delete，以保持非平凡
	// 可拷贝且抑制隐式默认构造。
	__hash_primary(__hash_primary &&);
#else
	// C++98 无右值引用：用私有拷贝构造达到等价的不可默认构造/不可拷贝声明面
	// （is_move_constructible 等 C++11 trait 在 C++98 档不可用）。
	__hash_primary(__hash_primary &);
#endif
	~__hash_primary();
};

template <typename _Tp>
struct __hash_primary<_Tp, true>
	: public __hash_base< ::std::size_t, _Tp>
{
	::std::size_t
	operator()(_Tp __val) const CXX14_DETAIL_NOEXCEPT
	{
		return static_cast< ::std::size_t>(__val);
	}
};
} // namespace container
} // namespace detail

/* R18：MSVC /W4 对「继承私有析构基类的禁用主模板」在实例化 `hash<T>`
 * 时把隐式析构标为 deleted 并报 C4624；该私有析构是 GCC 6.4
 * `__hash_enum<T,false>` 的声明面（#60），语义不可改。此处按库头 MSVC
 * 告警窗口定点关闭 C4624（非 MSVC 展开为空，不改变任何声明/语义）。 */
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4624)
template <typename _Tp>
struct hash : public detail::container::__hash_primary<_Tp>
{
};
CXX14_DIAGNOSTIC_POP_MSVC()

// GCC: bits/functional_hash.h 的 `hash<_Tp*>` 偏特化（指针直接取地址值）。
template <typename _Tp>
struct hash<_Tp*> : public detail::container::__hash_base< ::std::size_t, _Tp*>
{
	::std::size_t
	operator()(_Tp* __p) const CXX14_DETAIL_NOEXCEPT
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
		operator()(_Tp __val) const CXX14_DETAIL_NOEXCEPT                                   \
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
	operator()(float __val) const CXX14_DETAIL_NOEXCEPT
	{
		return __val != 0.0f ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<double>
	: public detail::container::__hash_base< ::std::size_t, double>
{
	::std::size_t
	operator()(double __val) const CXX14_DETAIL_NOEXCEPT
	{
		return __val != 0.0 ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<long double>
	: public detail::container::__hash_base< ::std::size_t, long double>
{
	::std::size_t
	operator()(long double __val) const CXX14_DETAIL_NOEXCEPT
	{
		return __val != 0.0L ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

} // namespace cxx14

#endif // CXX14_CONTAINER_FUNCTIONAL_HASH_HPP
