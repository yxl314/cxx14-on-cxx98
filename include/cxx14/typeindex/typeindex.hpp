#ifndef CXX14_TYPEINDEX_TYPEINDEX_HPP
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <typeindex>（third_party 只读参考），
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
#define CXX14_TYPEINDEX_TYPEINDEX_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/typeindex/typeindex.hpp —— <typeindex> 的 C++98 改造版
//
// 源：GCC 6.4 libstdc++ typeindex（C++11 新增接口），按 C++14 语义逐段落地：
//   - struct type_index：构造自 std::type_info、hash_code()、name()、全部比较
//     运算符（C++14 的无条件 noexcept 映射为 C++98 CXX14_DETAIL_NOEXCEPT；结构/命名/顺序一致）；
//   - hash<type_index> 特化。
// C++98 词汇替换：namespace std → cxx14；type_info/size_t 用宿主 C++98 标准库；
// 无条件 noexcept 写为 CXX14_DETAIL_NOEXCEPT（构造/六比较/hash_code/name 与
// hash::operator() 共 10 处，函数体只做指针操作、宿主 type_info 委托与
// _Hash_impl 算术哈希，确实不抛）；hash 主模板前向声明保留。
// cxx14 适配（hash_code 单一定义）：GCC 原文在 C++11+ 消费方下委托宿主
// type_info::hash_code()，否则走 name() 字节哈希；本库统一为 name() 字节哈希，
// 使该 inline 成员只有一份定义，避免不同标准模式 TU 链接时的 ODR 违规
// （详见函数体注释）。
#include <typeinfo>
#include <cstddef>

#include <cxx14/container/container.hpp>

namespace cxx14
{

  /**
   * @brief Class type_index
   * @ingroup utilities
   *
   *  The class type_index provides a simple wrapper for type_info
   *  which can be used as an index type in associative containers
   *  (23.6) and in unordered associative containers (23.7).
   */
  struct type_index
  {
    type_index(const ::std::type_info& __rhs) CXX14_DETAIL_NOEXCEPT
    : _M_target(&__rhs) { }

    bool
    operator==(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return *_M_target == *__rhs._M_target; }

    bool
    operator!=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return *_M_target != *__rhs._M_target; }

    bool
    operator<(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return _M_target->before(*__rhs._M_target); }

    bool
    operator<=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return !__rhs._M_target->before(*_M_target); }

    bool
    operator>(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return __rhs._M_target->before(*_M_target); }

    bool
    operator>=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return !_M_target->before(*__rhs._M_target); }

    ::std::size_t
    hash_code() const CXX14_DETAIL_NOEXCEPT
    {
      // cxx14 适配：统一用 name() 字节哈希（GCC 原文按标准版本分支委托宿主
      // type_info::hash_code()）。原因：hash_code() 是类内隐式 inline 成员，
      // 函数体随标准版本分叉会产生两份定义、违反 ODR（混合标准链接时同一
      // type_index 得到两个 hash 值，跨 TU 容器键查找静默失败）；宿主
      // hash_code() 是 C++11 新增成员，C++98 目标不可用；容器只要求相等类型
      // 同 hash、进程内稳定，name() 满足。边界：数值与宿主不同（数值本就不
      // 跨实现承诺）。
      const char* __n = _M_target->name();
      ::std::size_t __len = 0;
      while (__n[__len] != '\0')
        ++__len;
      return ::cxx14::container::_Hash_impl::hash(__n, __len);
    }

    const char*
    name() const CXX14_DETAIL_NOEXCEPT
    { return _M_target->name(); }

  private:
    const ::std::type_info* _M_target;
  };

  template<typename _Tp> struct hash;

  /// std::hash specialization for type_index.
  template<>
    struct hash<type_index>
    {
      typedef ::std::size_t result_type;
      typedef type_index  argument_type;

      ::std::size_t
      operator()(const type_index& __ti) const CXX14_DETAIL_NOEXCEPT
      { return __ti.hash_code(); }
    };

} // namespace cxx14

#endif // CXX14_TYPEINDEX_TYPEINDEX_HPP
