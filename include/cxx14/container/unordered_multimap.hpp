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

#ifndef CXX14_CONTAINER_UNORDERED_MULTIMAP_HPP
#define CXX14_CONTAINER_UNORDERED_MULTIMAP_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <stdexcept>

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
  class unordered_multimap
  {
    typedef detail::container::_Hashtable<
      _Key, pair<const _Key, _Tp>, _Alloc,
      detail::container::_Select1st<pair<const _Key, _Tp> >,
      _Pred, _Hash,
      detail::container::_Prime_rehash_policy,
      detail::container::_Hashtable_traits<true, false, false> > _Hashtable;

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

    unordered_multimap()
    : _M_h() { }

    explicit
    unordered_multimap(size_type __n,
		  const hasher& __hf = hasher(),
		  const key_equal& __eql = key_equal(),
		  const allocator_type& __a = allocator_type())
    : _M_h(__n, __hf, __eql, __a)
    { }

    template<typename _InputIterator>
      unordered_multimap(_InputIterator __first, _InputIterator __last,
		    size_type __n = 0,
		    const hasher& __hf = hasher(),
		    const key_equal& __eql = key_equal(),
		    const allocator_type& __a = allocator_type())
      : _M_h(__first, __last, __n, __hf, __eql, __a)
      { }

    unordered_multimap(const unordered_multimap& __x)
    : _M_h(__x._M_h) { }

    unordered_multimap(const cxx14::tag<unordered_multimap>& __x) CXX14_DETAIL_NOEXCEPT
    : _M_h(cxx14::move(__x.get()._M_h)) { }

    explicit
    unordered_multimap(const allocator_type& __a)
    : _M_h(0, hasher(), key_equal(), __a)
    { }

    unordered_multimap(const unordered_multimap& __x, const allocator_type& __a)
    : _M_h(0, __x._M_h.hash_function(), __x._M_h.key_eq(), __a)
    { _M_h.insert(__x.begin(), __x.end()); }

    unordered_multimap(const cxx14::tag<unordered_multimap>& __x,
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

    unordered_multimap(size_type __n, const allocator_type& __a)
    : _M_h(__n, hasher(), key_equal(), __a)
    { }

    unordered_multimap(size_type __n, const hasher& __hf,
		       const allocator_type& __a)
    : _M_h(__n, __hf, key_equal(), __a)
    { }

    template<typename _InputIterator>
      unordered_multimap(_InputIterator __first, _InputIterator __last,
		    size_type __n, const allocator_type& __a)
      : _M_h(__first, __last, __n, hasher(), key_equal(), __a)
      { }

    template<typename _InputIterator>
      unordered_multimap(_InputIterator __first, _InputIterator __last,
		    size_type __n, const hasher& __hf,
		    const allocator_type& __a)
      : _M_h(__first, __last, __n, __hf, key_equal(), __a)
      { }

    unordered_multimap&
    operator=(const unordered_multimap& __x)
    {
      _M_h = __x._M_h;
      return *this;
    }

    unordered_multimap&
    operator=(const cxx14::tag<unordered_multimap>& __x)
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

    iterator
    insert(const value_type& __x)
    { return _M_h.insert_equal(__x); }

    iterator
    insert(const cxx14::tag<value_type>& __x)
    { return insert(__x.get()); }

    iterator
    insert(const_iterator __hint, const value_type& __x)
    { return _M_h.insert_equal(__hint, __x); }

    iterator
    insert(iterator __hint, const value_type& __x)
    { return insert(const_iterator(__hint), __x); }

    iterator
    insert(const_iterator __hint, const cxx14::tag<value_type>& __x)
    { return insert(__hint, __x.get()); }

    template<typename _InputIterator>
      void
      insert(_InputIterator __first, _InputIterator __last)
      { _M_h.insert_equal(__first, __last); }

    iterator
    emplace()
    { return _M_h.emplace(); }

    template<typename _A1>
      iterator
      emplace(const _A1& __a1)
      { return _M_h.emplace(__a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace(const _A1& __a1, const _A2& __a2)
      { return _M_h.emplace(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      { value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7, const _A8& __a8)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_h.insert_equal(__v); }

    iterator
    emplace_hint(const_iterator __hint)
    { return _M_h.emplace_hint(__hint); }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1)
    { return _M_h.emplace_hint(__hint, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1, const _A2& __a2)
    { return _M_h.emplace_hint(__hint, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1, const _A2& __a2,
		   const _A3& __a3)
    { value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1, const _A2& __a2,
		   const _A3& __a3, const _A4& __a4)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5, const _A6& __a6)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5, const _A6& __a6, const _A7& __a7)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __hint, const _A1& __a1,
		   const _A2& __a2, const _A3& __a3, const _A4& __a4,
		   const _A5& __a5, const _A6& __a6, const _A7& __a7,
		   const _A8& __a8)
    { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_h.insert_equal(__hint, __v); }

    template<typename _A1>
      iterator
      emplace(_A1& __a1)
      { return _M_h.emplace(__a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace(_A1& __a1, _A2& __a2)
      { return _M_h.emplace(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3)
      { value_type __v(__a1, mapped_type(__a2, __a3));
        return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
        return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
        return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
        return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
        return _M_h.insert_equal(__v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7, _A8& __a8)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
        return _M_h.insert_equal(__v); }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1)
      { return _M_h.emplace_hint(__hint, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1,
                   _A2& __a2)
      { return _M_h.emplace_hint(__hint, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3)
      { value_type __v(__a1, mapped_type(__a2, __a3));
        return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4));
        return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
        return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5, _A6& __a6)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
        return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5, _A6& __a6,
                                          _A7& __a7)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
        return _M_h.insert_equal(__hint, __v); }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __hint, _A1& __a1, _A2& __a2, _A3& __a3,
                                          _A4& __a4, _A5& __a5, _A6& __a6,
                                          _A7& __a7, _A8& __a8)
      { value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
        return _M_h.insert_equal(__hint, __v); }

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

    void
    swap(unordered_multimap& __x)
    { _M_h.swap(__x._M_h); }

    template<typename _Key1, typename _Tp1, typename _Hash1, typename _Pred1,
	     typename _Alloc1>
      friend bool
      operator==(const unordered_multimap<_Key1, _Tp1, _Hash1, _Pred1, _Alloc1>&,
		 const unordered_multimap<_Key1, _Tp1, _Hash1, _Pred1, _Alloc1>&);
  };

  template<class _Key, class _Tp, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator==(const unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc>& __x,
	       const unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc>& __y)
    {
      if (__x.size() != __y.size())
	return false;
      typedef unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> _M;
      typedef typename _M::const_iterator _It;
      for (_It __i = __x.begin(); __i != __x.end(); )
	{
	  const typename _M::key_type& __k = __i->first;
	  cxx14::pair<_It, _It> __rx = __x.equal_range(__k);
	  cxx14::pair<_It, _It> __ry = __y.equal_range(__k);

	  typename _M::size_type __nx = 0, __ny = 0;
	  for (_It __t = __rx.first; __t != __rx.second; ++__t) ++__nx;
	  for (_It __t = __ry.first; __t != __ry.second; ++__t) ++__ny;
	  if (__nx != __ny)
	    return false;

	  for (_It __a = __rx.first; __a != __rx.second; ++__a)
	    {
	      typename _M::size_type __na = 0, __nb = 0;
	      for (_It __t = __rx.first; __t != __rx.second; ++__t)
		if (__t->second == __a->second) ++__na;
	      for (_It __t = __ry.first; __t != __ry.second; ++__t)
		if (__t->second == __a->second) ++__nb;
	      if (__na != __nb)
		return false;
	    }
	  __i = __rx.second;
	}
      return true;
    }

  template<class _Key, class _Tp, class _Hash, class _Pred, class _Alloc>
    inline bool
    operator!=(const unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc>& __x,
	       const unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc>& __y)
    { return !(__x == __y); }

  template<class _Key, class _Tp, class _Hash, class _Pred, class _Alloc>
    inline void
    swap(unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc>& __x,
	 unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc>& __y)
    { __x.swap(__y); }

}

#endif
