// unordered_map implementation -*- C++ -*-

// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2010-2016 Free Software Foundation, Inc.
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

/** @file bits/unordered_map.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{unordered_map}
 */

// cxx14/container/unordered_map.hpp —— std::unordered_map 的 C++98 改造版
//
// 来源：GCC 6.4 libstdc++ `bits/unordered_map.h`（1793 行，含 unordered_multimap；
// 本文件只实现 unordered_map，unordered_multimap 见 unordered_multimap.hpp）。底层
// 复用 `_Hashtable`（只读使用），支撑层复用 detail/container/*。保留 GCC 的类名、
// 成员 `_M_h`、公开接口顺序与文档注释结构。
//
// GCC 6.4 的 unordered_map 以 `_Hashtable` 为基类并通过 `_Map_base` 等 mixin
// 提供 operator[]/at；本移植的 C++98 `_Hashtable` 不含 mixin，因此本类改为
// 「持有 `_Hashtable _M_h` 成员 + 直接包一层」的等价结构（成员名、算法与公开
// 语义保持 GCC 一致），operator[]/at/emplace_hint 在包装层实现。
//
// C++11/14/17 设施处理：右值引用/完美转发 → cxx14::tag<T> + cxx14::move（哈希器/
// 相等谓词/分配器状态随 `_M_h.swap` 一起转移）；变参 emplace → 0~8 元定长重载，
// 转发 `_Hashtable::emplace`；constexpr/noexcept/=delete/using 别名/auto/decltype →
// C++98 改写；initializer_list、C++17/20 接口与 C++14 透明查找不实现；
// `__cache_default<_Value,_Hash>` 固定取“缓存 hash code”（_Hashtable_traits<true,
// false,true>，语义不变，节点多存一份 hash；建表时每元素只算一次用户 hash，rehash
// 只搬运节点、不重算 hash，D-001）。
//
// 默认哈希/相等：cxx14::hash<_Key> / cxx14::equal_to<_Key>（支撑层提供）；
// 默认分配器：detail::container::allocator<pair<const _Key, _Tp> >。
//
//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
// 本文件属于容器模块内部细头：只允许通过 <cxx14/container/container.hpp>
// 或伞头 <cxx14/cxx14.hpp> 使用。
#ifndef CXX14_CONTAINER_UNORDERED_MAP_HPP
#define CXX14_CONTAINER_UNORDERED_MAP_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <stdexcept>

#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>
#include <cxx14/detail/container/hashtable.hpp>

namespace cxx14
{

using ::std::size_t;
using ::std::ptrdiff_t;

/**
 *  @brief A standard container composed of unique keys (containing
 *  at most one of each key value) that associates values of another type
 *  with the keys.
 *
 *  @ingroup unordered_associative_containers
 *
 *  @tparam  _Key    Type of key objects.
 *  @tparam  _Tp     Type of mapped objects.
 *  @tparam  _Hash   Hashing function object type, defaults to hash<_Value>.
 *  @tparam  _Pred   Predicate function object type, defaults to equal_to<_Value>.
 *  @tparam  _Alloc  Allocator type, defaults to allocator<pair<const _Key,_Tp> >.
 *
 *  Meets the requirements of a container and an unordered associative
 *  container.  The resulting value type of the container is
 *  pair<const _Key, _Tp>.
 *
 *  Base is _Hashtable, dispatched at compile time via the C++98 equivalent of
 *  GCC's template alias __umap_hashtable (a nested typedef).
 */
template<typename _Key, typename _Tp,
	 typename _Hash = cxx14::hash<_Key>,
	 typename _Pred = cxx14::equal_to<_Key>,
	 typename _Alloc = detail::container::allocator<pair<const _Key, _Tp> > >
  class unordered_map
  {
    typedef detail::container::_Hashtable<
      _Key, pair<const _Key, _Tp>, _Alloc,
      detail::container::_Select1st<pair<const _Key, _Tp> >,
      _Pred, _Hash,
      detail::container::_Prime_rehash_policy,
      detail::container::_Hashtable_traits<true, false, true> > _Hashtable;

