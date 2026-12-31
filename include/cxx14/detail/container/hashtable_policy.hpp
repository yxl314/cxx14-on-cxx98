// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/hashtable_policy.h>（third_party 只读参考），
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

#ifndef CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP
#define CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP 1


#include <cxx14/detail/platform/compiler/override_spec.hpp>

#include <algorithm>
#include <cstddef>

#include <cxx14/detail/platform/support/aligned_buffer.hpp>
#include <new>

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/algorithm.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

#if CXX14_COMPILER_MSVC
# define CXX14_HASHTABLE_EBO_ACCESS public
#else
# define CXX14_HASHTABLE_EBO_ACCESS private
#endif

using ::std::size_t;
using ::std::ptrdiff_t;

  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last,
		  input_iterator_tag)
    {
      (void)__first; (void)__last;
      return 0;
    }

  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last,
		  forward_iterator_tag)
    {
      return ::cxx14::distance(__first, __last);
    }

  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last,
		  ::std::input_iterator_tag)
    {
      (void)__first; (void)__last;
      return 0;
    }

  template<class _Iterator, class _Tag>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last, _Tag)
    {
      typename iterator_traits<_Iterator>::difference_type __n = 0;
      for (; __first != __last; ++__first)
	++__n;
      return __n;
    }

  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last)
    {
      typedef typename iterator_traits<_Iterator>::iterator_category _Tag;
      return __distance_fw(__first, __last, _Tag());
    }

  template<typename _Tp>
    struct _Hashtable_use_ebo
    {
      enum
      {
	value = (!CXX14_DETAIL_IS_FINAL(_Tp) && cxx14::is_empty<_Tp>::value) ? 1 : 0
      };
    };

  template<int _Nm, typename _Tp,
	   bool __use_ebo = _Hashtable_use_ebo<_Tp>::value != 0>
    struct _Hashtable_ebo_helper;

  template<int _Nm, typename _Tp>
    struct _Hashtable_ebo_helper<_Nm, _Tp, true>
    : CXX14_HASHTABLE_EBO_ACCESS _Tp
    {
      _Hashtable_ebo_helper()
      { }

      _Hashtable_ebo_helper(const _Tp& __tp)
	: _Tp(__tp)
      { }

      static const _Tp&
      _S_cget(const _Hashtable_ebo_helper& __eboh)
      { return static_cast<const _Tp&>(__eboh); }

      static _Tp&
      _S_get(_Hashtable_ebo_helper& __eboh)
      { return static_cast<_Tp&>(__eboh); }
    };

  template<int _Nm, typename _Tp>
    struct _Hashtable_ebo_helper<_Nm, _Tp, false>
    {
      _Hashtable_ebo_helper()
      { }

      _Hashtable_ebo_helper(const _Tp& __tp)
	: _M_tp(__tp)
      { }

      static const _Tp&
      _S_cget(const _Hashtable_ebo_helper& __eboh)
      { return __eboh._M_tp; }

      static _Tp&
      _S_get(_Hashtable_ebo_helper& __eboh)
      { return __eboh._M_tp; }

    private:
      _Tp _M_tp;
    };

  template<bool _Cache_hash_code, bool _Constant_iterators, bool _Unique_keys>
    struct _Hashtable_traits
    {
      typedef cxx14::integral_constant<bool, _Cache_hash_code> __hash_cached;
      typedef cxx14::integral_constant<bool, _Constant_iterators> __constant_iterators;
      typedef cxx14::integral_constant<bool, _Unique_keys> __unique_keys;
    };

  struct _Hash_node_base
  {
    _Hash_node_base* _M_nxt;

    _Hash_node_base()
    throw() : _M_nxt() { }

    _Hash_node_base(_Hash_node_base* __next)
    throw() : _M_nxt(__next) { }
  };

  template<typename _Value>
    struct _Hash_node_value_base : _Hash_node_base
    {
      typedef _Value value_type;

      ::cxx14::detail::aligned_buffer<_Value> _M_storage;

      _Value*
      _M_valptr()
      throw()
      { return _M_storage._M_ptr(); }

      const _Value*
      _M_valptr() const
      throw()
      { return _M_storage._M_ptr(); }

      _Value&
      _M_v()
      throw()
      { return *_M_valptr(); }

      const _Value&
      _M_v() const
      throw()
      { return *_M_valptr(); }
    };

  template<typename _Value, bool _Cache_hash_code>
    struct _Hash_node;

  template<typename _Value>
    struct _Hash_node<_Value, true> : _Hash_node_value_base<_Value>
    {
      ::std::size_t  _M_hash_code;

      _Hash_node*
      _M_next() const
      throw()
      { return static_cast<_Hash_node*>(this->_M_nxt); }
    };

  template<typename _Value>
    struct _Hash_node<_Value, false> : _Hash_node_value_base<_Value>
    {
      _Hash_node*
      _M_next() const
      throw()
      { return static_cast<_Hash_node*>(this->_M_nxt); }
    };

  template<typename _Value, bool _Cache_hash_code>
    struct _Node_iterator_base
    {
      typedef _Hash_node<_Value, _Cache_hash_code> __node_type;

      __node_type*  _M_cur;

      _Node_iterator_base(__node_type* __p)
      throw()
      : _M_cur(__p) { }

      void
      _M_incr()
      throw()
      { _M_cur = _M_cur->_M_next(); }
    };

  template<typename _Value, bool _Cache_hash_code>
    inline bool
    operator==(const _Node_iterator_base<_Value, _Cache_hash_code>& __x,
	       const _Node_iterator_base<_Value, _Cache_hash_code >& __y)
    throw()
    { return __x._M_cur == __y._M_cur; }

  template<typename _Value, bool _Cache_hash_code>
    inline bool
    operator!=(const _Node_iterator_base<_Value, _Cache_hash_code>& __x,
	       const _Node_iterator_base<_Value, _Cache_hash_code>& __y)
    throw()
    { return __x._M_cur != __y._M_cur; }

  template<typename _Value, bool __constant_iterators, bool __cache>
    struct _Node_iterator
    : public _Node_iterator_base<_Value, __cache>
    {
    private:
      typedef _Node_iterator_base<_Value, __cache> __base_type;
      typedef typename __base_type::__node_type __node_type;

    public:
      typedef _Value					value_type;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value*, _Value*>::type
							pointer;

      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value&, _Value&>::type
							reference;

      _Node_iterator()
      throw()
      : __base_type(0) { }

      explicit
      _Node_iterator(__node_type* __p)
      throw()
      : __base_type(__p) { }

      reference
      operator*() const
      throw()
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      throw()
      { return this->_M_cur->_M_valptr(); }

      _Node_iterator&
      operator++()
      throw()
      {
	this->_M_incr();
	return *this;
      }

      _Node_iterator
      operator++(int)
      throw()
      {
	_Node_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

  template<typename _Value, bool __constant_iterators, bool __cache>
    struct _Node_const_iterator
    : public _Node_iterator_base<_Value, __cache>
    {
    private:
      typedef _Node_iterator_base<_Value, __cache> __base_type;
      typedef typename __base_type::__node_type __node_type;

    public:
      typedef _Value					value_type;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      typedef const _Value*				pointer;
      typedef const _Value&				reference;

      _Node_const_iterator()
      throw()
      : __base_type(0) { }

      explicit
      _Node_const_iterator(__node_type* __p)
      throw()
      : __base_type(__p) { }

      _Node_const_iterator(const _Node_iterator<_Value, __constant_iterators,
			   __cache>& __x)
      throw()
      : __base_type(__x._M_cur) { }

      reference
      operator*() const
      throw()
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      throw()
      { return this->_M_cur->_M_valptr(); }

      _Node_const_iterator&
      operator++()
      throw()
      {
	this->_M_incr();
	return *this;
      }

      _Node_const_iterator
      operator++(int)
      throw()
      {
	_Node_const_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

  struct _Mod_range_hashing
  {
    typedef ::std::size_t first_argument_type;
    typedef ::std::size_t second_argument_type;
    typedef ::std::size_t result_type;

    result_type
    operator()(first_argument_type __num,
	       second_argument_type __den) const
    throw()
    { return __num % __den; }
  };

  struct _Default_ranged_hash { };

  struct _Prime_rehash_policy
  {
    _Prime_rehash_policy(float __z = 1.0)
    throw()
    : _M_max_load_factor(__z), _M_next_resize(0) { }

    float
    max_load_factor() const
    throw()
    { return _M_max_load_factor; }

    ::std::size_t
    _M_next_bkt(::std::size_t __n) const;

    ::std::size_t
    _M_bkt_for_elements(::std::size_t __n) const
    { return static_cast< ::std::size_t>(
	CXX14_BUILTIN_CEIL(static_cast<double>(__n)
			   / static_cast<double>(_M_max_load_factor))); }

    cxx14::pair<bool, ::std::size_t>
    _M_need_rehash(::std::size_t __n_bkt, ::std::size_t __n_elt,
		   ::std::size_t __n_ins) const;

    typedef ::std::size_t _State;

    _State
    _M_state() const
    { return _M_next_resize; }

    void
    _M_reset()
    throw()
    { _M_next_resize = 0; }

    void
    _M_reset(_State __state)
    { _M_next_resize = __state; }

  private:
    static ::std::size_t
    _M_ceil(long double __x)
    {
      ::std::size_t __v = (::std::size_t)__x;
      return ((long double)__v < __x) ? __v + 1 : __v;
    }

  public:
    enum
    { _S_growth_factor = 2 };

  private:
    float		_M_max_load_factor;
    mutable ::std::size_t	_M_next_resize;
  };

  const unsigned long __prime_list[] =
    {
      2ul, 3ul, 5ul, 7ul, 11ul, 13ul, 17ul, 19ul, 23ul, 29ul, 31ul,
      37ul, 41ul, 43ul, 47ul, 53ul, 59ul, 61ul, 67ul, 71ul, 73ul, 79ul,
      83ul, 89ul, 97ul, 103ul, 109ul, 113ul, 127ul, 137ul, 139ul, 149ul, 157ul,
      167ul, 179ul, 193ul, 199ul, 211ul, 227ul, 241ul, 257ul, 277ul, 293ul, 313ul,
      337ul, 359ul, 383ul, 409ul, 439ul, 467ul, 503ul, 541ul, 577ul, 619ul, 661ul,
      709ul, 761ul, 823ul, 887ul, 953ul, 1031ul, 1109ul, 1193ul, 1289ul, 1381ul, 1493ul,
      1613ul, 1741ul, 1879ul, 2029ul, 2179ul, 2357ul, 2549ul, 2753ul, 2971ul, 3209ul, 3469ul,
      3739ul, 4027ul, 4349ul, 4703ul, 5087ul, 5503ul, 5953ul, 6427ul, 6949ul, 7517ul, 8123ul,
      8783ul, 9497ul, 10273ul, 11113ul, 12011ul, 12983ul, 14033ul, 15173ul, 16411ul, 17749ul, 19183ul,
      20753ul, 22447ul, 24281ul, 26267ul, 28411ul, 30727ul, 33223ul, 35933ul, 38873ul, 42043ul, 45481ul,
      49201ul, 53201ul, 57557ul, 62233ul, 67307ul, 72817ul, 78779ul, 85229ul, 92203ul, 99733ul, 107897ul,
      116731ul, 126271ul, 136607ul, 147793ul, 159871ul, 172933ul, 187091ul, 202409ul, 218971ul, 236897ul, 256279ul,
      277261ul, 299951ul, 324503ul, 351061ul, 379787ul, 410857ul, 444487ul, 480881ul, 520241ul, 562841ul, 608903ul,
      658753ul, 712697ul, 771049ul, 834181ul, 902483ul, 976369ul, 1056323ul, 1142821ul, 1236397ul, 1337629ul, 1447153ul,
      1565659ul, 1693859ul, 1832561ul, 1982627ul, 2144977ul, 2320627ul, 2510653ul, 2716249ul, 2938679ul, 3179303ul, 3439651ul,
      3721303ul, 4026031ul, 4355707ul, 4712381ul, 5098259ul, 5515729ul, 5967347ul, 6456007ul, 6984629ul, 7556579ul, 8175383ul,
      8844859ul, 9569143ul, 10352717ul, 11200489ul, 12117689ul, 13109983ul, 14183539ul, 15345007ul, 16601593ul, 17961079ul, 19431899ul,
      21023161ul, 22744717ul, 24607243ul, 26622317ul, 28802401ul, 31160981ul, 33712729ul, 36473443ul, 39460231ul, 42691603ul, 46187573ul,
      49969847ul, 54061849ul, 58488943ul, 63278561ul, 68460391ul, 74066549ul, 80131819ul, 86693767ul, 93793069ul, 101473717ul, 109783337ul,
      118773397ul, 128499677ul, 139022417ul, 150406843ul, 162723577ul, 176048909ul, 190465427ul, 206062531ul, 222936881ul, 241193053ul, 260944219ul,
      282312799ul, 305431229ul, 330442829ul, 357502601ul, 386778277ul, 418451333ul, 452718089ul, 489790921ul, 529899637ul, 573292817ul, 620239453ul,
      671030513ul, 725980837ul, 785430967ul, 849749479ul, 919334987ul, 994618837ul, 1076067617ul, 1164186217ul, 1259520799ul, 1362662261ul, 1474249943ul,
      1594975441ul, 1725587117ul, 1866894511ul, 2019773507ul, 2185171673ul, 2364114217ul, 2557710269ul, 2767159799ul, 2993761039ul, 3238918481ul, 3504151727ul,
      3791104843ul, 4101556399ul, 4294967291ul, 4294967291ul,
    };

  inline ::std::size_t
  _Prime_rehash_policy::_M_next_bkt(::std::size_t __n) const
  {
    static const unsigned char __fast_bkt[13]
      = { 2, 2, 3, 5, 5, 7, 7, 11, 11, 11, 11, 13, 13 };
    if (__n <= 12)
      {
	_M_next_resize = _M_ceil((long double)__fast_bkt[__n]
				 * (long double)_M_max_load_factor);
	return __fast_bkt[__n];
      }
    const ::std::size_t __n_primes
      = sizeof(__prime_list) / sizeof(unsigned long) - 1;
    const unsigned long* __last_prime = __prime_list + __n_primes - 1;
    const unsigned long* __lo = __prime_list + 6;
    const unsigned long* __hi = __last_prime;
    while (__lo < __hi)
      {
	const unsigned long* __mid = __lo + (__hi - __lo) / 2;
	if (*__mid < __n + 1)
	  __lo = __mid + 1;
	else
	  __hi = __mid;
      }
    if (__lo == __last_prime)
      _M_next_resize = ::std::size_t(-1);
    else
      _M_next_resize = _M_ceil((long double)(*__lo)
			       * (long double)_M_max_load_factor);
    return *__lo;
  }

  inline cxx14::pair<bool, ::std::size_t>
  _Prime_rehash_policy::
  _M_need_rehash(::std::size_t __n_bkt, ::std::size_t __n_elt,
		 ::std::size_t __n_ins) const
  {
    if (__n_elt + __n_ins >= _M_next_resize)
      {
	long double __min_bkts = (long double)(__n_elt + __n_ins)
				 / (long double)_M_max_load_factor;
	if (__min_bkts >= __n_bkt)
	  {
	    ::std::size_t __floor = (::std::size_t)__min_bkts;
	    if ((long double)__floor > __min_bkts)
	      --__floor;
	    const ::std::size_t __nxt = (__floor + 1 > __n_bkt * _S_growth_factor)
				      ? __floor + 1
				      : __n_bkt * _S_growth_factor;
	    return cxx14::make_pair(true, _M_next_bkt(__nxt));
	  }
	_M_next_resize = (::std::size_t)(__n_bkt * (long double)_M_max_load_factor);
	return cxx14::make_pair(false, 0);
      }
    return cxx14::make_pair(false, 0);
  }

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __cache_hash_code>
    struct _Local_iterator_base;

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __cache_hash_code>
    struct _Hash_code_base;

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2, _Hash, false>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _ExtractKey, _Hashtable_use_ebo<_ExtractKey>::value != 0>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<1, _Hash, _Hashtable_use_ebo<_Hash>::value != 0>
    {
    private:
      typedef _Hashtable_ebo_helper<0, _ExtractKey, _Hashtable_use_ebo<_ExtractKey>::value != 0> __ebo_extract_key;
      typedef _Hashtable_ebo_helper<1, _Hash, _Hashtable_use_ebo<_Hash>::value != 0> __ebo_hash;

    protected:
      typedef void* 					__hash_code;
      typedef _Hash_node<_Value, false>			__node_type;

      _Hash_code_base()
      { }

      _Hash_code_base(const _ExtractKey& __ex, const _H1&, const _H2&,
		      const _Hash& __h)
      : __ebo_extract_key(__ex), __ebo_hash(__h) { }

      __hash_code
      _M_hash_code(const _Key& __key) const
      {
	(void)__key;
	return 0;
      }

      ::std::size_t
      _M_bucket_index(const _Key& __k, __hash_code, ::std::size_t __n) const
      { return _M_ranged_hash()(__k, __n); }

      ::std::size_t
      _M_bucket_index(const __node_type* __p, ::std::size_t __n) const
      { return _M_ranged_hash()(_M_extract()(__p->_M_v()), __n); }

      void
      _M_store_code(__node_type*, __hash_code) const
      { }

      void
      _M_copy_code(__node_type*, const __node_type*) const
      { }

      void
      _M_swap(_Hash_code_base& __x)
      {
	::std::swap(_M_extract(), __x._M_extract());
	::std::swap(_M_ranged_hash(), __x._M_ranged_hash());
      }

      const _ExtractKey&
      _M_extract() const { return __ebo_extract_key::_S_cget(*this); }

      _ExtractKey&
      _M_extract() { return __ebo_extract_key::_S_get(*this); }

      const _Hash&
      _M_ranged_hash() const { return __ebo_hash::_S_cget(*this); }

      _Hash&
      _M_ranged_hash() { return __ebo_hash::_S_get(*this); }
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2, _Hash, true>;

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2,
			   _Default_ranged_hash, false>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _ExtractKey, _Hashtable_use_ebo<_ExtractKey>::value != 0>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<1, _H1, _Hashtable_use_ebo<_H1>::value != 0>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<2, _H2, _Hashtable_use_ebo<_H2>::value != 0>
    {
    private:
      typedef _Hashtable_ebo_helper<0, _ExtractKey, _Hashtable_use_ebo<_ExtractKey>::value != 0> __ebo_extract_key;
      typedef _Hashtable_ebo_helper<1, _H1, _Hashtable_use_ebo<_H1>::value != 0> __ebo_h1;
      typedef _Hashtable_ebo_helper<2, _H2, _Hashtable_use_ebo<_H2>::value != 0> __ebo_h2;

      friend struct _Local_iterator_base<_Key, _Value, _ExtractKey, _H1, _H2,
					 _Default_ranged_hash, false>;

    public:
      typedef _H1 					hasher;

      hasher
      hash_function() const
      { return _M_h1(); }

    protected:
      typedef ::std::size_t 				__hash_code;
      typedef _Hash_node<_Value, false>			__node_type;

      _Hash_code_base()
      { }

      _Hash_code_base(const _ExtractKey& __ex,
		      const _H1& __h1, const _H2& __h2,
		      const _Default_ranged_hash&)
      : __ebo_extract_key(__ex), __ebo_h1(__h1), __ebo_h2(__h2) { }

      __hash_code
      _M_hash_code(const _Key& __k) const
      { return _M_h1()(__k); }

      ::std::size_t
      _M_bucket_index(const _Key&, __hash_code __c, ::std::size_t __n) const
      { return _M_h2()(__c, __n); }

      ::std::size_t
      _M_bucket_index(const __node_type* __p, ::std::size_t __n) const
      { return _M_h2()(_M_h1()(_M_extract()(__p->_M_v())), __n); }

      void
      _M_store_code(__node_type*, __hash_code) const
      { }

      void
      _M_copy_code(__node_type*, const __node_type*) const
      { }

      void
      _M_swap(_Hash_code_base& __x)
      {
	::std::swap(_M_extract(), __x._M_extract());
	::std::swap(_M_h1(), __x._M_h1());
	::std::swap(_M_h2(), __x._M_h2());
      }

      const _ExtractKey&
      _M_extract() const { return __ebo_extract_key::_S_cget(*this); }

      _ExtractKey&
      _M_extract() { return __ebo_extract_key::_S_get(*this); }

      const _H1&
      _M_h1() const { return __ebo_h1::_S_cget(*this); }

      _H1&
      _M_h1() { return __ebo_h1::_S_get(*this); }

      const _H2&
      _M_h2() const { return __ebo_h2::_S_cget(*this); }

      _H2&
      _M_h2() { return __ebo_h2::_S_get(*this); }
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2,
			   _Default_ranged_hash, true>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _ExtractKey, _Hashtable_use_ebo<_ExtractKey>::value != 0>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<1, _H1, _Hashtable_use_ebo<_H1>::value != 0>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<2, _H2, _Hashtable_use_ebo<_H2>::value != 0>
    {
    private:
      friend struct _Local_iterator_base<_Key, _Value, _ExtractKey, _H1, _H2,
					 _Default_ranged_hash, true>;

      typedef _Hashtable_ebo_helper<0, _ExtractKey, _Hashtable_use_ebo<_ExtractKey>::value != 0> __ebo_extract_key;
      typedef _Hashtable_ebo_helper<1, _H1, _Hashtable_use_ebo<_H1>::value != 0> __ebo_h1;
      typedef _Hashtable_ebo_helper<2, _H2, _Hashtable_use_ebo<_H2>::value != 0> __ebo_h2;

    public:
      typedef _H1 					hasher;

      hasher
      hash_function() const
      { return _M_h1(); }

    protected:
      typedef ::std::size_t 				__hash_code;
      typedef _Hash_node<_Value, true>			__node_type;

      _Hash_code_base()
      { }

      _Hash_code_base(const _ExtractKey& __ex,
		      const _H1& __h1, const _H2& __h2,
		      const _Default_ranged_hash&)
      : __ebo_extract_key(__ex), __ebo_h1(__h1), __ebo_h2(__h2) { }

      __hash_code
      _M_hash_code(const _Key& __k) const
      { return _M_h1()(__k); }

      ::std::size_t
      _M_bucket_index(const _Key&, __hash_code __c,
		      ::std::size_t __n) const
      { return _M_h2()(__c, __n); }

      ::std::size_t
      _M_bucket_index(const __node_type* __p, ::std::size_t __n) const
      { return _M_h2()(__p->_M_hash_code, __n); }

      void
      _M_store_code(__node_type* __n, __hash_code __c) const
      { __n->_M_hash_code = __c; }

      void
      _M_copy_code(__node_type* __to, const __node_type* __from) const
      { __to->_M_hash_code = __from->_M_hash_code; }

      void
      _M_swap(_Hash_code_base& __x)
      {
	::std::swap(_M_extract(), __x._M_extract());
	::std::swap(_M_h1(), __x._M_h1());
	::std::swap(_M_h2(), __x._M_h2());
      }

      const _ExtractKey&
      _M_extract() const { return __ebo_extract_key::_S_cget(*this); }

      _ExtractKey&
      _M_extract() { return __ebo_extract_key::_S_get(*this); }

      const _H1&
      _M_h1() const { return __ebo_h1::_S_cget(*this); }

      _H1&
      _M_h1() { return __ebo_h1::_S_get(*this); }

      const _H2&
      _M_h2() const { return __ebo_h2::_S_cget(*this); }

      _H2&
      _M_h2() { return __ebo_h2::_S_get(*this); }
    };

  template <typename _Key, typename _Value, typename _ExtractKey,
	    typename _Equal, typename _HashCodeType,
	    bool __cache_hash_code>
  struct _Equal_helper;

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _Equal, typename _HashCodeType>
  struct _Equal_helper<_Key, _Value, _ExtractKey, _Equal, _HashCodeType, true>
  {
    static bool
    _S_equals(const _Equal& __eq, const _ExtractKey& __extract,
	      const _Key& __k, _HashCodeType __c, _Hash_node<_Value, true>* __n)
    { return __c == __n->_M_hash_code && __eq(__k, __extract(__n->_M_v())); }
  };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _Equal, typename _HashCodeType>
  struct _Equal_helper<_Key, _Value, _ExtractKey, _Equal, _HashCodeType, false>
  {
    static bool
    _S_equals(const _Equal& __eq, const _ExtractKey& __extract,
	      const _Key& __k, _HashCodeType, _Hash_node<_Value, false>* __n)
    { return __eq(__k, __extract(__n->_M_v())); }
  };

  template<typename _Tp,
	   bool _IsEmpty = (cxx14::is_empty<_Tp>::value && sizeof(_Tp) == 1)>
    struct _Hash_code_storage
    {
      ::cxx14::detail::aligned_buffer<_Tp> _M_storage;

      _Tp*
      _M_h() { return _M_storage._M_ptr(); }

      const _Tp*
      _M_h() const { return _M_storage._M_ptr(); }
    };

  template<typename _Tp>
    struct _Hash_code_storage<_Tp, true>
    {

      _Tp*
      _M_h() { return reinterpret_cast<_Tp*>(this); }

      const _Tp*
      _M_h() const { return reinterpret_cast<const _Tp*>(this); }
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct __hash_code_for_local_iter
    : public _Hash_code_storage<_Hash_code_base<_Key, _Value, _ExtractKey,
						_H1, _H2, _Hash, false> >
    { };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Local_iterator_base<_Key, _Value, _ExtractKey,
				_H1, _H2, _Hash, true>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _H2, _Hashtable_use_ebo<_H2>::value != 0>
    {
    protected:
      typedef _Hashtable_ebo_helper<0, _H2, _Hashtable_use_ebo<_H2>::value != 0> __base_type;
      typedef _Hash_code_base<_Key, _Value, _ExtractKey,
			      _H1, _H2, _Hash, true> __hash_code_base;

      _Local_iterator_base()
      : _M_cur(0), _M_bucket(0), _M_bucket_count(0) { }
      _Local_iterator_base(const __hash_code_base& __base,
			   _Hash_node<_Value, true>* __p,
			   ::std::size_t __bkt, ::std::size_t __bkt_count)
      : __base_type(__base._M_h2()),
	_M_cur(__p), _M_bucket(__bkt), _M_bucket_count(__bkt_count) { }

      void
      _M_incr()
      {
	_M_cur = _M_cur->_M_next();
	if (_M_cur)
	  {
	    ::std::size_t __bkt
	      = __base_type::_S_get(*this)(_M_cur->_M_hash_code,
					   _M_bucket_count);
	    if (__bkt != _M_bucket)
	      _M_cur = 0;
	  }
      }

      _Hash_node<_Value, true>*  _M_cur;
      ::std::size_t _M_bucket;
      ::std::size_t _M_bucket_count;

    public:
      const void*
      _M_curr() const { return _M_cur; }

      ::std::size_t
      _M_get_bucket() const { return _M_bucket; }
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Local_iterator_base<_Key, _Value, _ExtractKey,
				_H1, _H2, _Hash, false>
    : __hash_code_for_local_iter<_Key, _Value, _ExtractKey, _H1, _H2, _Hash>
    {
    protected:
      typedef _Hash_code_base<_Key, _Value, _ExtractKey,
			      _H1, _H2, _Hash, false> __hash_code_base;

      _Local_iterator_base() : _M_bucket_count(-1) { }

      _Local_iterator_base(const __hash_code_base& __base,
			   _Hash_node<_Value, false>* __p,
			   ::std::size_t __bkt, ::std::size_t __bkt_count)
      : _M_cur(__p), _M_bucket(__bkt), _M_bucket_count(__bkt_count)
      { _M_init(__base); }

      ~_Local_iterator_base()
      {
	if (_M_bucket_count != size_t(-1))
	  _M_destroy();
      }

      _Local_iterator_base(const _Local_iterator_base& __iter)
      : _M_cur(__iter._M_cur), _M_bucket(__iter._M_bucket),
        _M_bucket_count(__iter._M_bucket_count)
      {
	if (_M_bucket_count != size_t(-1))
	  _M_init(*__iter._M_h());
      }

      _Local_iterator_base&
      operator=(const _Local_iterator_base& __iter)
      {
	if (_M_bucket_count != size_t(-1))
	  _M_destroy();
	_M_cur = __iter._M_cur;
	_M_bucket = __iter._M_bucket;
	_M_bucket_count = __iter._M_bucket_count;
	if (_M_bucket_count != size_t(-1))
	  _M_init(*__iter._M_h());
	return *this;
      }

      void
      _M_incr()
      {
	_M_cur = _M_cur->_M_next();
	if (_M_cur)
	  {
	    ::std::size_t __bkt = this->_M_h()->_M_bucket_index(_M_cur,
							      _M_bucket_count);
	    if (__bkt != _M_bucket)
	      _M_cur = 0;
	  }
      }

      _Hash_node<_Value, false>*  _M_cur;
      ::std::size_t _M_bucket;
      ::std::size_t _M_bucket_count;

      void
      _M_init(const __hash_code_base& __base)
      { ::new(this->_M_h()) __hash_code_base(__base); }

      void
      _M_destroy() { this->_M_h()->~__hash_code_base(); }

    public:
      const void*
      _M_curr() const { return _M_cur; }

      ::std::size_t
      _M_get_bucket() const { return _M_bucket; }
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash, bool __cache>
    inline bool
    operator==(const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __x,
	       const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __y)
    { return __x._M_curr() == __y._M_curr(); }

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash, bool __cache>
    inline bool
    operator!=(const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __x,
	       const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __y)
    { return __x._M_curr() != __y._M_curr(); }

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __constant_iterators, bool __cache>
    struct _Local_iterator
    : public _Local_iterator_base<_Key, _Value, _ExtractKey,
				  _H1, _H2, _Hash, __cache>
    {
    private:
      typedef _Local_iterator_base<_Key, _Value, _ExtractKey,
				   _H1, _H2, _Hash, __cache> __base_type;
      typedef typename __base_type::__hash_code_base __hash_code_base;
    public:
      typedef _Value					value_type;
      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value*, _Value*>::type
						       pointer;
      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value&, _Value&>::type
						       reference;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      _Local_iterator()
      { }

      _Local_iterator(const __hash_code_base& __base,
		      _Hash_node<_Value, __cache>* __p,
		      ::std::size_t __bkt, ::std::size_t __bkt_count)
	: __base_type(__base, __p, __bkt, __bkt_count)
      { }

      reference
      operator*() const
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      { return this->_M_cur->_M_valptr(); }

      _Local_iterator&
      operator++()
      {
	this->_M_incr();
	return *this;
      }

      _Local_iterator
      operator++(int)
      {
	_Local_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __constant_iterators, bool __cache>
    struct _Local_const_iterator
    : public _Local_iterator_base<_Key, _Value, _ExtractKey,
				  _H1, _H2, _Hash, __cache>
    {
    private:
      typedef _Local_iterator_base<_Key, _Value, _ExtractKey,
				   _H1, _H2, _Hash, __cache> __base_type;
      typedef typename __base_type::__hash_code_base __hash_code_base;

    public:
      typedef _Value					value_type;
      typedef const _Value*				pointer;
      typedef const _Value&				reference;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      _Local_const_iterator()
      { }

      _Local_const_iterator(const __hash_code_base& __base,
			    _Hash_node<_Value, __cache>* __p,
			    ::std::size_t __bkt, ::std::size_t __bkt_count)
	: __base_type(__base, __p, __bkt, __bkt_count)
      { }

      _Local_const_iterator(const _Local_iterator<_Key, _Value, _ExtractKey,
						  _H1, _H2, _Hash,
						  __constant_iterators,
						  __cache>& __x)
	: __base_type(__x)
      { }

      reference
      operator*() const
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      { return this->_M_cur->_M_valptr(); }

      _Local_const_iterator&
      operator++()
      {
	this->_M_incr();
	return *this;
      }

      _Local_const_iterator
      operator++(int)
      {
	_Local_const_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

namespace __detail
{
  using ::cxx14::detail::container::_Hash_node;
  using ::cxx14::detail::container::_Hash_node_base;
  using ::cxx14::detail::container::_Node_iterator;
  using ::cxx14::detail::container::_Node_const_iterator;
  using ::cxx14::detail::container::_Local_iterator;
  using ::cxx14::detail::container::_Local_const_iterator;
  using ::cxx14::detail::container::_Hash_code_base;
  using ::cxx14::detail::container::_Equal_helper;
  using ::cxx14::detail::container::_Prime_rehash_policy;
  using ::cxx14::detail::container::_Hashtable_traits;
}

  template<typename _Key, typename _Value,
	   typename _ExtractKey, typename _Equal,
	   typename _H1, typename _Traits>
  struct _Hashtable_base
  : public _Hash_code_base<_Key, _Value, _ExtractKey, _H1,
			   ::cxx14::detail::container::_Mod_range_hashing,
			   ::cxx14::detail::container::_Default_ranged_hash,
			   _Traits::__hash_cached::value>,
    CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _Equal, _Hashtable_use_ebo<_Equal>::value != 0>
  {
  public:
    typedef ::cxx14::detail::container::_Mod_range_hashing _H2;
    typedef ::cxx14::detail::container::_Default_ranged_hash _Hash;

    typedef _Key					key_type;
    typedef _Value					value_type;
    typedef _Equal					key_equal;
    typedef ::std::size_t					size_type;
    typedef ::std::ptrdiff_t				difference_type;

    typedef _Traits __traits_type;
    typedef typename __traits_type::__hash_cached __hash_cached;
    typedef typename __traits_type::__constant_iterators __constant_iterators;
    typedef typename __traits_type::__unique_keys __unique_keys;

    typedef _Hash_code_base<_Key, _Value, _ExtractKey,
			    _H1, _H2, _Hash,
			    __hash_cached::value> __hash_code_base;

    typedef typename __hash_code_base::__hash_code __hash_code;
    typedef typename __hash_code_base::__node_type __node_type;

    typedef __detail::_Node_iterator<value_type,
				      __constant_iterators::value,
				      __hash_cached::value> iterator;

    typedef __detail::_Node_const_iterator<value_type,
					   __constant_iterators::value,
					   __hash_cached::value> const_iterator;

    typedef __detail::_Local_iterator<key_type, value_type,
				      _ExtractKey, _H1, _H2, _Hash,
				      __constant_iterators::value,
				      __hash_cached::value> local_iterator;

    typedef __detail::_Local_const_iterator<key_type,
					    value_type,
					    _ExtractKey, _H1, _H2, _Hash,
					    __constant_iterators::value,
					    __hash_cached::value>
      const_local_iterator;

    typedef typename cxx14::conditional<__unique_keys::value,
					 cxx14::pair<iterator, bool>,
					 iterator>::type __ireturn_type;
  private:
    typedef _Hashtable_ebo_helper<0, _Equal, _Hashtable_use_ebo<_Equal>::value != 0> _EqualEBO;
    typedef _Equal_helper<_Key, _Value, _ExtractKey, _Equal,
			  __hash_code, __hash_cached::value> _EqualHelper;

  protected:
    _Hashtable_base()
    { }
    _Hashtable_base(const _ExtractKey& __ex, const _H1& __h1, const _H2& __h2,
		    const _Hash& __hash, const _Equal& __eq)
    : __hash_code_base(__ex, __h1, __h2, __hash), _EqualEBO(__eq)
    { }

    bool
    _M_equals(const _Key& __k, __hash_code __c, __node_type* __n) const
    {
      return _EqualHelper::_S_equals(_M_eq(), this->_M_extract(),
				     __k, __c, __n);
    }

    void
    _M_swap(_Hashtable_base& __x)
    {
      __hash_code_base::_M_swap(__x);
      ::std::swap(_M_eq(), __x._M_eq());
    }

    const _Equal&
    _M_eq() const { return _EqualEBO::_S_cget(*this); }

    _Equal&
    _M_eq() { return _EqualEBO::_S_get(*this); }
  };

  template<typename _NodeAlloc>
    struct _Hashtable_alloc : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _NodeAlloc, _Hashtable_use_ebo<_NodeAlloc>::value != 0>
    {
    private:
      typedef _Hashtable_ebo_helper<0, _NodeAlloc, _Hashtable_use_ebo<_NodeAlloc>::value != 0> __ebo_node_alloc;
    public:
      typedef typename _NodeAlloc::value_type __node_type;
      typedef _NodeAlloc __node_alloc_type;
      typedef __alloc_traits<__node_alloc_type> __node_alloc_traits;

      typedef typename __node_type::value_type __value_type;
      typedef typename __alloc_rebind<__node_alloc_type, __value_type>::type
	__value_alloc_type;
      typedef allocator_traits<__value_alloc_type> __value_alloc_traits;

      typedef _Hash_node_base __node_base;
      typedef __node_base* __bucket_type;
      typedef typename __alloc_rebind<__node_alloc_type, __bucket_type>::type
	__bucket_alloc_type;
      typedef allocator_traits<__bucket_alloc_type> __bucket_alloc_traits;

      _Hashtable_alloc()
      { }
      _Hashtable_alloc(const _Hashtable_alloc& __a)
      : __ebo_node_alloc(__a._M_node_allocator()) { }

      _Hashtable_alloc(const _NodeAlloc& __a)
      : __ebo_node_alloc(__a)
      { }

      __node_alloc_type&
      _M_node_allocator()
      { return __ebo_node_alloc::_S_get(*this); }

      const __node_alloc_type&
      _M_node_allocator() const
      { return __ebo_node_alloc::_S_cget(*this); }

      __node_type*
      _M_allocate_node(const __value_type& __v);

      template<typename _A1, typename _A2>
	__node_type*
	_M_allocate_node(_A1& __a1, _A2& __a2);

      void
      _M_deallocate_node(__node_type* __n);

      void
      _M_deallocate_nodes(__node_type* __n);

      __bucket_type*
      _M_allocate_buckets(::std::size_t __n);

      void
      _M_deallocate_buckets(__bucket_type*, ::std::size_t __n);
    };

  template<typename _NodeAlloc>
    typename _Hashtable_alloc<_NodeAlloc>::__node_type*
    _Hashtable_alloc<_NodeAlloc>::_M_allocate_node(const __value_type& __v)
    {
      typename __node_alloc_traits::pointer __nptr
	= __node_alloc_traits::allocate(_M_node_allocator(), 1);
      __node_type* __n = ::cxx14::detail::container::__addressof(*__nptr);
      try
	{
	  __value_alloc_type __a(_M_node_allocator());
	  ::new ((void*)__n) __node_type;
	  __value_alloc_traits::construct(__a, __n->_M_valptr(), __v);
	  return __n;
	}
      catch(...)
	{
	  __node_alloc_traits::deallocate(_M_node_allocator(), __nptr, 1);
	  throw;
	}
    }

  template<typename _NodeAlloc>
    template<typename _A1, typename _A2>
    typename _Hashtable_alloc<_NodeAlloc>::__node_type*
    _Hashtable_alloc<_NodeAlloc>::_M_allocate_node(_A1& __a1,
						   _A2& __a2)
    {
      typename __node_alloc_traits::pointer __nptr
	= __node_alloc_traits::allocate(_M_node_allocator(), 1);
      __node_type* __n = ::cxx14::detail::container::__addressof(*__nptr);
      try
	{
	  __value_alloc_type __a(_M_node_allocator());
	  ::new ((void*)__n) __node_type;
	  __value_alloc_traits::construct(__a, __n->_M_valptr(), __a1, __a2);
	  return __n;
	}
      catch(...)
	{
	  __node_alloc_traits::deallocate(_M_node_allocator(), __nptr, 1);
	  throw;
	}
    }

  template<typename _NodeAlloc>
    void
    _Hashtable_alloc<_NodeAlloc>::_M_deallocate_node(__node_type* __n)
    {
      __value_alloc_type __a(_M_node_allocator());
      __value_alloc_traits::destroy(__a, __n->_M_valptr());
      __n->~__node_type();
      __node_alloc_traits::deallocate(_M_node_allocator(), __n, 1);
    }

  template<typename _NodeAlloc>
    void
    _Hashtable_alloc<_NodeAlloc>::_M_deallocate_nodes(__node_type* __n)
    {
      while (__n)
	{
	  __node_type* __tmp = __n;
	  __n = __n->_M_next();
	  _M_deallocate_node(__tmp);
	}
    }

  template<typename _NodeAlloc>
    typename _Hashtable_alloc<_NodeAlloc>::__bucket_type*
    _Hashtable_alloc<_NodeAlloc>::_M_allocate_buckets(::std::size_t __n)
    {
      __bucket_alloc_type __alloc(_M_node_allocator());

      typename __bucket_alloc_traits::pointer __ptr
	= __bucket_alloc_traits::allocate(__alloc, __n);
      __bucket_type* __p = ::cxx14::detail::container::__addressof(*__ptr);
      CXX14_BUILTIN_MEMSET(__p, 0, __n * sizeof(__bucket_type));
      return __p;
    }

  template<typename _NodeAlloc>
    void
    _Hashtable_alloc<_NodeAlloc>::_M_deallocate_buckets(__bucket_type* __bkts,
							::std::size_t __n)
    {
      __bucket_alloc_type __alloc(_M_node_allocator());
      __bucket_alloc_traits::deallocate(__alloc, __bkts, __n);
    }

  template <typename _Tp>
  struct _Identity
  {
    const _Tp&
    operator()(const _Tp& __x) const
    { return __x; }
  };

  template <typename _Pair>
  struct _Select1st
  {
    const typename _Pair::first_type&
    operator()(const _Pair& __x) const
    { return __x.first; }
  };

namespace __detail
{
  using ::cxx14::detail::container::_Hashtable_base;
  using ::cxx14::detail::container::_Hashtable_alloc;
}

}
}
}

#endif
