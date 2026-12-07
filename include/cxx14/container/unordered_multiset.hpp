// unordered_multiset implementation -*- C++ -*-

// Copyright (C) 2010-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

/** @file bits/unordered_multiset.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{unordered_multiset}
 */

// ===========================================================================
// cxx14/container/unordered_multiset.hpp —— std::unordered_multiset 的 C++98 改造版
//
// 来源：GCC 6.4 libstdc++ `bits/unordered_set.h`（1436 行；该头在 1040 行起定义
// unordered_multiset，本文件只实现其中的 multiset 部分）。底层直接复用
// `detail/container/hashtable.hpp` 的 `_Hashtable`（只读，不修改）。
// 保留类名 `unordered_multiset`、全部公开类型别名/成员名/重载形状/文档注释与
// 声明顺序。
//
// 与 unordered_set 的唯一区别（标准规定）：
//   - 哈希表 traits 的 unique_keys 置 false（`_Hashtable_traits<true,true,false>`），
//     insert/emplace 走 `_Hashtable::insert_equal`（等价键可重复，插入必成功）；
//   - insert/emplace/emplace_hint 返回 iterator（没有 pair<iterator,bool>）；
//   - count/equal_range 可能返回多个等价元素；erase(key) 删除全部等价元素。
//
// C++98 适配要点：
//   - GCC 的 `__umset_hashtable` 模板别名（C++11 using）→ 本文件直接写出
//     `_Hashtable` 的 8 参数实例化（本库 hashtable 已把 GCC 的
//     `_H1/_H2/_Hash` 三件套简化为单 `_Hash`，见 hashtable.hpp 头注释）；
//     GCC 的 `__cache_default<_Value,_Hash>` 在 C++98 无对应 trait，固定取
//     “缓存 hash code”（_Hashtable_traits<true,true,false>）——语义不变，只是
//     节点多存一份 hash code，文档化差异；
//   - 右值引用（unordered_multiset&&、value_type&&）→ cxx14::tag<T> 载体 +
//     cxx14::move：容器 tag 移动 O(1) 交换 `_M_h`；元素 tag 插入为拷贝载体
//     （C++98 节点构造需要 const value_type&）；
//   - 变参 emplace/emplace_hint → 0~8 元定长重载：emplace 转发 `_M_h.emplace`；
//     emplace_hint 先构造 value_type 再走 `_M_h.insert_equal(hint, v)`（本库
//     hashtable 的 emplace_hint 在 multi traits 下即 insert_equal，hint 只作提示）；
//   - constexpr/noexcept/= default/using 别名/auto/decltype/range-for → 改写或
//     去掉；initializer_list 构造/赋值/插入不实现；
//   - C++17 node handle/merge/extract/insert_return_type、C++20 contains 不实现。
//
// B 类边界（必须按此使用，否则不可移植）：
//   1) emplace 族最多 8 个实参（0~8），第 9 个实参必须编译失败（负向用例固化）；
//   2) 右值重载必须经 cxx14::tag 载体：调用点写 cxx14::move(x)，否则按拷贝处理；
//   3) 哈希器/相等谓词状态在 swap/移动后随容器转移；等价键在迭代序列中相邻。
//
// 分配器/哈希器/判等器的 C++98 适配：
//   - `std::allocator<_Value>` → `detail::container::allocator<_Value>`；
//   - `hash<_Value>` 用顶层 `cxx14::hash`（functional_hash.hpp，容器聚合头在
//     本文件之前包含）；`std::equal_to<_Value>` → detail::container::equal_to；
//   - `allocator-extended` 构造：默认构造/范围构造/拷贝构造按“指定分配器逐元素
//     复制”实现（hashtable 无该形参的拷贝构造，语义等价、复杂度 O(n)）；tag
//     移动+分配器在分配器相等时 O(1) 接管，否则逐元素复制；
//   - `max_size()`：hashtable 未暴露节点分配器的 max_size，按
//     `get_allocator().max_size()` 近似（值类型计数的上界；GCC 用节点分配器，
//     数值可能更大，文档化差异）。
//
// 与 GCC 源的可观察差异（详见 docs/cxx14差分-02-STL.md）：
//   - 无 noexcept/constexpr；无 initializer_list 形制；
//   - tag 元素插入是拷贝语义；容器 tag 移动不拷贝元素；
//   - cache-hash 固定开启（节点多存 hash code）；
//   - max_size 为值类型分配器上界近似；
//   - operator== 按等价键分组比较，最坏 O(n^2)（GCC 有哈希优化，结果一致）；
//   - 迭代器/引用稳定性与 GCC 6.4 一致（rehash 使迭代器失效、引用保持；
//     插入可能触发 rehash）。
// ===========================================================================
#ifndef _CXX14_CONTAINER_UNORDERED_MULTISET_HPP
#define _CXX14_CONTAINER_UNORDERED_MULTISET_HPP 1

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
   *  @brief A standard container composed of equivalent keys (possibly
   *  containing multiple of each key value) in which the elements' keys are
   *  the elements themselves.
   *
   *  @ingroup unordered_associative_containers
   *
   *  @tparam  _Value  Type of key objects.
   *  @tparam  _Hash  Hashing function object type, defaults to hash<_Value>.
   *
   *  @tparam _Pred Predicate function object type, defaults to
   *                equal_to<_Value>.
   *
   *  @tparam  _Alloc  Allocator type, defaults to allocator<_Key>.
   *
   *  Meets the requirements of a <a href="tables.html#65">container</a>, and
   *  <a href="tables.html#xx">unordered associative container</a>
   *
   *  Base is _Hashtable, dispatched at compile time via template
   *  alias __uset_hashtable.
   */
  template<class _Value,
	   class _Hash = cxx14::hash<_Value>,
	   class _Pred = detail::container::equal_to<_Value>,
	   class _Alloc = detail::container::allocator<_Value> >
    class unordered_multiset
    {
      typedef detail::container::_Hashtable<
	_Value, _Value, _Alloc,
	detail::container::_Identity<_Value>,
	_Pred, _Hash,
	detail::container::_Prime_rehash_policy,
	detail::container::_Hashtable_traits<true, true, false> > _Hashtable;
      // task-30 重做后的 _Hashtable 已按 GCC 6.4 C++14 语义修复 const
      // find/equal_range、bucket 头维护、load_factor 不变量与 swap 状态，
      // 原先为旧重写版加的 mutable/兜底 rehash/erase 后重建等绕开已移除。
      _Hashtable _M_h;

    public:
      // typedefs:
      /// Public typedefs.
      typedef typename _Hashtable::key_type	key_type;
      typedef typename _Hashtable::value_type	value_type;
      typedef typename _Hashtable::hasher	hasher;
      typedef typename _Hashtable::key_equal	key_equal;
      typedef typename _Hashtable::allocator_type allocator_type;

      ///  Iterator-related typedefs.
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

      // construct/destroy/copy

      /// Default constructor.
      unordered_multiset()
      { }

      /**
       *  @brief  Default constructor creates no elements.
       *  @param __n  Minimal initial number of buckets.
       *  @param __hf  A hash functor.
       *  @param __eql  A key equality functor.
       *  @param __a  An allocator object.
       */
      explicit
      unordered_multiset(size_type __n,
		    const hasher& __hf = hasher(),
		    const key_equal& __eql = key_equal(),
		    const allocator_type& __a = allocator_type())
      : _M_h(__n, __hf, __eql, __a)
      { }

      /**
       *  @brief  Builds an %unordered_multiset from a range.
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @param __n  Minimal initial number of buckets.
       *  @param __hf  A hash functor.
       *  @param __eql  A key equality functor.
       *  @param __a  An allocator object.
       *
       *  Create an %unordered_multiset consisting of copies of the elements from
       *  [__first,__last).  This is linear in N (where N is
       *  distance(__first,__last)).
       */
      template<typename _InputIterator>
	unordered_multiset(_InputIterator __first, _InputIterator __last,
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
	unordered_multiset(_InputIterator __first, _InputIterator __last,
		      size_type __n, const allocator_type& __a)
	: _M_h(__first, __last, __n, hasher(), key_equal(), __a)
	{ }

      /// Range constructor with hasher and allocator arguments（C++11 面）。
      template<typename _InputIterator>
	unordered_multiset(_InputIterator __first, _InputIterator __last,
		      size_type __n, const hasher& __hf,
		      const allocator_type& __a)
	: _M_h(__first, __last, __n, __hf, key_equal(), __a)
	{ }

      /// Copy constructor.
      unordered_multiset(const unordered_multiset& __x)
      : _M_h(__x._M_h)
      { }

      /**
       *  @brief %Unordered_set move constructor（C++14 `unordered_multiset(unordered_multiset&&)`
       *  的 C++98 载体形态）。
       *  @param __x  Input %unordered_multiset to move.
       *
       *  O(1) 交换 `_M_h`（桶数组/节点链/哈希器/判等器）；不拷贝元素；
       *  源容器变为空的有效容器。
       */
      unordered_multiset(const cxx14::tag<unordered_multiset>& __x)
      : _M_h(0, __x.get().hash_function(), __x.get().key_eq(),
	     __x.get().get_allocator())
      { _M_h.swap(__x.get()._M_h); }

      /**
       *  @brief Creates an %unordered_multiset with no elements.
       *  @param __a An allocator object.
       */
      explicit
      unordered_multiset(const allocator_type& __a)
      : _M_h(0, hasher(), key_equal(), __a)
      { }

      /*
       *  @brief Copy constructor with allocator argument.
       * @param  __uset  Input %unordered_multiset to copy.
       * @param  __a  An allocator object.
       */
      unordered_multiset(const unordered_multiset& __uset,
		    const allocator_type& __a)
      : _M_h(0, __uset.hash_function(), __uset.key_eq(), __a)
      {
	_M_h.insert_equal(__uset.begin(), __uset.end());
      }

      /*
       *  @brief  Move constructor with allocator argument（分配器相等时 O(1) 接管）。
       *  @param  __uset Input %unordered_multiset to move.
       *  @param  __a    An allocator object.
       */
      unordered_multiset(const cxx14::tag<unordered_multiset>& __uset,
		    const allocator_type& __a)
      : _M_h(0, __uset.get().hash_function(), __uset.get().key_eq(), __a)
      {
	if (allocator_type(__uset.get()._M_h.get_allocator()) == __a)
	  _M_h.swap(__uset.get()._M_h);
	else
	  {
	    _M_h.insert_equal(__uset.get().begin(), __uset.get().end());
	    __uset.get().clear();
	  }
      }

      /// Allocator-extended range constructor.
      template<typename _InputIterator>
	unordered_multiset(_InputIterator __first, _InputIterator __last,
		      const allocator_type& __a)
	: _M_h(0, hasher(), key_equal(), __a)
	{
	  _M_h.insert_equal(__first, __last);
	}

      /// Assignment operator.
      unordered_multiset&
      operator=(const unordered_multiset& __x)
      {
	_M_h = __x._M_h;
	return *this;
      }

      /// Move assignment operator（C++14 `operator=(unordered_multiset&&)` 的载体形态）。
      unordered_multiset&
      operator=(const cxx14::tag<unordered_multiset>& __x)
      {
	if (&__x.get() != this)
	  {
	    if (get_allocator() == __x.get().get_allocator())
	      {
	        clear();
	        _M_h.swap(__x.get()._M_h);
	      }
	    else
	      {
	        // 分配器不等：逐元素 move_if_noexcept 到自身 allocator 的
	        // 节点后清空源（A-011 同族修复：避免跨 allocator 释放）。
	        clear();
	        for (iterator __i = __x.get().begin();
	             __i != __x.get().end(); ++__i)
	          insert(cxx14::move_if_noexcept(*__i));
	        __x.get().clear();
	      }
	  }
	return *this;
      }

      ///  Returns the allocator object with which the %unordered_multiset was
      ///  constructed.
      allocator_type
      get_allocator() const
      { return _M_h.get_allocator(); }

      // size and capacity:

      ///  Returns true if the %unordered_multiset is empty.
      bool
      empty() const
      { return _M_h.empty(); }

      ///  Returns the size of the %unordered_multiset.
      size_type
      size() const
      { return _M_h.size(); }

      ///  Returns the maximum size of the %unordered_multiset.
      size_type
      max_size() const
      { return _M_h.get_allocator().max_size(); }

      // iterators.

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %unordered_multiset.
       */
      iterator
      begin()
      { return _M_h.begin(); }

      const_iterator
      begin() const
      { return _M_h.begin(); }

      /**
       *  Returns a read-only (constant) iterator that points one past the last
       *  element in the %unordered_multiset.
       */
      iterator
      end()
      { return _M_h.end(); }

      const_iterator
      end() const
      { return _M_h.end(); }

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %unordered_multiset.
       */
      const_iterator
      cbegin() const
      { return _M_h.begin(); }

      /**
       *  Returns a read-only (constant) iterator that points one past the last
       *  element in the %unordered_multiset.
       */
      const_iterator
      cend() const
      { return _M_h.end(); }

      // modifiers.

      /**
       *  @brief Attempts to build and insert an element into the
       *  %unordered_multiset.
       *  @param __args  Arguments used to generate an element.
       *  @return  A pair, of which the first element is an iterator that points
       *           to the possibly inserted element, and the second is a bool
       *           that is true if the element was actually inserted.
       *
       *  This function attempts to build and insert an element into the
       *  %unordered_multiset. An %unordered_multiset relies on unique keys and thus an
       *  element is only inserted if it is not already present in the
       *  %unordered_multiset.
       *
       *  Insertion requires amortized constant time.
       *
       *  C++98 适配：GCC 6.4 的 variadic `template<typename... _Args> emplace`
       *  展开为 0~8 元定长重载。
       */
      iterator
      emplace()
      {
	// C++14 emplace() 语义：value_type 值初始化后插入。支撑层 _Hashtable
	// 的 0 元 emplace 内部为 `value_type __v;`（标量非值初始化），故这里
	// 显式传 `value_type()` 走 1 元 emplace，保证标量键为 0。
	return _M_h.emplace(value_type());
      }

      template<typename _A1>
	iterator
	emplace(const _A1& __a1)
	{
	  return _M_h.emplace(__a1);
	}

      template<typename _A1, typename _A2>
	iterator
	emplace(const _A1& __a1, const _A2& __a2)
	{
	  return _M_h.emplace(__a1, __a2);
	}

      template<typename _A1, typename _A2, typename _A3>
	iterator
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
	{
	  return _M_h.emplace(__a1, __a2, __a3);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	iterator
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
	{
	  return _M_h.emplace(__a1, __a2, __a3, __a4);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	iterator
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
	{
	  return _M_h.emplace(__a1, __a2, __a3, __a4, __a5);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	iterator
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
	{
	  return _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	iterator
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
	{
	  return _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	iterator
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7, const _A8& __a8)
	{
	  cxx14::pair<iterator, bool> __r = _M_h.emplace(__a1, __a2, __a3, __a4, __a5, __a6, __a7,
			      __a8);
	  return __r;
	}

      /**
       *  @brief Attempts to insert an element into the %unordered_multiset.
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
	return _M_h.insert_equal(__pos, value_type());
      }

      template<typename _A1>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1)
	{
	  value_type __v(__a1);
	  iterator __r = _M_h.insert_equal(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2)
	{
	  value_type __v(__a1, __a2);
	  iterator __r = _M_h.insert_equal(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3)
	{
	  value_type __v(__a1, __a2, __a3);
	  iterator __r = _M_h.insert_equal(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4)
	{
	  value_type __v(__a1, __a2, __a3, __a4);
	  iterator __r = _M_h.insert_equal(__pos, __v);
	  return __r;
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	iterator
	emplace_hint(const_iterator __pos, const _A1& __a1, const _A2& __a2,
		     const _A3& __a3, const _A4& __a4, const _A5& __a5)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5);
	  iterator __r = _M_h.insert_equal(__pos, __v);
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
	  iterator __r = _M_h.insert_equal(__pos, __v);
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
	  iterator __r = _M_h.insert_equal(__pos, __v);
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
	  iterator __r = _M_h.insert_equal(__pos, __v);
	  return __r;
	}

      /**
       *  @brief Attempts to insert an element into the %unordered_multiset.
       *  @param  __x  Element to be inserted.
       *  @return  A pair, of which the first element is an iterator that points
       *           to the possibly inserted element, and the second is a bool
       *           that is true if the element was actually inserted.
       *
       *  This function attempts to insert an element into the %unordered_multiset.
       *  An %unordered_multiset relies on unique keys and thus an element is only
       *  inserted if it is not already present in the %unordered_multiset.
       *
       *  Insertion requires amortized constant time.
       */
      iterator
      insert(const value_type& __x)
      { return _M_h.insert_equal(__x); }

      /// C++14 insert(value_type&&) 的 C++98 载体形态（拷贝语义，见文件头）。
      iterator
      insert(const cxx14::tag<value_type>& __x)
      { return insert(__x.get()); }

      /**
       *  @brief Attempts to insert an element into the %unordered_multiset.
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
      { return _M_h.insert_equal(__hint, __x); }

      /// C++14 insert(const_iterator, value_type&&) 的 C++98 载体形态。
      iterator
      insert(const_iterator __hint, const cxx14::tag<value_type>& __x)
      { return insert(__hint, __x.get()); }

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
	{ _M_h.insert_equal(__first, __last); }

      /**
       *  @brief Erases an element from an %unordered_multiset.
       *  @param  __position  An iterator pointing to the element to be erased.
       *  @return An iterator pointing to the element immediately following
       *          @a __position prior to the element being erased. If no such
       *          element exists, end() is returned.
       *
       *  This function erases an element, pointed to by the given iterator,
       *  from an %unordered_multiset.  Note that this function only erases the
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
       *  an %unordered_multiset. For an %unordered_multiset the result of this function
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
       *  %unordered_multiset.
       *  @param  __first  Iterator pointing to the start of the range to be
       *                  erased.
       *  @param __last  Iterator pointing to the end of the range to
       *                be erased.
       *  @return The iterator @a __last.
       *
       *  This function erases a sequence of elements from an %unordered_multiset.
       *  Note that this function only erases the element, and that if
       *  the element is itself a pointer, the pointed-to memory is not touched
       *  in any way.  Managing the pointer is the user's responsibility.
       */
      iterator
      erase(const_iterator __first, const_iterator __last)
      { return _M_h.erase(__first, __last); }

      /**
       *  Erases all elements in an %unordered_multiset. Note that this function only
       *  erases the elements, and that if the elements themselves are pointers,
       *  the pointed-to memory is not touched in any way. Managing the pointer
       *  is the user's responsibility.
       */
      void
      clear()
      { _M_h.clear(); }

      /**
       *  @brief  Swaps data with another %unordered_multiset.
       *  @param  __x  An %unordered_multiset of the same element and allocator
       *  types.
       *
       *  This exchanges the elements between two sets in constant time.
       */
      void
      swap(unordered_multiset& __x)
      { _M_h.swap(__x._M_h); }

      // observers.

      ///  Returns the hash functor object with which the %unordered_multiset was
      ///  constructed.
      hasher
      hash_function() const
      { return _M_h.hash_function(); }

      ///  Returns the key comparison object with which the %unordered_multiset was
      ///  constructed.
      key_equal
      key_eq() const
      { return _M_h.key_eq(); }

      // lookup.

      /**
       *  @brief Tries to locate an element in an %unordered_multiset.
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
       *  unordered_multiset the result will either be 0 (not present) or 1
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

      // bucket interface.

      /// Returns the number of buckets of the %unordered_multiset.
      size_type
      bucket_count() const
      { return _M_h.bucket_count(); }

      /// Returns the maximum number of buckets of the %unordered_multiset.
      size_type
      max_bucket_count() const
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

      // hash policy.

      /// Returns the average number of elements per bucket.
      float
      load_factor() const
      { return _M_h.load_factor(); }

      /// Returns a positive number that the %unordered_multiset tries to keep the
      /// load factor less than or equal to.
      float
      max_load_factor() const
      { return _M_h.max_load_factor(); }

      /**
       *  @brief  Change the %unordered_multiset maximum load factor.
       *  @param  __z The new maximum load factor.
       */
      void
      max_load_factor(float __z)
      { _M_h.max_load_factor(__z); }

      /**
       *  @brief  May rehash the %unordered_multiset.
       *  @param  __n The new number of buckets.
       *
       *  Rehash will occur only if the new number of buckets respect the
       *  %unordered_multiset maximum load factor.
       */
      void
      rehash(size_type __n)
      { _M_h.rehash(__n); }

      /**
       *  @brief  Prepare the %unordered_multiset for a specified number of
       *          elements.
       *  @param  __n Number of elements required.
       *
       *  Same as rehash(ceil(n / max_load_factor())).
       */
      void
      reserve(size_type __n)
      { _M_h.reserve(__n); }
    };

  /// See cxx14::unordered_multiset::swap().
  template<class _Value, class _Hash, class _Pred, class _Alloc>
    inline void
    swap(unordered_multiset<_Value, _Hash, _Pred, _Alloc>& __x,
	 unordered_multiset<_Value, _Hash, _Pred, _Alloc>& __y)
    { __x.swap(__y); }

  /**
   *  @brief  %Unordered_set equality comparison.
   *  @param  __x  An %unordered_multiset.
   *  @param  __y  An %unordered_multiset of the same type as @a __x.
   *  @return  True iff the size and elements of the sets are equal.
   *
   *  C++98 适配：GCC 用 hashtable 内部的 `_M_equal` 做整体比较；本库
   *  hashtable 未暴露该接口，这里按公开语义实现：
   *  大小相等且 x 的每个元素都能在 y 中找到（unordered_multiset 键唯一）。
   */
  template<class _Value, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator==(const unordered_multiset<_Value, _Hash, _Pred, _Alloc>& __x,
	       const unordered_multiset<_Value, _Hash, _Pred, _Alloc>& __y)
    {
      // multi 容器的相等语义 = 按等价键分组比较（GCC 6.4 的实现同名，语义
      // 一致）；本移植用 equal_range 分组 + 组大小比较实现，最坏 O(n^2)
      // （GCC 用排序/哈希优化，本库不追求常数优化）。
      if (__x.size() != __y.size())
	return false;
      typedef unordered_multiset<_Value, _Hash, _Pred, _Alloc> _M;
      typedef typename _M::const_iterator _It;
      for (_It __i = __x.begin(); __i != __x.end(); )
	{
	  cxx14::pair<_It, _It> __rx = __x.equal_range(*__i);
	  cxx14::pair<_It, _It> __ry = __y.equal_range(*__i);
	  typename _M::size_type __nx = 0, __ny = 0;
	  for (_It __t = __rx.first; __t != __rx.second; ++__t) ++__nx;
	  for (_It __t = __ry.first; __t != __ry.second; ++__t) ++__ny;
	  if (__nx != __ny)
	    return false;
	  __i = __rx.second;
	}
      return true;
    }

  template<class _Value, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator!=(const unordered_multiset<_Value, _Hash, _Pred, _Alloc>& __x,
	       const unordered_multiset<_Value, _Hash, _Pred, _Alloc>& __y)
    { return !(__x == __y); }

} // namespace cxx14
#endif /* _CXX14_CONTAINER_UNORDERED_MULTISET_HPP */
