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

#ifndef CXX14_CONTAINER_MAP_HPP
#define CXX14_CONTAINER_MAP_HPP 1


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
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>
#include <cxx14/detail/container/tree.hpp>

namespace cxx14
{

using ::std::size_t;
using ::std::ptrdiff_t;

template<typename _Key, typename _Tp,
	 typename _Compare = cxx14::less<_Key>,
	 typename _Alloc = detail::container::allocator<pair<const _Key, _Tp> > >
  class map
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
      friend class map<_Key, _Tp, _Compare, _Alloc>;
    protected:
      _Compare comp;

      value_compare(_Compare __c)
      : comp(__c) { }

    public:
      typedef value_type first_argument_type;
      typedef value_type second_argument_type;
      typedef bool result_type;

      bool operator()(const value_type& __x, const value_type& __y) const
      { return comp(__x.first, __y.first); }
    };

  private:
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
    typedef value_type& reference;
    typedef const value_type& const_reference;
    typedef typename _Rep_type::iterator               iterator;
    typedef typename _Rep_type::const_iterator         const_iterator;
    typedef typename _Rep_type::size_type              size_type;
    typedef typename _Rep_type::difference_type        difference_type;
    typedef typename _Rep_type::reverse_iterator       reverse_iterator;
    typedef typename _Rep_type::const_reverse_iterator const_reverse_iterator;

    map()
    : _M_t() { }

    explicit
    map(const _Compare& __comp,
	const allocator_type& __a = allocator_type())
    : _M_t(__comp, _Pair_alloc_type(__a)) { }

    explicit
    map(const allocator_type& __a)
    : _M_t(_Pair_alloc_type(__a)) { }

    map(const map& __x)
    : _M_t(__x._M_t) { }

    map(const cxx14::tag<map>& __x)
    : _M_t(cxx14::move(__x.get()._M_t)) { }

    map(const map& __x, const allocator_type& __a)
    : _M_t(__x.key_comp(), _Pair_alloc_type(__a))
    { _M_t._M_insert_unique(__x.begin(), __x.end()); }

    map(const cxx14::tag<map>& __x, const allocator_type& __a)
    : _M_t(__x.get().key_comp(), _Pair_alloc_type(__a))
    {
      if (allocator_type(__x.get()._M_t.get_allocator()) == __a)
	_M_t.swap(__x.get()._M_t);
      else
	{
	  _M_t._M_insert_unique(__x.get().begin(), __x.get().end());
	  __x.get().clear();
	}
    }

    template<typename _InputIterator>
      map(_InputIterator __first, _InputIterator __last,
	  const allocator_type& __a)
      : _M_t(_Compare(), _Pair_alloc_type(__a))
      { _M_t._M_insert_unique(__first, __last); }

    template<typename _InputIterator>
      map(_InputIterator __first, _InputIterator __last)
      : _M_t()
      { _M_t._M_insert_unique(__first, __last); }

    template<typename _InputIterator>
      map(_InputIterator __first, _InputIterator __last,
	  const _Compare& __comp,
	  const allocator_type& __a = allocator_type())
      : _M_t(__comp, _Pair_alloc_type(__a))
      { _M_t._M_insert_unique(__first, __last); }

    map&
    operator=(const map& __x)
    {
      _M_t = __x._M_t;
      return *this;
    }

    map&
    operator=(const cxx14::tag<map>& __x)
    {
      if (&__x.get() != this)
	_M_t = cxx14::move(__x.get()._M_t);
      return *this;
    }

    allocator_type
    get_allocator() const CXX14_DETAIL_NOEXCEPT
    { return allocator_type(_M_t.get_allocator()); }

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

    bool
    empty() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.empty(); }

    size_type
    size() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.size(); }

    size_type
    max_size() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.max_size(); }

    mapped_type&
    operator[](const key_type& __k)
    {
      iterator __i = lower_bound(__k);
      if (__i == end() || key_comp()(__k, (*__i).first))
	__i = _M_default_emplace(__k,
	    cxx14::integral_constant<bool,
	      cxx14::move_detail::has_tag_ctor<mapped_type>::value != 0>());
      return (*__i).second;
    }

  private:
    iterator
    _M_default_emplace(const key_type& __k, cxx14::true_type)
    {
      mapped_type __v;
      return _M_t._M_emplace_unique(__k, cxx14::move(__v)).first;
    }

    iterator
    _M_default_emplace(const key_type& __k, cxx14::false_type)
    { return _M_t._M_insert_unique(value_type(__k, mapped_type())).first; }

    iterator
    _M_subscript_tag_value(const cxx14::tag<key_type>& __k, cxx14::true_type)
    {
      mapped_type __v;
      return _M_t._M_emplace_unique(__k, cxx14::move(__v)).first;
    }

    iterator
    _M_subscript_tag_value(const cxx14::tag<key_type>& __k, cxx14::false_type)
    { return _M_t._M_emplace_unique(__k, mapped_type()).first; }

    mapped_type&
    _M_subscript_tag(const cxx14::tag<key_type>& __k, cxx14::true_type)
    {
      iterator __i = lower_bound(__k.get());
      if (__i == end() || key_comp()(__k.get(), (*__i).first))
	__i = _M_subscript_tag_value(__k,
	    cxx14::integral_constant<bool,
	      cxx14::move_detail::has_tag_ctor<mapped_type>::value != 0>());
      return (*__i).second;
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
      iterator __i = lower_bound(__k);
      if (__i == end() || key_comp()(__k, (*__i).first))
	::cxx14::detail::container::__throw_out_of_range("map::at");
      return (*__i).second;
    }

    const mapped_type&
    at(const key_type& __k) const
    {
      const_iterator __i = lower_bound(__k);
      if (__i == end() || key_comp()(__k, (*__i).first))
	::cxx14::detail::container::__throw_out_of_range("map::at");
      return (*__i).second;
    }

    pair<iterator, bool>
    insert(const value_type& __x)
    { return _M_t._M_insert_unique(__x); }

    pair<iterator, bool>
    insert(const cxx14::tag<value_type>& __x)
    { return _M_t._M_insert_unique(__x.get()); }

    template<typename _U1, typename _U2>
      pair<iterator, bool>
      insert(const ::std::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    template<typename _U1, typename _U2>
      pair<iterator, bool>
      insert(const cxx14::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    iterator
    insert(iterator __position, const value_type& __x)
    { return _M_t._M_insert_unique_(__position, __x); }

    iterator
    insert(const_iterator __position, const value_type& __x)
    { return _M_t._M_insert_unique_(__position, __x); }

    iterator
    insert(const_iterator __position, const cxx14::tag<value_type>& __x)
    { return _M_t._M_insert_unique_(__position, __x.get()); }

    template<typename _InputIterator>
      void
      insert(_InputIterator __first, _InputIterator __last)
      { _M_t._M_insert_unique(__first, __last); }

    pair<iterator, bool>
    emplace()
    { return _M_t._M_emplace_unique(); }

    template<typename _A1>
      pair<iterator, bool>
      emplace(const _A1& __a1)
      { return _M_t._M_emplace_unique(__a1); }

    template<typename _A1, typename _A2>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2)
      { return _M_t._M_emplace_unique(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7, typename _A8>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7, const _A8& __a8)
      {
	value_type __v(
	  __a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique(__v);
      }

    iterator
    emplace_hint(const_iterator __position)
    { return _M_t._M_emplace_hint_unique(__position); }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1)
      { return _M_t._M_emplace_hint_unique(__position, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1,
		   const _A2& __a2)
      { return _M_t._M_emplace_hint_unique(__position, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1>
      pair<iterator, bool>
      emplace(_A1& __a1)
	{ return _M_t._M_emplace_unique(__a1); }

    template<typename _A1, typename _A2>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2)
	{ return _M_t._M_emplace_unique(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7, _A8& __a8)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1)
	{ return _M_t._M_emplace_hint_unique(__position, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1,
		   _A2& __a2)
	{ return _M_t._M_emplace_hint_unique(__position, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4, _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6, _A7& __a7)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6,
                                              _A7& __a7, _A8& __a8)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique_(__position, __v);
      }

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
      return _M_t.erase(__position);
    }

    size_type
    erase(const key_type& __x)
    { return _M_t.erase(__x); }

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
      return _M_t.erase(__first, __last);
    }

    void
    clear() CXX14_DETAIL_NOEXCEPT
    { _M_t.clear(); }

    key_compare
    key_comp() const
    { return _M_t.key_comp(); }

    value_compare
    value_comp() const
    { return value_compare(_M_t.key_comp()); }

    iterator
    find(const key_type& __x)
    { return _M_t.find(__x); }

    const_iterator
    find(const key_type& __x) const
    { return _M_t.find(__x); }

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
    swap(map& __x)
    { _M_t.swap(__x._M_t); }

    template<typename _K1, typename _T1, typename _C1, typename _A1>
      friend bool
      operator==(const map<_K1, _T1, _C1, _A1>&,
		 const map<_K1, _T1, _C1, _A1>&);

    template<typename _K1, typename _T1, typename _C1, typename _A1>
      friend bool
      operator<(const map<_K1, _T1, _C1, _A1>&,
		const map<_K1, _T1, _C1, _A1>&);
  };

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator==(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return __x.size() == __y.size()
	     && cxx14::equal(__x.begin(), __x.end(), __y.begin()); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator<(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	      const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					    __y.begin(), __y.end()); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator!=(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__x == __y); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator>(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	      const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return __y < __x; }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator<=(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__y < __x); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator>=(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__x < __y); }

  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline void
    swap(map<_Key, _Tp, _Compare, _Alloc>& __x,
	 map<_Key, _Tp, _Compare, _Alloc>& __y)
    { __x.swap(__y); }

}

#endif
