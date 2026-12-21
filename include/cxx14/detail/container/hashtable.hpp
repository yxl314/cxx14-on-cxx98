#ifndef CXX14_DETAIL_CONTAINER_HASHTABLE_HPP
#define CXX14_DETAIL_CONTAINER_HASHTABLE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/hashtable.h>（third_party 只读参考），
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

// cxx14/detail/container/hashtable.hpp —— 哈希表底层（unordered_* 前置）
//
// 来源：GCC 6.4 libstdc++ bits/hashtable.h（third_party 只读参考）。保真口径：
// 类内函数体/变量名/数据成员逐字保留；GCC 的 out-of-line 定义在 header-only 下就地
// 落为类内定义（内容不变）。无法保留的行以 `// cxx14 适配：<原因>（非 GCC 原文）`
// 标注。
//
// 保留的 GCC 内容：数据成员与布局（_M_buckets/_M_bucket_count/_M_before_begin/
// _M_element_count/_M_rehash_policy/_M_single_bucket —— 单桶优化：bucket_count==1 时
// 不分配桶数组）；桶/节点原语、插入/删除/查找/桶接口/局部迭代器/替换策略接口全部
// 对照 GCC 原文；bucket 中保存的是"桶首节点前驱"（可为 &_M_before_begin），
// find/insert/erase 的 O(1) 前驱操作与原版一致。
//
// C++98 适配（每处另有行内标注）：GCC 的 C++11 面（移动构造/赋值、initializer_list、
// node handle、委托构造、默认成员初始化器、rvalue 引用/完美转发、noexcept）等价落地
// 或按项目边界省略；emplace/emplace_hint 的变参模板 → 0~8 元固定重载（先在栈上构造
// value_type，再走 insert/insert_equal）；GCC 的 _H2/_Hash 模板参数本库固定为
// _Mod_range_hashing/_Default_ranged_hash，故本类模板参数为 8 个；_M_allocate_node
// 只需 value_type 拷贝构造；local_begin/local_end 转调 GCC 的
// begin(size_type)/end(size_type)（非 GCC 原文，见函数旁注释）。

#include <cstddef>
#include <new>

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

