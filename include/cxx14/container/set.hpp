// Set implementation -*- C++ -*-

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

/*
 *
 * Copyright (c) 1994
 * Hewlett-Packard Company
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Hewlett-Packard Company makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 *
 *
 * Copyright (c) 1996,1997
 * Silicon Graphics Computer Systems, Inc.
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Silicon Graphics makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 */

/** @file bits/stl_set.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{set}
 */

// cxx14/container/set.hpp —— std::set 的 C++98 改造版（GCC 6.4 bits/stl_set.h 移植，third_party 只读参考）。
//
// 底层复用 detail/container/tree.hpp 的 _Rb_tree（只读）；保留类名、公开类型别名/
// 成员名/重载形状与声明顺序。
// C++11/14 设施适配：
//   - 右值引用 → cxx14::tag<T> + cxx14::move：容器 tag 移动 O(1) 接管 _M_t（源变空），
//     元素 tag 插入是拷贝载体（C++98 树节点构造需 const value_type&）；
//   - 变参 emplace/emplace_hint → 0~8 元定长重载；
//   - initializer_list 与 C++17/20 接口（node handle/merge/extract/contains）不实现；
//   - C++14 is_transparent 透明查找已实现（SFINAE + tree 的 _M_*_tr 助手）。
// 分配器/比较器用 detail::container::allocator 与 cxx14::less（1.1.9 起 cxx14::less
// 主模板定义在容器支撑层，默认模板实参与 GCC 6.4 std::less 同型；
// detail::container::less / cxx14::container::less 为同一实体别名）；
// 分配器扩展构造在 C++98 树底层无对应构造：拷贝+分配器逐元素复制 O(n)。
// 可观察差异：无 noexcept/constexpr；无 initializer_list；迭代器稳定性同 GCC 6.4。

#ifndef CXX14_CONTAINER_SET_HPP
#define CXX14_CONTAINER_SET_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/tree.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>

namespace cxx14
{
  /**
   *  @brief A standard container made up of unique keys, which can be
   *  retrieved in logarithmic time.
   *
   *  @ingroup associative_containers
   *
   *  @tparam _Key  Type of key objects.
   *  @tparam _Compare  Comparison function object type, defaults to less<_Key>.
   *  @tparam _Alloc  Allocator type, defaults to allocator<_Key>.
   *
   *  Meets the requirements of a <a href="tables.html#65">container</a>, a
   *  <a href="tables.html#66">reversible container</a>, and an
   *  <a href="tables.html#69">associative container</a> (using unique keys).
   *
   *  Sets support bidirectional iterators.
   *
   *  The private tree data is declared exactly the same way for set and
   *  multiset; the distinction is made entirely in how the tree functions are
   *  called (*_unique versus *_equal, same as the standard).
  */
  template<typename _Key,
	   typename _Compare = cxx14::less<_Key>,
	   typename _Alloc = detail::container::allocator<_Key> >
    class set
    {
    public:
      typedef _Key     key_type;
      typedef _Key     value_type;
      typedef _Compare key_compare;
      typedef _Compare value_compare;
      typedef _Alloc   allocator_type;

    private:
      typedef typename detail::container::__alloc_rebind<_Alloc, _Key>::type
	_Key_alloc_type;

      typedef detail::container::_Rb_tree<
	key_type, value_type, detail::container::_Identity<value_type>,
	key_compare, _Key_alloc_type> _Rep_type;
      _Rep_type _M_t;  // Red-black tree representing set.

      typedef detail::container::__alloc_traits<_Key_alloc_type> _Alloc_traits;

