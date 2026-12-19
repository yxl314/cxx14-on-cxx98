// unordered_set implementation -*- C++ -*-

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

/** @file bits/unordered_set.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{unordered_set}
 */

// cxx14/container/unordered_set.hpp —— std::unordered_set 的 C++98 改造版
//
// 来源：GCC 6.4 libstdc++ bits/unordered_set.h 的 unordered_set 部分（类名/
// 公开类型别名/成员名/重载形状保持）；底层复用 detail/container/hashtable.hpp
// 的 _Hashtable（hasher/key_equal 简化为单 _Hash）。
// C++98 适配：右值引用 → cxx14::tag<T> 载体 + cxx14::move（容器 tag 移动
// O(1) 交换；元素 tag 插入为拷贝语义）；变参 emplace/emplace_hint → 0~8 元
// 定长重载（hint 只作提示、被忽略）；无 noexcept/constexpr/initializer_list；
// 不实现 C++17 node handle/merge/extract、C++20 contains。
// 可观察差异：cache-hash 固定开启（节点多存 hash code）；max_size 为值类型
// 分配器上界近似；迭代器/引用稳定性与 GCC 6.4 一致（rehash 使迭代器失效、
// 引用保持）。
// B 类边界：emplace 第 9 个实参必须编译失败；右值重载只认 cxx14::move(x)
// 载体；initializer_list 构造/插入与 constexpr 求值不提供。

#ifndef CXX14_CONTAINER_UNORDERED_SET_HPP
#define CXX14_CONTAINER_UNORDERED_SET_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/hashtable.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>

namespace cxx14
{
  /**
   *  @brief A standard container composed of unique keys (containing
   *  at most one of each key value) in which the elements' keys are the
   *  elements themselves.
   *
   *  @tparam  _Value  Type of key objects.
   *  @tparam  _Hash  Hashing function object type, defaults to hash<_Value>.
   *  @tparam _Pred Predicate function object type, defaults to equal_to<_Value>.
   *  @tparam  _Alloc  Allocator type, defaults to allocator<_Value>.
   *
   *  Meets the requirements of a container and an unordered associative container.
   *  Base is _Hashtable.
   */
  template<class _Value,
	   class _Hash = cxx14::hash<_Value>,
	   class _Pred = detail::container::equal_to<_Value>,
	   class _Alloc = detail::container::allocator<_Value> >
    class unordered_set
    {
      typedef detail::container::_Hashtable<
	_Value, _Value, _Alloc,
	detail::container::_Identity<_Value>,
	_Pred, _Hash,
	detail::container::_Prime_rehash_policy,
	detail::container::_Hashtable_traits<true, true, true> > _Hashtable;
      _Hashtable _M_h;

    public:
      typedef typename _Hashtable::key_type	key_type;
      typedef typename _Hashtable::value_type	value_type;
      typedef typename _Hashtable::hasher	hasher;
      typedef typename _Hashtable::key_equal	key_equal;
      typedef typename _Hashtable::allocator_type allocator_type;

      typedef typename _Hashtable::pointer		pointer;
      typedef typename _Hashtable::const_pointer	const_pointer;
      typedef typename _Hashtable::reference		reference;
      typedef typename _Hashtable::const_reference	const_reference;
      typedef typename _Hashtable::iterator		iterator;
      typedef typename _Hashtable::const_iterator	const_iterator;
      typedef typename _Hashtable::local_iterator	local_iterator;
      typedef typename _Hashtable::const_local_iterator	const_local_iterator;
      typedef typename _Hashtable::size_type		size_type;
      typedef typename _Hashtable::difference_type	difference_type;

      unordered_set()
      { }

      /**
       *  @brief  Default constructor creates no elements.
       *  @param __n  Minimal initial number of buckets.
       *  @param __hf  A hash functor.
       *  @param __eql  A key equality functor.
       *  @param __a  An allocator object.
       */
      explicit
      unordered_set(size_type __n,
		    const hasher& __hf = hasher(),
		    const key_equal& __eql = key_equal(),
		    const allocator_type& __a = allocator_type())
      : _M_h(__n, __hf, __eql, __a)
      { }

