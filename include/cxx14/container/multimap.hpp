// Multimap implementation -*- C++ -*-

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

/** @file bits/stl_multimap.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{map}
 */

// cxx14/container/multimap.hpp —— std::multimap 的 C++98 改造版（GCC 6.4 bits/stl_multimap.h 移植）。
// 与 map.hpp 共用 _Rb_tree，区别全部在调用 *_equal（允许重复键）而非 *_unique，
// 且没有 operator[]/at。保留 GCC 类名/成员 _M_t/公开接口顺序与文档注释结构。
// C++11/14 设施处理与 map.hpp 一致（tag 移动、0~8 元 emplace；initializer_list 与
// C++17 node handle/merge 等跳过），详见 docs/cxx14差分-02-STL.md。
#ifndef CXX14_CONTAINER_MULTIMAP_HPP
#define CXX14_CONTAINER_MULTIMAP_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>
#include <cxx14/detail/container/tree.hpp>

namespace cxx14
{

using ::std::size_t;
using ::std::ptrdiff_t;

/**
 *  @brief std::multimap：按 key 对数时间检索的 (key,value) 容器（允许重复键）。
 *
 *  key_type=Key、mapped_type=T、value_type=pair<const Key,T>；支持双向迭代器。
 *  内部树数据与 map 相同，区别只在树函数调用（*_equal vs *_unique）。
 */
template<typename _Key, typename _Tp,
	 typename _Compare = cxx14::less<_Key>,
	 typename _Alloc = detail::container::allocator<pair<const _Key, _Tp> > >
  class multimap
  {
  public:
    typedef _Key                                          key_type;
    typedef _Tp                                           mapped_type;
    typedef pair<const _Key, _Tp>                         value_type;
    typedef _Compare                                      key_compare;
    typedef _Alloc                                        allocator_type;

  public:
    class value_compare
    {
      friend class multimap<_Key, _Tp, _Compare, _Alloc>;
    protected:
      _Compare comp;

      value_compare(_Compare __c)
      : comp(__c) { }

    public:
      // 1.1.10 P0：C++14 [multimap.overview] 的 value_compare 说明与 GCC 6.4
      // bits/stl_multimap.h:113-126（经 binary_function 基类）提供三个参数/结果
      // 别名；本库按 C++14 公开面直接给出 typedef，不引入 binary_function 基类。
      typedef value_type first_argument_type;
      typedef value_type second_argument_type;
      typedef bool result_type;

      bool operator()(const value_type& __x, const value_type& __y) const
      { return comp(__x.first, __y.first); }
    };

  private:
    /// This turns a red-black tree into a [multi]map.
    typedef typename detail::container::__alloc_rebind<_Alloc,
						       value_type>::type
      _Pair_alloc_type;

    typedef detail::container::_Rb_tree<key_type, value_type,
					detail::container::_Select1st<value_type>,
					key_compare, _Pair_alloc_type> _Rep_type;

    _Rep_type _M_t;

    typedef detail::container::__alloc_traits<_Pair_alloc_type> _Alloc_traits;

  public:
    typedef typename _Alloc_traits::pointer            pointer;
    typedef typename _Alloc_traits::const_pointer      const_pointer;
    typedef value_type&                                reference;
    typedef const value_type&                          const_reference;
    typedef typename _Rep_type::iterator               iterator;
    typedef typename _Rep_type::const_iterator         const_iterator;
    typedef typename _Rep_type::size_type              size_type;
    typedef typename _Rep_type::difference_type        difference_type;
    typedef typename _Rep_type::reverse_iterator       reverse_iterator;
    typedef typename _Rep_type::const_reverse_iterator const_reverse_iterator;

    // [23.3.2.1] construct/copy/destroy
    // (get_allocator() is also listed in this section)

    /**
     *  @brief  Default constructor creates no elements.
     */
    multimap()
    : _M_t() { }

    /**
     *  @brief  Creates a %multimap with no elements.
     *  @param  __comp  A comparison object.
     *  @param  __a  An allocator object.
     */
    explicit
    multimap(const _Compare& __comp,
	     const allocator_type& __a = allocator_type())
    : _M_t(__comp, _Pair_alloc_type(__a)) { }

