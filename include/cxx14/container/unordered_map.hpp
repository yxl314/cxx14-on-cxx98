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
    typedef typename _Hashtable::key_type	key_type;
    typedef typename _Hashtable::value_type	value_type;
    typedef _Tp					mapped_type;
    typedef typename _Hashtable::hasher		hasher;
    typedef typename _Hashtable::key_equal	key_equal;
    typedef typename _Hashtable::allocator_type	allocator_type;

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

    unordered_map()
    : _M_h() { }

    explicit
    unordered_map(size_type __n,
		  const hasher& __hf = hasher(),
		  const key_equal& __eql = key_equal(),
		  const allocator_type& __a = allocator_type())
    : _M_h(__n, __hf, __eql, __a)
    { }

    template<typename _InputIterator>
      unordered_map(_InputIterator __first, _InputIterator __last,
		    size_type __n = 0,
		    const hasher& __hf = hasher(),
		    const key_equal& __eql = key_equal(),
		    const allocator_type& __a = allocator_type())
      : _M_h(__first, __last, __n, __hf, __eql, __a)
      { }

    unordered_map(const unordered_map& __x)
    : _M_h(__x._M_h) { }

    unordered_map(const cxx14::tag<unordered_map>& __x) CXX14_DETAIL_NOEXCEPT
    : _M_h(cxx14::move(__x.get()._M_h)) { }

    explicit
    unordered_map(const allocator_type& __a)
    : _M_h(0, hasher(), key_equal(), __a)
    { }

    unordered_map(const unordered_map& __x, const allocator_type& __a)
    : _M_h(0, __x._M_h.hash_function(), __x._M_h.key_eq(), __a)
    { _M_h.insert(__x.begin(), __x.end()); }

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

    unordered_map(size_type __n, const allocator_type& __a)
    : _M_h(__n, hasher(), key_equal(), __a)
    { }

    unordered_map(size_type __n, const hasher& __hf,
		  const allocator_type& __a)
    : _M_h(__n, __hf, key_equal(), __a)
    { }

    template<typename _InputIterator>
      unordered_map(_InputIterator __first, _InputIterator __last,
		    size_type __n, const allocator_type& __a)
      : _M_h(__first, __last, __n, hasher(), key_equal(), __a)
      { }

    template<typename _InputIterator>
      unordered_map(_InputIterator __first, _InputIterator __last,
		    size_type __n, const hasher& __hf,
		    const allocator_type& __a)
      : _M_h(__first, __last, __n, __hf, key_equal(), __a)
      { }

    unordered_map&
    operator=(const unordered_map& __x)
    {
      _M_h = __x._M_h;
      return *this;
    }

    unordered_map&
    operator=(const cxx14::tag<unordered_map>& __x)
    {
      if (&__x.get() != this)
	_M_h = cxx14::move(__x.get()._M_h);
      return *this;
    }

    allocator_type
    get_allocator() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.get_allocator(); }

  public:

    iterator
    begin() CXX14_DETAIL_NOEXCEPT
    { return _M_h.begin(); }

    const_iterator
    begin() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.begin(); }

    iterator
    end() CXX14_DETAIL_NOEXCEPT
    { return _M_h.end(); }

    const_iterator
    end() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.end(); }

    const_iterator
    cbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.begin(); }

    const_iterator
    cend() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.end(); }

    bool
    empty() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.empty(); }

    size_type
    size() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.size(); }

    size_type
    max_size() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.get_allocator().max_size(); }

    pair<iterator, bool>
    insert(const value_type& __x)
    { return _M_h.insert(__x); }

    pair<iterator, bool>
    insert(const cxx14::tag<value_type>& __x)
    { return insert(__x.get()); }

    template<typename _U1, typename _U2>
      pair<iterator, bool>
      insert(const ::std::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    iterator
    insert(const_iterator __hint, const value_type& __x)
    { return _M_h.insert(__hint, __x); }

    iterator
    insert(iterator __hint, const value_type& __x)
    { return insert(const_iterator(__hint), __x); }

    iterator
    insert(const_iterator __hint, const cxx14::tag<value_type>& __x)
    { return insert(__hint, __x.get()); }

    template<typename _InputIterator>
      void
      insert(_InputIterator __first, _InputIterator __last)
      { _M_h.insert(__first, __last); }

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

    iterator
    erase(const_iterator __position)
    { return _M_h.erase(__position); }

    iterator
    erase(iterator __position)
    { return _M_h.erase(__position); }

    size_type
    erase(const key_type& __x)
    { return _M_h.erase(__x); }

    iterator
    erase(const_iterator __first, const_iterator __last)
    { return _M_h.erase(__first, __last); }

    iterator
    erase(iterator __first, iterator __last)
    { return _M_h.erase(__first, __last); }

    void
    clear() CXX14_DETAIL_NOEXCEPT
    { _M_h.clear(); }

    hasher
    hash_function() const
    { return _M_h.hash_function(); }

    key_equal
    key_eq() const
    { return _M_h.key_eq(); }

    iterator
    find(const key_type& __x)
    { return _M_h.find(__x); }

    const_iterator
    find(const key_type& __x) const
    { return _M_h.find(__x); }

    size_type
    count(const key_type& __x) const
    { return _M_h.count(__x); }

    pair<iterator, iterator>
    equal_range(const key_type& __x)
    { return _M_h.equal_range(__x); }

    pair<const_iterator, const_iterator>
    equal_range(const key_type& __x) const
    { return _M_h.equal_range(__x); }

    size_type
    bucket_count() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.bucket_count(); }

    size_type
    max_bucket_count() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.max_bucket_count(); }

    size_type
    bucket_size(size_type __bkt) const
    { return _M_h.bucket_size(__bkt); }

    size_type
    bucket(const key_type& __key) const
    { return _M_h.bucket(__key); }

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

    const_local_iterator
    cbegin(size_type __bkt) const
    { return _M_h.local_begin(__bkt); }

    const_local_iterator
    cend(size_type __bkt) const
    { return _M_h.local_end(__bkt); }

    float
    load_factor() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.load_factor(); }

    float
    max_load_factor() const CXX14_DETAIL_NOEXCEPT
    { return _M_h.max_load_factor(); }

    void
    max_load_factor(float __z)
    { _M_h.max_load_factor(__z); }

    void
    rehash(size_type __n)
    { _M_h.rehash(__n); }

    void
    reserve(size_type __n)
    { _M_h.reserve(__n); }

    mapped_type&
    operator[](const key_type& __k)
    {
      iterator __i = _M_h.find(__k);
      if (__i == _M_h.end())
	__i = _M_h.insert(value_type(__k, mapped_type())).first;
      return __i->second;
    }

  private:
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
    mapped_type&
    operator[](const cxx14::tag<key_type>& __k)
    {
      return _M_subscript_tag(
	  __k, cxx14::integral_constant<
		   bool,
		   cxx14::detail::__pair_tag_constructible<const key_type,
							   key_type>::value>());
    }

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

    void
    swap(unordered_map& __x)
    { _M_h.swap(__x._M_h); }

    template<typename _Key1, typename _Tp1, typename _Hash1, typename _Pred1,
	     typename _Alloc1>
      friend bool
      operator==(const unordered_map<_Key1, _Tp1, _Hash1, _Pred1, _Alloc1>&,
		 const unordered_map<_Key1, _Tp1, _Hash1, _Pred1, _Alloc1>&);
  };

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

  template<class _Key, class _Tp, class _Hash, class _Pred, class _Alloc>
    inline void
    swap(unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __x,
	 unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>& __y)
    { __x.swap(__y); }

}

#endif