    _Hashtable _M_h;

  public:
    // typedefs:
    typedef typename _Hashtable::key_type	key_type;
    typedef typename _Hashtable::value_type	value_type;
    typedef _Tp					mapped_type;
    typedef typename _Hashtable::hasher		hasher;
    typedef typename _Hashtable::key_equal	key_equal;
    typedef typename _Hashtable::allocator_type	allocator_type;

    // Iterator-related typedefs.
    typedef typename _Hashtable::pointer		pointer;
    typedef typename _Hashtable::const_pointer		const_pointer;
    typedef typename _Hashtable::reference		reference;
    typedef typename _Hashtable::const_reference	const_reference;
    typedef typename _Hashtable::iterator		iterator;
    typedef typename _Hashtable::const_iterator		const_iterator;
    typedef typename _Hashtable::local_iterator		local_iterator;
    typedef typename _Hashtable::const_local_iterator	const_local_iterator;
    typedef typename _Hashtable::size_type		size_type;
    typedef typename _Hashtable::difference_type	difference_type;

    // construct/destroy/copy

    /// Default constructor.
    unordered_map()
    : _M_h() { }

    /**
     *  @brief  Default constructor creates no elements.
     *  @param __n  Minimal initial number of buckets.
     *  @param __hf  A hash functor.
     *  @param __eql  A key equality functor.
     *  @param __a  An allocator object.
     */
    explicit
    unordered_map(size_type __n,
		  const hasher& __hf = hasher(),
		  const key_equal& __eql = key_equal(),
		  const allocator_type& __a = allocator_type())
    : _M_h(__n, __hf, __eql, __a)
    { }

    /**
     *  @brief  Builds an %unordered_map from a range.
     *  @param  __first  An input iterator.
     *  @param  __last  An input iterator.
     *  @param __n  Minimal initial number of buckets.
     *  @param __hf  A hash functor.
     *  @param __eql  A key equality functor.
     *  @param __a  An allocator object.
     */
    template<typename _InputIterator>
      unordered_map(_InputIterator __first, _InputIterator __last,
		    size_type __n = 0,
		    const hasher& __hf = hasher(),
		    const key_equal& __eql = key_equal(),
		    const allocator_type& __a = allocator_type())
      : _M_h(__first, __last, __n, __hf, __eql, __a)
      { }

    /// Copy constructor.
    unordered_map(const unordered_map& __x)
    : _M_h(__x._M_h) { }

    /// C++14 unordered_map(unordered_map&&) 的 C++98 载体形态（O(1) 接管）。
    /// GCC 6.4 `unordered_map(unordered_map&&) = default`，其唯一成员
    /// _Hashtable 的移动构造为无条件 noexcept（hashtable.h:1118），故本构造也
    /// 无条件 noexcept；源容器变为空的有效容器。A-CONTAINER-1.1.5-002。
    unordered_map(const cxx14::tag<unordered_map>& __x) CXX14_DETAIL_NOEXCEPT
    : _M_h(cxx14::move(__x.get()._M_h)) { }

    /**
     *  @brief Creates an %unordered_map with no elements.
     *  @param __a An allocator object.
     */
    explicit
    unordered_map(const allocator_type& __a)
    : _M_h(0, hasher(), key_equal(), __a)
    { }

    /// Copy constructor with allocator argument.
    /// C++14 [unord.map.cons]：用传入的 `__a` 分配桶/节点并逐元素复制
    /// （不允许忽略 `__a` 用源 allocator 的副本）。
    unordered_map(const unordered_map& __x, const allocator_type& __a)
    : _M_h(0, __x._M_h.hash_function(), __x._M_h.key_eq(), __a)
    { _M_h.insert(__x.begin(), __x.end()); }

