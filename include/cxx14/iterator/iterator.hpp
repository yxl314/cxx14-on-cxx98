// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/stl_iterator_base_types.h、bits/stl_iterator_base_funcs.h、bits/stl_iterator.h、bits/range_access.h（third_party 只读参考），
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

#ifndef CXX14_ITERATOR_ITERATOR_HPP
#define CXX14_ITERATOR_ITERATOR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>

#include <cstddef>
#include <iterator>
#include <ios>
#include <istream>
#include <ostream>
#include <streambuf>
#include <valarray>

#include <cxx14/detail/iterator/addressof.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>

namespace cxx14
{

using ::std::size_t;
using ::std::ptrdiff_t;

namespace detail
{
namespace iterator
{
template <typename _Tp, bool = is_class<_Tp>::value>
struct __move_iterator_ref
{
	typedef _Tp type;
};
template <typename _Tp>
struct __move_iterator_ref<_Tp, true>
{
	typedef cxx14::tag<_Tp> type;
};

template <typename _Tp>
struct __move_iterator_keep_ref
{
	typedef typename remove_cv<_Tp>::type _M_value_type;
	enum
	{
		value = ((is_const<_Tp>::value || is_volatile<_Tp>::value)
		         && is_class<_M_value_type>::value)
		        || is_array<_Tp>::value
		        || is_function<_Tp>::value
	};
};

template <typename _BaseRef, bool = is_reference<_BaseRef>::value,
          bool = __move_iterator_keep_ref<
              typename remove_reference<_BaseRef>::type>::value>
struct __move_iterator_ref_of;

template <typename _BaseRef, bool _KeepRef>
struct __move_iterator_ref_of<_BaseRef, false, _KeepRef>
{
	typedef _BaseRef type;
};

template <typename _BaseRef>
struct __move_iterator_ref_of<_BaseRef, true, true>
{
	typedef _BaseRef type;
};

template <typename _BaseRef>
struct __move_iterator_ref_of<_BaseRef, true, false>
{
	typedef typename __move_iterator_ref<
		typename remove_cv<
			typename remove_reference<_BaseRef>::type>::type>::type type;
};

template <typename _Tp>
inline _Tp *
__addressof(_Tp &__r)
{
	return ::cxx14::addressof(__r);
}
}
}

  struct input_iterator_tag { };

  struct output_iterator_tag { };

  struct forward_iterator_tag : public input_iterator_tag { };

  struct bidirectional_iterator_tag : public forward_iterator_tag { };

  struct random_access_iterator_tag : public bidirectional_iterator_tag { };


  template<typename _Iterator>
    struct iterator_traits
    {
      typedef typename _Iterator::iterator_category iterator_category;
      typedef typename _Iterator::value_type        value_type;
      typedef typename _Iterator::difference_type   difference_type;
      typedef typename _Iterator::pointer           pointer;
      typedef typename _Iterator::reference         reference;
    };

  template<typename _Tp>
    struct iterator_traits<_Tp*>
    {
      typedef random_access_iterator_tag iterator_category;
      typedef _Tp                         value_type;
      typedef ::std::ptrdiff_t            difference_type;
      typedef _Tp*                        pointer;
      typedef _Tp&                        reference;
    };

  template<typename _Tp>
    struct iterator_traits<const _Tp*>
    {
      typedef random_access_iterator_tag iterator_category;
      typedef _Tp                         value_type;
      typedef ::std::ptrdiff_t            difference_type;
      typedef const _Tp*                  pointer;
      typedef const _Tp&                  reference;
    };

  namespace detail
  {
  namespace iterator
  {
  template <bool _RA, bool _BI, bool _FW, bool _IN, bool _OUT,
            typename _Tag>
  struct __host_tag_choose
  {
    typedef _Tag type;
  };
  template <bool _BI, bool _FW, bool _IN, bool _OUT, typename _Tag>
  struct __host_tag_choose<true, _BI, _FW, _IN, _OUT, _Tag>
  {
    typedef ::cxx14::random_access_iterator_tag type;
  };
  template <bool _FW, bool _IN, bool _OUT, typename _Tag>
  struct __host_tag_choose<false, true, _FW, _IN, _OUT, _Tag>
  {
    typedef ::cxx14::bidirectional_iterator_tag type;
  };
  template <bool _IN, bool _OUT, typename _Tag>
  struct __host_tag_choose<false, false, true, _IN, _OUT, _Tag>
  {
    typedef ::cxx14::forward_iterator_tag type;
  };
  template <bool _OUT, typename _Tag>
  struct __host_tag_choose<false, false, false, true, _OUT, _Tag>
  {
    typedef ::cxx14::input_iterator_tag type;
  };
  template <typename _Tag>
  struct __host_tag_choose<false, false, false, false, true, _Tag>
  {
    typedef ::cxx14::output_iterator_tag type;
  };

  template <typename _Tag, bool = is_class<_Tag>::value>
  struct __host_tag_select
  {
    typedef _Tag type;
  };