    /// Allocator-extended default constructor（C++14 `multimap(const allocator_type&)`）。
    explicit
    multimap(const allocator_type& __a)
    : _M_t(_Pair_alloc_type(__a)) { }

    /**
     *  @brief  %Multimap copy constructor.
     *  @param  __x  A %multimap of identical element and allocator types.
     */
    multimap(const multimap& __x)
    : _M_t(__x._M_t) { }

    /**
     *  @brief C++14 multimap(multimap&&) 的 C++98 载体形态：O(1) 接管源树，
     *  allocator 由源移动构造。
     */
    multimap(const cxx14::tag<multimap>& __x)
    : _M_t(cxx14::move(__x.get()._M_t)) { }

    /**
     *  @brief Allocator-extended copy constructor（C++14 `multimap(const multimap&,
     *  const Allocator&)`）：用 __a 逐元素复制到新节点（O(n)），比较器从源复制。
     */
    multimap(const multimap& __x, const allocator_type& __a)
    : _M_t(__x.key_comp(), _Pair_alloc_type(__a))
    { _M_t._M_insert_equal(__x.begin(), __x.end()); }

    /**
     *  @brief C++14 `multimap(multimap&&, const Allocator&)` 的 C++98 载体形态：
     *  allocator 相等 → O(1) 接管（源变空）；不等 → 逐元素复制重建后清空源，
     *  源节点由源 allocator 释放（禁止跨 allocator deallocate）。
     */
    multimap(const cxx14::tag<multimap>& __x, const allocator_type& __a)
    : _M_t(__x.get().key_comp(), _Pair_alloc_type(__a))
    {
      if (allocator_type(__x.get()._M_t.get_allocator()) == __a)
	_M_t.swap(__x.get()._M_t);
      else
	{
	  _M_t._M_insert_equal(__x.get().begin(), __x.get().end());
	  __x.get().clear();
	}
    }

    /**
     *  @brief C++14 [multimap.cons] 分配器扩展范围构造：用 __a 分配节点，
     *  比较器取默认值。
     */
    template<typename _InputIterator>
      multimap(_InputIterator __first, _InputIterator __last,
	       const allocator_type& __a)
      : _M_t(_Compare(), _Pair_alloc_type(__a))
      { _M_t._M_insert_equal(__first, __last); }

    /**
     *  @brief 从 [__first,__last) 构造；范围已排序时 O(N)，否则 O(NlogN)。
     */
    template<typename _InputIterator>
      multimap(_InputIterator __first, _InputIterator __last)
      : _M_t()
      { _M_t._M_insert_equal(__first, __last); }

    /**
     *  @brief  Builds a %multimap from a range.
     *  @param  __first  An input iterator.
     *  @param  __last  An input iterator.
     *  @param  __comp  A comparison functor.
     *  @param  __a  An allocator object.
     */
    template<typename _InputIterator>
      multimap(_InputIterator __first, _InputIterator __last,
	       const _Compare& __comp,
	       const allocator_type& __a = allocator_type())
      : _M_t(__comp, _Pair_alloc_type(__a))
      { _M_t._M_insert_equal(__first, __last); }

    /**
     *  @brief  %Multimap assignment operator.
     *  @param  __x  A %multimap of identical element and allocator types.
     *
     *  All the elements of @a __x are copied, but unlike the copy
     *  constructor, the allocator object is not copied.
     */
    multimap&
    operator=(const multimap& __x)
    {
      _M_t = __x._M_t;
      return *this;
    }

    /**
     *  @brief C++14 operator=(multimap&&) 的 C++98 载体形态。
     *  委托 _Rb_tree::operator=(tag) 的 POCMA 分派；allocator 不相等时不传播、
     *  用目标 allocator 重建节点。
     */
    multimap&
    operator=(const cxx14::tag<multimap>& __x)
    {
      if (&__x.get() != this)
	_M_t = cxx14::move(__x.get()._M_t);
      return *this;
    }

    allocator_type
    get_allocator() const CXX14_DETAIL_NOEXCEPT
    { return allocator_type(_M_t.get_allocator()); }

