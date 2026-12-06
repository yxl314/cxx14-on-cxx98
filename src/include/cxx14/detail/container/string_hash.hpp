#ifndef _CXX14_CONTAINER_STRING_HASH_HPP
#define _CXX14_CONTAINER_STRING_HASH_HPP 1

// -----------------------------------------------------------------------------
// 许可与来源（派生作品，必须随分发保留）
//
// 本文件改造自 GCC 6.4 libstdc++（GNU ISO C++ Library）对应实现，属
// GCC 6.4 libstdc++ 的衍生作品。版权归 Free Software Foundation, Inc. 所有，
// 按 GNU GPL v3（或更新版本）+ GCC Runtime Library Exception v3.1 授权发布；
// 原文件版权行与许可声明如下（逐字保留）。
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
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
// -----------------------------------------------------------------------------


// ===========================================================================
// cxx14/detail/container/string_hash.hpp —— 容器支撑层：字符串 hash 特化
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - bits/basic_string.h 的 std::hash<basic_string<...>> 特化（C++11 起）；
//     GCC 6.4 用 `_Hash_impl::hash(s.data(), s.length()*sizeof(CharT))`。
//   - 本库容器支撑层已有 FNV-1a 字节哈希（detail/container/functional_hash.hpp
//     的 _Hash_impl），此处直接复用其语义（跨编译器数值不承诺一致，容器只
//     要求同进程内稳定）。
//
// 为什么需要本头：
//   unordered_map/unordered_multimap/unordered_set/unordered_multiset 的默认
//   hasher 是 `cxx14::hash<Key>`；C++14 下 `unordered_map< ::std::string, T>` 可
//   直接使用，因为 std 为 basic_string 提供了 hash 特化。本库复用宿主 C++98
//   的 ::std::basic_string，但 C++98 没有 std::hash，若不给 cxx14::hash 提供
//   basic_string 特化，字符串键的无序容器会退化为 hash 主模板的 static_cast
//   而编译失败。本特化补齐该 C++14 公开面。
//
// C++98 边界（B 类）：
//   - 只提供 `basic_string<char, char_traits<char>, Alloc>`（::std::string）与
//     `basic_string<wchar_t, char_traits<wchar_t>, Alloc>`（::std::wstring）
//     的特化：C++98 没有 char16_t/char32_t 类型，u16string/u32string 不存在，
//     不需要也不提供（C 类：不存在的类型不伪造）。
//   - 自定义 allocator 的 basic_string 同样命中该偏特化（Alloc 为模板参数）。
//   - 数值不承诺与 libstdc++ 的 std::hash 一致（GCC 用 Murmur2/本库 FNV-1a），
//     只保证同进程内哈希稳定（容器语义只依赖这一点）。
//
// 本文件属于容器模块内部细头（detail 层），不对外承诺。
// ===========================================================================

#include <cstddef>
#include <string>

#include <cxx14/detail/container/functional_hash.hpp>

namespace cxx14
{

// ::std::string / ::std::wstring 的 hash 偏特化（按字节 FNV-1a）。
template <typename _Alloc>
struct hash< ::std::basic_string<char, ::std::char_traits<char>, _Alloc> >
	: public detail::container::__hash_base<
		  ::std::size_t,
		  ::std::basic_string<char, ::std::char_traits<char>, _Alloc> >
{
	typedef ::std::basic_string<char, ::std::char_traits<char>, _Alloc>
		argument_type;
	typedef ::std::size_t result_type;

	::std::size_t
	operator()(const argument_type &__s) const
	{
		return __s.empty()
			       ? 0
			       : detail::container::_Hash_impl::hash(
					 __s.data(),
					 __s.length() * sizeof(char));
	}
};

template <typename _Alloc>
struct hash< ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc> >
	: public detail::container::__hash_base<
		  ::std::size_t,
		  ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc> >
{
	typedef ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc>
		argument_type;
	typedef ::std::size_t result_type;

	::std::size_t
	operator()(const argument_type &__s) const
	{
		return __s.empty()
			       ? 0
			       : detail::container::_Hash_impl::hash(
					 __s.data(),
					 __s.length() * sizeof(wchar_t));
	}
};

} // namespace cxx14

#endif // _CXX14_CONTAINER_STRING_HASH_HPP