      /**
       *  @brief  Builds an %unordered_set from a range.
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @param __n  Minimal initial number of buckets.
       *  @param __hf  A hash functor.
       *  @param __eql  A key equality functor.
       *  @param __a  An allocator object.
       *
       *  Create an %unordered_set consisting of copies of the elements from
       *  [__first,__last).  This is linear in N (where N is
       *  distance(__first,__last)).
       */
      template<typename _InputIterator>
	unordered_set(_InputIterator __first, _InputIterator __last,
		      size_type __n = 0,
		      const hasher& __hf = hasher(),
		      const key_equal& __eql = key_equal(),
		      const allocator_type& __a = allocator_type())
	: _M_h(__first, __last, __n, __hf, __eql, __a)
	{ }

      /**
       *  @brief  Range constructor with allocator argument（C++11 面）。
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @param  __n  Minimal initial number of buckets.
       *  @param  __a  An allocator object.
       *
       *  cxx14 适配：GCC 6.4 bits/unordered_set.h 的 C++11 分支提供
       *  (first,last,n,a) 与 (first,last,n,hf,a) 两个 allocator-extended
       *  范围构造；本包装层按完整形参版本转发（hasher/key_equal 取默认值），
       *  语义等价。
       */
      template<typename _InputIterator>
	unordered_set(_InputIterator __first, _InputIterator __last,
		      size_type __n, const allocator_type& __a)
	: _M_h(__first, __last, __n, hasher(), key_equal(), __a)
	{ }

      /// Range constructor with hasher and allocator arguments（C++11 面）。
      template<typename _InputIterator>
	unordered_set(_InputIterator __first, _InputIterator __last,
		      size_type __n, const hasher& __hf,
		      const allocator_type& __a)
	: _M_h(__first, __last, __n, __hf, key_equal(), __a)
	{ }

      unordered_set(const unordered_set& __x)
      : _M_h(__x._M_h)
      { }

      /**
       *  @brief %Unordered_set move constructor（C++14 `unordered_set(unordered_set&&)`
       *  的 C++98 载体形态）。
       *  @param __x  Input %unordered_set to move.
       *
       *  O(1) 交换 `_M_h`（桶数组/节点链/哈希器/判等器）；不拷贝元素；
       *  源容器变为空的有效容器。
       */
      unordered_set(const cxx14::tag<unordered_set>& __x) CXX14_DETAIL_NOEXCEPT
      : _M_h(cxx14::move(__x.get()._M_h)) { }

      /**
       *  @brief Creates an %unordered_set with no elements.
       *  @param __a An allocator object.
       */
      explicit
      unordered_set(const allocator_type& __a)
      : _M_h(0, hasher(), key_equal(), __a)
      { }

      /*
       *  @brief Copy constructor with allocator argument.
       * @param  __uset  Input %unordered_set to copy.
       * @param  __a  An allocator object.
       */
      unordered_set(const unordered_set& __uset,
		    const allocator_type& __a)
      : _M_h(0, __uset.hash_function(), __uset.key_eq(), __a)
      {
	_M_h.insert(__uset.begin(), __uset.end());
      }

      /*
       *  @brief  Move constructor with allocator argument（分配器相等时 O(1) 接管）。
       *  @param  __uset Input %unordered_set to move.
       *  @param  __a    An allocator object.
       */
      unordered_set(const cxx14::tag<unordered_set>& __uset,
		    const allocator_type& __a)
      : _M_h(0, __uset.get().hash_function(), __uset.get().key_eq(), __a)
      {
	if (allocator_type(__uset.get()._M_h.get_allocator()) == __a)
	  _M_h.swap(__uset.get()._M_h);
	else
	  {
	    _M_h.insert(__uset.get().begin(), __uset.get().end());
	    __uset.get().clear();
	  }
      }

      /// C++14 [unord.set.cons] 分配器扩展桶数构造：仅指定桶数与分配器。
      unordered_set(size_type __n, const allocator_type& __a)
      : _M_h(__n, hasher(), key_equal(), __a)
      { }

      /// C++14 [unord.set.cons] 分配器扩展桶数+哈希器构造。
      unordered_set(size_type __n, const hasher& __hf,
		    const allocator_type& __a)
      : _M_h(__n, __hf, key_equal(), __a)
      { }