    // iterators

    iterator
    begin() CXX14_DETAIL_NOEXCEPT
    { return _M_t.begin(); }

    iterator
    end() CXX14_DETAIL_NOEXCEPT
    { return _M_t.end(); }

    reverse_iterator
    rbegin() CXX14_DETAIL_NOEXCEPT
    { return _M_t.rbegin(); }

    reverse_iterator
    rend() CXX14_DETAIL_NOEXCEPT
    { return _M_t.rend(); }

    const_iterator
    begin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.begin(); }

    const_iterator
    end() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.end(); }

    const_reverse_iterator
    rbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rbegin(); }

    const_reverse_iterator
    rend() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rend(); }

    const_iterator
    cbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.begin(); }

    const_iterator
    cend() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.end(); }

    const_reverse_iterator
    crbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rbegin(); }

    const_reverse_iterator
    crend() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rend(); }

    // capacity

    bool
    empty() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.empty(); }

    size_type
    size() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.size(); }

    size_type
    max_size() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.max_size(); }

    // modifiers

    /**
     *  @brief Inserts a std::pair into the %multimap.
     *  @param __x Pair to be inserted (see std::make_pair for easy creation
     *	     of pairs).
     *  @return An iterator that points to the inserted pair.
     *
     *  Insertion requires logarithmic time.
     */
    iterator
    insert(const value_type& __x)
    { return _M_t._M_insert_equal(__x); }

    /** C++14 insert(value_type&&) 的 C++98 载体形态。 */
    iterator
    insert(const cxx14::tag<value_type>& __x)
    { return _M_t._M_insert_equal(__x.get()); }

    /** C++98 互操作构造入口：std::make_pair 返回 std::pair（与 cxx14::pair 不同型），
        两元素转发到 emplace 节点内就地构造；move-only 键经 tag 载体可用。 */
    template<typename _U1, typename _U2>
      iterator
      insert(const ::std::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    /** C++98 互操作构造入口：cxx14::make_pair 返回 cxx14::pair，元素可为 tag 载体；
        两元素转发到 emplace 在树节点内就地构造 value_type。 */
    template<typename _U1, typename _U2>
      iterator
      insert(const cxx14::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    /**
     *  @brief Inserts a std::pair into the %multimap.
     *  @param  __position  An iterator that serves as a hint as to where the
     *                    pair should be inserted.
     *  @param  __x  Pair to be inserted (see std::make_pair for easy creation
     *               of pairs).
     *  @return An iterator that points to the element with key of
     *           @a __x (may or may not be the %pair passed in).
     *
     *  Insertion requires logarithmic time (if the hint is not taken).
     */
    iterator
    insert(iterator __position, const value_type& __x)
    { return _M_t._M_insert_equal_(__position, __x); }

    iterator
    insert(const_iterator __position, const value_type& __x)
    { return _M_t._M_insert_equal_(__position, __x); }

    /** C++14 insert(const_iterator, value_type&&) 的 C++98 载体形态。 */
    iterator
    insert(const_iterator __position, const cxx14::tag<value_type>& __x)
    { return _M_t._M_insert_equal_(__position, __x.get()); }

    /**
     *  @brief Template function that attempts to insert a range of elements.
     *  @param  __first  Iterator pointing to the start of the range to be
     *                   inserted.
     *  @param  __last  Iterator pointing to the end of the range.
     *
     *  Complexity similar to that of the range constructor.
     */
    template<typename _InputIterator>
      void
      insert(_InputIterator __first, _InputIterator __last)
      { _M_t._M_insert_equal(__first, __last); }

    // C++17 try_emplace/merge/node handle 不实现。

    /**
     *  @brief Attempts to build and insert a std::pair into the %multimap.
     *  @param __args  Arguments used to generate a new pair instance.
     *  @return An iterator that points to the inserted (key,value) pair.
     *
     *  This function builds and inserts a (key, value) %pair into the
     *  %multimap.  A %multimap does not require unique keys and thus a %pair
     *  is always inserted.
     *
     *  Insertion requires logarithmic time.
     */
    iterator
    emplace()
    { return _M_t._M_emplace_equal(); }

    template<typename _A1>
      iterator
      emplace(const _A1& __a1)
      { return _M_t._M_emplace_equal(__a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace(const _A1& __a1, const _A2& __a2)
      { return _M_t._M_emplace_equal(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      { value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7, const _A8& __a8)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_equal(__v); }

    /**
     *  @brief Attempts to build and insert a std::pair into the %multimap.
     *  @param  __position  An iterator that serves as a hint as to where the
     *                    pair should be inserted.
     *  @param __args  Arguments used to generate a new pair instance.
     *  @return An iterator that points to the inserted (key,value) pair.
     */
    iterator
    emplace_hint(const_iterator __position)
    { return _M_t._M_emplace_hint_equal(__position); }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1)
      { return _M_t._M_emplace_hint_equal(__position, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1,
		   const _A2& __a2)
      { return _M_t._M_emplace_hint_equal(__position, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_equal_(__position, __v);
      }

    // ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
    // 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
    // 左值引用原样转发；1~2 元在树节点内就地构造 pair，3~8 元按
    // pair<const Key, T> 的 C++98 构造边界走“先构造 value_type 再插入”。
    // const 左值/临时量仍走 const& 档。
    template<typename _A1>
      iterator
      emplace(_A1& __a1)
	{ return _M_t._M_emplace_equal(__a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace(_A1& __a1, _A2& __a2)
	{ return _M_t._M_emplace_equal(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_equal(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_equal(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_equal(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_equal(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_equal(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7, _A8& __a8)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_equal(__v);
      }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1)
	{ return _M_t._M_emplace_hint_equal(__position, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1,
		   _A2& __a2)
	{ return _M_t._M_emplace_hint_equal(__position, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4, _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6, _A7& __a7)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_equal_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6,
                                              _A7& __a7, _A8& __a8)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_equal_(__position, __v);
      }

    /**
     *  @brief Erases an element from a %multimap.
     *  @param  __position  An iterator pointing to the element to be erased.
     *  @return An iterator pointing to the element immediately following
     *          @a position prior to the element being erased.
     */
    iterator
    erase(iterator __position)
    {
      iterator __next = __position;
      ++__next;
      _M_t.erase(__position);
      return __next;
    }

    iterator
    erase(const_iterator __position)
    {
      // 直接委托 _Rb_tree::erase(const_iterator)，返回被删元素后继的 iterator。
      return _M_t.erase(__position);
    }

    /**
     *  @brief Erases elements according to the provided key.
     *  @param  __x  Key of element to be erased.
     *  @return  The number of elements erased.
     */
    size_type
    erase(const key_type& __x)
    { return _M_t.erase(__x); }

    /**
     *  @brief Erases a [first,last) range of elements from a %multimap.
     *  @return The iterator @a __last.
     */
    iterator
    erase(iterator __first, iterator __last)
    {
      iterator __next = __last;
      _M_t.erase(__first, __last);
      return __next;
    }

    iterator
    erase(const_iterator __first, const_iterator __last)
    {
      // 直接委托 _Rb_tree::erase(const_iterator, const_iterator)。
      return _M_t.erase(__first, __last);
    }

    /**
     *  @brief Erases all elements in a %multimap.
     */
    void
    clear() CXX14_DETAIL_NOEXCEPT
    { _M_t.clear(); }

    // observers

    key_compare
    key_comp() const
    { return _M_t.key_comp(); }

    value_compare
    value_comp() const
    { return value_compare(_M_t.key_comp()); }

    // [23.3.2.3] multimap operations

    iterator
    find(const key_type& __x)
    { return _M_t.find(__x); }

    const_iterator
    find(const key_type& __x) const
    { return _M_t.find(__x); }

    /**
     *  @brief  Finds the number of elements with given key.
     *  @param  __x  Key of (key, value) pairs to be located.
     *  @return  Number of elements with specified key.
     */
    size_type
    count(const key_type& __x) const
    { return _M_t.count(__x); }

    iterator
    lower_bound(const key_type& __x)
    { return _M_t.lower_bound(__x); }

    const_iterator
    lower_bound(const key_type& __x) const
    { return _M_t.lower_bound(__x); }

    iterator
    upper_bound(const key_type& __x)
    { return _M_t.upper_bound(__x); }

    const_iterator
    upper_bound(const key_type& __x) const
    { return _M_t.upper_bound(__x); }

    pair<iterator, iterator>
    equal_range(const key_type& __x)
    { return _M_t.equal_range(__x); }

    pair<const_iterator, const_iterator>
    equal_range(const key_type& __x) const
    { return _M_t.equal_range(__x); }

    // C++14 透明查找重载：仅当比较器带嵌套 typedef is_transparent 时经 SFINAE 参与重载
    // （比较器不透明则从候选集移除，与 C++14 一致）；查找实参以 const _Kt& 传入。
    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	iterator>::type
      find(const _Kt& __x)
      { return _M_t._M_find_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	const_iterator>::type
      find(const _Kt& __x) const
      { return _M_t._M_find_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	size_type>::type
      count(const _Kt& __x) const
      { return _M_t._M_count_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	iterator>::type
      lower_bound(const _Kt& __x)
      { return _M_t._M_lower_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	const_iterator>::type
      lower_bound(const _Kt& __x) const
      { return _M_t._M_lower_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	iterator>::type
      upper_bound(const _Kt& __x)
      { return _M_t._M_upper_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	const_iterator>::type
      upper_bound(const _Kt& __x) const
      { return _M_t._M_upper_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	pair<iterator, iterator> >::type
      equal_range(const _Kt& __x)
      { return _M_t._M_equal_range_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	pair<const_iterator, const_iterator> >::type
      equal_range(const _Kt& __x) const
      { return _M_t._M_equal_range_tr(__x); }

    void
    swap(multimap& __x)
    { _M_t.swap(__x._M_t); }

    template<typename _K1, typename _T1, typename _C1, typename _A1>
      friend bool
      operator==(const multimap<_K1, _T1, _C1, _A1>&,
		 const multimap<_K1, _T1, _C1, _A1>&);

    template<typename _K1, typename _T1, typename _C1, typename _A1>
      friend bool
      operator<(const multimap<_K1, _T1, _C1, _A1>&,
		const multimap<_K1, _T1, _C1, _A1>&);
  };

  /**
   *  @brief  Multimap equality comparison.
   *  @param  __x  A %multimap.
   *  @param  __y  A %multimap of the same type as @a __x.
   *  @return  True iff the size and elements of the maps are equal.
   */
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator==(const multimap<_Key, _Tp, _Compare, _Alloc>& __x,
	       const multimap<_Key, _Tp, _Compare, _Alloc>& __y)
    { return __x.size() == __y.size()
	     && cxx14::equal(__x.begin(), __x.end(), __y.begin()); }

  /**
   *  @brief  Multimap ordering relation.
   *  @param  __x  A %multimap.
   *  @param  __y  A %multimap of the same type as @a __x.
   *  @return  True iff @a __x is lexicographically less than @a __y.
   */
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator<(const multimap<_Key, _Tp, _Compare, _Alloc>& __x,
	      const multimap<_Key, _Tp, _Compare, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					    __y.begin(), __y.end()); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator!=(const multimap<_Key, _Tp, _Compare, _Alloc>& __x,
	       const multimap<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__x == __y); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator>(const multimap<_Key, _Tp, _Compare, _Alloc>& __x,
	      const multimap<_Key, _Tp, _Compare, _Alloc>& __y)
    { return __y < __x; }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator<=(const multimap<_Key, _Tp, _Compare, _Alloc>& __x,
	       const multimap<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__y < __x); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator>=(const multimap<_Key, _Tp, _Compare, _Alloc>& __x,
	       const multimap<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__x < __y); }

  /// See std::multimap::swap().
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline void
    swap(multimap<_Key, _Tp, _Compare, _Alloc>& __x,
	 multimap<_Key, _Tp, _Compare, _Alloc>& __y)
    { __x.swap(__y); }

} // namespace cxx14

#endif // CXX14_CONTAINER_MULTIMAP_HPP