    public:
      typedef typename _Alloc_traits::pointer		    pointer;
      typedef typename _Alloc_traits::const_pointer	    const_pointer;
      // C++98 分配器没有 reference 别名；与 std::set 的公开面一致。
      typedef value_type&				    reference;
      typedef const value_type&				    const_reference;
      // LWG 缺陷
      // DR 103. set::iterator is required to be modifiable,
      // but this allows modification of keys.
      typedef typename _Rep_type::const_iterator            iterator;
      typedef typename _Rep_type::const_iterator            const_iterator;
      typedef typename _Rep_type::const_reverse_iterator    reverse_iterator;
      typedef typename _Rep_type::const_reverse_iterator const_reverse_iterator;
      typedef typename _Rep_type::size_type                 size_type;
      typedef typename _Rep_type::difference_type           difference_type;

      // allocation/deallocation
      /**
       *  @brief  Default constructor creates no elements.
       */
      set()
      : _M_t() { }

      /**
       *  @brief  Creates a %set with no elements.
       *  @param  __comp  Comparator to use.
       *  @param  __a  An allocator object.
       */
      explicit
      set(const _Compare& __comp,
	  const allocator_type& __a = allocator_type())
      : _M_t(__comp, _Key_alloc_type(__a)) { }

      /**
       *  @brief  Builds a %set from a range.
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *
       *  Create a %set consisting of copies of the elements from
       *  [__first,__last).  This is linear in N if the range is
       *  already sorted, and NlogN otherwise (where N is
       *  distance(__first,__last)).
       */
      template<typename _InputIterator>
	set(_InputIterator __first, _InputIterator __last)
	: _M_t()
	{ _M_t._M_insert_unique(__first, __last); }

      /**
       *  @brief  Builds a %set from a range.
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @param  __comp  A comparison functor.
       *  @param  __a  An allocator object.
       *
       *  Create a %set consisting of copies of the elements from
       *  [__first,__last).  This is linear in N if the range is
       *  already sorted, and NlogN otherwise (where N is
       *  distance(__first,__last)).
       */
      template<typename _InputIterator>
	set(_InputIterator __first, _InputIterator __last,
	    const _Compare& __comp,
	    const allocator_type& __a = allocator_type())
	: _M_t(__comp, _Key_alloc_type(__a))
        { _M_t._M_insert_unique(__first, __last); }

      /**
       *  @brief  %Set copy constructor.
       *  @param  __x  A %set of identical element and allocator types.
       *
       *  The newly-created %set uses a copy of the allocation object used
       *  by @a __x.
       */
      set(const set& __x)
      : _M_t(__x._M_t) { }

      /**
       *  @brief %Set move constructor（C++14 `set(set&&)` 的 C++98 载体形态）。
       *  @param __x  A %set of identical element and allocator types.
       *
       *  O(1) 接管 @a __x 的红黑树；@a __x 变为空的有效容器；
       *  不拷贝任何元素（元素类型不必可拷贝）。
       */
      set(const cxx14::tag<set>& __x)
      : _M_t(cxx14::move(__x.get()._M_t)) { }

      /// Allocator-extended default constructor.
      explicit
      set(const allocator_type& __a)
      : _M_t(_Compare(), _Key_alloc_type(__a)) { }

      /// Allocator-extended copy constructor（指定分配器逐元素复制，O(n)）。
      set(const set& __x, const allocator_type& __a)
      : _M_t(__x.key_comp(), _Key_alloc_type(__a))
      { _M_t._M_insert_unique(__x.begin(), __x.end()); }

      /// Allocator-extended move constructor（分配器相等时 O(1) 接管）。
      set(const cxx14::tag<set>& __x, const allocator_type& __a)
      : _M_t(__x.get().key_comp(), _Key_alloc_type(__a))
      {
	if (allocator_type(__x.get()._M_t.get_allocator()) == __a)
	  _M_t.swap(__x.get()._M_t);
	else
	  {
	    _M_t._M_insert_unique(__x.get().begin(), __x.get().end());
	    __x.get().clear();
	  }
      }

      /// Allocator-extended range constructor.
      template<typename _InputIterator>
        set(_InputIterator __first, _InputIterator __last,
	    const allocator_type& __a)
	: _M_t(_Compare(), _Key_alloc_type(__a))
        { _M_t._M_insert_unique(__first, __last); }