    /// C++14 move constructor with allocator argument 的 C++98 载体形态。
    ///
    /// C++14 [unord.map.cons]：allocator 相等 → O(1) 接管源桶/节点（源变
    /// 空）；不等 → 用传入的 `__a` 分配新桶/节点、逐元素移动后清空源
    /// （源节点由源 allocator 释放，禁止跨 allocator deallocate 的 UB）。
    /// 判据=运行期 allocator 相等性。
    unordered_map(const cxx14::tag<unordered_map>& __x,
		  const allocator_type& __a)
    : _M_h(0, __x.get()._M_h.hash_function(), __x.get()._M_h.key_eq(), __a)
    {
      if (allocator_type(__x.get()._M_h.get_allocator()) == __a)
	_M_h.swap(__x.get()._M_h);
      else
	{
	  _M_h.insert(__x.get().begin(), __x.get().end());
	  __x.get().clear();
	}
    }

    /// C++14 [unord.map.cons] 分配器扩展桶数构造：仅指定桶数与分配器。
    unordered_map(size_type __n, const allocator_type& __a)
    : _M_h(__n, hasher(), key_equal(), __a)
    { }

    /// C++14 [unord.map.cons] 分配器扩展桶数+哈希器构造。
    unordered_map(size_type __n, const hasher& __hf,
		  const allocator_type& __a)
    : _M_h(__n, __hf, key_equal(), __a)
    { }

    /// Range constructor with allocator argument.
    template<typename _InputIterator>
      unordered_map(_InputIterator __first, _InputIterator __last,
		    size_type __n, const allocator_type& __a)
      : _M_h(__first, __last, __n, hasher(), key_equal(), __a)
      { }

    /// Builds an %unordered_map from a range with allocator and no bucket
    /// count argument.
    template<typename _InputIterator>
      unordered_map(_InputIterator __first, _InputIterator __last,
		    size_type __n, const hasher& __hf,
		    const allocator_type& __a)
      : _M_h(__first, __last, __n, __hf, key_equal(), __a)
      { }

    // C++11 initializer_list constructors are not implemented.

    /**
     *  @brief  %Unordered_map assignment operator.
     *  @param  __x  An %unordered_map of identical element and allocator types.
     *
     *  All the elements of @a __x are copied, but unlike the copy constructor,
     *  the allocator object is not copied.
     */
    unordered_map&
    operator=(const unordered_map& __x)
    {
      _M_h = __x._M_h;
      return *this;
    }

    /// C++14 operator=(unordered_map&&) 的 C++98 载体形态。
    ///
    /// 委托 _Hashtable::operator=(tag) 的 POC-MA 分派
    /// （[container.requirements.general]/11 与 [unord.req]/10）：
    /// POC-MA=true 或分配器恒等 → O(1) 接管并传播分配器实例；false 且实例
    /// 不等 → 哈希器/等价谓词/再散列策略从源复制、元素用目标分配器重建后
    /// 清空源（源节点由源分配器释放，不跨 allocator deallocate）。
    unordered_map&
    operator=(const cxx14::tag<unordered_map>& __x)
    {
      if (&__x.get() != this)
	_M_h = cxx14::move(__x.get()._M_h);
      return *this;
    }

    // C++11 initializer_list assignment is not implemented.

    /// Get a copy of the memory allocation object.
    allocator_type
    get_allocator() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.get_allocator(); }

  public:
    // iterators

    /**
     *  Returns a read/write iterator that points to the first element in the
     *  %unordered_map.
     */
    iterator
    begin() CXX14_DETAIL_NOEXCEPT
    { return _M_h.begin(); }