      template<typename _InputIterator>
	unordered_set(_InputIterator __first, _InputIterator __last,
		      const allocator_type& __a)
	: _M_h(0, hasher(), key_equal(), __a)
	{
	  _M_h.insert(__first, __last);
	}

      unordered_set&
      operator=(const unordered_set& __x)
      {
	_M_h = __x._M_h;
	return *this;
      }

      /// Move assignment operator（C++14 `operator=(unordered_set&&)` 的载体形态）。
      ///
      /// 委托 _Hashtable::operator=(tag) 的 POC-MA 分派
      /// （[container.requirements.general]/11 与 [unord.req]/10）：
      /// POC-MA=true 或分配器恒等 → O(1) 接管并传播分配器实例；false 且实例
      /// 不等 → 哈希器/等价谓词/再散列策略从源复制、元素用目标分配器重建后
      /// 清空源（源节点由源分配器释放，不跨 allocator deallocate）。
      unordered_set&
      operator=(const cxx14::tag<unordered_set>& __x)
      {
	if (&__x.get() != this)
	  _M_h = cxx14::move(__x.get()._M_h);
	return *this;
      }

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.get_allocator(); }

      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.empty(); }

      size_type
      size() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.size(); }

      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.get_allocator().max_size(); }

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %unordered_set.
       */
      iterator
      begin() CXX14_DETAIL_NOEXCEPT
      { return _M_h.begin(); }

      const_iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.begin(); }

      /**
       *  Returns a read-only (constant) iterator that points one past the last
       *  element in the %unordered_set.
       */
      iterator
      end() CXX14_DETAIL_NOEXCEPT
      { return _M_h.end(); }

      const_iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.end(); }

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %unordered_set.
       */
      const_iterator
      cbegin() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.begin(); }

      /**
       *  Returns a read-only (constant) iterator that points one past the last
       *  element in the %unordered_set.
       */
      const_iterator
      cend() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.end(); }

      /**
       *  @brief Attempts to build and insert an element into the
       *  %unordered_set.
       *  @param __args  Arguments used to generate an element.
       *  @return  A pair, of which the first element is an iterator that points
       *           to the possibly inserted element, and the second is a bool
       *           that is true if the element was actually inserted.
       *
       *  This function attempts to build and insert an element into the
       *  %unordered_set. An %unordered_set relies on unique keys and thus an
       *  element is only inserted if it is not already present in the
       *  %unordered_set.
       *
       *  Insertion requires amortized constant time.
       *
       *  C++98 适配：GCC 6.4 的 variadic `template<typename... _Args> emplace`
       *  展开为 0~8 元定长重载。
       */
      cxx14::pair<iterator, bool>
      emplace()
      {
	// C++14 emplace() 语义：value_type 值初始化后插入。支撑层 _Hashtable
	// 的 0 元 emplace 内部为 `value_type __v;`（标量非值初始化），故这里
	// 显式传 `value_type()` 走 1 元 emplace，保证标量键为 0。
	return _M_h.emplace(value_type());
      }

      template<typename _A1>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1);
	  return __r;
	}

      template<typename _A1, typename _A2>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2, __a3);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2, __a3, __a4);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2, __a3, __a4, __a5);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	cxx14::pair<iterator, bool>
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7, const _A8& __a8)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6, __a7,
			      __a8);
	  return __r;
	}

      /**
       *  @brief Attempts to insert an element into the %unordered_set.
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
       *  Insertion requires amortized constant time.
       */
      iterator
      emplace_hint(const_iterator __pos)
      {
	// 0 实参 emplace_hint 与 emplace() 一致：value_type 值初始化后插入。
	return _M_h.insert(__pos, value_type());
      }

      template<typename _A1>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1)
	{
	  value_type __v(__a1);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2)
	{
	  value_type __v(__a1, __a2);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3)
	{
	  value_type __v(__a1, __a2, __a3);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4)
	{
	  value_type __v(__a1, __a2, __a3, __a4);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5,
		     const _A6& __a6)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5,
		     const _A6& __a6, const _A7& __a7)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5,
		     const _A6& __a6, const _A7& __a7, const _A8& __a8)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	  iterator __r = _M_h.insert(__pos, __v);
	  return __r;
	}

      // ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
      // 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
      // 左值引用原样转发；const 左值/临时量仍走 const& 档。
      template<typename _A1>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1)
        { return _M_h.emplace(__a1); }

      template<typename _A1, typename _A2>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1, _A2& __a2)
        { return _M_h.emplace(__a1, __a2); }

      template<typename _A1, typename _A2, typename _A3>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1, _A2& __a2, _A3& __a3)
        { return _M_h.emplace(__a1, __a2, __a3); }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
        { return _M_h.emplace(__a1, __a2, __a3, __a4); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
        { return _M_h.emplace(__a1, __a2, __a3, __a4, __a5); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
                _A6& __a6)
        { return _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
                _A6& __a6, _A7& __a7)
        { return _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
        cxx14::pair<iterator, bool>
        emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
                _A6& __a6, _A7& __a7, _A8& __a8)
        { return _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

      template<typename _A1>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1)
        {
          value_type __v(__a1);
          return _M_h.insert(__pos, __v);
        }

      template<typename _A1, typename _A2>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2)
        {
          value_type __v(__a1, __a2);
          return _M_h.insert(__pos, __v);
        }

      template<typename _A1, typename _A2, typename _A3>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3)
        {
          value_type __v(__a1, __a2, __a3);
          return _M_h.insert(__pos, __v);
        }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                           _A4& __a4)
        {
          value_type __v(__a1, __a2, __a3, __a4);
          return _M_h.insert(__pos, __v);
        }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                           _A4& __a4, _A5& __a5)
        {
          value_type __v(__a1, __a2, __a3, __a4, __a5);
          return _M_h.insert(__pos, __v);
        }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                           _A4& __a4, _A5& __a5, _A6& __a6)
        {
          value_type __v(__a1, __a2, __a3, __a4, __a5, __a6);
          return _M_h.insert(__pos, __v);
        }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                           _A4& __a4, _A5& __a5, _A6& __a6,
                                           _A7& __a7)
        {
          value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
          return _M_h.insert(__pos, __v);
        }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
        iterator
        emplace_hint(const_iterator __pos, _A1& __a1, _A2& __a2, _A3& __a3,
                                           _A4& __a4, _A5& __a5, _A6& __a6,
                                           _A7& __a7, _A8& __a8)
        {
          value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
          return _M_h.insert(__pos, __v);
        }

      /**
       *  @brief Attempts to insert an element into the %unordered_set.
       *  @param  __x  Element to be inserted.
       *  @return  A pair, of which the first element is an iterator that points
       *           to the possibly inserted element, and the second is a bool
       *           that is true if the element was actually inserted.
       *
       *  This function attempts to insert an element into the %unordered_set.
       *  An %unordered_set relies on unique keys and thus an element is only
       *  inserted if it is not already present in the %unordered_set.
       *
       *  Insertion requires amortized constant time.
       */
      cxx14::pair<iterator, bool>
      insert(const value_type& __x)
      {
	cxx14::pair<iterator, bool> __r = _M_h.insert(__x);
	return __r;
      }

      /// C++14 insert(value_type&&) 的 C++98 载体形态（拷贝语义，见文件头）。
      cxx14::pair<iterator, bool>
      insert(const cxx14::tag<value_type>& __x)
      {
	value_type __v(__x.get());
	cxx14::pair<iterator, bool> __r = _M_h.insert(__v);
	return __r;
      }

      /**
       *  @brief Attempts to insert an element into the %unordered_set.
       *  @param  __hint  An iterator that serves as a hint as to where the
       *                 element should be inserted.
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
       *  Insertion requires amortized constant time.
       */
      iterator
      insert(const_iterator __hint, const value_type& __x)
      {
	iterator __r = _M_h.insert(__hint, __x);
	return __r;
      }

      /// C++14 insert(const_iterator, value_type&&) 的 C++98 载体形态。
      iterator
      insert(const_iterator __hint, const cxx14::tag<value_type>& __x)
      {
	value_type __v(__x.get());
	iterator __r = _M_h.insert(__hint, __v);
	return __r;
      }

      /**
       *  @brief A template function that attempts to insert a range of
       *  elements.
       *  @param  __first  Iterator pointing to the start of the range to be
       *                   inserted.
       *  @param  __last  Iterator pointing to the end of the range.
       *
       *  Complexity similar to that of the range constructor.
       */
      template<typename _InputIterator>
	void
	insert(_InputIterator __first, _InputIterator __last)
	{ _M_h.insert(__first, __last); }

      /**
       *  @brief Erases an element from an %unordered_set.
       *  @param  __position  An iterator pointing to the element to be erased.
       *  @return An iterator pointing to the element immediately following
       *          @a __position prior to the element being erased. If no such
       *          element exists, end() is returned.
       *
       *  This function erases an element, pointed to by the given iterator,
       *  from an %unordered_set.  Note that this function only erases the
       *  element, and that if the element is itself a pointer, the pointed-to
       *  memory is not touched in any way.  Managing the pointer is the user's
       *  responsibility.
       */
      iterator
      erase(const_iterator __position)
      { return _M_h.erase(__position); }

      // LWG 2059.
      iterator
      erase(iterator __position)
      { return _M_h.erase(__position); }

      /**
       *  @brief Erases elements according to the provided key.
       *  @param  __x  Key of element to be erased.
       *  @return  The number of elements erased.
       *
       *  This function erases all the elements located by the given key from
       *  an %unordered_set. For an %unordered_set the result of this function
       *  can only be 0 (not present) or 1 (present).
       *  Note that this function only erases the element, and that if
       *  the element is itself a pointer, the pointed-to memory is not touched
       *  in any way.  Managing the pointer is the user's responsibility.
       */
      size_type
      erase(const key_type& __x)
      { return _M_h.erase(__x); }

      /**
       *  @brief Erases a [__first,__last) range of elements from an
       *  %unordered_set.
       *  @param  __first  Iterator pointing to the start of the range to be
       *                  erased.
       *  @param __last  Iterator pointing to the end of the range to
       *                be erased.
       *  @return The iterator @a __last.
       *
       *  This function erases a sequence of elements from an %unordered_set.
       *  Note that this function only erases the element, and that if
       *  the element is itself a pointer, the pointed-to memory is not touched
       *  in any way.  Managing the pointer is the user's responsibility.
       */
      iterator
      erase(const_iterator __first, const_iterator __last)
      { return _M_h.erase(__first, __last); }

      /**
       *  Erases all elements in an %unordered_set. Note that this function only
       *  erases the elements, and that if the elements themselves are pointers,
       *  the pointed-to memory is not touched in any way. Managing the pointer
       *  is the user's responsibility.
       */
      void
      clear() CXX14_DETAIL_NOEXCEPT
      { _M_h.clear(); }

      /**
       *  @brief  Swaps data with another %unordered_set.
       *  @param  __x  An %unordered_set of the same element and allocator
       *  types.
       *
       *  This exchanges the elements between two sets in constant time.
       */
      void
      swap(unordered_set& __x)
      { _M_h.swap(__x._M_h); }

      hasher
      hash_function() const
      { return _M_h.hash_function(); }

      key_equal
      key_eq() const
      { return _M_h.key_eq(); }

      /**
       *  @brief Tries to locate an element in an %unordered_set.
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
      { return _M_h.find(__x); }

      const_iterator
      find(const key_type& __x) const
      { return _M_h.find(__x); }

      /**
       *  @brief  Finds the number of elements.
       *  @param  __x  Element to located.
       *  @return  Number of elements with specified key.
       *
       *  This function only makes sense for unordered_multisets; for
       *  unordered_set the result will either be 0 (not present) or 1
       *  (present).
       */
      size_type
      count(const key_type& __x) const
      { return _M_h.count(__x); }

      /**
       *  @brief Finds a subsequence matching given key.
       *  @param  __x  Key to be located.
       *  @return  Pair of iterators that possibly points to the subsequence
       *           matching given key.
       *
       *  This function probably only makes sense for multisets.
       */
      cxx14::pair<iterator, iterator>
      equal_range(const key_type& __x)
      { return _M_h.equal_range(__x); }

      cxx14::pair<const_iterator, const_iterator>
      equal_range(const key_type& __x) const
      { return _M_h.equal_range(__x); }

      size_type
      bucket_count() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.bucket_count(); }

      size_type
      max_bucket_count() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.max_bucket_count(); }

      /*
       * @brief  Returns the number of elements in a given bucket.
       * @param  __n  A bucket index.
       * @return  The number of elements in the bucket.
       */
      size_type
      bucket_size(size_type __n) const
      { return _M_h.bucket_size(__n); }

      /*
       * @brief  Returns the bucket index of a given element.
       * @param  __key  A key instance.
       * @return  The key bucket index.
       */
      size_type
      bucket(const key_type& __key) const
      { return _M_h.bucket(__key); }

      /**
       *  @brief  Returns a read-only (constant) iterator pointing to the first
       *         bucket element.
       *  @param  __n The bucket index.
       *  @return  A read-only local iterator.
       */
      local_iterator
      begin(size_type __n)
      { return _M_h.local_begin(__n); }

      const_local_iterator
      begin(size_type __n) const
      { return _M_h.local_begin(__n); }

      const_local_iterator
      cbegin(size_type __n) const
      { return _M_h.local_begin(__n); }

      /**
       *  @brief  Returns a read-only (constant) iterator pointing to one past
       *         the last bucket elements.
       *  @param  __n The bucket index.
       *  @return  A read-only local iterator.
       */
      local_iterator
      end(size_type __n)
      { return _M_h.local_end(__n); }

      const_local_iterator
      end(size_type __n) const
      { return _M_h.local_end(__n); }

      const_local_iterator
      cend(size_type __n) const
      { return _M_h.local_end(__n); }

      float
      load_factor() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.load_factor(); }

      float
      max_load_factor() const CXX14_DETAIL_NOEXCEPT
      { return _M_h.max_load_factor(); }

      /**
       *  @brief  Change the %unordered_set maximum load factor.
       *  @param  __z The new maximum load factor.
       */
      void
      max_load_factor(float __z)
      { _M_h.max_load_factor(__z); }

      /**
       *  @brief  May rehash the %unordered_set.
       *  @param  __n The new number of buckets.
       *
       *  Rehash will occur only if the new number of buckets respect the
       *  %unordered_set maximum load factor.
       */
      void
      rehash(size_type __n)
      { _M_h.rehash(__n); }

      /**
       *  @brief  Prepare the %unordered_set for a specified number of
       *          elements.
       *  @param  __n Number of elements required.
       *
       *  Same as rehash(ceil(n / max_load_factor())).
       */
      void
      reserve(size_type __n)
      { _M_h.reserve(__n); }
    };

  template<class _Value, class _Hash, class _Pred, class _Alloc>
    inline void
    swap(unordered_set<_Value, _Hash, _Pred, _Alloc>& __x,
	 unordered_set<_Value, _Hash, _Pred, _Alloc>& __y)
    { __x.swap(__y); }

  /**
   *  @brief  %Unordered_set equality comparison.
   *  @param  __x  An %unordered_set.
   *  @param  __y  An %unordered_set of the same type as @a __x.
   *  @return  True iff the size and elements of the sets are equal.
   *
   *  C++98 适配：GCC 用 hashtable 内部的 `_M_equal` 做整体比较；本库
   *  hashtable 未暴露该接口，这里按公开语义实现：
   *  大小相等且 x 的每个元素都能在 y 中找到（unordered_set 键唯一）。
   */
  template<class _Value, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator==(const unordered_set<_Value, _Hash, _Pred, _Alloc>& __x,
	       const unordered_set<_Value, _Hash, _Pred, _Alloc>& __y)
    {
      if (__x.size() != __y.size())
	return false;
      typedef unordered_set<_Value, _Hash, _Pred, _Alloc> _Set;
      for (typename _Set::const_iterator __i = __x.begin();
	   __i != __x.end(); ++__i)
	if (__y.find(*__i) == __y.end())
	  return false;
      return true;
    }

  template<class _Value, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator!=(const unordered_set<_Value, _Hash, _Pred, _Alloc>& __x,
	       const unordered_set<_Value, _Hash, _Pred, _Alloc>& __y)
    { return !(__x == __y); }

} // namespace cxx14
#endif /* CXX14_CONTAINER_UNORDERED_SET_HPP */