      /**
       *  @brief  %Set assignment operator.
       *  @param  __x  A %set of identical element and allocator types.
       *
       *  All the elements of @a __x are copied, but unlike the copy
       *  constructor, the allocator object is not copied.
       */
      set&
      operator=(const set& __x)
      {
	_M_t = __x._M_t;
	return *this;
      }

      /**
       *  @brief C++14 `operator=(set&&)` 的 C++98 载体形态。
       *  委托 _Rb_tree::operator=(tag) 的 POCMA 分派：分配器相等 → O(1) 接管；
       *  不相等 → 目标 allocator 重建节点、源节点由源 allocator 释放（不串用）。
       */
      set&
      operator=(const cxx14::tag<set>& __x)
      {
	if (&__x.get() != this)
	  _M_t = cxx14::move(__x.get()._M_t);
	return *this;
      }

      // accessors:

      key_compare
      key_comp() const
      { return _M_t.key_comp(); }
      ///  Returns the comparison object with which the %set was constructed.
      value_compare
      value_comp() const
      { return _M_t.key_comp(); }
      ///  Returns the allocator object with which the %set was constructed.
      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(_M_t.get_allocator()); }

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %set.  Iteration is done in ascending order according
       *  to the keys.
       */
      iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.begin(); }

      /**
       *  Returns a read-only (constant) iterator that points one past the last
       *  element in the %set.  Iteration is done in ascending order according
       *  to the keys.
       */
      iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.end(); }

      /**
       *  Returns a read-only (constant) iterator that points to the last
       *  element in the %set.  Iteration is done in descending order according
       *  to the keys.
       */
      reverse_iterator
      rbegin() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.rbegin(); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to the
       *  last pair in the %set.  Iteration is done in descending order
       *  according to the keys.
       */
      reverse_iterator
      rend() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.rend(); }

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %set.  Iteration is done in ascending order according
       *  to the keys.
       */
      iterator
      cbegin() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.begin(); }

      /**
       *  Returns a read-only (constant) iterator that points one past the last
       *  element in the %set.  Iteration is done in ascending order according
       *  to the keys.
       */
      iterator
      cend() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.end(); }

      /**
       *  Returns a read-only (constant) iterator that points to the last
       *  element in the %set.  Iteration is done in descending order according
       *  to the keys.
       */
      reverse_iterator
      crbegin() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.rbegin(); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to the
       *  last pair in the %set.  Iteration is done in descending order
       *  according to the keys.
       */
      reverse_iterator
      crend() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.rend(); }

      ///  Returns true if the %set is empty.
      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.empty(); }

      ///  Returns the size of the %set.
      size_type
      size() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.size(); }

      ///  Returns the maximum size of the %set.
      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _M_t.max_size(); }

      /**
       *  @brief  Swaps data with another %set.
       *  @param  __x  A %set of the same element and allocator types.
       *
       *  This exchanges the elements between two sets in constant
       *  time.  (It is only swapping a pointer, an integer, and an
       *  instance of the @c Compare type (which itself is often
       *  stateless and empty), so it should be quite fast.)  Note
       *  that the global cxx14::swap() function is specialized such
       *  that cxx14::swap(s1,s2) will feed to this function.
       */
      void
      swap(set& __x)
      { _M_t.swap(__x._M_t); }

      // insert/erase
      /**
       *  @brief Attempts to build and insert an element into the %set.
       *  @param __args  Arguments used to generate an element.
       *  @return  A pair, of which the first element is an iterator that points
       *           to the possibly inserted element, and the second is a bool
       *           that is true if the element was actually inserted.
       *
       *  This function attempts to build and insert an element into the %set.
       *  A %set relies on unique keys and thus an element is only inserted if
       *  it is not already present in the %set.
       *
       *  Insertion requires logarithmic time.
       *
       *  C++98 适配：GCC 6.4 的 variadic `template<typename... _Args> emplace`
       *  展开为 0~8 元定长重载（与 `_Rb_tree` 的 C++98 改造段一一对应）。
       */
      cxx14::pair<iterator, bool>
      emplace()
      {
	// 0 实参 emplace 必须值初始化（GCC allocator::construct 的 T()
	// 语义）；底层 tree 的 0 元 emplace 内部是未初始化的 `value_type
	// __v;`（对 int 等为不确定值），故值初始化后走 insert 绕开。
	value_type __v = value_type();
	return insert(__v);
      }

      template<typename _A1>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1)
	{ return _M_t._M_emplace_unique(__a1); }

      template<typename _A1, typename _A2>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2)
	{ return _M_t._M_emplace_unique(__a1, __a2); }

      template<typename _A1, typename _A2, typename _A3>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3); }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5, __a6); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5, __a6,
					__a7); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7, const _A8& __a8)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5, __a6,
					__a7, __a8); }

      /**
       *  @brief Attempts to insert an element into the %set.
       *  @param  __pos  An iterator that serves as a hint as to where the
       *                element should be inserted.
       *  @param  __args  Arguments used to generate the element to be
       *                 inserted.
       *  @return An iterator that points to the element with key equivalent to
       *          the one generated from @a __args (may or may not be the
       *          element itself).
       *
       *  This function is not concerned about whether the insertion took place,
       *  and thus does not return a boolean like the single-argument emplace()
       *  does.  Note that the first parameter is only a hint and can
       *  potentially improve the performance of the insertion process.  A bad
       *  hint would cause no gains in efficiency.
       *
       *  Insertion requires logarithmic time (if the hint is not taken).
       */
      iterator
      emplace_hint(const_iterator __pos)
      {
	value_type __v = value_type();
	return insert(__pos, __v);
      }

      template<typename _A1>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1); }

      template<typename _A1, typename _A2>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2); }

      template<typename _A1, typename _A2, typename _A3>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3); }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4,
					     __a5); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5,
		     const _A6& __a6)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4,
					     __a5, __a6); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5,
		     const _A6& __a6, const _A7& __a7)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4,
					     __a5, __a6, __a7); }

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5,
		     const _A6& __a6, const _A7& __a7, const _A8& __a8)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4,
					     __a5, __a6, __a7, __a8); }

      // ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
      // 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
      // 左值引用原样交给树节点就地构造（不额外拷贝）；const 左值/临时量
      // 仍走 const& 档。
      template<typename _A1>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1)
	{ return _M_t._M_emplace_unique(__a1); }

      template<typename _A1, typename _A2>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2)
	{ return _M_t._M_emplace_unique(__a1, __a2); }

      template<typename _A1, typename _A2, typename _A3>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3); }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5, __a6); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      cxx14::pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
	{ return _M_t._M_emplace_unique(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

      template<typename _A1>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1); }

      template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2); }

      template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3); }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                         _A4& __a4)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                         _A4& __a4, _A5& __a5)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4, __a5); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                         _A4& __a4, _A5& __a5, _A6& __a6)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4, __a5, __a6); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                         _A4& __a4, _A5& __a5, _A6& __a6,
                                         _A7& __a7)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                         _A4& __a4, _A5& __a5, _A6& __a6,
                                         _A7& __a7, _A8& __a8)
	{ return _M_t._M_emplace_hint_unique(__pos, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

      /**
       *  @brief Attempts to insert an element into the %set.
       *  @param  __x  Element to be inserted.
       *  @return  A pair, of which the first element is an iterator that points
       *           to the possibly inserted element, and the second is a bool
       *           that is true if the element was actually inserted.
       *
       *  This function attempts to insert an element into the %set.  A %set
       *  relies on unique keys and thus an element is only inserted if it is
       *  not already present in the %set.
       *
       *  Insertion requires logarithmic time.
       */
      cxx14::pair<iterator, bool>
      insert(const value_type& __x)
      {
	cxx14::pair<typename _Rep_type::iterator, bool> __p =
	  _M_t._M_insert_unique(__x);
	return cxx14::pair<iterator, bool>(__p.first, __p.second);
      }

      /// C++14 insert(value_type&&) 的 C++98 载体形态（tag 命中移动，否则退化为拷贝）。
      cxx14::pair<iterator, bool>
      insert(const cxx14::tag<value_type>& __x)
      {
	return _M_insert_tag_impl(
	    __x,
	    cxx14::integral_constant<bool,
		cxx14::move_detail::has_tag_ctor<value_type>::value != 0>());
      }

      /**
       *  @brief Attempts to insert an element into the %set.
       *  @param  __position  An iterator that serves as a hint as to where the
       *                    element should be inserted.
       *  @param  __x  Element to be inserted.
       *  @return An iterator that points to the element with key of
       *           @a __x (may or may not be the element passed in).
       *
       *  This function is not concerned about whether the insertion took place,
       *  and thus does not return a boolean like the single-argument insert()
       *  does.  Note that the first parameter is only a hint and can
       *  potentially improve the performance of the insertion process.  A bad
       *  hint would cause no gains in efficiency.
       *
       *  Insertion requires logarithmic time (if the hint is not taken).
       */
      iterator
      insert(const_iterator __position, const value_type& __x)
      { return _M_t._M_insert_unique_(__position, __x); }

      /// C++14 insert(const_iterator, value_type&&) 的 C++98 载体形态
      /// （tag 命中移动；无 tag 移动构造时退化为拷贝）。
      iterator
      insert(const_iterator __position, const cxx14::tag<value_type>& __x)
      {
	return _M_insert_tag_hint_impl(
	    __position, __x,
	    cxx14::integral_constant<bool,
		cxx14::move_detail::has_tag_ctor<value_type>::value != 0>());
      }

      /**
       *  @brief A template function that attempts to insert a range
       *  of elements.
       *  @param  __first  Iterator pointing to the start of the range to be
       *                   inserted.
       *  @param  __last  Iterator pointing to the end of the range.
       *
       *  Complexity similar to that of the range constructor.
       */
      template<typename _InputIterator>
	void
	insert(_InputIterator __first, _InputIterator __last)
	{ _M_t._M_insert_unique(__first, __last); }

      /**
       *  @brief Erases an element from a %set.
       *  @param  __position  An iterator pointing to the element to be erased.
       *  @return An iterator pointing to the element immediately following
       *          @a __position prior to the element being erased. If no such
       *          element exists, end() is returned.
       *
       *  This function erases an element, pointed to by the given iterator,
       *  from a %set.  Note that this function only erases the element, and
       *  that if the element is itself a pointer, the pointed-to memory is not
       *  touched in any way.  Managing the pointer is the user's
       *  responsibility.
       */
      iterator
      erase(const_iterator __position)
      {
	iterator __next(__position);
	++__next;
	_M_t.erase(__position);
	return __next;
      }

      /**
       *  @brief Erases elements according to the provided key.
       *  @param  __x  Key of element to be erased.
       *  @return  The number of elements erased.
       *
       *  This function erases all the elements located by the given key from
       *  a %set.
       *  Note that this function only erases the element, and that if
       *  the element is itself a pointer, the pointed-to memory is not touched
       *  in any way.  Managing the pointer is the user's responsibility.
       */
      size_type
      erase(const key_type& __x)
      { return _M_t.erase(__x); }

      /**
       *  @brief Erases a [__first,__last) range of elements from a %set.
       *  @param  __first  Iterator pointing to the start of the range to be
       *                 erased.
       *  @param __last Iterator pointing to the end of the range to
       *  be erased.
       *  @return The iterator @a __last.
       *
       *  This function erases a sequence of elements from a %set.
       *  Note that this function only erases the element, and that if
       *  the element is itself a pointer, the pointed-to memory is not touched
       *  in any way.  Managing the pointer is the user's responsibility.
       */
      iterator
      erase(const_iterator __first, const_iterator __last)
      {
	iterator __l(__last);
	_M_t.erase(__first, __last);
	return __l;
      }

      /**
       *  Erases all elements in a %set.  Note that this function only erases
       *  the elements, and that if the elements themselves are pointers, the
       *  pointed-to memory is not touched in any way.  Managing the pointer is
       *  the user's responsibility.
       */
      void
      clear() CXX14_DETAIL_NOEXCEPT
      { _M_t.clear(); }

      // set operations:

      /**
       *  @brief  Finds the number of elements.
       *  @param  __x  Element to located.
       *  @return  Number of elements with specified key.
       *
       *  This function only makes sense for multisets; for set the result will
       *  either be 0 (not present) or 1 (present).
       */
      size_type
      count(const key_type& __x) const
      { return _M_t.find(__x) == _M_t.end() ? 0 : 1; }

      // LWG 缺陷
      // 214.  set::find() missing const overload
      /**
       *  @brief Tries to locate an element in a %set.
       *  @param  __x  Element to be located.
       *  @return  Iterator pointing to sought-after element, or end() if not
       *           found.
       *
       *  This function takes a key and tries to locate the element with which
       *  the key matches.  If successful the function returns an iterator
       *  pointing to the sought after element.  If unsuccessful it returns the
       *  past-the-end ( @c end() ) iterator.
       */
      iterator
      find(const key_type& __x)
      { return _M_t.find(__x); }

      const_iterator
      find(const key_type& __x) const
      { return _M_t.find(__x); }

      /**
       *  @brief Finds the beginning of a subsequence matching given key.
       *  @param  __x  Key to be located.
       *  @return  Iterator pointing to first element equal to or greater
       *           than key, or end().
       *
       *  This function returns the first element of a subsequence of elements
       *  that matches the given key.  If unsuccessful it returns an iterator
       *  pointing to the first element that has a greater value than given key
       *  or end() if no such element exists.
       */
      iterator
      lower_bound(const key_type& __x)
      { return _M_t.lower_bound(__x); }

      const_iterator
      lower_bound(const key_type& __x) const
      { return _M_t.lower_bound(__x); }

      /**
       *  @brief Finds the end of a subsequence matching given key.
       *  @param  __x  Key to be located.
       *  @return Iterator pointing to the first element
       *          greater than key, or end().
       */
      iterator
      upper_bound(const key_type& __x)
      { return _M_t.upper_bound(__x); }

      const_iterator
      upper_bound(const key_type& __x) const
      { return _M_t.upper_bound(__x); }

      /**
       *  @brief Finds a subsequence matching given key.
       *  @param  __x  Key to be located.
       *  @return  Pair of iterators that possibly points to the subsequence
       *           matching given key.
       *
       *  This function is equivalent to
       *  @code
       *    std::make_pair(c.lower_bound(val),
       *                   c.upper_bound(val))
       *  @endcode
       *  (but is faster than making the calls separately).
       *
       *  This function probably only makes sense for multisets.
       */
      cxx14::pair<iterator, iterator>
      equal_range(const key_type& __x)
      { return _M_t.equal_range(__x); }

      cxx14::pair<const_iterator, const_iterator>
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
  	cxx14::pair<iterator, iterator> >::type
        equal_range(const _Kt& __x)
        { return _M_t._M_equal_range_tr(__x); }

      template<typename _Kt>
        typename ::cxx14::enable_if<
  	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
  	cxx14::pair<const_iterator, const_iterator> >::type
        equal_range(const _Kt& __x) const
        { return _M_t._M_equal_range_tr(__x); }

    private:
      // tag 插入的编译期分派：有 tag 移动构造走树节点就地构造（源被搬空），否则回退拷贝。
      cxx14::pair<iterator, bool>
      _M_insert_tag_impl(const cxx14::tag<value_type>& __x, cxx14::true_type)
      { return cxx14::pair<iterator, bool>(_M_t._M_emplace_unique(__x)); }

      cxx14::pair<iterator, bool>
      _M_insert_tag_impl(const cxx14::tag<value_type>& __x, cxx14::false_type)
      { return cxx14::pair<iterator, bool>(_M_t._M_insert_unique(__x.get())); }

      iterator
      _M_insert_tag_hint_impl(const_iterator __position,
			      const cxx14::tag<value_type>& __x,
			      cxx14::true_type)
      { return iterator(_M_t._M_emplace_hint_unique(__position, __x)); }

      iterator
      _M_insert_tag_hint_impl(const_iterator __position,
			      const cxx14::tag<value_type>& __x,
			      cxx14::false_type)
      { return iterator(_M_t._M_insert_unique_(__position, __x.get())); }

    public:
      template<typename _K1, typename _C1, typename _A1>
	friend bool
	operator==(const set<_K1, _C1, _A1>&, const set<_K1, _C1, _A1>&);

      template<typename _K1, typename _C1, typename _A1>
	friend bool
	operator<(const set<_K1, _C1, _A1>&, const set<_K1, _C1, _A1>&);
    };

  /**
   *  @brief  Set equality comparison.
   *  @param  __x  A %set.
   *  @param  __y  A %set of the same type as @a x.
   *  @return  True iff the size and elements of the sets are equal.
   *
   *  This is an equivalence relation.  It is linear in the size of the sets.
   *  Sets are considered equivalent if their sizes are equal, and if
   *  corresponding elements compare equal.
  */
  template<typename _Key, typename _Compare, typename _Alloc>
    inline bool
    operator==(const set<_Key, _Compare, _Alloc>& __x,
	       const set<_Key, _Compare, _Alloc>& __y)
    { return __x._M_t == __y._M_t; }

  /**
   *  @brief  Set ordering relation.
   *  @param  __x  A %set.
   *  @param  __y  A %set of the same type as @a x.
   *  @return  True iff @a __x is lexicographically less than @a __y.
   *
   *  This is a total ordering relation.  It is linear in the size of the
   *  sets.  The elements must be comparable with @c <.
   *
   *  See cxx14::lexicographical_compare() for how the determination is made.
  */
  template<typename _Key, typename _Compare, typename _Alloc>
    inline bool
    operator<(const set<_Key, _Compare, _Alloc>& __x,
	      const set<_Key, _Compare, _Alloc>& __y)
    { return __x._M_t < __y._M_t; }

  template<typename _Key, typename _Compare, typename _Alloc>
    inline bool
    operator!=(const set<_Key, _Compare, _Alloc>& __x,
	       const set<_Key, _Compare, _Alloc>& __y)
    { return !(__x == __y); }

  template<typename _Key, typename _Compare, typename _Alloc>
    inline bool
    operator>(const set<_Key, _Compare, _Alloc>& __x,
	      const set<_Key, _Compare, _Alloc>& __y)
    { return __y < __x; }

  template<typename _Key, typename _Compare, typename _Alloc>
    inline bool
    operator<=(const set<_Key, _Compare, _Alloc>& __x,
	       const set<_Key, _Compare, _Alloc>& __y)
    { return !(__y < __x); }

  template<typename _Key, typename _Compare, typename _Alloc>
    inline bool
    operator>=(const set<_Key, _Compare, _Alloc>& __x,
	       const set<_Key, _Compare, _Alloc>& __y)
    { return !(__x < __y); }

  /// See cxx14::set::swap().
  template<typename _Key, typename _Compare, typename _Alloc>
    inline void
    swap(set<_Key, _Compare, _Alloc>& __x, set<_Key, _Compare, _Alloc>& __y)
    { __x.swap(__y); }

} // namespace cxx14
#endif /* CXX14_CONTAINER_SET_HPP */