  template <typename _Tag>
  struct __host_tag_select<_Tag, true>
  {
    typedef typename __host_tag_choose<
        is_base_of< ::std::random_access_iterator_tag, _Tag>::value,
        is_base_of< ::std::bidirectional_iterator_tag, _Tag>::value,
        is_base_of< ::std::forward_iterator_tag, _Tag>::value,
        is_base_of< ::std::input_iterator_tag, _Tag>::value,
        is_base_of< ::std::output_iterator_tag, _Tag>::value,
        _Tag>::type type;
  };

  template<typename _Tag> struct __host_iterator_tag
      : __host_tag_select<_Tag>
  { };
  template<> struct __host_iterator_tag< ::std::input_iterator_tag>
  { typedef ::cxx14::input_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::output_iterator_tag>
  { typedef ::cxx14::output_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::forward_iterator_tag>
  { typedef ::cxx14::forward_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::bidirectional_iterator_tag>
  { typedef ::cxx14::bidirectional_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::random_access_iterator_tag>
  { typedef ::cxx14::random_access_iterator_tag type; };
  }
  }

  template<typename _Iter>
    struct __iterator_category_of
    {
      typedef typename detail::iterator::__host_iterator_tag<
	typename iterator_traits<_Iter>::iterator_category>::type type;
    };

  template<typename _Iter>
    inline typename __iterator_category_of<_Iter>::type
    __iterator_category(const _Iter&)
    { return typename __iterator_category_of<_Iter>::type(); }

  template<typename _Tag>
    struct normalize_iterator_tag : detail::iterator::__host_iterator_tag<_Tag>
    { };

  template<typename _Iter>
    struct iterator_category_t : __iterator_category_of<_Iter>
    { };

  template<typename _Iter>
    inline typename iterator_category_t<_Iter>::type
    normalize_iterator_category(const _Iter&)
    { return typename iterator_category_t<_Iter>::type(); }

  template<typename _InputIterator>
    inline typename iterator_traits<_InputIterator>::difference_type
    __distance(_InputIterator __first, _InputIterator __last,
               input_iterator_tag)
    {
      

      typename iterator_traits<_InputIterator>::difference_type __n = 0;
      while (__first != __last)
	{
	  ++__first;
	  ++__n;
	}
      return __n;
    }

  template<typename _RandomAccessIterator>
    inline typename iterator_traits<_RandomAccessIterator>::difference_type
    __distance(_RandomAccessIterator __first, _RandomAccessIterator __last,
               random_access_iterator_tag)
    {
      
      return __last - __first;
    }


  template<typename _InputIterator>
    inline typename iterator_traits<_InputIterator>::difference_type
    __distance(_InputIterator __first, _InputIterator __last,
               ::std::input_iterator_tag __tag)
    { (void)__tag; return cxx14::__distance(__first, __last, input_iterator_tag()); }

  template<typename _RandomAccessIterator>
    inline typename iterator_traits<_RandomAccessIterator>::difference_type
    __distance(_RandomAccessIterator __first, _RandomAccessIterator __last,
               ::std::random_access_iterator_tag __tag)
    { (void)__tag; return cxx14::__distance(__first, __last, random_access_iterator_tag()); }

  template<typename _InputIterator>
    inline typename iterator_traits<_InputIterator>::difference_type
    distance(_InputIterator __first, _InputIterator __last)
    {
      return cxx14::__distance(__first, __last,
			     cxx14::__iterator_category(__first));
    }

  template<typename _InputIterator, typename _Distance>
    inline void
    __advance(_InputIterator& __i, _Distance __n, input_iterator_tag)
    {
      
      ;
      while (__n--)
	++__i;
    }

  template<typename _BidirectionalIterator, typename _Distance>
    inline void
    __advance(_BidirectionalIterator& __i, _Distance __n,
	      bidirectional_iterator_tag)
    {
      
      if (__n > 0)
        while (__n--)
	  ++__i;
      else
        while (__n++)
	  --__i;
    }

  template<typename _RandomAccessIterator, typename _Distance>
    inline void
    __advance(_RandomAccessIterator& __i, _Distance __n,
              random_access_iterator_tag)
    {
      
      __i += __n;
    }

  template<typename _InputIterator, typename _Distance>
    inline void
    __advance(_InputIterator& __i, _Distance __n,
              ::std::input_iterator_tag __tag)
    { (void)__tag; cxx14::__advance(__i, __n, input_iterator_tag()); }

  template<typename _BidirectionalIterator, typename _Distance>
    inline void
    __advance(_BidirectionalIterator& __i, _Distance __n,
              ::std::bidirectional_iterator_tag __tag)
    { (void)__tag; cxx14::__advance(__i, __n, bidirectional_iterator_tag()); }

  template<typename _RandomAccessIterator, typename _Distance>
    inline void
    __advance(_RandomAccessIterator& __i, _Distance __n,
              ::std::random_access_iterator_tag __tag)
    { (void)__tag; cxx14::__advance(__i, __n, random_access_iterator_tag()); }

  template<typename _InputIterator, typename _Distance>
    inline void
    advance(_InputIterator& __i, _Distance __n)
    {
      typename iterator_traits<_InputIterator>::difference_type __d =
        static_cast<typename iterator_traits<_InputIterator>::difference_type>(__n);
      cxx14::__advance(__i, __d, cxx14::__iterator_category(__i));
    }


  template<typename _ForwardIterator>
    inline _ForwardIterator
    next(_ForwardIterator __x, typename
	 iterator_traits<_ForwardIterator>::difference_type __n = 1)
    {
      
      cxx14::advance(__x, __n);
      return __x;
    }

  template<typename _BidirectionalIterator>
    inline _BidirectionalIterator
    prev(_BidirectionalIterator __x, typename
	 iterator_traits<_BidirectionalIterator>::difference_type __n = 1) 
    {
      
      cxx14::advance(__x, -__n);
      return __x;
    }



  template<typename _Iterator>
    class reverse_iterator
    {
    protected:
      _Iterator current;

      typedef iterator_traits<_Iterator>		__traits_type;

    public:
      typedef typename __traits_type::iterator_category iterator_category;
      typedef typename __traits_type::value_type	value_type;
      typedef _Iterator					iterator_type;
      typedef typename __traits_type::difference_type	difference_type;
      typedef typename __traits_type::pointer		pointer;
      typedef typename __traits_type::reference		reference;

      reverse_iterator() : current() { }

      explicit
      reverse_iterator(iterator_type __x) : current(__x) { }

      reverse_iterator(const reverse_iterator& __x)
      : current(__x.current) { }

#if CXX14_TT_CXX11
      reverse_iterator&
      operator=(const reverse_iterator&) = default;
#endif

      template<typename _Iter>
        reverse_iterator(const reverse_iterator<_Iter>& __x)
	: current(__x.base()) { }

      iterator_type
      base() const
      { return current; }

      reference
      operator*() const
      {
	_Iterator __tmp = current;
	return *--__tmp;
      }

      pointer
      operator->() const
      { return detail::iterator::__addressof(operator*()); }

      reverse_iterator&
      operator++()
      {
	--current;
	return *this;
      }

      reverse_iterator
      operator++(int)
      {
	reverse_iterator __tmp = *this;
	--current;
	return __tmp;
      }

      reverse_iterator&
      operator--()
      {
	++current;
	return *this;
      }

      reverse_iterator
      operator--(int)
      {
	reverse_iterator __tmp = *this;
	++current;
	return __tmp;
      }

      reverse_iterator
      operator+(difference_type __n) const
      { return reverse_iterator(current - __n); }

      reverse_iterator&
      operator+=(difference_type __n)
      {
	current -= __n;
	return *this;
      }

      reverse_iterator
      operator-(difference_type __n) const
      { return reverse_iterator(current + __n); }

      reverse_iterator&
      operator-=(difference_type __n)
      {
	current += __n;
	return *this;
      }

      reference
      operator[](difference_type __n) const
      { return *(*this + __n); }
    };

  template<typename _Iterator>
    inline bool
    operator==(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return __x.base() == __y.base(); }

  template<typename _Iterator>
    inline bool
    operator<(const reverse_iterator<_Iterator>& __x,
	      const reverse_iterator<_Iterator>& __y)
    { return __y.base() < __x.base(); }

  template<typename _Iterator>
    inline bool
    operator!=(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return !(__x == __y); }

  template<typename _Iterator>
    inline bool
    operator>(const reverse_iterator<_Iterator>& __x,
	      const reverse_iterator<_Iterator>& __y)
    { return __y < __x; }

  template<typename _Iterator>
    inline bool
    operator<=(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return !(__y < __x); }

  template<typename _Iterator>
    inline bool
    operator>=(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return !(__x < __y); }

  template<typename _Iterator>
    inline typename reverse_iterator<_Iterator>::difference_type
    operator-(const reverse_iterator<_Iterator>& __x,
	      const reverse_iterator<_Iterator>& __y)
    { return __y.base() - __x.base(); }

  template<typename _Iterator>
    inline reverse_iterator<_Iterator>
    operator+(typename reverse_iterator<_Iterator>::difference_type __n,
	      const reverse_iterator<_Iterator>& __x)
    { return reverse_iterator<_Iterator>(__x.base() - __n); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator==(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return __x.base() == __y.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<(const reverse_iterator<_IteratorL>& __x,
	      const reverse_iterator<_IteratorR>& __y)
    { return __y.base() < __x.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator!=(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return !(__x == __y); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>(const reverse_iterator<_IteratorL>& __x,
	      const reverse_iterator<_IteratorR>& __y)
    { return __y < __x; }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<=(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return !(__y < __x); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>=(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return !(__x < __y); }

  template<typename _IteratorL, typename _IteratorR>
    inline typename reverse_iterator<_IteratorL>::difference_type
    operator-(const reverse_iterator<_IteratorL>& __x,
	      const reverse_iterator<_IteratorR>& __y)
    { return __y.base() - __x.base(); }


  template<typename _Iterator>
    inline reverse_iterator<_Iterator>
    __make_reverse_iterator(_Iterator __i)
    { return reverse_iterator<_Iterator>(__i); }

  template<typename _Iterator>
    inline reverse_iterator<_Iterator>
    make_reverse_iterator(_Iterator __i)
    { return reverse_iterator<_Iterator>(__i); }

  template<typename _Container>
    class back_insert_iterator
    {
    protected:
      _Container* container;

    public:
      typedef output_iterator_tag iterator_category;
      typedef void                value_type;
      typedef void                difference_type;
      typedef void                pointer;
      typedef void                reference;

      typedef _Container          container_type;

      explicit
      back_insert_iterator(_Container& __x)
      : container(detail::iterator::__addressof(__x)) { }

      back_insert_iterator&
      operator=(const typename _Container::value_type& __value)
      {
#if CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG
	typename _Container::value_type __cxx14_back_insert_tmp(__value);
	container->push_back(__cxx14_back_insert_tmp);
#else
	container->push_back(__value);
#endif
	return *this;
      }

      back_insert_iterator&
      operator=(const cxx14::tag<typename _Container::value_type>& __value)
      {
	container->push_back(__value);
	return *this;
      }

      back_insert_iterator&
      operator*()
      { return *this; }

      back_insert_iterator&
      operator++()
      { return *this; }

      back_insert_iterator
      operator++(int)
      { return *this; }
    };

  template<typename _Container>
    inline back_insert_iterator<_Container>
    back_inserter(_Container& __x)
    { return back_insert_iterator<_Container>(__x); }

  template<typename _Container>
    class front_insert_iterator
    {
    protected:
      _Container* container;

    public:
      typedef output_iterator_tag iterator_category;
      typedef void                value_type;
      typedef void                difference_type;
      typedef void                pointer;
      typedef void                reference;

      typedef _Container          container_type;

      explicit front_insert_iterator(_Container& __x)
      : container(detail::iterator::__addressof(__x)) { }

      front_insert_iterator&
      operator=(const typename _Container::value_type& __value)
      {
	container->push_front(__value);
	return *this;
      }

      front_insert_iterator&
      operator=(const cxx14::tag<typename _Container::value_type>& __value)
      {
	container->push_front(__value);
	return *this;
      }

      front_insert_iterator&
      operator*()
      { return *this; }

      front_insert_iterator&
      operator++()
      { return *this; }

      front_insert_iterator
      operator++(int)
      { return *this; }
    };

  template<typename _Container>
    inline front_insert_iterator<_Container>
    front_inserter(_Container& __x)
    { return front_insert_iterator<_Container>(__x); }

  template<typename _Container>
    class insert_iterator
    {
    protected:
      _Container* container;
      typename _Container::iterator iter;

    public:
      typedef output_iterator_tag iterator_category;
      typedef void                value_type;
      typedef void                difference_type;
      typedef void                pointer;
      typedef void                reference;

      typedef _Container          container_type;

      insert_iterator(_Container& __x, typename _Container::iterator __i)
      : container(detail::iterator::__addressof(__x)), iter(__i) {}

      insert_iterator&
      operator=(const typename _Container::value_type& __value)
      {
	iter = container->insert(iter, __value);
	++iter;
	return *this;
      }

      insert_iterator&
      operator=(const cxx14::tag<typename _Container::value_type>& __value)
      {
	iter = container->insert(iter, __value);
	++iter;
	return *this;
      }

      insert_iterator&
      operator*()
      { return *this; }

      insert_iterator&
      operator++()
      { return *this; }

      insert_iterator&
      operator++(int)
      { return *this; }
    };

  template<typename _Container, typename _Iterator>
    inline insert_iterator<_Container>
    inserter(_Container& __x, _Iterator __i)
    {
      return insert_iterator<_Container>(__x,
					 typename _Container::iterator(__i));
    }


  template<typename _Iterator>
    class move_iterator
    {
    protected:
      _Iterator _M_current;

      typedef iterator_traits<_Iterator>		__traits_type;
      typedef typename __traits_type::reference		__base_ref;

    public:
      typedef _Iterator					iterator_type;
      typedef typename __traits_type::iterator_category iterator_category;
      typedef typename __traits_type::value_type  	value_type;
      typedef typename __traits_type::difference_type	difference_type;
      typedef _Iterator					pointer;
      typedef typename detail::iterator::__move_iterator_ref_of<__base_ref>::type
							reference;

      move_iterator()
      : _M_current() { }

      explicit
      move_iterator(iterator_type __i)
      : _M_current(__i) { }

      template<typename _Iter>
	move_iterator(const move_iterator<_Iter>& __i)
	: _M_current(__i.base()) { }

      iterator_type
      base() const
      { return _M_current; }

      reference
      operator*() const
      { return static_cast<reference>(*_M_current); }

      pointer
      operator->() const
      { return _M_current; }

      move_iterator&
      operator++()
      {
	++_M_current;
	return *this;
      }

      move_iterator
      operator++(int)
      {
	move_iterator __tmp = *this;
	++_M_current;
	return __tmp;
      }

      move_iterator&
      operator--()
      {
	--_M_current;
	return *this;
      }

      move_iterator
      operator--(int)
      {
	move_iterator __tmp = *this;
	--_M_current;
	return __tmp;
      }

      move_iterator
      operator+(difference_type __n) const
      { return move_iterator(_M_current + __n); }

      move_iterator&
      operator+=(difference_type __n)
      {
	_M_current += __n;
	return *this;
      }

      move_iterator
      operator-(difference_type __n) const
      { return move_iterator(_M_current - __n); }
    
      move_iterator&
      operator-=(difference_type __n)
      { 
	_M_current -= __n;
	return *this;
      }

      reference
      operator[](difference_type __n) const
      { return static_cast<reference>(_M_current[__n]); }
    };

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator==(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return __x.base() == __y.base(); }

  template<typename _Iterator>
    inline bool
    operator==(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return __x.base() == __y.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator!=(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return !(__x == __y); }

  template<typename _Iterator>
    inline bool
    operator!=(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return !(__x == __y); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<(const move_iterator<_IteratorL>& __x,
	      const move_iterator<_IteratorR>& __y)
    { return __x.base() < __y.base(); }

  template<typename _Iterator>
    inline bool
    operator<(const move_iterator<_Iterator>& __x,
	      const move_iterator<_Iterator>& __y)
    { return __x.base() < __y.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<=(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return !(__y < __x); }

  template<typename _Iterator>
    inline bool
    operator<=(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return !(__y < __x); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>(const move_iterator<_IteratorL>& __x,
	      const move_iterator<_IteratorR>& __y)
    { return __y < __x; }

  template<typename _Iterator>
    inline bool
    operator>(const move_iterator<_Iterator>& __x,
	      const move_iterator<_Iterator>& __y)
    { return __y < __x; }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>=(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return !(__x < __y); }

  template<typename _Iterator>
    inline bool
    operator>=(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return !(__x < __y); }

  template<typename _IteratorL, typename _IteratorR>
    inline typename move_iterator<_IteratorL>::difference_type
    operator-(const move_iterator<_IteratorL>& __x,
	      const move_iterator<_IteratorR>& __y)
    { return __x.base() - __y.base(); }

  template<typename _Iterator>
    inline typename move_iterator<_Iterator>::difference_type
    operator-(const move_iterator<_Iterator>& __x,
	      const move_iterator<_Iterator>& __y)
    { return __x.base() - __y.base(); }

  template<typename _Iterator>
    inline move_iterator<_Iterator>
    operator+(typename move_iterator<_Iterator>::difference_type __n,
	      const move_iterator<_Iterator>& __x)
    { return __x + __n; }

  template<typename _Iterator>
    inline move_iterator<_Iterator>
    make_move_iterator(_Iterator __i)
    { return move_iterator<_Iterator>(__i); }


  template<typename _Tp, typename _CharT = char,
           typename _Traits = ::std::char_traits<_CharT>, typename _Dist = ::std::ptrdiff_t>
    class istream_iterator
    {
    public:
      typedef input_iterator_tag                      iterator_category;
      typedef _Tp                                     value_type;
      typedef _Dist                                   difference_type;
      typedef const _Tp*                              pointer;
      typedef const _Tp&                              reference;
      typedef _CharT                         char_type;
      typedef _Traits                        traits_type;
      typedef ::std::basic_istream<_CharT, _Traits> istream_type;

    private:
      istream_type*	_M_stream;
      _Tp		_M_value;
      bool		_M_ok;

    public:
      CXX14_DETAIL_CONSTEXPR istream_iterator()
      : _M_stream(0), _M_value(), _M_ok(false) {}

      istream_iterator(istream_type& __s)
      : _M_stream(&__s), _M_value()
      { _M_read(); }

      const _Tp&
      operator*() const
      {
	;
	return _M_value;
      }

      const _Tp*
      operator->() const { return detail::iterator::__addressof(operator*()); }

      istream_iterator&
      operator++()
      {
	;
	_M_read();
	return *this;
      }

      istream_iterator
      operator++(int)
      {
	;
	istream_iterator __tmp = *this;
	_M_read();
	return __tmp;
      }

      bool
      _M_equal(const istream_iterator& __x) const
      { return (_M_ok == __x._M_ok) && (!_M_ok || _M_stream == __x._M_stream); }

    private:
      void
      _M_read()
      {
	_M_ok = (_M_stream && *_M_stream) ? true : false;
	if (_M_ok)
	  {
	    *_M_stream >> _M_value;
	    _M_ok = *_M_stream ? true : false;
	  }
      }
    };

  template<typename _Tp, typename _CharT, typename _Traits, typename _Dist>
    inline bool
    operator==(const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __x,
	       const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __y)
    { return __x._M_equal(__y); }

  template <class _Tp, class _CharT, class _Traits, class _Dist>
    inline bool
    operator!=(const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __x,
	       const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __y)
    { return !__x._M_equal(__y); }

  template<typename _Tp, typename _CharT = char,
           typename _Traits = ::std::char_traits<_CharT> >
    class ostream_iterator
    {
    public:
      typedef output_iterator_tag                    iterator_category;
      typedef void                                   value_type;
      typedef void                                   difference_type;
      typedef void                                   pointer;
      typedef void                                   reference;
      typedef _CharT                         char_type;
      typedef _Traits                        traits_type;
      typedef ::std::basic_ostream<_CharT, _Traits> ostream_type;

    private:
      ostream_type*	_M_stream;
      const _CharT*	_M_string;

    public:
      ostream_iterator(ostream_type& __s) : _M_stream(&__s), _M_string(0) {}

      ostream_iterator(ostream_type& __s, const _CharT* __c)
      : _M_stream(&__s), _M_string(__c)  { }

      ostream_iterator(const ostream_iterator& __obj)
      : _M_stream(__obj._M_stream), _M_string(__obj._M_string)  { }

#if CXX14_TT_CXX11
      ostream_iterator&
      operator=(const ostream_iterator&) = default;
#endif

      ostream_iterator&
      operator=(const _Tp& __value)
      {
	;
	*_M_stream << __value;
	if (_M_string) *_M_stream << _M_string;
	return *this;
      }

      ostream_iterator&
      operator*()
      { return *this; }

      ostream_iterator&
      operator++()
      { return *this; }

      ostream_iterator&
      operator++(int)
      { return *this; }
    };


  template<typename _CharT, typename _Traits = ::std::char_traits<_CharT> >
    class istreambuf_iterator
    {
    public:
      typedef input_iterator_tag                          iterator_category;
      typedef _CharT                                      value_type;
      typedef typename _Traits::off_type                  difference_type;
      typedef _CharT*                                     pointer;
      typedef _CharT                                      reference;
      typedef _CharT					char_type;
      typedef _Traits					traits_type;
      typedef typename _Traits::int_type		int_type;
      typedef ::std::basic_streambuf<_CharT, _Traits>		streambuf_type;
      typedef ::std::basic_istream<_CharT, _Traits>		istream_type;

    private:
      mutable streambuf_type*	_M_sbuf;
      mutable int_type		_M_c;

    public:
      CXX14_DETAIL_CONSTEXPR istreambuf_iterator() CXX14_DETAIL_NOEXCEPT
      : _M_sbuf(0), _M_c(traits_type::eof()) { }

      istreambuf_iterator(istream_type& __s) CXX14_DETAIL_NOEXCEPT
      : _M_sbuf(__s.rdbuf()), _M_c(traits_type::eof()) { }

      istreambuf_iterator(streambuf_type* __s) CXX14_DETAIL_NOEXCEPT
      : _M_sbuf(__s), _M_c(traits_type::eof()) { }

      char_type
      operator*() const
      {
	;
	return traits_type::to_char_type(_M_get());
      }

      istreambuf_iterator&
      operator++()
      {
	;
	if (_M_sbuf)
	  {
	    _M_sbuf->sbumpc();
	    _M_c = traits_type::eof();
	  }
	return *this;
      }

      istreambuf_iterator
      operator++(int)
      {
	;

	istreambuf_iterator __old = *this;
	if (_M_sbuf)
	  {
	    __old._M_c = _M_sbuf->sbumpc();
	    _M_c = traits_type::eof();
	  }
	return __old;
      }

      bool
      equal(const istreambuf_iterator& __b) const
      { return _M_at_eof() == __b._M_at_eof(); }

    private:
      int_type
      _M_get() const
      {
	const int_type __eof = traits_type::eof();
	int_type __ret = __eof;
	if (_M_sbuf)
	  {
	    if (!traits_type::eq_int_type(_M_c, __eof))
	      __ret = _M_c;
	    else if (!traits_type::eq_int_type((__ret = _M_sbuf->sgetc()),
					       __eof))
	      _M_c = __ret;
	    else
	      _M_sbuf = 0;
	  }
	return __ret;
      }

      bool
      _M_at_eof() const
      {
	const int_type __eof = traits_type::eof();
	return traits_type::eq_int_type(_M_get(), __eof);
      }
    };


  template<typename _CharT, typename _Traits>
    inline bool
    operator==(const istreambuf_iterator<_CharT, _Traits>& __a,
	       const istreambuf_iterator<_CharT, _Traits>& __b)
    { return __a.equal(__b); }

  template<typename _CharT, typename _Traits>
    inline bool
    operator!=(const istreambuf_iterator<_CharT, _Traits>& __a,
	       const istreambuf_iterator<_CharT, _Traits>& __b)
    { return !__a.equal(__b); }


  template<typename _CharT, typename _Traits = ::std::char_traits<_CharT> >
    class ostreambuf_iterator
    {
    public:
      typedef output_iterator_tag                         iterator_category;
      typedef void                                        value_type;
      typedef void                                        difference_type;
      typedef void                                        pointer;
      typedef void                                        reference;
      typedef _CharT                           char_type;
      typedef _Traits                          traits_type;
      typedef ::std::basic_streambuf<_CharT, _Traits> streambuf_type;
      typedef ::std::basic_ostream<_CharT, _Traits>   ostream_type;

    private:
      streambuf_type*	_M_sbuf;
      bool		_M_failed;

    public:
      ostreambuf_iterator(ostream_type& __s) CXX14_DETAIL_NOEXCEPT
      : _M_sbuf(__s.rdbuf()), _M_failed(!_M_sbuf) { }

      ostreambuf_iterator(streambuf_type* __s) CXX14_DETAIL_NOEXCEPT
      : _M_sbuf(__s), _M_failed(!_M_sbuf) { }

      ostreambuf_iterator&
      operator=(_CharT __c)
      {
	if (!_M_failed &&
	    _Traits::eq_int_type(_M_sbuf->sputc(__c), _Traits::eof()))
	  _M_failed = true;
	return *this;
      }

      ostreambuf_iterator&
      operator*()
      { return *this; }

      ostreambuf_iterator&
      operator++(int)
      { return *this; }

      ostreambuf_iterator&
      operator++()
      { return *this; }

      bool
      failed() const CXX14_DETAIL_NOEXCEPT
      { return _M_failed; }

      ostreambuf_iterator&
      _M_put(const _CharT* __ws, ::std::streamsize __len)
      {
	if (!_M_failed && this->_M_sbuf->sputn(__ws, __len) != __len)
	  _M_failed = true;
	return *this;
      }
    };


  namespace detail
  {
  namespace iterator
  {
  struct __range_probe_yes { char _M_pad[2]; };
  struct __range_probe_no { char _M_pad; };
  template <typename _Tp>
  struct __range_probe_yes_of
  {
    typedef __range_probe_yes type;
  };

  template <typename _U>
  _U &__range_declval();

#if CXX14_TT_CXX11
# define CXX14_ITERATOR_RANGE_PROBE(_name, _expr)                             \
  template <typename _U>                                                      \
  struct _name                                                                \
  {                                                                           \
    template <typename _V>                                                    \
    static typename __range_probe_yes_of<decltype(_expr)>::type test(int);    \
    template <typename _V>                                                    \
    static __range_probe_no test(...);                                        \
    enum { value = sizeof(test<_U>(0)) == sizeof(__range_probe_yes) };        \
  }
# define CXX14_ITERATOR_RANGE_RESULT_TYPE(_expr) decltype(_expr)
#else
# define CXX14_ITERATOR_RANGE_PROBE(_name, _expr)                             \
  template <typename _U>                                                      \
  struct _name                                                                \
  {                                                                           \
    template <typename _V>                                                    \
    static __range_probe_yes test(char (*)[sizeof((_expr, 0))]);              \
    template <typename _V>                                                    \
    static __range_probe_no test(...);                                        \
    enum { value = sizeof(test<_U>(0)) == sizeof(__range_probe_yes) };        \
  }
# define CXX14_ITERATOR_RANGE_RESULT_TYPE(_expr) CXX14_TYPEOF(_expr)
#endif

  CXX14_ITERATOR_RANGE_PROBE(__range_has_iterator,
                             (static_cast<typename _V::iterator *>(0)));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_const_iterator,
                             (static_cast<typename _V::const_iterator *>(0)));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_reverse_iterator,
                             (static_cast<typename _V::reverse_iterator *>(0)));
  CXX14_ITERATOR_RANGE_PROBE(
      __range_has_const_reverse_iterator,
      (static_cast<typename _V::const_reverse_iterator *>(0)));

  CXX14_ITERATOR_RANGE_PROBE(__range_has_begin, (__range_declval<_V>().begin()));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_const_begin,
                             (__range_declval<const _V>().begin()));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_end, (__range_declval<_V>().end()));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_const_end,
                             (__range_declval<const _V>().end()));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_rbegin, (__range_declval<_V>().rbegin()));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_const_rbegin,
                             (__range_declval<const _V>().rbegin()));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_rend, (__range_declval<_V>().rend()));
  CXX14_ITERATOR_RANGE_PROBE(__range_has_const_rend,
                             (__range_declval<const _V>().rend()));

#undef CXX14_ITERATOR_RANGE_PROBE

#define CXX14_ITERATOR_RANGE_RESULT(_name, _typedef_name, _probe_typedef,      \
                                    _probe_member, _member_expr)              \
  template <typename _U, bool = _probe_typedef<_U>::value,                    \
            bool = _probe_member<_U>::value>                                  \
  struct _name                                                                \
  {                                                                           \
  };                                                                          \
  template <typename _U, bool _HasMember>                                     \
  struct _name<_U, true, _HasMember>                                          \
  {                                                                           \
    typedef typename _U::_typedef_name type;                                  \
  };                                                                          \
  template <typename _U>                                                      \
  struct _name<_U, false, true>                                               \
  {                                                                           \
    typedef CXX14_ITERATOR_RANGE_RESULT_TYPE(_member_expr) type;              \
  }

  CXX14_ITERATOR_RANGE_RESULT(__range_begin_result, iterator,
                              __range_has_iterator, __range_has_begin,
                              __range_declval<_U>().begin());
  CXX14_ITERATOR_RANGE_RESULT(__range_const_begin_result, const_iterator,
                              __range_has_const_iterator,
                              __range_has_const_begin,
                              __range_declval<const _U>().begin());
  CXX14_ITERATOR_RANGE_RESULT(__range_end_result, iterator,
                              __range_has_iterator, __range_has_end,
                              __range_declval<_U>().end());
  CXX14_ITERATOR_RANGE_RESULT(__range_const_end_result, const_iterator,
                              __range_has_const_iterator, __range_has_const_end,
                              __range_declval<const _U>().end());
  CXX14_ITERATOR_RANGE_RESULT(__range_rbegin_result, reverse_iterator,
                              __range_has_reverse_iterator, __range_has_rbegin,
                              __range_declval<_U>().rbegin());
  CXX14_ITERATOR_RANGE_RESULT(__range_const_rbegin_result,
                              const_reverse_iterator,
                              __range_has_const_reverse_iterator,
                              __range_has_const_rbegin,
                              __range_declval<const _U>().rbegin());
  CXX14_ITERATOR_RANGE_RESULT(__range_rend_result, reverse_iterator,
                              __range_has_reverse_iterator, __range_has_rend,
                              __range_declval<_U>().rend());
  CXX14_ITERATOR_RANGE_RESULT(__range_const_rend_result,
                              const_reverse_iterator,
                              __range_has_const_reverse_iterator,
                              __range_has_const_rend,
                              __range_declval<const _U>().rend());

#undef CXX14_ITERATOR_RANGE_RESULT
#undef CXX14_ITERATOR_RANGE_RESULT_TYPE
  }
  }

  template<typename _Container>
    inline typename detail::iterator::__range_begin_result<_Container>::type
    begin(_Container& __cont)
    { return __cont.begin(); }

  template<typename _Container>
    inline typename detail::iterator::__range_const_begin_result<_Container>::
      type
    begin(const _Container& __cont)
    { return __cont.begin(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline CXX14_DETAIL_CONSTEXPR _Tp*
    begin(_Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT
    { return __arr; }

  template<typename _Container>
    inline typename detail::iterator::__range_end_result<_Container>::type
    end(_Container& __cont)
    { return __cont.end(); }

  template<typename _Container>
    inline typename detail::iterator::__range_const_end_result<_Container>::type
    end(const _Container& __cont)
    { return __cont.end(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline CXX14_DETAIL_CONSTEXPR _Tp*
    end(_Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT
    { return __arr + _Nm; }

  template<typename _Container>
    inline CXX14_DETAIL_CONSTEXPR
    typename detail::iterator::__range_const_begin_result<_Container>::
      type
    cbegin(const _Container& __cont)
    { return __cont.begin(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline CXX14_DETAIL_CONSTEXPR const _Tp*
    cbegin(const _Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT
    { return __arr; }

  template<typename _Container>
    inline CXX14_DETAIL_CONSTEXPR
    typename detail::iterator::__range_const_end_result<_Container>::type
    cend(const _Container& __cont)
    { return __cont.end(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline CXX14_DETAIL_CONSTEXPR const _Tp*
    cend(const _Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT
    { return __arr + _Nm; }

  template<typename _Tp>
    inline _Tp*
    begin(::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]); }

  template<typename _Tp>
    inline const _Tp*
    begin(const ::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]); }

  template<typename _Tp>
    inline _Tp*
    end(::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]) + __va.size(); }

  template<typename _Tp>
    inline const _Tp*
    end(const ::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]) + __va.size(); }

  template<typename _Tp>
    inline const _Tp*
    cbegin(const ::std::valarray<_Tp>& __va)
    { return cxx14::begin(__va); }

  template<typename _Tp>
    inline const _Tp*
    cend(const ::std::valarray<_Tp>& __va)
    { return cxx14::end(__va); }

  template<typename _Container>
    inline typename detail::iterator::__range_rbegin_result<_Container>::type
    rbegin(_Container& __cont)
    { return __cont.rbegin(); }

  template<typename _Container>
    inline typename detail::iterator::__range_const_rbegin_result<_Container>::
      type
    rbegin(const _Container& __cont)
    { return __cont.rbegin(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<_Tp*>
    rbegin(_Tp (&__arr)[_Nm])
    { return reverse_iterator<_Tp*>(__arr + _Nm); }

  template<typename _Container>
    inline typename detail::iterator::__range_rend_result<_Container>::type
    rend(_Container& __cont)
    { return __cont.rend(); }

  template<typename _Container>
    inline typename detail::iterator::__range_const_rend_result<_Container>::
      type
    rend(const _Container& __cont)
    { return __cont.rend(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<_Tp*>
    rend(_Tp (&__arr)[_Nm])
    { return reverse_iterator<_Tp*>(__arr); }

  template<typename _Container>
    inline typename detail::iterator::__range_const_rbegin_result<_Container>::
      type
    crbegin(const _Container& __cont)
    { return __cont.rbegin(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<const _Tp*>
    crbegin(const _Tp (&__arr)[_Nm])
    { return reverse_iterator<const _Tp*>(__arr + _Nm); }

  template<typename _Container>
    inline typename detail::iterator::__range_const_rend_result<_Container>::
      type
    crend(const _Container& __cont)
    { return __cont.rend(); }

  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<const _Tp*>
    crend(const _Tp (&__arr)[_Nm])
    { return reverse_iterator<const _Tp*>(__arr); }

}

#endif