    /**
     *  Returns a read-only (constant) iterator that points to the first
     *  element in the %unordered_map.
     */
    const_iterator
    begin() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.begin(); }

    /**
     *  Returns a read/write iterator that points one past the last element in
     *  the %unordered_map.
     */
    iterator
    end() CXX14_DETAIL_NOEXCEPT
    { return _M_h.end(); }

    /**
     *  Returns a read-only (constant) iterator that points one past the last
     *  element in the %unordered_map.
     */
    const_iterator
    end() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.end(); }

    /// C++14 cbegin().
    const_iterator
    cbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.begin(); }

    /// C++14 cend().
    const_iterator
    cend() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.end(); }

    // capacity

    /// Returns true if the %unordered_map is empty.
    bool
    empty() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.empty(); }

    /// Returns the size of the %unordered_map.
    size_type
    size() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.size(); }

    /// Returns the maximum size of the %unordered_map.
    size_type
    max_size() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.get_allocator().max_size(); }

    // modifiers

    /**
     *  @brief Attempts to insert an element into the %unordered_map.
     *  @param  __x  Element to be inserted.
     *  @return  A pair, of which the first element is an iterator that points
     *           to the possibly inserted element, and the second is a bool
     *           that is true if the element was actually inserted.
     */
    pair<iterator, bool>
    insert(const value_type& __x)
    { return _M_h.insert(__x); }

    /// C++14 insert(value_type&&) 的 C++98 载体形态。
    pair<iterator, bool>
    insert(const cxx14::tag<value_type>& __x)
    { return insert(__x.get()); }

    /// C++98 互操作构造入口：std::make_pair 返回
    /// std::pair（与 cxx14::pair 不同类型），两元素转发到 emplace 节点内就地
    /// 构造；move-only 键经 tag 载体（std::pair<tag<K>, V>）可用。
    template<typename _U1, typename _U2>
      pair<iterator, bool>
      insert(const ::std::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    /**
     *  @brief Attempts to insert an element into the %unordered_map.
     *  @param  __hint  An iterator that serves as a hint as to where the
     *                 element should be inserted.
     *  @param  __x  Element to be inserted.
     *  @return An iterator that points to the element with key of
     *          @a __x (may or may not be the element passed in).
     */
    iterator
    insert(const_iterator __hint, const value_type& __x)
    { return _M_h.insert(__hint, __x); }

    iterator
    insert(iterator __hint, const value_type& __x)
    { return insert(const_iterator(__hint), __x); }

    /// C++14 insert(const_iterator, value_type&&) 的 C++98 载体形态。
    iterator
    insert(const_iterator __hint, const cxx14::tag<value_type>& __x)
    { return insert(__hint, __x.get()); }

    /**
     *  @brief A template function that attempts to insert a range of elements.
     *  @param  __first  Iterator pointing to the start of the range to be
     *                   inserted.
     *  @param  __last  Iterator pointing to the end of the range.
     */
    template<typename _InputIterator>
      void
      insert(_InputIterator __first, _InputIterator __last)
      { _M_h.insert(__first, __last); }

    // C++17 insert_or_assign/try_emplace/merge/node handle 不实现。

    /**
     *  @brief Attempts to build and insert an element into the
     *  %unordered_map.
     *  @param __args  Arguments used to generate an element.
     *  @return  A pair, of which the first element is an iterator that points
     *           to the possibly inserted element, and the second is a bool
     *           that is true if the element was actually inserted.
     */
    pair<iterator, bool>
    emplace()
    { return _M_h.emplace(); }

    template<typename _A1>
      pair<iterator, bool>
      emplace(const _A1& __a1)
      { return _M_h.emplace(__a1); }

    template<typename _A1, typename _A2>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2)
      { return _M_h.emplace(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      { value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7, typename _A8>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7, const _A8& __a8)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_h.insert(__v); }

    /**
     *  @brief Attempts to build and insert an element into the
     *  %unordered_map.
     *  @param  __hint  An iterator that serves as a hint as to where the
     *                 element should be inserted.
     *  @param __args  Arguments used to generate an element.
     *  @return An iterator that points to the element with key of the
     *          element built from @a __args.
     */
    iterator
    emplace_hint(const_iterator __hint)
    { return _M_h.emplace_hint(__hint).first; }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1)
    { return _M_h.emplace_hint(__hint, __a1).first; }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1, const _A2& __a2)
    { return _M_h.emplace_hint(__hint, __a1, __a2).first; }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1, const _A2& __a2,
		   const _A3& __a3)
    { value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1, const _A2& __a2,
		   const _A3& __a3, const _A4& __a4)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5, const _A6& __a6)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5, const _A6& __a6, const _A7& __a7)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5, const _A6& __a6, const _A7& __a7,
		   const _A8& __a8)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_h.insert(__hint, __v); }

    // ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
    // 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
    // 左值引用原样转发（1 元在栈上直接构造 value_type，2 元以上按各
    // 容器的 C++98 构造边界处理）；const 左值/临时量仍走 const& 档。
    template<typename _A1>
      pair<iterator, bool>
      emplace(_A1& __a1)
      { return _M_h.emplace(__a1); }

    template<typename _A1, typename _A2>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2)
      { return _M_h.emplace(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3)
      { value_type __v(__a1, mapped_type(__a2, __a3));
        return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
        return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
        return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
        return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
        return _M_h.insert(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7, _A8& __a8)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
        return _M_h.insert(__v); }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1)
      { return _M_h.emplace_hint(__hint, __a1).first; }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1,
                   _A2& __a2)
      { return _M_h.emplace_hint(__hint, __a1, __a2).first; }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3)
      { value_type __v(__a1, mapped_type(__a2, __a3));
        return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
        return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
        return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5, _A6& __a6)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
        return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5, _A6& __a6,
                                          _A7& __a7)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
        return _M_h.insert(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5, _A6& __a6,
                                          _A7& __a7, _A8& __a8)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
        return _M_h.insert(__hint, __v); }

    /**
     *  @brief Erases an element from an %unordered_map.
     *  @param  __position  An iterator pointing to the element to be erased.
     *  @return An iterator pointing to the element immediately following
     *          @a position prior to the element being erased.
     */
    iterator
    erase(const_iterator __position)
    { return _M_h.erase(__position); }

    /// LWG 2059.
    iterator
    erase(iterator __position)
    { return _M_h.erase(__position); }

    /**
     *  @brief Erases elements according to the provided key.
     *  @param  __x  Key of element to be erased.
     *  @return  The number of elements erased.
     */
    size_type
    erase(const key_type& __x)
    { return _M_h.erase(__x); }

    /**
     *  @brief Erases a [first,last) range of elements from an
     *  %unordered_map.
     *  @return The iterator @a __last.
     */
    iterator
    erase(const_iterator __first, const_iterator __last)
    { return _M_h.erase(__first, __last); }

    iterator
    erase(iterator __first, iterator __last)
    { return _M_h.erase(__first, __last); }

    /**
     *  @brief Erases all elements in an %unordered_map.
     */
    void
    clear() CXX14_DETAIL_NOEXCEPT
    { _M_h.clear(); }

    // observers

    /// Returns the hash functor object with which the %unordered_map was
    /// constructed.
    hasher
    hash_function() const
    { return _M_h.hash_function(); }

    /// Returns the key comparison object with which the %unordered_map was
    /// constructed.
    key_equal
    key_eq() const
    { return _M_h.key_eq(); }

    // lookup

    /**
     *  @brief Tries to locate an element in an %unordered_map.
     *  @param  __x  Key to be located.
     *  @return  Iterator pointing to sought-after element, or end() if not
     *           found.
     */
    iterator
    find(const key_type& __x)
    { return _M_h.find(__x); }

    const_iterator
    find(const key_type& __x) const
    { return _M_h.find(__x); }

    /**
     *  @brief  Finds the number of elements.
     *  @param  __x  Key to be located.
     *  @return  Number of elements with specified key.
     */
    size_type
    count(const key_type& __x) const
    { return _M_h.count(__x); }

    /**
     *  @brief Finds a subsequence matching given key.
     *  @param  __x  Key to be located.
     *  @return  Pair of iterators that possibly points to the subsequence
     *           matching given key.
     */
    pair<iterator, iterator>
    equal_range(const key_type& __x)
    { return _M_h.equal_range(__x); }

    pair<const_iterator, const_iterator>
    equal_range(const key_type& __x) const
    { return _M_h.equal_range(__x); }

    // bucket interface

    /// Returns the number of buckets of the %unordered_map.
    size_type
    bucket_count() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.bucket_count(); }

    /// Returns the maximum number of buckets of the %unordered_map.
    size_type
    max_bucket_count() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.max_bucket_count(); }

    /**
     *  @brief Returns the number of elements in a given bucket.
     *  @param  __bkt  A bucket index.
     *  @return  The number of elements in the bucket.
     */
    size_type
    bucket_size(size_type __bkt) const
    { return _M_h.bucket_size(__bkt); }

    /**
     *  @brief Returns the bucket index of a given element.
     *  @param  __key  A key instance.
     *  @return  The key bucket index.
     */
    size_type
    bucket(const key_type& __key) const
    { return _M_h.bucket(__key); }

    /**
     *  @brief Returns a read/write iterator pointing to the first bucket
     *  element.
     *  @param  __bkt  The bucket index.
     *  @return  A read/write local iterator.
     */
    local_iterator
    begin(size_type __bkt)
    { return _M_h.local_begin(__bkt); }

    local_iterator
    end(size_type __bkt)
    { (void)__bkt; return _M_h.local_end(__bkt); }

    const_local_iterator
    begin(size_type __bkt) const
    { return _M_h.local_begin(__bkt); }

    const_local_iterator
    end(size_type __bkt) const
    { return _M_h.local_end(__bkt); }

    /// C++14 cbegin(n).
    const_local_iterator
    cbegin(size_type __bkt) const
    { return _M_h.local_begin(__bkt); }

    /// C++14 cend(n).
    const_local_iterator
    cend(size_type __bkt) const
    { return _M_h.local_end(__bkt); }

    // hash policy

    /// Returns the average number of elements per bucket.
    float
    load_factor() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.load_factor(); }

    /// Returns the current maximum load factor.
    float
    max_load_factor() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.max_load_factor(); }

    /// Sets the maximum load factor.
    void
    max_load_factor(float __z)
    { _M_h.max_load_factor(__z); }

    /**
     *  @brief  Changes the number of buckets.
     *  @param  __n  The new number of buckets.
     */
    void
    rehash(size_type __n)
    { _M_h.rehash(__n); }

    /**
     *  @brief  Prepare the %unordered_map for a specified number of elements.
     *  @param  __n  Number of elements required.
     */
    void
    reserve(size_type __n)
    { _M_h.reserve(__n); }

    // [23.5.4.1] element access

    /**
     *  @brief  Subscript ( @c [] ) access to %unordered_map data.
     *  @param  __k  The key for which data should be retrieved.
     *  @return  A reference to the data of the (key,data) %pair.
     */
    mapped_type&
    operator[](const key_type& __k)
    {
      iterator __i = _M_h.find(__k);
      if (__i == _M_h.end())
	__i = _M_h.insert(value_type(__k, mapped_type())).first;
      return __i->second;
    }

  private:
    // operator[](tag<key_type>) 的两条形态（与 map 同构）。
    mapped_type&
    _M_subscript_tag(const cxx14::tag<key_type>& __k, cxx14::true_type)
    {
      iterator __i = _M_h.find(__k.get());
      if (__i == _M_h.end())
	__i = _M_h.emplace(__k, mapped_type()).first;
      return __i->second;
    }

    mapped_type&
    _M_subscript_tag(const cxx14::tag<key_type>& __k, cxx14::false_type)
    { return (*this)[__k.get()]; }

  public:
    /// C++14 operator[](key_type&&) 的 C++98 载体形态。
    /// 先查重、未命中再按 tag 就地构造插入（不拷贝 key，move-only 键可用）。
    /// key_type 无 tag 移动入口（如 int）时退回拷贝形态（见 map 同名注释）。
    mapped_type&
    operator[](const cxx14::tag<key_type>& __k)
    {
      // 用 pair 层的 tag 构造判定：无 __is_constructible 内建的
      // 老编译器（GCC 4.4–5.4 / 老 Clang）上 is_constructible 的跨类型源
      // 近似会把 explicit tag 构造判假 → 这里会退回“拷贝 key”形态，
      // move-only 键硬错。pair::detail::__pair_tag_constructible 按直接
      // 初始化语义判定（与 pair 的 tag 转发构造同一判据）。
      return _M_subscript_tag(
	  __k, cxx14::integral_constant<
		   bool,
		   cxx14::detail::__pair_tag_constructible<const key_type,
							   key_type>::value>());
    }

    /**
     *  @brief  Access to %unordered_map data.
     *  @param  __k  The key for which data should be retrieved.
     *  @return  A reference to the data whose key is equivalent to @a __k, if
     *           such a data is present in the %unordered_map.
     *  @throw  std::out_of_range  If no such data is present.
     */
    mapped_type&
    at(const key_type& __k)
    {
      iterator __i = _M_h.find(__k);
      if (__i == _M_h.end())
	::cxx14::detail::container::__throw_out_of_range("unordered_map::at");
      return __i->second;
    }

    const mapped_type&
    at(const key_type& __k) const
    {
      const_iterator __i = find(__k);
      if (__i == _M_h.end())
	::cxx14::detail::container::__throw_out_of_range("unordered_map::at");
      return __i->second;
    }

    /**
     *  @brief  Swaps data with another %unordered_map.
     *  @param  __x  An %unordered_map of the same element and allocator types.
     */
    void
    swap(unordered_map& __x)
    { _M_h.swap(__x._M_h); }

    template<typename _Key1, typename _Tp1, typename _Hash1, typename _Pred1,
	     typename _Alloc1>
      friend bool
      operator==(const unordered_map<_Key1, _Tp1, _Hash1, _Pred1, _Alloc1>&,
		 const unordered_map<_Key1, _Tp1, _Hash1, _Pred1, _Alloc1>&);
  };

  /**
   *  @brief  Unordered_map equality comparison.
   *  @param  __x  An %unordered_map.
   *  @param  __y  An %unordered_map of the same type as @a __x.
   *  @return  True iff the size and elements of the maps are equal.
   *
   *  This is an equivalence relation.  It is linear in the size of the
   *  maps.  Unordered_maps are considered equivalent if their sizes are
   *  equal, and if corresponding elements compare equal.
   */
  template<class _Key, class _Tp, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator==(const unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __x,
	       const unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __y)
    {
      if (__x.size() != __y.size())
	return false;
      typedef unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> _M;
      for (typename _M::const_iterator __i = __x.begin();
	   __i != __x.end(); ++__i)
	{
	  typename _M::const_iterator __j = __y.find(__i->first);
	  if (__j == __y.end() || !(__i->second == __j->second))
	    return false;
	}
      return true;
    }

  template<class _Key, class _Tp, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator!=(const unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __x,
	       const unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __y)
    { return !(__x == __y); }

  /// See std::unordered_map::swap().
  template<class _Key, class _Tp, class _Hash, class _Pred, class _Alloc>
    inline void
    swap(unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __x,
	 unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __y)
    { __x.swap(__y); }

} // namespace cxx14

#endif // CXX14_CONTAINER_UNORDERED_MAP_HPP