// 前面未用的 include 保留以维持与既有模块的包含顺序（memory/functional 等
// 提供 value 构造/哈希默认实现）。

  template<typename _Key, typename _Value, typename _Alloc,
	   typename _ExtractKey, typename _Equal,
	   typename _H1, typename _RehashPolicy, typename _Traits>
    class _Hashtable
    : public _Hashtable_base<_Key, _Value, _ExtractKey, _Equal, _H1, _Traits>,
      private _Hashtable_alloc<
	typename __alloc_rebind<_Alloc,
				_Hash_node<_Value,
					   _Traits::__hash_cached::value> >::type>
    {
      typedef _Traits __traits_type;
      typedef typename __traits_type::__hash_cached __hash_cached;
      typedef _Hash_node<_Value, __hash_cached::value> __node_type;
      typedef typename __alloc_rebind<_Alloc, __node_type>::type
	__node_alloc_type;

      typedef _Hashtable_alloc<__node_alloc_type> __hashtable_alloc;

      typedef typename __hashtable_alloc::__value_alloc_traits
	__value_alloc_traits;
      typedef typename __hashtable_alloc::__node_alloc_traits
	__node_alloc_traits;
      typedef typename __hashtable_alloc::__node_base __node_base;
      typedef typename __hashtable_alloc::__bucket_type __bucket_type;

    public:
      typedef _Key						key_type;
      typedef _Value						value_type;
      typedef _Alloc						allocator_type;
      typedef _Equal						key_equal;

      // mapped_type, if present, comes from _Map_base.
      // hasher, if present, comes from _Hash_code_base/_Hashtable_base.
      typedef typename __value_alloc_traits::pointer		pointer;
      typedef typename __value_alloc_traits::const_pointer	const_pointer;
      typedef value_type&					reference;
      typedef const value_type&					const_reference;

    private:
      typedef _RehashPolicy __rehash_type;
      typedef typename __rehash_type::_State __rehash_state;

      typedef typename __traits_type::__constant_iterators __constant_iterators;
      typedef typename __traits_type::__unique_keys __unique_keys;

      typedef _Hashtable_base<_Key, _Value, _ExtractKey,
			      _Equal, _H1, _Traits> __hashtable_base;

      typedef typename __hashtable_base::__hash_code_base __hash_code_base;
      // cxx14 适配：GCC 的 _H2/_Hash 是本类模板参数；本库固定为
      // _Mod_range_hashing/_Default_ranged_hash（_Hashtable_base 以同名
      // typedef 提供），此处再导出以便构造函数原文行使用（非 GCC 原文）。
      typedef typename __hashtable_base::_H2 _H2;
      typedef typename __hashtable_base::_Hash _Hash;
      typedef typename __hashtable_base::__hash_code __hash_code;
      typedef typename __hashtable_base::__ireturn_type __ireturn_type;

    public:
      typedef typename __hashtable_base::iterator iterator;
      typedef typename __hashtable_base::const_iterator const_iterator;
      typedef typename __hashtable_base::local_iterator local_iterator;
      typedef typename __hashtable_base::const_local_iterator
	const_local_iterator;

      typedef typename __hashtable_base::size_type size_type;
      typedef typename __hashtable_base::difference_type difference_type;

    private:

      // cxx14 适配：GCC 用 std::conditional 由 __constant_iterators 计算
      // __key_extract；本库 _ExtractKey 就是调用方给的提取器（_Identity 或
      // _Select1st），无需再算（非 GCC 原文）。
      typedef _ExtractKey __key_extract;

      // _Hash_code_base has everything protected, so use this derived type to
      // access it.
      struct __hash_code_base_access : __hash_code_base
      { };

    private:
      __bucket_type*		_M_buckets;
      size_type			_M_bucket_count;
      __node_base		_M_before_begin;
      size_type			_M_element_count;
      _RehashPolicy		_M_rehash_policy;

      // A single bucket used when only need for 1 bucket. Especially
      // interesting in move semantic to leave hashtable with only 1 buckets
      // which is not allocated so that we can have those operations noexcept
      // qualified.
      // Note that we can't leave hashtable with 0 bucket without adding
      // numerous checks in the code to avoid 0 modulus.
      __bucket_type		_M_single_bucket;

      bool
      _M_uses_single_bucket(__bucket_type* __bkts) const
      { return CXX14_BUILTIN_EXPECT(__bkts == &_M_single_bucket, false); }

      bool
      _M_uses_single_bucket() const
      { return _M_uses_single_bucket(_M_buckets); }

      __hashtable_alloc&
      _M_base_alloc() { return *this; }

      __bucket_type*
      _M_allocate_buckets(size_type __n)
      {
	if (CXX14_BUILTIN_EXPECT(__n == 1, false))
	  {
	    _M_single_bucket = 0;
	    return &_M_single_bucket;
	  }

	return __hashtable_alloc::_M_allocate_buckets(__n);
      }

      void
      _M_deallocate_buckets(__bucket_type* __bkts, size_type __n)
      {
	if (_M_uses_single_bucket(__bkts))
	  return;

	__hashtable_alloc::_M_deallocate_buckets(__bkts, __n);
      }

      void
      _M_deallocate_buckets()
      { _M_deallocate_buckets(_M_buckets, _M_bucket_count); }

      // Gets bucket begin, deals with the fact that non-empty buckets contain
      // their before begin node.
      __node_type*
      _M_bucket_begin(size_type __bkt) const
      {
	__node_base* __n = _M_buckets[__bkt];
	return __n ? static_cast<__node_type*>(__n->_M_nxt) : 0;
      }

      __node_type*
      _M_begin() const
      { return static_cast<__node_type*>(_M_before_begin._M_nxt); }

      // cxx14 适配：GCC 的 _M_assign 接收 node generator（C++14 泛型 lambda
      // 或 _AllocNode）；C++98 用本头内的 __alloc_node_gen 仿函数等价实现
      // （非 GCC 原文）。
      struct __alloc_node_gen
      {
	_Hashtable* _M_h;

	explicit __alloc_node_gen(_Hashtable& __h) : _M_h(&__h) { }

	__node_type*
	operator()(const __node_type* __n) const
	{ return _M_h->_M_allocate_node(__n->_M_v()); }
      };

      template<typename _NodeGenerator>
	void
	_M_assign(const _Hashtable& __ht, const _NodeGenerator& __node_gen)
	{
	  __bucket_type* __buckets = 0;
	  if (!_M_buckets)
	    _M_buckets = __buckets = _M_allocate_buckets(_M_bucket_count);

	  try
	    {
	      if (!__ht._M_before_begin._M_nxt)
		return;

	      // First deal with the special first node pointed to by
	      // _M_before_begin.
	      __node_type* __ht_n = __ht._M_begin();
	      __node_type* __this_n = __node_gen(__ht_n);
	      this->_M_copy_code(__this_n, __ht_n);
	      _M_before_begin._M_nxt = __this_n;
	      _M_buckets[_M_bucket_index(__this_n)] = &_M_before_begin;

	      // Then deal with other nodes.
	      __node_base* __prev_n = __this_n;
	      for (__ht_n = __ht_n->_M_next(); __ht_n; __ht_n = __ht_n->_M_next())
		{
		  __this_n = __node_gen(__ht_n);
		  __prev_n->_M_nxt = __this_n;
		  this->_M_copy_code(__this_n, __ht_n);
		  size_type __bkt = _M_bucket_index(__this_n);
		  if (!_M_buckets[__bkt])
		    _M_buckets[__bkt] = __prev_n;
		  __prev_n = __this_n;
		}
	    }
	  catch(...)
	    {
	      clear();
	      if (__buckets)
		_M_deallocate_buckets();
	      throw;
	    }
	}

      void
      _M_reset()
      {
	_M_rehash_policy._M_reset();
	_M_bucket_count = 1;
	_M_single_bucket = 0;
	_M_buckets = &_M_single_bucket;
	_M_before_begin._M_nxt = 0;
	_M_element_count = 0;
      }

      // 按本对象**当前**分配器实例销毁全部节点/桶，回到 _M_reset() 的单桶空表
      // 不变量（可析构、可再次赋值）。
      void
      _M_release_storage()
      {
	clear();
	_M_deallocate_buckets();
	_M_reset();
      }

      // 用本对象**当前**分配器实例从 __ht 逐节点重建内容（前置：本对象为空表、
      // _M_bucket_count/_M_rehash_policy 尚未对齐；异常时回到单桶空表并重抛，基本
      // 保证）。存储分配/节点构造全部走本对象分配器，__ht 的节点只读，不跨
      // allocator 释放。
      void
      _M_copy_assign_rebuild(const _Hashtable& __ht)
      {
	// 先拷贝哈希器/判等器（可能抛）；此阶段仍是可析构的单桶空表状态。
	__hashtable_base::operator=(__ht);
	_M_rehash_policy = __ht._M_rehash_policy;
	// 交出桶存储给 _M_assign 内部按本对象分配器分配（GCC 原文形态：
	// _M_buckets = nullptr 后由 _M_assign 分配并在异常时释放）。
	_M_bucket_count = __ht._M_bucket_count;
	_M_buckets = 0;
	try
	  {
	    _M_assign(__ht, __alloc_node_gen(*this));
	  }
	catch (...)
	  {
	    // _M_assign 已清掉已构造节点；重置回可析构单桶空表后重抛。
	    _M_reset();
	    throw;
	  }
	_M_element_count = __ht._M_element_count;
      }

      // POC-CA = true：分配器实例随拷贝赋值传播（[allocator.requirements]）。
      void
      _M_copy_assign(const _Hashtable& __ht, cxx14::true_type)
      {
	if (this->_M_node_allocator() == __ht._M_node_allocator())
	  {
	    // 实例相等：传播与不传播可观察等价，copy-and-swap 强保证。
	    _Hashtable __tmp(__ht);
	    this->swap(__tmp);
	    return;
	  }

	// 实例不等：旧存储只能由旧实例释放，先释放再复制实例，最后用新实例
	// 重建（等价 GCC 6.4 operator= 的 POC-CA 分支）。
	_M_release_storage();
	this->_M_node_allocator() = __ht._M_node_allocator();
	_M_copy_assign_rebuild(__ht);
      }

      // POC-CA = false：分配器实例保持本对象原值。
      void
      _M_copy_assign(const _Hashtable& __ht, cxx14::false_type)
      {
	if (this->_M_node_allocator() == __ht._M_node_allocator())
	  {
	    // 实例相等：copy-and-swap 不跨实例释放，强保证。
	    _Hashtable __tmp(__ht);
	    this->swap(__tmp);
	    return;
	  }

	// 实例不等：copy-and-swap 会让临时对象用 __ht 的实例释放本对象旧存储
	// （跨 allocator 释放是根因）。改为本对象实例销毁旧存储后逐节点重建。
	_M_release_storage();
	_M_copy_assign_rebuild(__ht);
      }

      void
      _M_initialize_buckets(size_type __bucket_hint)
      {
	size_type __bkt = _M_rehash_policy._M_next_bkt(__bucket_hint);
	if (__bkt > _M_bucket_count)
	  {
	    _M_buckets = _M_allocate_buckets(__bkt);
	    _M_bucket_count = __bkt;
	  }
      }

    public:
      // Constructor, destructor, assignment, swap
      // cxx14 适配：GCC 的 `_Hashtable() = default` + 默认成员初始化器 →
      // C++98 显式初始化列表（非 GCC 原文，语义相同）。
      _Hashtable()
      : __hashtable_base(),
	__hashtable_alloc(),
	_M_buckets(&_M_single_bucket),
	_M_bucket_count(1),
	_M_before_begin(),
	_M_element_count(0),
	_M_rehash_policy(),
	_M_single_bucket(0)
      { }

      _Hashtable(size_type __bucket_hint,
		 const _H1& __h1, const _H2& __h2, const _Hash& __h,
		 const _Equal& __eq, const _ExtractKey& __exk,
		 const allocator_type& __a)
      : __hashtable_base(__exk, __h1, __h2, __h, __eq),
	__hashtable_alloc(__node_alloc_type(__a)),
	_M_buckets(&_M_single_bucket),
	_M_bucket_count(1),
	_M_before_begin(),
	_M_element_count(0),
	_M_rehash_policy(),
	_M_single_bucket(0)
      {
	_M_initialize_buckets(__bucket_hint);
      }

      template<typename _InputIterator>
	_Hashtable(_InputIterator __first, _InputIterator __last,
		   size_type __bucket_hint,
		   const _H1& __h1, const _H2& __h2, const _Hash& __h,
		   const _Equal& __eq, const _ExtractKey& __exk,
		   const allocator_type& __a)
	: __hashtable_base(__exk, __h1, __h2, __h, __eq),
	  __hashtable_alloc(__node_alloc_type(__a)),
	  _M_buckets(&_M_single_bucket),
	  _M_bucket_count(1),
	  _M_before_begin(),
	  _M_element_count(0),
	  _M_rehash_policy(),
	  _M_single_bucket(0)
	{
	  size_type __nb_elems = __distance_fw(__first, __last);
	  size_type __bkt_count =
	    _M_rehash_policy._M_next_bkt(
	      (cxx14::max)(_M_rehash_policy._M_bkt_for_elements(__nb_elems),
			 __bucket_hint));

	  if (__bkt_count > _M_bucket_count)
	    {
	      _M_buckets = _M_allocate_buckets(__bkt_count);
	      _M_bucket_count = __bkt_count;
	    }

	  _M_insert_range(__first, __last, __unique_keys());
	}

      _Hashtable(const _Hashtable& __ht)
      : __hashtable_base(__ht),
	__hashtable_alloc(
	  __node_alloc_traits::_S_select_on_copy(__ht._M_node_allocator())),
	_M_buckets(0),
	_M_bucket_count(__ht._M_bucket_count),
	_M_before_begin(),
	_M_element_count(__ht._M_element_count),
	_M_rehash_policy(__ht._M_rehash_policy),
	_M_single_bucket(0)
      {
	_M_assign(__ht, __alloc_node_gen(*this));
      }

      // C++14 `_Hashtable(_Hashtable&&) noexcept`（GCC 6.4 hashtable.h:1118）的
      // C++98 载体形态：O(1) 接管源桶/节点，哈希器/等价谓词/再散列策略从源复制，
      // 源回到单桶空表。哈希器/谓词/分配器的复制若抛出按 noexcept 语义 terminate。
      _Hashtable(const cxx14::tag<_Hashtable>& __x) CXX14_DETAIL_NOEXCEPT
      : __hashtable_base(__x.get()),
	__hashtable_alloc(__x.get()),
	_M_buckets(__x.get()._M_buckets),
	_M_bucket_count(__x.get()._M_bucket_count),
	_M_before_begin(),
	_M_element_count(__x.get()._M_element_count),
	_M_rehash_policy(__x.get()._M_rehash_policy),
	_M_single_bucket(__x.get()._M_single_bucket)
      {
	_Hashtable& __ht = __x.get();
	_M_before_begin._M_nxt = __ht._M_before_begin._M_nxt;
	// Update, if necessary, buckets if __ht is using its single bucket.
	if (__ht._M_uses_single_bucket())
	  _M_buckets = &_M_single_bucket;

	// Update, if necessary, bucket pointing to before begin that hasn't
	// moved.
	if (_M_begin())
	  _M_buckets[_M_bucket_index(_M_begin())] = &_M_before_begin;

	__ht._M_reset();
      }

      // cxx14 适配：GCC 的移动构造/移动赋值/initializer_list 构造与赋值
      // 属 C++11 面，本库 C++98 不提供（按项目边界省略）。

      explicit
      _Hashtable(const allocator_type& __a)
      : __hashtable_base(),
	__hashtable_alloc(__node_alloc_type(__a)),
	_M_buckets(&_M_single_bucket),
	_M_bucket_count(1),
	_M_before_begin(),
	_M_element_count(0),
	_M_rehash_policy(),
	_M_single_bucket(0)
      { }

      explicit
      _Hashtable(size_type __n,
		 const _H1& __hf = _H1(),
		 const key_equal& __eql = key_equal(),
		 const allocator_type& __a = allocator_type())
      : __hashtable_base(__key_extract(), __hf, _H2(), _Hash(), __eql),
	__hashtable_alloc(__node_alloc_type(__a)),
	_M_buckets(&_M_single_bucket),
	_M_bucket_count(1),
	_M_before_begin(),
	_M_element_count(0),
	_M_rehash_policy(),
	_M_single_bucket(0)
      {
	_M_initialize_buckets(__n);
      }

      template<typename _InputIterator>
	_Hashtable(_InputIterator __f, _InputIterator __l,
		   size_type __n = 0,
		   const _H1& __hf = _H1(),
		   const key_equal& __eql = key_equal(),
		   const allocator_type& __a = allocator_type())
	: __hashtable_base(__key_extract(), __hf, _H2(), _Hash(), __eql),
	  __hashtable_alloc(__node_alloc_type(__a)),
	  _M_buckets(&_M_single_bucket),
	  _M_bucket_count(1),
	  _M_before_begin(),
	  _M_element_count(0),
	  _M_rehash_policy(),
	  _M_single_bucket(0)
	{
	  size_type __nb_elems = __distance_fw(__f, __l);
	  size_type __bkt_count =
	    _M_rehash_policy._M_next_bkt(
	      (cxx14::max)(_M_rehash_policy._M_bkt_for_elements(__nb_elems),
			 __n));

	  if (__bkt_count > _M_bucket_count)
	    {
	      _M_buckets = _M_allocate_buckets(__bkt_count);
	      _M_bucket_count = __bkt_count;
	    }

	  _M_insert_range(__f, __l, __unique_keys());
	}

      // 拷贝赋值的分配器分派（GCC 6.4 operator= 的 C++98 等价实现；GCC 原文见
      // third_party .../bits/hashtable.h）。
      //
      // 按 propagate_on_container_copy_assignment 分派，任何路径都只用「分配该存储
      // 的分配器实例」释放它（跨 allocator deallocate 是 UB）：
      //   * POC-CA = true：传播分配器实例。实例不等时先按旧实例释放旧存储，复制
      //     实例后用新实例逐节点重建（等价 GCC 原文 POC-CA 分支）；
      //   * POC-CA = false：分配器实例保持不变。实例相等时 copy-and-swap（强保证、
      //     O(1) 存储接管）；实例不等时按本对象实例释放旧存储，再用本对象实例逐节点
      //     重建。
      // 两条路径的复杂度同为 O(n)（GCC 的节点池复用未移植；C++98 无 node generator
      // 池，直接释放后重建，可观察语义一致）。
      _Hashtable&
      operator=(const _Hashtable& __ht)
      {
	if (&__ht == this)
	  return *this;

	typedef typename __node_alloc_traits::propagate_on_container_copy_assignment
	  __pocca;
	_M_copy_assign(__ht, __pocca());
	return *this;
      }

      // C++14 `_Hashtable::_M_move_assign(std::true_type)` 的 C++98 等价实现
      // （POC-MA=true 或 is_always_equal）：O(1) 接管源桶/节点，node allocator
      // 按 POC-MA 传播，哈希器/等价谓词/再散列策略从源复制（GCC 6.4 原文）。
      void
      _M_move_assign(_Hashtable& __ht, cxx14::true_type)
      {
	// 先回到可析构的单桶空表：此后任一步抛异常都能安全析构（基本保证）。
	_M_release_storage();
	__hashtable_base::operator=(__ht);
	_M_rehash_policy = __ht._M_rehash_policy;
	if (!__ht._M_uses_single_bucket())
	  _M_buckets = __ht._M_buckets;
	else
	  {
	    _M_buckets = &_M_single_bucket;
	    _M_single_bucket = __ht._M_single_bucket;
	  }
	_M_bucket_count = __ht._M_bucket_count;
	_M_before_begin._M_nxt = __ht._M_before_begin._M_nxt;
	_M_element_count = __ht._M_element_count;
	__node_alloc_traits::_S_on_move(this->_M_node_allocator(),
					__ht._M_node_allocator());

	// Fix buckets containing the _M_before_begin pointers that can't be
	// swapped.
	if (_M_begin())
	  _M_buckets[_M_bucket_index(_M_begin())] = &_M_before_begin;
	__ht._M_reset();
      }

      // C++14 `_Hashtable::_M_move_assign(std::false_type)` 的 C++98 等价实现
      // （POC-MA=false 且 is_always_equal=false）：allocator 实例相等 → O(1)
      // 接管；不等 → 哈希器/等价谓词/再散列策略从源复制、元素用本对象
      // allocator 逐节点重建，最后清空源（源节点由源 allocator 释放）。
      void
      _M_move_assign(_Hashtable& __ht, cxx14::false_type)
      {
	if (this->_M_node_allocator() == __ht._M_node_allocator())
	  return _M_move_assign(__ht, cxx14::true_type());

	// 本对象旧存储由本对象实例释放；哈希器/策略先复制（可能抛）后重建。
	_M_release_storage();
	__hashtable_base::operator=(__ht);
	_M_rehash_policy = __ht._M_rehash_policy;
	_M_bucket_count = __ht._M_bucket_count;
	// 交出桶存储给 _M_assign 内部按本对象分配器分配（GCC 原文形态）。
	_M_buckets = 0;
	try
	  {
	    _M_assign(__ht, __alloc_node_gen(*this));
	  }
	catch (...)
	  {
	    _M_reset();
	    throw;
	  }
	_M_element_count = __ht._M_element_count;
	__ht.clear();
      }

      // C++14 `_Hashtable::operator=(_Hashtable&&)` 的 C++98 载体形态：按
      // POC-MA || is_always_equal 分派（[container.requirements.general]/11）。
      _Hashtable&
      operator=(const cxx14::tag<_Hashtable>& __x)
      {
	if (&__x.get() != this)
	  {
	    typedef cxx14::integral_constant<bool,
	      __node_alloc_traits::propagate_on_container_move_assignment::value
	      || __node_alloc_traits::is_always_equal::value> __move_storage;
	    _M_move_assign(__x.get(), __move_storage());
	  }
	return *this;
      }

      ~_Hashtable()
      {
	clear();
	_M_deallocate_buckets();
      }

      void
      swap(_Hashtable& __x)
      {
	// The only base class with member variables is hash_code_base.
	// We define _Hash_code_base::_M_swap because different
	// specializations have different members.
	this->_M_swap(__x);

	// C++14 std::__alloc_on_swap：POC-SW=true 时交换节点分配器实例
	// （GCC 6.4 hashtable.h 原文紧随 _M_swap 同位置）。
	__node_alloc_traits::_S_on_swap(this->_M_node_allocator(),
					__x._M_node_allocator());

	cxx14::swap(_M_rehash_policy, __x._M_rehash_policy);

	// cxx14 适配：GCC 原文用 std::swap 逐个交换下列指针/整数成员；C++98 的
	// std::swap 位于 <algorithm>/<utility>（本库不引入真实标准库容器头），
	// 故改为等价的临时变量三段交换（非 GCC 原文，语义相同）。
	__bucket_type* __tmp_buckets = _M_buckets;
	size_type __tmp_bucket_count = _M_bucket_count;
	__node_base* __tmp_before_begin_nxt = _M_before_begin._M_nxt;
	size_type __tmp_element_count = _M_element_count;
	__bucket_type __tmp_single_bucket = _M_single_bucket;

	// Deal properly with potentially moved instances.
	if (this->_M_uses_single_bucket())
	  {
	    if (!__x._M_uses_single_bucket())
	      {
		_M_buckets = __x._M_buckets;
		__x._M_buckets = &__x._M_single_bucket;
	      }
	  }
	else if (__x._M_uses_single_bucket())
	  {
	    __x._M_buckets = _M_buckets;
	    _M_buckets = &_M_single_bucket;
	  }
	else
	  {
	    _M_buckets = __x._M_buckets;
	    __x._M_buckets = __tmp_buckets;
	  }

	_M_bucket_count = __x._M_bucket_count;
	__x._M_bucket_count = __tmp_bucket_count;
	_M_before_begin._M_nxt = __x._M_before_begin._M_nxt;
	__x._M_before_begin._M_nxt = __tmp_before_begin_nxt;
	_M_element_count = __x._M_element_count;
	__x._M_element_count = __tmp_element_count;
	_M_single_bucket = __x._M_single_bucket;
	__x._M_single_bucket = __tmp_single_bucket;

	// Fix buckets containing the _M_before_begin pointers that can't be
	// swapped.
	if (_M_begin())
	  _M_buckets[_M_bucket_index(_M_begin())] = &_M_before_begin;

	if (__x._M_begin())
	  __x._M_buckets[__x._M_bucket_index(__x._M_begin())]
	    = &__x._M_before_begin;
      }

      // Basic container operations
      iterator
      begin()
      { return iterator(_M_begin()); }

      const_iterator
      begin() const
      { return const_iterator(_M_begin()); }

      iterator
      end()
      { return iterator(0); }

      const_iterator
      end() const
      { return const_iterator(0); }

      const_iterator
      cbegin() const
      { return const_iterator(_M_begin()); }

      const_iterator
      cend() const
      { return const_iterator(0); }

      size_type
      size() const
      { return _M_element_count; }

      bool
      empty() const
      { return size() == 0; }

      allocator_type
      get_allocator() const
      { return allocator_type(this->_M_node_allocator()); }

      size_type
      max_size() const
      { return __node_alloc_traits::max_size(this->_M_node_allocator()); }

      // Observers
      key_equal
      key_eq() const
      { return this->_M_eq(); }

      // hash_function, if present, comes from _Hash_code_base.

      // Bucket operations
      size_type
      bucket_count() const
      { return _M_bucket_count; }

      size_type
      max_bucket_count() const
      { return max_size(); }

      size_type
      bucket_size(size_type __n) const
      { return ::cxx14::distance(begin(__n), end(__n)); }

      size_type
      bucket(const key_type& __k) const
      { return _M_bucket_index(__k, this->_M_hash_code(__k)); }

      local_iterator
      begin(size_type __n)
      {
	return local_iterator(*this, _M_bucket_begin(__n),
			      __n, _M_bucket_count);
      }

      local_iterator
      end(size_type __n)
      { return local_iterator(*this, 0, __n, _M_bucket_count); }

      const_local_iterator
      begin(size_type __n) const
      {
	return const_local_iterator(*this, _M_bucket_begin(__n),
				    __n, _M_bucket_count);
      }

      const_local_iterator
      end(size_type __n) const
      { return const_local_iterator(*this, 0, __n, _M_bucket_count); }

      // DR 691.
      const_local_iterator
      cbegin(size_type __n) const
      {
	return const_local_iterator(*this, _M_bucket_begin(__n),
				    __n, _M_bucket_count);
      }

      const_local_iterator
      cend(size_type __n) const
      { return const_local_iterator(*this, 0, __n, _M_bucket_count); }

      // cxx14 适配：本库公共容器层沿用 local_begin/local_end 名字，转调
      // GCC 的 begin(size_type)/end(size_type)（非 GCC 原文）。
      local_iterator
      local_begin(size_type __n)
      { return begin(__n); }

      const_local_iterator
      local_begin(size_type __n) const
      { return begin(__n); }

      local_iterator
      local_end(size_type __n)
      { return end(__n); }

      const_local_iterator
      local_end(size_type __n) const
      { return end(__n); }

      float
      load_factor() const
      {
	return static_cast<float>(size()) / static_cast<float>(bucket_count());
      }

      // max_load_factor, if present, comes from _Rehash_base.
      float
      max_load_factor() const
      CXX14_DETAIL_NOEXCEPT
      {
	const _Hashtable* __this = static_cast<const _Hashtable*>(this);
	return __this->__rehash_policy().max_load_factor();
      }

      void
      max_load_factor(float __z)
      {
	_Hashtable* __this = static_cast<_Hashtable*>(this);
	__this->__rehash_policy(_RehashPolicy(__z));
      }

      // Generalization of max_load_factor.  Extension, not found in
      // TR1.  Only useful if _RehashPolicy is something other than
      // the default.
      const _RehashPolicy&
      __rehash_policy() const
      { return _M_rehash_policy; }

      void
      __rehash_policy(const _RehashPolicy& __pol)
      { _M_rehash_policy = __pol; }

      // Lookup.
      iterator
      find(const key_type& __k)
      {
	__hash_code __code = this->_M_hash_code(__k);
	::std::size_t __n = _M_bucket_index(__k, __code);
	__node_type* __p = _M_find_node(__n, __k, __code);
	return __p ? iterator(__p) : end();
      }

      const_iterator
      find(const key_type& __k) const
      {
	__hash_code __code = this->_M_hash_code(__k);
	::std::size_t __n = _M_bucket_index(__k, __code);
	__node_type* __p = _M_find_node(__n, __k, __code);
	return __p ? const_iterator(__p) : end();
      }

      size_type
      count(const key_type& __k) const
      {
	__hash_code __code = this->_M_hash_code(__k);
	::std::size_t __n = _M_bucket_index(__k, __code);
	__node_type* __p = _M_bucket_begin(__n);
	if (!__p)
	  return 0;

	::std::size_t __result = 0;
	for (;; __p = __p->_M_next())
	  {
	    if (this->_M_equals(__k, __code, __p))
	      ++__result;
	    else if (__result)
	      // All equivalent values are next to each other, if we
	      // found a non-equivalent value after an equivalent one it
	      // means that we won't find any new equivalent value.
	      break;
	    if (!__p->_M_nxt || _M_bucket_index(__p->_M_next()) != __n)
	      break;
	  }
	return __result;
      }

      cxx14::pair<iterator, iterator>
      equal_range(const key_type& __k)
      {
	__hash_code __code = this->_M_hash_code(__k);
	::std::size_t __n = _M_bucket_index(__k, __code);
	__node_type* __p = _M_find_node(__n, __k, __code);

	if (__p)
	  {
	    __node_type* __p1 = __p->_M_next();
	    while (__p1 && _M_bucket_index(__p1) == __n
		   && this->_M_equals(__k, __code, __p1))
	      __p1 = __p1->_M_next();

	    return cxx14::make_pair(iterator(__p), iterator(__p1));
	  }
	else
	  return cxx14::make_pair(end(), end());
      }

      cxx14::pair<const_iterator, const_iterator>
      equal_range(const key_type& __k) const
      {
	__hash_code __code = this->_M_hash_code(__k);
	::std::size_t __n = _M_bucket_index(__k, __code);
	__node_type* __p = _M_find_node(__n, __k, __code);

	if (__p)
	  {
	    __node_type* __p1 = __p->_M_next();
	    while (__p1 && _M_bucket_index(__p1) == __n
		   && this->_M_equals(__k, __code, __p1))
	      __p1 = __p1->_M_next();

	    return cxx14::make_pair(const_iterator(__p), const_iterator(__p1));
	  }
	else
	  return cxx14::make_pair(end(), end());
      }

    protected:
      // Bucket index computation helpers.
      size_type
      _M_bucket_index(__node_type* __n) const
      CXX14_DETAIL_NOEXCEPT
      { return __hash_code_base::_M_bucket_index(__n, _M_bucket_count); }

      size_type
      _M_bucket_index(const key_type& __k, __hash_code __c) const
      { return __hash_code_base::_M_bucket_index(__k, __c, _M_bucket_count); }

    private:
      // Find the node whose key compares equal to k in the bucket n.
      // Return nullptr if no node is found.
      __node_base*
      _M_find_before_node(size_type __n, const key_type& __k,
			  __hash_code __code) const
      {
	__node_base* __prev_p = _M_buckets[__n];
	if (!__prev_p)
	  return 0;

	for (__node_type* __p = static_cast<__node_type*>(__prev_p->_M_nxt);;
	     __p = __p->_M_next())
	  {
	    if (this->_M_equals(__k, __code, __p))
	      return __prev_p;

	    if (!__p->_M_nxt || _M_bucket_index(__p->_M_next()) != __n)
	      break;
	    __prev_p = __p;
	  }
	return 0;
      }

      __node_type*
      _M_find_node(size_type __bkt, const key_type& __key,
		   __hash_code __c) const
      {
	__node_base* __before_n = _M_find_before_node(__bkt, __key, __c);
	if (__before_n)
	  return static_cast<__node_type*>(__before_n->_M_nxt);
	return 0;
      }

      void
      _M_insert_bucket_begin(size_type __bkt, __node_type* __node)
      {
	if (_M_buckets[__bkt])
	  {
	    // Bucket is not empty, we just need to insert the new node
	    // after the bucket before begin.
	    __node->_M_nxt = _M_buckets[__bkt]->_M_nxt;
	    _M_buckets[__bkt]->_M_nxt = __node;
	  }
	else
	  {
	    // The bucket is empty, the new node is inserted at the
	    // beginning of the singly-linked list and the bucket will
	    // contain _M_before_begin pointer.
	    __node->_M_nxt = _M_before_begin._M_nxt;
	    _M_before_begin._M_nxt = __node;
	    if (__node->_M_nxt)
	      // We must update former begin bucket that is pointing to
	      // _M_before_begin.
	      _M_buckets[_M_bucket_index(__node->_M_next())] = __node;
	    _M_buckets[__bkt] = &_M_before_begin;
	  }
      }

      void
      _M_remove_bucket_begin(size_type __bkt, __node_type* __next,
			     size_type __next_bkt)
      {
	if (!__next || __next_bkt != __bkt)
	  {
	    // Bucket is now empty
	    // First update next bucket if any
	    if (__next)
	      _M_buckets[__next_bkt] = _M_buckets[__bkt];

	    // Second update before begin node if necessary
	    if (&_M_before_begin == _M_buckets[__bkt])
	      _M_before_begin._M_nxt = __next;
	    _M_buckets[__bkt] = 0;
	  }
      }

      __node_base*
      _M_get_previous_node(size_type __bkt, __node_base* __n)
      {
	__node_base* __prev_n = _M_buckets[__bkt];
	while (__prev_n->_M_nxt != __n)
	  __prev_n = __prev_n->_M_nxt;
	return __prev_n;
      }

      // Insert node, in bucket bkt if no rehash (assumes no element with its key
      // already present). Take ownership of the node, deallocate it on exception.
      iterator
      _M_insert_unique_node(size_type __bkt, __hash_code __code,
			    __node_type* __node)
      {
	const __rehash_state& __saved_state = _M_rehash_policy._M_state();
	cxx14::pair<bool, ::std::size_t> __do_rehash
	  = _M_rehash_policy._M_need_rehash(_M_bucket_count, _M_element_count, 1);

	try
	  {
	    if (__do_rehash.first)
	      {
		_M_rehash(__do_rehash.second, __saved_state);
		__bkt = _M_bucket_index(this->_M_extract()(__node->_M_v()), __code);
	      }

	    this->_M_store_code(__node, __code);

	    // Always insert at the beginning of the bucket.
	    _M_insert_bucket_begin(__bkt, __node);
	    ++_M_element_count;
	    return iterator(__node);
	  }
	catch(...)
	  {
	    this->_M_deallocate_node(__node);
	    throw;
	  }
      }

      // Erase the node, which __bkt is the bucket of __n and __prev_n the
      // node before it.
      iterator
      _M_erase(size_type __bkt, __node_base* __prev_n, __node_type* __n)
      {
	if (__prev_n == _M_buckets[__bkt])
	  _M_remove_bucket_begin(__bkt, __n->_M_next(),
	     __n->_M_nxt ? _M_bucket_index(__n->_M_next()) : 0);
	else if (__n->_M_nxt)
	  {
	    size_type __next_bkt = _M_bucket_index(__n->_M_next());
	    if (__next_bkt != __bkt)
	      _M_buckets[__next_bkt] = __prev_n;
	  }

	__prev_n->_M_nxt = __n->_M_nxt;
	iterator __result(__n->_M_next());
	this->_M_deallocate_node(__n);
	--_M_element_count;

	return __result;
      }

      // Insert node, in bucket bkt if no rehash (assumes no element with its key
      // already present). Take ownership of the node, deallocate it on exception.
      iterator
      _M_insert_multi_node(__node_type* __hint, __hash_code __code,
			   __node_type* __node)
      {
	const __rehash_state& __saved_state = _M_rehash_policy._M_state();
	cxx14::pair<bool, ::std::size_t> __do_rehash
	  = _M_rehash_policy._M_need_rehash(_M_bucket_count, _M_element_count, 1);

	try
	  {
	    if (__do_rehash.first)
	      _M_rehash(__do_rehash.second, __saved_state);

	    this->_M_store_code(__node, __code);
	    const key_type& __k = this->_M_extract()(__node->_M_v());
	    size_type __bkt = _M_bucket_index(__k, __code);

	    // Find the node before an equivalent one or use hint if it exists and
	    // if it is equivalent.
	    __node_base* __prev
	      = CXX14_BUILTIN_EXPECT(__hint != 0, false)
		&& this->_M_equals(__k, __code, __hint)
		  ? __hint
		  : _M_find_before_node(__bkt, __k, __code);
	    if (__prev)
	      {
		// Insert after the node before the equivalent one.
		__node->_M_nxt = __prev->_M_nxt;
		__prev->_M_nxt = __node;
		if (CXX14_BUILTIN_EXPECT(__prev == __hint, false))
		  // hint might be the last bucket node, in this case we need to
		  // update next bucket.
		  if (__node->_M_nxt
		      && !this->_M_equals(__k, __code, __node->_M_next()))
		    {
		      size_type __next_bkt = _M_bucket_index(__node->_M_next());
		      if (__next_bkt != __bkt)
			_M_buckets[__next_bkt] = __node;
		    }
	      }
	    else
	      // The inserted node has no equivalent in the
	      // hashtable. We must insert the new node at the
	      // beginning of the bucket to preserve equivalent
	      // elements' relative positions.
	      _M_insert_bucket_begin(__bkt, __node);
	    ++_M_element_count;
	    return iterator(__node);
	  }
	catch(...)
	  {
	    this->_M_deallocate_node(__node);
	    throw;
	  }
      }

      size_type
      _M_erase(cxx14::true_type, const key_type& __k)
      {
	__hash_code __code = this->_M_hash_code(__k);
	::std::size_t __bkt = _M_bucket_index(__k, __code);

	// Look for the node before the first matching node.
	__node_base* __prev_n = _M_find_before_node(__bkt, __k, __code);
	if (!__prev_n)
	  return 0;

	// We found a matching node, erase it.
	__node_type* __n = static_cast<__node_type*>(__prev_n->_M_nxt);
	_M_erase(__bkt, __prev_n, __n);
	return 1;
      }

      size_type
      _M_erase(cxx14::false_type, const key_type& __k)
      {
	__hash_code __code = this->_M_hash_code(__k);
	::std::size_t __bkt = _M_bucket_index(__k, __code);

	// Look for the node before the first matching node.
	__node_base* __prev_n = _M_find_before_node(__bkt, __k, __code);
	if (!__prev_n)
	  return 0;

	// LWG 缺陷
	// 526. Is it undefined if a function in the standard changes
	// in parameters?
	// We use one loop to find all matching nodes and another to deallocate
	// them so that the key stays valid during the first loop. It might be
	// invalidated indirectly when destroying nodes.
	__node_type* __n = static_cast<__node_type*>(__prev_n->_M_nxt);
	__node_type* __n_last = __n;
	::std::size_t __n_last_bkt = __bkt;
	do
	  {
	    __n_last = __n_last->_M_next();
	    if (!__n_last)
	      break;
	    __n_last_bkt = _M_bucket_index(__n_last);
	  }
	while (__n_last_bkt == __bkt && this->_M_equals(__k, __code, __n_last));

	// Deallocate nodes.
	size_type __result = 0;
	do
	  {
	    __node_type* __p = __n->_M_next();
	    this->_M_deallocate_node(__n);
	    __n = __p;
	    ++__result;
	    --_M_element_count;
	  }
	while (__n != __n_last);

	if (__prev_n == _M_buckets[__bkt])
	  _M_remove_bucket_begin(__bkt, __n_last, __n_last_bkt);
	else if (__n_last && __n_last_bkt != __bkt)
	  _M_buckets[__n_last_bkt] = __prev_n;
	__prev_n->_M_nxt = __n_last;
	return __result;
      }

    public:
      // Insert v if no element with its key is already present.
      // cxx14 适配：GCC 的 _M_insert 用 _Arg&& + _NodeGenerator；本库直接接收
      // const value_type& 并调用 _M_allocate_node（非 GCC 原文，语义等价）。
      __ireturn_type
      insert(const value_type& __v)
      {
	const key_type& __k = this->_M_extract()(__v);
	__hash_code __code = this->_M_hash_code(__k);
	size_type __bkt = _M_bucket_index(__k, __code);

	__node_type* __n = _M_find_node(__bkt, __k, __code);
	if (__n)
	  return cxx14::make_pair(iterator(__n), false);

	__n = this->_M_allocate_node(__v);
	return cxx14::make_pair(_M_insert_unique_node(__bkt, __code, __n), true);
      }

      // Insert v unconditionally.
      iterator
      insert_equal(const value_type& __v)
      {
	__hash_code __code = this->_M_hash_code(this->_M_extract()(__v));
	__node_type* __node = this->_M_allocate_node(__v);

	return _M_insert_multi_node(0, __code, __node);
      }

      // Insert v with hint.
      iterator
      insert(const_iterator __hint, const value_type& __v)
      {
	// cxx14 适配：GCC 的 _M_insert(__hint, __v, __unique_keys()) 在唯一键
	// 分支里只用 hint 做位置优化；本库保留等价语义（hint 仅作提示，
	// 非 GCC 原文）。
	(void)__hint;
	return this->insert(__v).first;
      }

      iterator
      insert_equal(const_iterator __hint, const value_type& __v)
      {
	__hash_code __code = this->_M_hash_code(this->_M_extract()(__v));
	__node_type* __node = this->_M_allocate_node(__v);

	return _M_insert_multi_node(__hint._M_cur, __code, __node);
      }

      // cxx14 适配：GCC 6.4 的 _Hashtable::insert(_InputIterator,_InputIterator) 内部
      // 以 `__unique_keys()` 分派到 _M_insert(..., true_type/false_type)，因此 multi
      // 容器（unique_keys=false）的范围插入会保留等价键。本库把 insert 拆成
      // insert/insert_equal 两个具名函数，故必须显式分派，否则 multi 容器的范围
      // 构造/范围插入会静默丢元素。
      template<typename _InputIterator>
	void
	_M_insert_range(_InputIterator __first, _InputIterator __last,
			cxx14::true_type)
	{
	  for (; __first != __last; ++__first)
	    this->insert(*__first);
	}

      template<typename _InputIterator>
	void
	_M_insert_range(_InputIterator __first, _InputIterator __last,
			cxx14::false_type)
	{
	  for (; __first != __last; ++__first)
	    this->insert_equal(*__first);
	}

      template<typename _InputIterator>
	void
	insert(_InputIterator __first, _InputIterator __last)
	{
	  size_type __n_elt = __distance_fw(__first, __last);
	  const __rehash_state& __saved_state = _M_rehash_policy._M_state();
	  cxx14::pair<bool, ::std::size_t> __do_rehash
	    = _M_rehash_policy._M_need_rehash(_M_bucket_count,
					      _M_element_count,
					      __n_elt);
	  if (__do_rehash.first)
	    _M_rehash(__do_rehash.second, __saved_state);

	  _M_insert_range(__first, __last, __unique_keys());
	}

      template<typename _InputIterator>
	void
	insert_equal(_InputIterator __first, _InputIterator __last)
	{
	  size_type __n_elt = __distance_fw(__first, __last);
	  const __rehash_state& __saved_state = _M_rehash_policy._M_state();
	  cxx14::pair<bool, ::std::size_t> __do_rehash
	    = _M_rehash_policy._M_need_rehash(_M_bucket_count,
					      _M_element_count,
					      __n_elt);
	  if (__do_rehash.first)
	    _M_rehash(__do_rehash.second, __saved_state);

	  for (; __first != __last; ++__first)
	    this->insert_equal(*__first);
	}

    private:
      // cxx14 适配：GCC 的变参 emplace 直接以实参在节点内构造 value；C++98
      // 先在栈上构造 value_type 再插入（节点内仍是就地构造）。按
      // __unique_keys 分派到 insert/insert_equal（非 GCC 原文）。
      __ireturn_type
      _M_emplace(cxx14::true_type, const value_type& __v)
      { return this->insert(__v); }

      iterator
      _M_emplace(cxx14::false_type, const value_type& __v)
      { return this->insert_equal(__v); }

      __ireturn_type
      _M_emplace_hint(cxx14::true_type, const_iterator,
		      const value_type& __v)
      { return this->insert(__v); }

      __ireturn_type
      _M_emplace_hint(cxx14::false_type, const_iterator __hint,
		      const value_type& __v)
      { return this->insert_equal(__hint, __v); }

      // 2 元实参版就地构造（等价 GCC 变参 emplace，与 tree 的
      // _M_emplace_unique(_Args&...) 同形态）。value_type 直接由 (__a1, __a2) 在节点
      // 内构造 —— 无临时 value、无拷贝，move-only 元素（unordered_map 的
      // pair<const unique_ptr<...>, V> 键）可用。唯一键：先按节点内构造出的 key 查重；
      // 重复时销毁节点（std emplace 允许消耗实参）。
      template<typename _A1, typename _A2>
	__ireturn_type
	_M_emplace(cxx14::true_type, _A1& __a1, _A2& __a2)
	{
	  __node_type* __n = this->_M_allocate_node(__a1, __a2);
	  __hash_code __code = 0;
	  size_type __bkt = 0;
	  try
	    {
	      const key_type& __k = this->_M_extract()(*__n->_M_valptr());
	      __code = this->_M_hash_code(__k);
	      __bkt = _M_bucket_index(__k, __code);
	      __node_type* __exist = _M_find_node(__bkt, __k, __code);
	      if (__exist)
		{
		  this->_M_deallocate_node(__n);
		  return cxx14::make_pair(iterator(__exist), false);
		}
	    }
	  catch(...)
	    {
	      // 节点尚未交给 _M_insert_unique_node，异常路径由本函数回收。
	      this->_M_deallocate_node(__n);
	      throw;
	    }
	  // _M_insert_unique_node 接管节点所有权（异常时自行销毁节点）。
	  return cxx14::make_pair(_M_insert_unique_node(__bkt, __code, __n),
				  true);
	}

      template<typename _A1, typename _A2>
	iterator
	_M_emplace(cxx14::false_type, _A1& __a1, _A2& __a2)
	{
	  __node_type* __n = this->_M_allocate_node(__a1, __a2);
	  __hash_code __code;
	  try
	    {
	      __code = this->_M_hash_code(this->_M_extract()(*__n->_M_valptr()));
	    }
	  catch(...)
	    {
	      this->_M_deallocate_node(__n);
	      throw;
	    }
	  return _M_insert_multi_node(0, __code, __n);  // 接管节点所有权
	}

    public:
      // Emplace
      __ireturn_type
      emplace()
      {
	value_type __v;
	return _M_emplace(__unique_keys(), __v);
      }

      template<typename _A1>
	__ireturn_type
	emplace(const _A1& __a1)
	{
	  value_type __v(__a1);
	  return _M_emplace(__unique_keys(), __v);
	}

      // 2 元 emplace 走节点内就地构造（与 tree 的 2 元 emplace 对齐）；
      // move-only 键经 tag 载体（emplace(move(k), v)）可用。
      template<typename _A1, typename _A2>
	__ireturn_type
	emplace(const _A1& __a1, const _A2& __a2)
	{ return _M_emplace(__unique_keys(), __a1, __a2); }

      template<typename _A1, typename _A2, typename _A3>
	__ireturn_type
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
	{
	  value_type __v(__a1, __a2, __a3);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	__ireturn_type
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
	{
	  value_type __v(__a1, __a2, __a3, __a4);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	__ireturn_type
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	__ireturn_type
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	__ireturn_type
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	__ireturn_type
	emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7, const _A8& __a8)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	  return _M_emplace(__unique_keys(), __v);
	}

      __ireturn_type
      emplace_hint(const_iterator __hint)
      {
	value_type __v;
	return _M_emplace_hint(__unique_keys(), __hint, __v);
      }

      template<typename _A1>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1)
	{
	  value_type __v(__a1);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1, const _A2& __a2)
	{
	  value_type __v(__a1, __a2);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2, typename _A3>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1,
		     const _A2& __a2, const _A3& __a3)
	{
	  value_type __v(__a1, __a2, __a3);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1,
		     const _A2& __a2, const _A3& __a3, const _A4& __a4)
	{
	  value_type __v(__a1, __a2, __a3, __a4);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1,
		     const _A2& __a2, const _A3& __a3, const _A4& __a4,
		     const _A5& __a5)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1,
		     const _A2& __a2, const _A3& __a3, const _A4& __a4,
		     const _A5& __a5, const _A6& __a6)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1,
		     const _A2& __a2, const _A3& __a3, const _A4& __a4,
		     const _A5& __a5, const _A6& __a6, const _A7& __a7)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	__ireturn_type
	emplace_hint(const_iterator __hint, const _A1& __a1,
		     const _A2& __a2, const _A3& __a3, const _A4& __a4,
		     const _A5& __a5, const _A6& __a6, const _A7& __a7,
		     const _A8& __a8)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}
      // ===== C++98 扩展（B8）：emplace 非 const 左值引用档（支撑层内部入口）=====
      // 由 public 容器（unordered_*）的非 const 左值重载转发；与既有 const& 档
      // 并存，非常量左值优先绑定本组重载。2 元路径仍在节点内就地构造 value_type
      // （与 const& 档同一路径，仅参数量化不同），其余元数按栈上 value_type 构造。
      template<typename _A1>
	__ireturn_type
	emplace(_A1& __a1)
	{
	  value_type __v(__a1);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2>
	__ireturn_type
	emplace(_A1& __a1, _A2& __a2)
	{ return _M_emplace(__unique_keys(), __a1, __a2); }

      template<typename _A1, typename _A2, typename _A3>
	__ireturn_type
	emplace(_A1& __a1, _A2& __a2, _A3& __a3)
	{
	  value_type __v(__a1, __a2, __a3);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4>
	__ireturn_type
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
	{
	  value_type __v(__a1, __a2, __a3, __a4);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5>
	__ireturn_type
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6>
	__ireturn_type
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
		_A6& __a6)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7>
	__ireturn_type
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
		_A6& __a6, _A7& __a7)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1, typename _A2, typename _A3, typename _A4,
	       typename _A5, typename _A6, typename _A7, typename _A8>
	__ireturn_type
	emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
		_A6& __a6, _A7& __a7, _A8& __a8)
	{
	  value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	  return _M_emplace(__unique_keys(), __v);
	}

      template<typename _A1>
	__ireturn_type
	emplace_hint(const_iterator __hint, _A1& __a1)
	{
	  value_type __v(__a1);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      template<typename _A1, typename _A2>
	__ireturn_type
	emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2)
	{
	  value_type __v(__a1, __a2);
	  return _M_emplace_hint(__unique_keys(), __hint, __v);
	}

      // Erase
      iterator
      erase(const_iterator __it)
      {
	__node_type* __n = __it._M_cur;
	::std::size_t __bkt = _M_bucket_index(__n);

	// Look for previous node to unlink it from the erased one, this
	// is why we need buckets to contain the before begin to make
	// this search fast.
	__node_base* __prev_n = _M_get_previous_node(__bkt, __n);
	return _M_erase(__bkt, __prev_n, __n);
      }

      // LWG 2059.
      iterator
      erase(iterator __it)
      { return erase(const_iterator(__it)); }

      size_type
      erase(const key_type& __k)
      { return _M_erase(__unique_keys(), __k); }

      iterator
      erase(const_iterator __first, const_iterator __last)
      {
	__node_type* __n = __first._M_cur;
	__node_type* __last_n = __last._M_cur;
	if (__n == __last_n)
	  return iterator(__n);

	::std::size_t __bkt = _M_bucket_index(__n);

	__node_base* __prev_n = _M_get_previous_node(__bkt, __n);
	bool __is_bucket_begin = __n == _M_bucket_begin(__bkt);
	::std::size_t __n_bkt = __bkt;
	for (;;)
	  {
	    do
	      {
		__node_type* __tmp = __n;
		__n = __n->_M_next();
		this->_M_deallocate_node(__tmp);
		--_M_element_count;
		if (!__n)
		  break;
		__n_bkt = _M_bucket_index(__n);
	      }
	    while (__n != __last_n && __n_bkt == __bkt);
	    if (__is_bucket_begin)
	      _M_remove_bucket_begin(__bkt, __n, __n_bkt);
	    if (__n == __last_n)
	      break;
	    __is_bucket_begin = true;
	    __bkt = __n_bkt;
	  }

	if (__n && (__n_bkt != __bkt || __is_bucket_begin))
	  _M_buckets[__n_bkt] = __prev_n;
	__prev_n->_M_nxt = __n;
	return iterator(__n);
      }

      void
      clear()
      {
	this->_M_deallocate_nodes(_M_begin());
	CXX14_BUILTIN_MEMSET(_M_buckets, 0, _M_bucket_count * sizeof(__bucket_type));
	_M_element_count = 0;
	_M_before_begin._M_nxt = 0;
      }

      // Set number of buckets to be appropriate for container of n element.
      void
      rehash(size_type __n)
      {
	const __rehash_state& __saved_state = _M_rehash_policy._M_state();
	::std::size_t __buckets
	  = (cxx14::max)(_M_rehash_policy._M_bkt_for_elements(_M_element_count + 1),
		       __n);
	__buckets = _M_rehash_policy._M_next_bkt(__buckets);

	if (__buckets != _M_bucket_count)
	  _M_rehash(__buckets, __saved_state);
	else
	  // No rehash, restore previous state to keep a consistent state.
	  _M_rehash_policy._M_reset(__saved_state);
      }

      // DR 1189.
      // reserve, if present, comes from _Rehash_base.
      void
      reserve(::std::size_t __n)
      {
	_Hashtable* __this = static_cast<_Hashtable*>(this);
	__this->rehash(static_cast< ::std::size_t>(
	    CXX14_BUILTIN_CEIL(__n / max_load_factor())));   /* 桶数：显式收窄 */
      }

    private:
      // Helper rehash method used when keys are unique.
      void
      _M_rehash_aux(size_type __n, cxx14::true_type)
      {
	__bucket_type* __new_buckets = _M_allocate_buckets(__n);
	__node_type* __p = _M_begin();
	_M_before_begin._M_nxt = 0;
	::std::size_t __bbegin_bkt = 0;
	while (__p)
	  {
	    __node_type* __next = __p->_M_next();
	    ::std::size_t __bkt = __hash_code_base::_M_bucket_index(__p, __n);
	    if (!__new_buckets[__bkt])
	      {
		__p->_M_nxt = _M_before_begin._M_nxt;
		_M_before_begin._M_nxt = __p;
		__new_buckets[__bkt] = &_M_before_begin;
		if (__p->_M_nxt)
		  __new_buckets[__bbegin_bkt] = __p;
		__bbegin_bkt = __bkt;
	      }
	    else
	      {
		__p->_M_nxt = __new_buckets[__bkt]->_M_nxt;
		__new_buckets[__bkt]->_M_nxt = __p;
	      }
	    __p = __next;
	  }

	_M_deallocate_buckets();
	_M_bucket_count = __n;
	_M_buckets = __new_buckets;
      }

      // Helper rehash method used when keys can be non-unique.
      void
      _M_rehash_aux(size_type __n, cxx14::false_type)
      {
	__bucket_type* __new_buckets = _M_allocate_buckets(__n);

	__node_type* __p = _M_begin();
	_M_before_begin._M_nxt = 0;
	::std::size_t __bbegin_bkt = 0;
	::std::size_t __prev_bkt = 0;
	__node_type* __prev_p = 0;
	bool __check_bucket = false;

	while (__p)
	  {
	    __node_type* __next = __p->_M_next();
	    ::std::size_t __bkt = __hash_code_base::_M_bucket_index(__p, __n);

	    if (__prev_p && __prev_bkt == __bkt)
	      {
		// Previous insert was already in this bucket, we insert after
		// the previously inserted one to preserve equivalent elements
		// relative order.
		__p->_M_nxt = __prev_p->_M_nxt;
		__prev_p->_M_nxt = __p;

		// Inserting after a node in a bucket require to check that we
		// haven't change the bucket last node, in this case next
		// bucket containing its before begin node must be updated. We
		// schedule a check as soon as we move out of the sequence of
		// equivalent nodes to limit the number of checks.
		__check_bucket = true;
	      }
	    else
	      {
		if (__check_bucket)
		  {
		    // Check if we shall update the next bucket because of
		    // insertions into __prev_bkt bucket.
		    if (__prev_p->_M_nxt)
		      {
			::std::size_t __next_bkt
			  = __hash_code_base::_M_bucket_index(__prev_p->_M_next(),
							      __n);
			if (__next_bkt != __prev_bkt)
			  __new_buckets[__next_bkt] = __prev_p;
		      }
		    __check_bucket = false;
		  }

		if (!__new_buckets[__bkt])
		  {
		    __p->_M_nxt = _M_before_begin._M_nxt;
		    _M_before_begin._M_nxt = __p;
		    __new_buckets[__bkt] = &_M_before_begin;
		    if (__p->_M_nxt)
		      __new_buckets[__bbegin_bkt] = __p;
		    __bbegin_bkt = __bkt;
		  }
		else
		  {
		    __p->_M_nxt = __new_buckets[__bkt]->_M_nxt;
		    __new_buckets[__bkt]->_M_nxt = __p;
		  }
	      }
	    __prev_p = __p;
	    __prev_bkt = __bkt;
	    __p = __next;
	  }

	if (__check_bucket && __prev_p->_M_nxt)
	  {
	    ::std::size_t __next_bkt
	      = __hash_code_base::_M_bucket_index(__prev_p->_M_next(), __n);
	    if (__next_bkt != __prev_bkt)
	      __new_buckets[__next_bkt] = __prev_p;
	  }

	_M_deallocate_buckets();
	_M_bucket_count = __n;
	_M_buckets = __new_buckets;
      }

      // Unconditionally change size of bucket array to n, restore
      // hash policy state to __state on exception.
      void
      _M_rehash(size_type __n, const __rehash_state& __state)
      {
	try
	  {
	    _M_rehash_aux(__n, __unique_keys());
	  }
	catch(...)
	  {
	    // A failure here means that buckets allocation failed.  We only
	    // have to restore hash policy previous state.
	    _M_rehash_policy._M_reset(__state);
	    throw;
	  }
      }
    };

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_CONTAINER_HASHTABLE_HPP
