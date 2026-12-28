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

#ifndef CXX14_CONTAINER_DEQUE_HPP
#define CXX14_CONTAINER_DEQUE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>
#include <iterator>
#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>

#if CXX14_COMPILER_HAS_BUILTIN_IS_TRIVIALLY_DESTRUCTIBLE
# define CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR(_Tp) __is_trivially_destructible(_Tp)
#else
# define CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR(_Tp) __has_trivial_destructor(_Tp)
#endif

namespace cxx14
{

using ::std::size_t;
using ::std::ptrdiff_t;

namespace __deque_detail
{

template <typename _Alloc>
struct __alloc_traits : cxx14::detail::container::allocator_traits<_Alloc>
{
  typedef typename cxx14::detail::container::allocator_traits<_Alloc>::value_type
    value_type;
  typedef value_type&		reference;
  typedef const value_type&	const_reference;

  static bool _S_propagate_on_copy_assign()
  {
    return cxx14::detail::container::allocator_traits<_Alloc>::
      propagate_on_container_copy_assignment::value;
  }

  static bool _S_always_equal()
  {
    return cxx14::detail::container::allocator_traits<_Alloc>::
      is_always_equal::value;
  }

  static void _S_on_copy(_Alloc& __one, const _Alloc& __two)
  { ::cxx14::detail::container::__alloc_on_copy(__one, __two); }
};

template <typename _ForwardIterator, typename _Alloc>
void
_Destroy(_ForwardIterator __first, _ForwardIterator __last, _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  for (; __first != __last; ++__first)
    _Traits::destroy(__alloc, cxx14::addressof(*__first));
}

template <typename _Tp>
struct __has_tag_assign
{
  struct __tag_assign_yes { char _M_pad[2]; };
  struct __tag_assign_no { char _M_pad; };

#if !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER
  template <typename _Up>
  static auto test(int)
    -> decltype(*(_Up *)0 = *(const cxx14::tag<_Up> *)0, __tag_assign_yes());

  template <typename _Up>
  static __tag_assign_no test(...);
#else
  template <typename _Up>
  static __tag_assign_yes
  test(char (*)[sizeof(*(_Up *)0 = *(const cxx14::tag<_Up> *)0)]);

  template <typename _Up>
  static __tag_assign_no test(...);
#endif

  enum { value = sizeof(test<_Tp>(0)) == sizeof(__tag_assign_yes) };
};

template <typename _Alloc, typename _Tp>
void
__construct_tag_impl(_Alloc& __a, _Tp* __p, const cxx14::tag<_Tp>& __x,
                     cxx14::true_type)
{
  cxx14::detail::container::allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp>
void
__construct_tag_impl(_Alloc& __a, _Tp* __p, const cxx14::tag<_Tp>& __x,
                     cxx14::false_type)
{
  cxx14::detail::container::allocator_traits<_Alloc>::construct(__a, __p,
                                                               __x.get());
}

template <typename _Alloc, typename _Tp>
void
__construct_tag(_Alloc& __a, _Tp* __p, const cxx14::tag<_Tp>& __x)
{
  __construct_tag_impl(
      __a, __p, __x,
      cxx14::integral_constant<bool,
          cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

template <typename _Alloc, typename _Tp>
void
__construct_arg(_Alloc& __a, _Tp* __p, const _Tp& __x)
{
  cxx14::detail::container::allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp, typename _Up>
void
__construct_arg(_Alloc& __a, _Up* __p, const cxx14::tag<_Tp>& __x)
{
  __construct_tag(__a, __p, __x);
}

template <typename _Tp>
void
__assign_tag_impl2(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::true_type)
{
  __dst = _Tp(__src);
}

template <typename _Tp>
void
__assign_tag_impl2(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::false_type)
{
  __dst = __src.get();
}

template <typename _Tp>
void
__assign_tag_impl(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::true_type)
{
  __dst = __src;
}

template <typename _Tp>
void
__assign_tag_impl(_Tp& __dst, const cxx14::tag<_Tp>& __src, cxx14::false_type)
{
  __assign_tag_impl2(
      __dst, __src,
      cxx14::integral_constant<bool,
          cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

template <typename _Tp>
void
__assign_arg(_Tp& __dst, const _Tp& __src)
{
  __dst = __src;
}

template <typename _Tp>
void
__assign_arg(_Tp& __dst, const cxx14::tag<_Tp>& __src)
{
  __assign_tag_impl(
      __dst, __src,
      cxx14::integral_constant<bool, __has_tag_assign<_Tp>::value != 0>());
}

template <typename _ForwardIterator>
void
__move_a(_ForwardIterator __first, _ForwardIterator __last,
         _ForwardIterator __result)
{
  for (; __first != __last; ++__first, ++__result)
    __assign_arg(*__result, cxx14::move_if_noexcept(*__first));
}

template <typename _BidirectionalIterator>
void
__move_backward_a(_BidirectionalIterator __first,
                  _BidirectionalIterator __last,
                  _BidirectionalIterator __result)
{
  while (__first != __last)
    {
      --__last;
      --__result;
      __assign_arg(*__result, cxx14::move_if_noexcept(*__last));
    }
}

template <typename _Alloc, typename _Tp>
struct __emplace_ctor0
{
  _Alloc& _M_alloc;
  explicit __emplace_ctor0(_Alloc& __a) : _M_alloc(__a) { }
  void operator()(_Tp* __p) const
  { cxx14::detail::container::allocator_traits<_Alloc>::construct(_M_alloc, __p); }
};
template <typename _Alloc, typename _Tp, typename _A1>
struct __emplace_ctor1
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  __emplace_ctor1(_Alloc& __a, _A1 __a1) : _M_alloc(__a), _M_a1(__a1) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2>
struct __emplace_ctor2
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  _A2 _M_a2;
  __emplace_ctor2(_Alloc& __a, _A1 __a1, _A2 __a2) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3>
struct __emplace_ctor3
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  _A2 _M_a2;
  _A3 _M_a3;
  __emplace_ctor3(_Alloc& __a, _A1 __a1, _A2 __a2, _A3 __a3) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
struct __emplace_ctor4
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  _A2 _M_a2;
  _A3 _M_a3;
  _A4 _M_a4;
  __emplace_ctor4(_Alloc& __a, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct __emplace_ctor5
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  _A2 _M_a2;
  _A3 _M_a3;
  _A4 _M_a4;
  _A5 _M_a5;
  __emplace_ctor5(_Alloc& __a, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct __emplace_ctor6
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  _A2 _M_a2;
  _A3 _M_a3;
  _A4 _M_a4;
  _A5 _M_a5;
  _A6 _M_a6;
  __emplace_ctor6(_Alloc& __a, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct __emplace_ctor7
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  _A2 _M_a2;
  _A3 _M_a3;
  _A4 _M_a4;
  _A5 _M_a5;
  _A6 _M_a6;
  _A7 _M_a7;
  __emplace_ctor7(_Alloc& __a, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7);
  }
};
template <typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct __emplace_ctor8
{
  _Alloc& _M_alloc;
  _A1 _M_a1;
  _A2 _M_a2;
  _A3 _M_a3;
  _A4 _M_a4;
  _A5 _M_a5;
  _A6 _M_a6;
  _A7 _M_a7;
  _A8 _M_a8;
  __emplace_ctor8(_Alloc& __a, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7, _A8 __a8) : _M_alloc(__a), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6), _M_a7(__a7), _M_a8(__a8) { }
  void operator()(_Tp* __p) const
  {
    cxx14::detail::container::allocator_traits<_Alloc>::construct(
        _M_alloc, __p, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7, _M_a8);
  }
};
template <typename _Alloc, typename _Tp>
struct __emplace_ctor_tag
{
  _Alloc& _M_alloc;
  const cxx14::tag<_Tp>& _M_x;
  __emplace_ctor_tag(_Alloc& __a, const cxx14::tag<_Tp>& __x)
  : _M_alloc(__a), _M_x(__x) { }
  void operator()(_Tp* __p) const
  { __construct_tag(_M_alloc, __p, _M_x); }
};

template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_move_a(_InputIterator __first, _InputIterator __last,
                       _ForwardIterator __result, _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  _ForwardIterator __cur = __result;
  try
    {
      for (; __first != __last; ++__first, ++__cur)
        _Traits::construct(__alloc, cxx14::addressof(*__cur), *__first);
      return __cur;
    }
  catch (...)
    {
      __deque_detail::_Destroy(__result, __cur, __alloc);
      throw;
    }
}

template <typename _ForwardIterator, typename _Tp, typename _Alloc>
void
__uninitialized_fill_a(_ForwardIterator __first, _ForwardIterator __last,
                       const _Tp& __x, _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  _ForwardIterator __cur = __first;
  try
    {
      for (; __cur != __last; ++__cur)
        _Traits::construct(__alloc, cxx14::addressof(*__cur), __x);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first, __cur, __alloc);
      throw;
    }
}

template <typename _ForwardIterator, typename _Alloc>
void
__uninitialized_default_a(_ForwardIterator __first, _ForwardIterator __last,
                          _Alloc& __alloc)
{
  typedef cxx14::detail::container::allocator_traits<_Alloc> _Traits;
  _ForwardIterator __cur = __first;
  try
    {
      for (; __cur != __last; ++__cur)
        _Traits::construct(__alloc, cxx14::addressof(*__cur));
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first, __cur, __alloc);
      throw;
    }
}

template <typename _Deque>
struct __shrink_to_fit_aux
{
  static bool
  _S_do_it(_Deque& __c) CXX14_DETAIL_NOEXCEPT
  {
    try
      {
        _Deque __tmp(__c);
        __c.swap(__tmp);
        return true;
      }
    catch(...)
      {
        return false;
      }
  }
};

template <typename _InputIterator, typename _ForwardIterator,
          typename _Tp, typename _Alloc>
void
__uninitialized_move_fill(_InputIterator __first1, _InputIterator __last1,
                          _ForwardIterator __first2, _ForwardIterator __last2,
                          const _Tp& __x, _Alloc& __alloc)
{
  _ForwardIterator __cur = __deque_detail::__uninitialized_move_a(__first1, __last1,
                                                  __first2, __alloc);
  try
    {
      __deque_detail::__uninitialized_fill_a(__cur, __last2, __x, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first2, __cur, __alloc);
      throw;
    }
}

template <typename _ForwardIterator, typename _Tp,
          typename _InputIterator, typename _Alloc>
void
__uninitialized_fill_move(_ForwardIterator __first, _ForwardIterator __last,
                          const _Tp& __x, _InputIterator __first2,
                          _InputIterator __last2, _Alloc& __alloc)
{
  __deque_detail::__uninitialized_fill_a(__first, __last, __x, __alloc);
  try
    {
      __deque_detail::__uninitialized_move_a(__first2, __last2, __last, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__first, __last, __alloc);
      throw;
    }
}

template <typename _InputIterator1, typename _InputIterator2,
          typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_move_copy(_InputIterator1 __first1, _InputIterator1 __last1,
                          _InputIterator2 __first2, _InputIterator2 __last2,
                          _ForwardIterator __result, _Alloc& __alloc)
{
  _ForwardIterator __cur = __deque_detail::__uninitialized_move_a(__first1, __last1,
                                                  __result, __alloc);
  try
    {
      return cxx14::detail::container::__uninitialized_copy_a(__first2, __last2,
                                                             __cur, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__result, __cur, __alloc);
      throw;
    }
}

template <typename _InputIterator1, typename _InputIterator2,
          typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_copy_move(_InputIterator1 __first1, _InputIterator1 __last1,
                          _InputIterator2 __first2, _InputIterator2 __last2,
                          _ForwardIterator __result, _Alloc& __alloc)
{
  _ForwardIterator __cur = __result;
  try
    {
      __cur = cxx14::detail::container::__uninitialized_copy_a(__first1, __last1,
                                                               __cur, __alloc);
      return __deque_detail::__uninitialized_move_a(__first2, __last2, __cur, __alloc);
    }
  catch (...)
    {
      __deque_detail::_Destroy(__result, __cur, __alloc);
      throw;
    }
}

template <typename _Tag>
struct __tag_map
{
  typedef _Tag type;
};
template <> struct __tag_map< ::std::input_iterator_tag>
{ typedef cxx14::input_iterator_tag type; };
template <> struct __tag_map< ::std::forward_iterator_tag>
{ typedef cxx14::forward_iterator_tag type; };
template <> struct __tag_map< ::std::bidirectional_iterator_tag>
{ typedef cxx14::bidirectional_iterator_tag type; };
template <> struct __tag_map< ::std::random_access_iterator_tag>
{ typedef cxx14::random_access_iterator_tag type; };

template <typename _Tag>
inline typename __tag_map<_Tag>::type
__to_tag(_Tag)
{ return typename __tag_map<_Tag>::type(); }

template <typename _It>
typename cxx14::iterator_traits<_It>::difference_type
__do_distance(_It __first, _It __last, cxx14::input_iterator_tag)
{
  typename cxx14::iterator_traits<_It>::difference_type __n = 0;
  for (; __first != __last; ++__first)
    ++__n;
  return __n;
}

template <typename _It>
typename cxx14::iterator_traits<_It>::difference_type
__do_distance(_It __first, _It __last, cxx14::random_access_iterator_tag)
{ return __last - __first; }

template <typename _It>
typename cxx14::iterator_traits<_It>::difference_type
__distance(_It __first, _It __last)
{
  typedef typename cxx14::iterator_traits<_It>::iterator_category _Cat;
  return __do_distance(__first, __last, __to_tag(_Cat()));
}

template <typename _It, typename _Dist>
void
__do_advance(_It& __i, _Dist __n, cxx14::input_iterator_tag)
{
  for (; __n > 0; --__n)
    ++__i;
}

template <typename _It, typename _Dist>
void
__do_advance(_It& __i, _Dist __n, cxx14::bidirectional_iterator_tag)
{
  if (__n >= 0)
    for (; __n > 0; --__n)
      ++__i;
  else
    for (; __n < 0; ++__n)
      --__i;
}

template <typename _It, typename _Dist>
void
__do_advance(_It& __i, _Dist __n, cxx14::random_access_iterator_tag)
{ __i += __n; }

template <typename _It, typename _Dist>
void
__advance(_It& __i, _Dist __n)
{
  typedef typename cxx14::iterator_traits<_It>::iterator_category _Cat;
  __do_advance(__i, __n, __to_tag(_Cat()));
}

inline void
__out_of_range_check(const char*, ::std::size_t, ::std::size_t)
{
  ::cxx14::detail::container::__throw_out_of_range(
      "deque::_M_range_check: index out of range");
}

template <typename _Alloc>
void
__alloc_on_swap(_Alloc& __one, _Alloc& __two)
{
  ::cxx14::detail::container::__alloc_on_swap(__one, __two);
}

}

   inline size_t
  __deque_buf_size(size_t __size)
  { return (__size < 512
	    ? size_t(512 / __size) : size_t(1)); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    struct _Deque_iterator
    {
      typedef _Deque_iterator<_Tp, _Tp&, _Tp*>             iterator;
      typedef _Deque_iterator<_Tp, const _Tp&, const _Tp*> const_iterator;
      typedef _Tp*                                         _Elt_pointer;
      typedef _Tp**                                        _Map_pointer;

      static size_t _S_buffer_size() 
      { return __deque_buf_size(sizeof(_Tp)); }

      typedef cxx14::random_access_iterator_tag iterator_category;
      typedef _Tp                             value_type;
      typedef _Ptr                            pointer;
      typedef _Ref                            reference;
      typedef size_t                          size_type;
      typedef ptrdiff_t                       difference_type;
      typedef _Deque_iterator                 _Self;

      _Elt_pointer _M_cur;
      _Elt_pointer _M_first;
      _Elt_pointer _M_last;
      _Map_pointer _M_node;

      _Deque_iterator(_Elt_pointer __x, _Map_pointer __y) 
      : _M_cur(__x), _M_first(*__y),
        _M_last(*__y + _S_buffer_size()), _M_node(__y) { }

      _Deque_iterator() 
      : _M_cur(), _M_first(), _M_last(), _M_node() { }

      template<typename _P>
      _Deque_iterator(const _Deque_iterator<_Tp, _Tp&, _P>& __x) 
      : _M_cur(__x._M_cur), _M_first(__x._M_first),
        _M_last(__x._M_last), _M_node(__x._M_node) { }

      _Deque_iterator(const _Deque_iterator& __x) 
      : _M_cur(__x._M_cur), _M_first(__x._M_first),
        _M_last(__x._M_last), _M_node(__x._M_node) { }

      _Deque_iterator&
      operator=(const _Deque_iterator& __x)
      {
	_M_cur = __x._M_cur;
	_M_first = __x._M_first;
	_M_last = __x._M_last;
	_M_node = __x._M_node;
	return *this;
      }

      iterator
      _M_const_cast() const 
      { return iterator(_M_cur, _M_node); }

      reference
      operator*() const 
      { return *_M_cur; }

      pointer
      operator->() const 
      { return _M_cur; }

      _Self&
      operator++() 
      {
	++_M_cur;
	if (_M_cur == _M_last)
	  {
	    _M_set_node(_M_node + 1);
	    _M_cur = _M_first;
	  }
	return *this;
      }

      _Self
      operator++(int) 
      {
	_Self __tmp = *this;
	++*this;
	return __tmp;
      }

      _Self&
      operator--() 
      {
	if (_M_cur == _M_first)
	  {
	    _M_set_node(_M_node - 1);
	    _M_cur = _M_last;
	  }
	--_M_cur;
	return *this;
      }

      _Self
      operator--(int) 
      {
	_Self __tmp = *this;
	--*this;
	return __tmp;
      }

      _Self&
      operator+=(difference_type __n) 
      {
	const difference_type __offset = __n + (_M_cur - _M_first);
	if (__offset >= 0 && __offset < difference_type(_S_buffer_size()))
	  _M_cur += __n;
	else
	  {
	    const difference_type __node_offset =
	      __offset > 0 ? __offset / difference_type(_S_buffer_size())
	                   : -difference_type((-__offset - 1)
					      / _S_buffer_size()) - 1;
	    _M_set_node(_M_node + __node_offset);
	    _M_cur = _M_first + (__offset - __node_offset
				 * difference_type(_S_buffer_size()));
	  }
	return *this;
      }

      _Self
      operator+(difference_type __n) const 
      {
	_Self __tmp = *this;
	return __tmp += __n;
      }

      _Self&
      operator-=(difference_type __n) 
      { return *this += -__n; }

      _Self
      operator-(difference_type __n) const 
      {
	_Self __tmp = *this;
	return __tmp -= __n;
      }

      reference
      operator[](difference_type __n) const 
      { return *(*this + __n); }

      void
      _M_set_node(_Map_pointer __new_node) 
      {
	_M_node = __new_node;
	_M_first = *__new_node;
	_M_last = _M_first + difference_type(_S_buffer_size());
      }
    };

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator==(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return __x._M_cur == __y._M_cur; }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator==(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return __x._M_cur == __y._M_cur; }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator!=(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return !(__x == __y); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator!=(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return !(__x == __y); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator<(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	      const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return (__x._M_node == __y._M_node) ? (__x._M_cur < __y._M_cur)
                                          : (__x._M_node < __y._M_node); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator<(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	      const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return (__x._M_node == __y._M_node) ? (__x._M_cur < __y._M_cur)
	                                  : (__x._M_node < __y._M_node); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator>(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	      const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return __y < __x; }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator>(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	      const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return __y < __x; }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator<=(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return !(__y < __x); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator<=(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return !(__y < __x); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline bool
    operator>=(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	       const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    { return !(__x < __y); }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline bool
    operator>=(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	       const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    { return !(__x < __y); }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline typename _Deque_iterator<_Tp, _Ref, _Ptr>::difference_type
    operator-(const _Deque_iterator<_Tp, _Ref, _Ptr>& __x,
	      const _Deque_iterator<_Tp, _Ref, _Ptr>& __y) 
    {
      return typename _Deque_iterator<_Tp, _Ref, _Ptr>::difference_type
	(_Deque_iterator<_Tp, _Ref, _Ptr>::_S_buffer_size())
	* (__x._M_node - __y._M_node - 1) + (__x._M_cur - __x._M_first)
	+ (__y._M_last - __y._M_cur);
    }

  template<typename _Tp, typename _RefL, typename _PtrL,
	   typename _RefR, typename _PtrR>
    inline typename _Deque_iterator<_Tp, _RefL, _PtrL>::difference_type
    operator-(const _Deque_iterator<_Tp, _RefL, _PtrL>& __x,
	      const _Deque_iterator<_Tp, _RefR, _PtrR>& __y) 
    {
      return typename _Deque_iterator<_Tp, _RefL, _PtrL>::difference_type
	(_Deque_iterator<_Tp, _RefL, _PtrL>::_S_buffer_size())
	* (__x._M_node - __y._M_node - 1) + (__x._M_cur - __x._M_first)
	+ (__y._M_last - __y._M_cur);
    }

  template<typename _Tp, typename _Ref, typename _Ptr>
    inline _Deque_iterator<_Tp, _Ref, _Ptr>
    operator+(ptrdiff_t __n, const _Deque_iterator<_Tp, _Ref, _Ptr>& __x)
    
    { return __x + __n; }

  template<typename _Tp>
    void
    fill(const _Deque_iterator<_Tp, _Tp&, _Tp*>&,
	 const _Deque_iterator<_Tp, _Tp&, _Tp*>&, const _Tp&);

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy(_Deque_iterator<_Tp, const _Tp&, const _Tp*>,
	 _Deque_iterator<_Tp, const _Tp&, const _Tp*>,
	 _Deque_iterator<_Tp, _Tp&, _Tp*>);

  template<typename _Tp>
    inline _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy(_Deque_iterator<_Tp, _Tp&, _Tp*> __first,
	 _Deque_iterator<_Tp, _Tp&, _Tp*> __last,
	 _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    { return cxx14::copy(_Deque_iterator<_Tp, const _Tp&, const _Tp*>(__first),
		       _Deque_iterator<_Tp, const _Tp&, const _Tp*>(__last),
		       __result); }

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy_backward(_Deque_iterator<_Tp, const _Tp&, const _Tp*>,
		  _Deque_iterator<_Tp, const _Tp&, const _Tp*>,
		  _Deque_iterator<_Tp, _Tp&, _Tp*>);

  template<typename _Tp>
    inline _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy_backward(_Deque_iterator<_Tp, _Tp&, _Tp*> __first,
		  _Deque_iterator<_Tp, _Tp&, _Tp*> __last,
		  _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    { return cxx14::copy_backward(_Deque_iterator<_Tp,
				const _Tp&, const _Tp*>(__first),
				_Deque_iterator<_Tp,
				const _Tp&, const _Tp*>(__last),
				__result); }

  template<typename _Tp, typename _Alloc>
    class _Deque_base
    {
    protected:
      typedef typename cxx14::detail::container::__alloc_rebind<_Alloc, _Tp>::type _Tp_alloc_type;
      typedef __deque_detail::__alloc_traits<_Tp_alloc_type>	 _Alloc_traits;

      typedef _Tp*					_Ptr;
      typedef const _Tp*				_Ptr_const;

      typedef typename cxx14::detail::container::__alloc_rebind<_Tp_alloc_type, _Ptr>::type
	_Map_alloc_type;
      typedef __deque_detail::__alloc_traits<_Map_alloc_type> _Map_alloc_traits;

    public:
      typedef _Alloc                  allocator_type;
      typedef typename _Alloc_traits::size_type size_type;

      allocator_type
      get_allocator() const 
      { return allocator_type(_M_get_Tp_allocator()); }

      typedef _Deque_iterator<_Tp, _Tp&, _Ptr>          iterator;
      typedef _Deque_iterator<_Tp, const _Tp&, _Ptr_const>   const_iterator;

      _Deque_base()
      : _M_impl()
      { _M_initialize_map(0); }

      _Deque_base(size_t __num_elements)
      : _M_impl()
      { _M_initialize_map(__num_elements); }

      _Deque_base(const allocator_type& __a, size_t __num_elements)
      : _M_impl(__a)
      { _M_initialize_map(__num_elements); }

      _Deque_base(const allocator_type& __a)
      : _M_impl(__a)
      {  }

      ~_Deque_base() ;

    protected:
      typedef typename iterator::_Map_pointer _Map_pointer;

      struct _Deque_impl
      : public _Tp_alloc_type
      {
	_Map_pointer _M_map;
	size_t _M_map_size;
	iterator _M_start;
	iterator _M_finish;

	_Deque_impl()
	: _Tp_alloc_type(), _M_map(), _M_map_size(0),
	  _M_start(), _M_finish()
	{ }

	_Deque_impl(const _Tp_alloc_type& __a) 
	: _Tp_alloc_type(__a), _M_map(), _M_map_size(0),
	  _M_start(), _M_finish()
	{ }

		void _M_swap_data(_Deque_impl& __x)
	{
	  ::std::swap(this->_M_start, __x._M_start);
	  ::std::swap(this->_M_finish, __x._M_finish);
	  ::std::swap(this->_M_map, __x._M_map);
	  ::std::swap(this->_M_map_size, __x._M_map_size);
	}
      };

      _Tp_alloc_type&
      _M_get_Tp_allocator() 
      { return *static_cast<_Tp_alloc_type*>(&this->_M_impl); }

      const _Tp_alloc_type&
      _M_get_Tp_allocator() const 
      { return *static_cast<const _Tp_alloc_type*>(&this->_M_impl); }

      _Map_alloc_type
      _M_get_map_allocator() const 
      { return _Map_alloc_type(_M_get_Tp_allocator()); }

      _Ptr
      _M_allocate_node()
      { 
	typedef __deque_detail::__alloc_traits<_Tp_alloc_type> _Traits;
	return _Traits::allocate(_M_impl, __deque_buf_size(sizeof(_Tp)));
      }

      void
      _M_deallocate_node(_Ptr __p) 
      {
	typedef __deque_detail::__alloc_traits<_Tp_alloc_type> _Traits;
	_Traits::deallocate(_M_impl, __p, __deque_buf_size(sizeof(_Tp)));
      }

      _Map_pointer
      _M_allocate_map(size_t __n)
      {
	_Map_alloc_type __map_alloc = _M_get_map_allocator();
	return _Map_alloc_traits::allocate(__map_alloc, __n);
      }

      void
      _M_deallocate_map(_Map_pointer __p, size_t __n) 
      {
	_Map_alloc_type __map_alloc = _M_get_map_allocator();
	_Map_alloc_traits::deallocate(__map_alloc, __p, __n);
      }

    protected:
      void _M_initialize_map(size_t);
      void _M_create_nodes(_Map_pointer __nstart, _Map_pointer __nfinish);
      void _M_destroy_nodes(_Map_pointer __nstart,
			    _Map_pointer __nfinish) ;
      enum { _S_initial_map_size = 8 };

      _Deque_impl _M_impl;

    };

  template<typename _Tp, typename _Alloc>
    _Deque_base<_Tp, _Alloc>::
    ~_Deque_base() 
    {
      if (this->_M_impl._M_map)
	{
	  _M_destroy_nodes(this->_M_impl._M_start._M_node,
			   this->_M_impl._M_finish._M_node + 1);
	  _M_deallocate_map(this->_M_impl._M_map, this->_M_impl._M_map_size);
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    _Deque_base<_Tp, _Alloc>::
    _M_initialize_map(size_t __num_elements)
    {
      const size_t __num_nodes = (__num_elements/ __deque_buf_size(sizeof(_Tp))
				  + 1);

      this->_M_impl._M_map_size = (cxx14::max)((size_t) _S_initial_map_size,
					   size_t(__num_nodes + 2));
      this->_M_impl._M_map = _M_allocate_map(this->_M_impl._M_map_size);

      _Map_pointer __nstart = (this->_M_impl._M_map
			       + (this->_M_impl._M_map_size - __num_nodes) / 2);
      _Map_pointer __nfinish = __nstart + __num_nodes;

      try
	{ _M_create_nodes(__nstart, __nfinish); }
      catch(...)
	{
	  _M_deallocate_map(this->_M_impl._M_map, this->_M_impl._M_map_size);
	  this->_M_impl._M_map = _Map_pointer();
	  this->_M_impl._M_map_size = 0;
	  throw;
	}

      this->_M_impl._M_start._M_set_node(__nstart);
      this->_M_impl._M_finish._M_set_node(__nfinish - 1);
      this->_M_impl._M_start._M_cur = _M_impl._M_start._M_first;
      this->_M_impl._M_finish._M_cur = (this->_M_impl._M_finish._M_first
					+ __num_elements
					% __deque_buf_size(sizeof(_Tp)));
    }

  template<typename _Tp, typename _Alloc>
    void
    _Deque_base<_Tp, _Alloc>::
    _M_create_nodes(_Map_pointer __nstart, _Map_pointer __nfinish)
    {
      _Map_pointer __cur;
      try
	{
	  for (__cur = __nstart; __cur < __nfinish; ++__cur)
	    *__cur = this->_M_allocate_node();
	}
      catch(...)
	{
	  _M_destroy_nodes(__nstart, __cur);
	  throw;
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    _Deque_base<_Tp, _Alloc>::
    _M_destroy_nodes(_Map_pointer __nstart,
		     _Map_pointer __nfinish) 
    {
      for (_Map_pointer __n = __nstart; __n < __nfinish; ++__n)
	_M_deallocate_node(*__n);
    }

  template<typename _Tp, typename _Alloc = cxx14::detail::container::allocator<_Tp> >
    class deque : protected _Deque_base<_Tp, _Alloc>
    {
      typedef typename _Alloc::value_type        _Alloc_value_type;

      typedef _Deque_base<_Tp, _Alloc>			_Base;
      typedef typename _Base::_Tp_alloc_type		_Tp_alloc_type;
      typedef typename _Base::_Alloc_traits		_Alloc_traits;
      typedef typename _Base::_Map_pointer		_Map_pointer;

    public:
      typedef _Tp                                        value_type;
      typedef typename _Alloc_traits::pointer            pointer;
      typedef typename _Alloc_traits::const_pointer      const_pointer;
      typedef typename _Alloc_traits::reference          reference;
      typedef typename _Alloc_traits::const_reference    const_reference;
      typedef typename _Base::iterator                   iterator;
      typedef typename _Base::const_iterator             const_iterator;
      typedef cxx14::reverse_iterator<const_iterator>      const_reverse_iterator;
      typedef cxx14::reverse_iterator<iterator>            reverse_iterator;
      typedef size_t                             size_type;
      typedef ptrdiff_t                          difference_type;
      typedef _Alloc                             allocator_type;

    protected:
      static size_t _S_buffer_size() 
      { return __deque_buf_size(sizeof(_Tp)); }

      using _Base::_M_initialize_map;
      using _Base::_M_create_nodes;
      using _Base::_M_destroy_nodes;
      using _Base::_M_allocate_node;
      using _Base::_M_deallocate_node;
      using _Base::_M_allocate_map;
      using _Base::_M_deallocate_map;
      using _Base::_M_get_Tp_allocator;

      using _Base::_M_impl;

    public:
      deque() : _Base() { }

      explicit
      deque(const allocator_type& __a)
      : _Base(__a, 0) { }

      explicit
      deque(size_type __n, const allocator_type& __a = allocator_type())
      : _Base(__a, __n)
      { _M_default_initialize(); }

      deque(size_type __n, const value_type& __value,
	    const allocator_type& __a = allocator_type())
      : _Base(__a, __n)
      { _M_fill_initialize(__value); }

      deque(const deque& __x)
      : _Base(_Alloc_traits::select_on_container_copy_construction(__x._M_get_Tp_allocator()),
	      __x.size())
      { cxx14::detail::container::__uninitialized_copy_a(__x.begin(), __x.end(), 
				    this->_M_impl._M_start,
				    _M_get_Tp_allocator()); }

      deque(const deque& __x, const allocator_type& __a)
      : _Base(__a, __x.size())
      { cxx14::detail::container::__uninitialized_copy_a(__x.begin(), __x.end(),
				    this->_M_impl._M_start,
				    _M_get_Tp_allocator()); }

      template<typename _InputIterator>
        deque(_InputIterator __first, _InputIterator __last,
	      const allocator_type& __a = allocator_type())
	: _Base(__a)
        {
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_initialize_dispatch(__first, __last, _Integral());
	}

      ~deque()
      { _M_destroy_data(begin(), end(), _M_get_Tp_allocator()); }

      deque&
      operator=(const deque& __x);

      void
      assign(size_type __n, const value_type& __val)
      { _M_fill_assign(__n, __val); }

      template<typename _InputIterator>
        void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_assign_dispatch(__first, __last, _Integral());
	}

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return _Base::get_allocator(); }

      iterator
      begin() CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_start; }

      const_iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_start; }

      iterator
      end() CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_finish; }

      const_iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_finish; }

      reverse_iterator
      rbegin() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(this->_M_impl._M_finish); }

      const_reverse_iterator
      rbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(this->_M_impl._M_finish); }

      reverse_iterator
      rend() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(this->_M_impl._M_start); }

      const_reverse_iterator
      rend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(this->_M_impl._M_start); }

      size_type
      size() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_finish - this->_M_impl._M_start; }

      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _Alloc_traits::max_size(_M_get_Tp_allocator()); }

      void
      resize(size_type __new_size)
      {
	const size_type __len = size();
	if (__new_size > __len)
	  _M_default_append(__new_size - __len);
	else if (__new_size < __len)
	  _M_erase_at_end(this->_M_impl._M_start
			  + difference_type(__new_size));
      }

      void
      resize(size_type __new_size, const value_type& __x)
      {
	const size_type __len = size();
	if (__new_size > __len)
	  insert(this->_M_impl._M_finish, __new_size - __len, __x);
	else if (__new_size < __len)
	  _M_erase_at_end(this->_M_impl._M_start
			  + difference_type(__new_size));
      }

      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_finish == this->_M_impl._M_start; }

      reference
      operator[](size_type __n) CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_start[difference_type(__n)]; }

      const_reference
      operator[](size_type __n) const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_start[difference_type(__n)]; }

    protected:
      void
      _M_range_check(size_type __n) const
      {
	if (__n >= this->size())
	  __deque_detail::__out_of_range_check("deque::_M_range_check: __n "
				       "(which is %zu)>= this->size() "
				       "(which is %zu)",
				   __n, this->size());
      }

    public:
      reference
      at(size_type __n)
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      const_reference
      at(size_type __n) const
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      reference
      front() CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      const_reference
      front() const CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      reference
      back() CXX14_DETAIL_NOEXCEPT
      {
	iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }

      const_reference
      back() const CXX14_DETAIL_NOEXCEPT
      {
	const_iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }

      deque(const cxx14::tag<deque>& __x)
      : _Base(__x.get()._M_get_Tp_allocator(), 0)
      { this->_M_impl._M_swap_data(__x.get()._M_impl); }

      deque(const cxx14::tag<deque>& __x, const allocator_type& __a)
      : _Base(__a, 0)
      {
	if (this->_M_get_Tp_allocator() == __x.get()._M_get_Tp_allocator())
	  {
	    if (__x.get()._M_impl._M_map)
	      this->_M_impl._M_swap_data(__x.get()._M_impl);
	  }
	else
	  {
	    try
	      {
		for (iterator __i = __x.get().begin();
		     __i != __x.get().end(); ++__i)
		  this->push_back(cxx14::move_if_noexcept(*__i));
	      }
	    catch (...)
	      {
		this->_M_destroy_data(this->begin(), this->end(),
				      this->_M_get_Tp_allocator());
		throw;
	      }
	    __x.get().clear();
	  }
      }

      deque&
      operator=(const cxx14::tag<deque>& __x)
      {
	if (&__x.get() != this)
	  {
	    if (this->_M_get_Tp_allocator()
		== __x.get()._M_get_Tp_allocator())
	      {
		clear();
		this->swap(__x.get());
	      }
	    else
	      {
		clear();
		for (iterator __i = __x.get().begin();
		     __i != __x.get().end(); ++__i)
		  this->push_back(cxx14::move_if_noexcept(*__i));
		__x.get().clear();
	      }
	  }
	return *this;
      }

      const_iterator
      cbegin() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_start; }

      const_iterator
      cend() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_finish; }

      const_reverse_iterator
      crbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(this->_M_impl._M_finish); }

      const_reverse_iterator
      crend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(this->_M_impl._M_start); }

      void
      shrink_to_fit() CXX14_DETAIL_NOEXCEPT
      { _M_shrink_to_fit(); }

      iterator
      insert(const_iterator __position, const cxx14::tag<value_type>& __x)
      { return _M_insert_tag(__position._M_const_cast(), __x); }

      iterator
      insert(iterator __position, const cxx14::tag<value_type>& __x)
      { return _M_insert_tag(__position, __x); }

      iterator
      insert(const_iterator __position, const value_type& __x)
      { return insert(__position._M_const_cast(), __x); }

      iterator
      insert(const_iterator __position, size_type __n, const value_type& __x)
      {
	difference_type __offset = __position - cbegin();
	_M_fill_insert(__position._M_const_cast(), __n, __x);
	return begin() + __offset;
      }

      template<typename _InputIterator>
        iterator
        insert(const_iterator __position, _InputIterator __first,
	       _InputIterator __last)
        {
	  difference_type __offset = __position - cbegin();
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_insert_dispatch(__position._M_const_cast(), __first, __last,
			     _Integral());
	  return begin() + __offset;
	}

      iterator
      erase(const_iterator __position)
      { return _M_erase(__position._M_const_cast()); }

      iterator
      erase(const_iterator __first, const_iterator __last)
      { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

      void
      push_front(const cxx14::tag<value_type>& __x)
      {
	if (this->_M_impl._M_start._M_cur != this->_M_impl._M_start._M_first)
	  {
	    __deque_detail::__construct_tag(this->_M_impl,
					    this->_M_impl._M_start._M_cur - 1,
					    __x);
	    --this->_M_impl._M_start._M_cur;
	  }
	else
	  _M_push_front_aux_ctor(
	      __deque_detail::__emplace_ctor_tag<_Tp_alloc_type, value_type>(
		  this->_M_get_Tp_allocator(), __x));
      }

      void
      push_back(const cxx14::tag<value_type>& __x)
      {
	if (this->_M_impl._M_finish._M_cur
	    != this->_M_impl._M_finish._M_last - 1)
	  {
	    __deque_detail::__construct_tag(this->_M_impl,
					    this->_M_impl._M_finish._M_cur,
					    __x);
	    ++this->_M_impl._M_finish._M_cur;
	  }
	else
	  _M_push_back_aux_ctor(
	      __deque_detail::__emplace_ctor_tag<_Tp_alloc_type, value_type>(
		  this->_M_get_Tp_allocator(), __x));
      }
      void
      emplace_back()
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor0<_Tp_alloc_type, value_type>(this->_M_get_Tp_allocator()));
          }
      }

      void
      emplace_front()
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor0<_Tp_alloc_type, value_type>(this->_M_get_Tp_allocator()));
          }
      }

      iterator
      emplace(const_iterator __position)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(); return begin(); }
        if (__p == end())
          { emplace_back(); return end() - 1; }
        value_type __x = value_type();
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1>
      void
      emplace_back(const _A1& __a1)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor1<_Tp_alloc_type, value_type, const _A1&>(this->_M_get_Tp_allocator(), __a1));
          }
      }

      template<typename _A1>
      void
      emplace_front(const _A1& __a1)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor1<_Tp_alloc_type, value_type, const _A1&>(this->_M_get_Tp_allocator(), __a1));
          }
      }

      template<typename _A1>
      iterator
      emplace(const_iterator __position, const _A1& __a1)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1); return begin(); }
        if (__p == end())
          { emplace_back(__a1); return end() - 1; }
        value_type __x(__a1);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2>
      void
      emplace_back(const _A1& __a1, const _A2& __a2)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor2<_Tp_alloc_type, value_type, const _A1&, const _A2&>(this->_M_get_Tp_allocator(), __a1, __a2));
          }
      }

      template<typename _A1, typename _A2>
      void
      emplace_front(const _A1& __a1, const _A2& __a2)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor2<_Tp_alloc_type, value_type, const _A1&, const _A2&>(this->_M_get_Tp_allocator(), __a1, __a2));
          }
      }

      template<typename _A1, typename _A2>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2); return end() - 1; }
        value_type __x(__a1, __a2);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor3<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3));
          }
      }

      template<typename _A1, typename _A2, typename _A3>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor3<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3));
          }
      }

      template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3); return end() - 1; }
        value_type __x(__a1, __a2, __a3);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor4<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor4<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor5<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor5<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor6<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor6<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor7<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor7<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6, __a7); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor8<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&, const _A8&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor8<_Tp_alloc_type, value_type, const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&, const _A8&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
        return _M_insert_aux_value(__p, __x);
      }


      template<typename _A1>
      void
      emplace_back(_A1& __a1)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor1<_Tp_alloc_type, value_type, _A1&>(this->_M_get_Tp_allocator(), __a1));
          }
      }

      template<typename _A1, typename _A2>
      void
      emplace_back(_A1& __a1, _A2& __a2)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor2<_Tp_alloc_type, value_type, _A1&, _A2&>(this->_M_get_Tp_allocator(), __a1, __a2));
          }
      }

      template<typename _A1, typename _A2, typename _A3>
      void
      emplace_back(_A1& __a1, _A2& __a2, _A3& __a3)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor3<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor4<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor5<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor6<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor7<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
        if (this->_M_impl._M_finish._M_cur
            != this->_M_impl._M_finish._M_last - 1)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_finish._M_cur, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
            ++this->_M_impl._M_finish._M_cur;
          }
        else
          {
            _M_push_back_aux_ctor(__deque_detail::__emplace_ctor8<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
          }
      }

      template<typename _A1>
      void
      emplace_front(_A1& __a1)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor1<_Tp_alloc_type, value_type, _A1&>(this->_M_get_Tp_allocator(), __a1));
          }
      }

      template<typename _A1, typename _A2>
      void
      emplace_front(_A1& __a1, _A2& __a2)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor2<_Tp_alloc_type, value_type, _A1&, _A2&>(this->_M_get_Tp_allocator(), __a1, __a2));
          }
      }

      template<typename _A1, typename _A2, typename _A3>
      void
      emplace_front(_A1& __a1, _A2& __a2, _A3& __a3)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor3<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      void
      emplace_front(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor4<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void
      emplace_front(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor5<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void
      emplace_front(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor6<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void
      emplace_front(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor7<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7));
          }
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void
      emplace_front(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
        if (this->_M_impl._M_start._M_cur
            != this->_M_impl._M_start._M_first)
          {
            _Alloc_traits::construct(this->_M_impl,
                                     this->_M_impl._M_start._M_cur - 1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
            --this->_M_impl._M_start._M_cur;
          }
        else
          {
            _M_push_front_aux_ctor(__deque_detail::__emplace_ctor8<_Tp_alloc_type, value_type, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&>(this->_M_get_Tp_allocator(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
          }
      }

      template<typename _A1>
      iterator
      emplace(const_iterator __position, _A1& __a1)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1); return begin(); }
        if (__p == end())
          { emplace_back(__a1); return end() - 1; }
        value_type __x(__a1);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2>
      iterator
      emplace(const_iterator __position, _A1& __a1, _A2& __a2)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2); return end() - 1; }
        value_type __x(__a1, __a2);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3); return end() - 1; }
        value_type __x(__a1, __a2, __a3);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6, __a7); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
        return _M_insert_aux_value(__p, __x);
      }

      template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
        iterator __p = __position._M_const_cast();
        if (__p == begin())
          { emplace_front(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); return begin(); }
        if (__p == end())
          { emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); return end() - 1; }
        value_type __x(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
        return _M_insert_aux_value(__p, __x);
      }

      void
      push_front(const value_type& __x)
      {
	if (this->_M_impl._M_start._M_cur != this->_M_impl._M_start._M_first)
	  {
	    _Alloc_traits::construct(this->_M_impl,
	                             this->_M_impl._M_start._M_cur - 1,
	                             __x);
	    --this->_M_impl._M_start._M_cur;
	  }
	else
	  _M_push_front_aux(__x);
      }

      void
      push_back(const value_type& __x)
      {
	if (this->_M_impl._M_finish._M_cur
	    != this->_M_impl._M_finish._M_last - 1)
	  {
	    _Alloc_traits::construct(this->_M_impl,
	                             this->_M_impl._M_finish._M_cur, __x);
	    ++this->_M_impl._M_finish._M_cur;
	  }
	else
	  _M_push_back_aux(__x);
      }

      void
      pop_front() CXX14_DETAIL_NOEXCEPT
      {
	if (this->_M_impl._M_start._M_cur
	    != this->_M_impl._M_start._M_last - 1)
	  {
	    _Alloc_traits::destroy(this->_M_impl,
	                           this->_M_impl._M_start._M_cur);
	    ++this->_M_impl._M_start._M_cur;
	  }
	else
	  _M_pop_front_aux();
      }

      void
      pop_back() CXX14_DETAIL_NOEXCEPT
      {
	if (this->_M_impl._M_finish._M_cur
	    != this->_M_impl._M_finish._M_first)
	  {
	    --this->_M_impl._M_finish._M_cur;
	    _Alloc_traits::destroy(this->_M_impl,
	                           this->_M_impl._M_finish._M_cur);
	  }
	else
	  _M_pop_back_aux();
      }

      iterator
      insert(iterator __position, const value_type& __x);

      iterator
      insert(iterator __position, size_type __n, const value_type& __x)
      {
	difference_type __offset = __position - begin();
	_M_fill_insert(__position, __n, __x);
	return begin() + __offset;
      }

      template<typename _InputIterator>
        iterator
        insert(iterator __position, _InputIterator __first,
	       _InputIterator __last)
        {
	  difference_type __offset = __position - begin();
	  typedef typename cxx14::is_integral<_InputIterator> _Integral;
	  _M_insert_dispatch(__position, __first, __last, _Integral());
	  return begin() + __offset;
	}

      iterator
      erase(iterator __position)
      { return _M_erase(__position._M_const_cast()); }

      iterator
      erase(iterator __first, iterator __last)
      { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

      void
      swap(deque& __x) CXX14_DETAIL_NOEXCEPT
      {
	_M_impl._M_swap_data(__x._M_impl);
	__deque_detail::__alloc_on_swap(_M_get_Tp_allocator(),
				  __x._M_get_Tp_allocator());
      }

      void
      clear() CXX14_DETAIL_NOEXCEPT
      { _M_erase_at_end(begin()); }

    protected:
      template<typename _Integer>
        void
        _M_initialize_dispatch(_Integer __n, _Integer __x, true_type)
        {
	  _M_initialize_map(static_cast<size_type>(__n));
	  _M_fill_initialize(__x);
	}

      template<typename _InputIterator>
        void
        _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			       false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_range_initialize(__first, __last, __deque_detail::__to_tag(_IterCategory()));
	}

      template<typename _InputIterator>
        void
        _M_range_initialize(_InputIterator __first, _InputIterator __last,
			    cxx14::input_iterator_tag);

      template<typename _ForwardIterator>
        void
        _M_range_initialize(_ForwardIterator __first, _ForwardIterator __last,
			    cxx14::forward_iterator_tag);
      void
      _M_fill_initialize(const value_type& __value);

      void
      _M_default_initialize();

      void
      _M_replace_map_copy(const deque& __x);

      template<typename _Integer>
        void
        _M_assign_dispatch(_Integer __n, _Integer __val, true_type)
        { _M_fill_assign(__n, __val); }

      template<typename _InputIterator>
        void
        _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			   false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_assign_aux(__first, __last, __deque_detail::__to_tag(_IterCategory()));
	}

      template<typename _InputIterator>
        void
        _M_assign_aux(_InputIterator __first, _InputIterator __last,
		      cxx14::input_iterator_tag);

      template<typename _ForwardIterator>
        void
        _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		      cxx14::forward_iterator_tag)
        {
	  const size_type __len = __deque_detail::__distance(__first, __last);
	  if (__len > size())
	    {
	      _ForwardIterator __mid = __first;
	      __deque_detail::__advance(__mid, size());
	      cxx14::copy(__first, __mid, begin());
	      insert(end(), __mid, __last);
	    }
	  else
	    _M_erase_at_end(cxx14::copy(__first, __last, begin()));
	}

      void
      _M_fill_assign(size_type __n, const value_type& __val)
      {
	if (__n > size())
	  {
	    cxx14::fill(begin(), end(), __val);
	    insert(end(), __n - size(), __val);
	  }
	else
	  {
	    _M_erase_at_end(begin() + difference_type(__n));
	    cxx14::fill(begin(), end(), __val);
	  }
      }

      void _M_push_back_aux(const value_type&);

      void _M_push_front_aux(const value_type&);

      template <typename _Ctor>
      void _M_push_back_aux_ctor(const _Ctor& __ctor);

      template <typename _Ctor>
      void _M_push_front_aux_ctor(const _Ctor& __ctor);

      void _M_pop_back_aux();

      void _M_pop_front_aux();
      template<typename _Integer>
        void
        _M_insert_dispatch(iterator __pos,
			   _Integer __n, _Integer __x, true_type)
        { _M_fill_insert(__pos, __n, __x); }

      template<typename _InputIterator>
        void
        _M_insert_dispatch(iterator __pos,
			   _InputIterator __first, _InputIterator __last,
			   false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
          _M_range_insert_aux(__pos, __first, __last, __deque_detail::__to_tag(_IterCategory()));
	}

      template<typename _InputIterator>
        void
        _M_range_insert_aux(iterator __pos, _InputIterator __first,
			    _InputIterator __last, cxx14::input_iterator_tag);

      template<typename _ForwardIterator>
        void
        _M_range_insert_aux(iterator __pos, _ForwardIterator __first,
			    _ForwardIterator __last, cxx14::forward_iterator_tag);

      void
      _M_fill_insert(iterator __pos, size_type __n, const value_type& __x);

      iterator
      _M_insert_aux(iterator __pos, const value_type& __x);

      iterator
      _M_insert_aux_value(iterator __pos, value_type& __x);

      iterator
      _M_insert_tag(iterator __pos, const cxx14::tag<value_type>& __x);

      iterator
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::true_type);

      iterator
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::false_type);

      void
      _M_insert_aux(iterator __pos, size_type __n, const value_type& __x);

      template<typename _ForwardIterator>
        void
        _M_insert_aux(iterator __pos,
		      _ForwardIterator __first, _ForwardIterator __last,
		      size_type __n);

      void
      _M_destroy_data_aux(iterator __first, iterator __last);

      template<typename _Alloc1>
        void
        _M_destroy_data(iterator __first, iterator __last, const _Alloc1&)
        { _M_destroy_data_aux(__first, __last); }

      void
      _M_destroy_data(iterator __first, iterator __last,
		      const cxx14::detail::container::allocator<_Tp>&)
      {
	if (!CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR(value_type))
	  _M_destroy_data_aux(__first, __last);
      }

      void
      _M_erase_at_begin(iterator __pos)
      {
	_M_destroy_data(begin(), __pos, _M_get_Tp_allocator());
	_M_destroy_nodes(this->_M_impl._M_start._M_node, __pos._M_node);
	this->_M_impl._M_start = __pos;
      }

      void
      _M_erase_at_end(iterator __pos)
      {
	_M_destroy_data(__pos, end(), _M_get_Tp_allocator());
	_M_destroy_nodes(__pos._M_node + 1,
			 this->_M_impl._M_finish._M_node + 1);
	this->_M_impl._M_finish = __pos;
      }

      iterator
      _M_erase(iterator __pos);

      iterator
      _M_erase(iterator __first, iterator __last);

      iterator
      _M_reserve_elements_at_front(size_type __n)
      {
	const size_type __vacancies = this->_M_impl._M_start._M_cur
	                              - this->_M_impl._M_start._M_first;
	if (__n > __vacancies)
	  _M_new_elements_at_front(__n - __vacancies);
	return this->_M_impl._M_start - difference_type(__n);
      }

      iterator
      _M_reserve_elements_at_back(size_type __n)
      {
	const size_type __vacancies = (this->_M_impl._M_finish._M_last
				       - this->_M_impl._M_finish._M_cur) - 1;
	if (__n > __vacancies)
	  _M_new_elements_at_back(__n - __vacancies);
	return this->_M_impl._M_finish + difference_type(__n);
      }

      void
      _M_new_elements_at_front(size_type __new_elements);

      void
      _M_new_elements_at_back(size_type __new_elements);
      void
      _M_reserve_map_at_back(size_type __nodes_to_add = 1)
      {
	if (__nodes_to_add + 1 > this->_M_impl._M_map_size
	    - (this->_M_impl._M_finish._M_node - this->_M_impl._M_map))
	  _M_reallocate_map(__nodes_to_add, false);
      }

      void
      _M_reserve_map_at_front(size_type __nodes_to_add = 1)
      {
	if (__nodes_to_add > size_type(this->_M_impl._M_start._M_node
				       - this->_M_impl._M_map))
	  _M_reallocate_map(__nodes_to_add, true);
      }

      void
      _M_reallocate_map(size_type __nodes_to_add, bool __add_at_front);
      void
      _M_default_append(size_type __n);

      bool
      _M_shrink_to_fit();

    };

#undef CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR

  template<typename _Tp, typename _Alloc>
    inline bool
    operator==(const deque<_Tp, _Alloc>& __x,
                         const deque<_Tp, _Alloc>& __y)
    { return __x.size() == __y.size()
             && cxx14::equal(__x.begin(), __x.end(), __y.begin()); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator<(const deque<_Tp, _Alloc>& __x,
	      const deque<_Tp, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					  __y.begin(), __y.end()); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator!=(const deque<_Tp, _Alloc>& __x,
	       const deque<_Tp, _Alloc>& __y)
    { return !(__x == __y); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator>(const deque<_Tp, _Alloc>& __x,
	      const deque<_Tp, _Alloc>& __y)
    { return __y < __x; }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator<=(const deque<_Tp, _Alloc>& __x,
	       const deque<_Tp, _Alloc>& __y)
    { return !(__y < __x); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator>=(const deque<_Tp, _Alloc>& __x,
	       const deque<_Tp, _Alloc>& __y)
    { return !(__x < __y); }

  template<typename _Tp, typename _Alloc>
    inline void
    swap(deque<_Tp,_Alloc>& __x, deque<_Tp,_Alloc>& __y)
    
    { __x.swap(__y); }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_replace_map_copy(const deque& __x)
    {
      deque __newobj(__x, __x.get_allocator());
      this->_M_erase_at_end(this->_M_impl._M_start);
      _M_deallocate_node(*this->begin()._M_node);
      _M_deallocate_map(this->_M_impl._M_map, this->_M_impl._M_map_size);
      this->_M_impl._M_map = _Map_pointer();
      this->_M_impl._M_map_size = 0;
      _Alloc_traits::_S_on_copy(_M_get_Tp_allocator(),
				__x._M_get_Tp_allocator());
      this->_M_impl._M_swap_data(__newobj._M_impl);
    }

  template <typename _Tp, typename _Alloc>
    deque<_Tp, _Alloc>&
    deque<_Tp, _Alloc>::
    operator=(const deque& __x)
    {
      if (&__x != this)
	{
	  if (_Alloc_traits::_S_propagate_on_copy_assign())
	    {
	      if (!_Alloc_traits::_S_always_equal()
		  && _M_get_Tp_allocator() != __x._M_get_Tp_allocator())
		{
		  _M_replace_map_copy(__x);
		  return *this;
		}
	      _Alloc_traits::_S_on_copy(_M_get_Tp_allocator(),
					__x._M_get_Tp_allocator());
	    }
	  const size_type __len = size();
	  if (__len >= __x.size())
	    _M_erase_at_end(cxx14::copy(__x.begin(), __x.end(),
				      this->_M_impl._M_start));
	  else
	    {
	      const_iterator __mid = __x.begin() + difference_type(__len);
	      cxx14::copy(__x.begin(), __mid, this->_M_impl._M_start);
	      insert(this->_M_impl._M_finish, __mid, __x.end());
	    }
	}
      return *this;
    }

  template <typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
    deque<_Tp, _Alloc>::
    insert(iterator __position, const value_type& __x)
    {
      if (__position._M_cur == this->_M_impl._M_start._M_cur)
	{
	  push_front(__x);
	  return this->_M_impl._M_start;
	}
      else if (__position._M_cur == this->_M_impl._M_finish._M_cur)
	{
	  push_back(__x);
	  iterator __tmp = this->_M_impl._M_finish;
	  --__tmp;
	  return __tmp;
	}
      else
	return _M_insert_aux(__position._M_const_cast(), __x);
   }

  template <typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
    deque<_Tp, _Alloc>::
    _M_erase(iterator __position)
    {
      iterator __next = __position;
      ++__next;
      const difference_type __index = __position - begin();
      if (static_cast<size_type>(__index) < (size() >> 1))
	{
	  if (__position != begin())
	    __deque_detail::__move_backward_a(begin(), __position, __next);
	  pop_front();
	}
      else
	{
	  if (__next != end())
	    __deque_detail::__move_a(__next, end(), __position);
	  pop_back();
	}
      return begin() + __index;
    }

  template <typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
    deque<_Tp, _Alloc>::
    _M_erase(iterator __first, iterator __last)
    {
      if (__first == __last)
	return __first;
      else if (__first == begin() && __last == end())
	{
	  clear();
	  return end();
	}
      else
	{
	  const difference_type __n = __last - __first;
	  const difference_type __elems_before = __first - begin();
	  if (static_cast<size_type>(__elems_before) <= (size() - __n) / 2)
	    {
	      if (__first != begin())
		__deque_detail::__move_backward_a(begin(), __first, __last);
	      _M_erase_at_begin(begin() + __n);
	    }
	  else
	    {
	      if (__last != end())
		__deque_detail::__move_a(__last, end(), __first);
	      _M_erase_at_end(end() - __n);
	    }
	  return begin() + __elems_before;
	}
    }

  template <typename _Tp, class _Alloc>
    template <typename _InputIterator>
      void
      deque<_Tp, _Alloc>::
      _M_assign_aux(_InputIterator __first, _InputIterator __last,
		    cxx14::input_iterator_tag)
      {
        iterator __cur = begin();
        for (; __first != __last && __cur != end(); ++__cur, ++__first)
          *__cur = *__first;
        if (__first == __last)
          _M_erase_at_end(__cur);
        else
          insert(end(), __first, __last);
      }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_fill_insert(iterator __pos, size_type __n, const value_type& __x)
    {
      if (__pos._M_cur == this->_M_impl._M_start._M_cur)
	{
	  iterator __new_start = _M_reserve_elements_at_front(__n);
	  try
	    {
	      __deque_detail::__uninitialized_fill_a(__new_start, this->_M_impl._M_start,
					  __x, _M_get_Tp_allocator());
	      this->_M_impl._M_start = __new_start;
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(__new_start._M_node,
			       this->_M_impl._M_start._M_node);
	      throw;
	    }
	}
      else if (__pos._M_cur == this->_M_impl._M_finish._M_cur)
	{
	  iterator __new_finish = _M_reserve_elements_at_back(__n);
	  try
	    {
	      __deque_detail::__uninitialized_fill_a(this->_M_impl._M_finish,
					  __new_finish, __x,
					  _M_get_Tp_allocator());
	      this->_M_impl._M_finish = __new_finish;
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
	      throw;
	    }
	}
      else
        _M_insert_aux(__pos, __n, __x);
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_default_initialize()
    {
      _Map_pointer __cur;
      try
        {
          for (__cur = this->_M_impl._M_start._M_node;
	       __cur < this->_M_impl._M_finish._M_node;
	       ++__cur)
            __deque_detail::__uninitialized_default_a(*__cur, *__cur + _S_buffer_size(),
					   _M_get_Tp_allocator());
          __deque_detail::__uninitialized_default_a(this->_M_impl._M_finish._M_first,
					 this->_M_impl._M_finish._M_cur,
					 _M_get_Tp_allocator());
        }
      catch(...)
        {
          __deque_detail::_Destroy(this->_M_impl._M_start, iterator(*__cur, __cur),
			_M_get_Tp_allocator());
          throw;
        }
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_default_append(size_type __n)
    {
      if (__n)
	{
	  iterator __new_finish = _M_reserve_elements_at_back(__n);
	  try
	    {
	      __deque_detail::__uninitialized_default_a(this->_M_impl._M_finish,
					     __new_finish,
					     _M_get_Tp_allocator());
	      this->_M_impl._M_finish = __new_finish;
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
	      throw;
	    }
	}
    }

  template <typename _Tp, typename _Alloc>
    bool
    deque<_Tp, _Alloc>::
    _M_shrink_to_fit()
    {
      const difference_type __front_capacity
	= (this->_M_impl._M_start._M_cur - this->_M_impl._M_start._M_first);
      if (__front_capacity == 0)
	return false;

      const difference_type __back_capacity
	= (this->_M_impl._M_finish._M_last - this->_M_impl._M_finish._M_cur);
      if (__front_capacity + __back_capacity < difference_type(_S_buffer_size()))
	return false;

      return __deque_detail::__shrink_to_fit_aux<deque>::_S_do_it(*this);
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_fill_initialize(const value_type& __value)
    {
      _Map_pointer __cur;
      try
        {
          for (__cur = this->_M_impl._M_start._M_node;
	       __cur < this->_M_impl._M_finish._M_node;
	       ++__cur)
            __deque_detail::__uninitialized_fill_a(*__cur, *__cur + _S_buffer_size(),
					__value, _M_get_Tp_allocator());
          __deque_detail::__uninitialized_fill_a(this->_M_impl._M_finish._M_first,
				      this->_M_impl._M_finish._M_cur,
				      __value, _M_get_Tp_allocator());
        }
      catch(...)
        {
          __deque_detail::_Destroy(this->_M_impl._M_start, iterator(*__cur, __cur),
			_M_get_Tp_allocator());
          throw;
        }
    }

  template <typename _Tp, typename _Alloc>
    template <typename _InputIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_initialize(_InputIterator __first, _InputIterator __last,
                          cxx14::input_iterator_tag)
      {
        this->_M_initialize_map(0);
        try
          {
            for (; __first != __last; ++__first)
              push_back(*__first);
          }
        catch(...)
          {
            clear();
            throw;
          }
      }

  template <typename _Tp, typename _Alloc>
    template <typename _ForwardIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_initialize(_ForwardIterator __first, _ForwardIterator __last,
                          cxx14::forward_iterator_tag)
      {
        const size_type __n = __deque_detail::__distance(__first, __last);
        this->_M_initialize_map(__n);

        _Map_pointer __cur_node;
        try
          {
            for (__cur_node = this->_M_impl._M_start._M_node;
                 __cur_node < this->_M_impl._M_finish._M_node;
                 ++__cur_node)
	      {
		_ForwardIterator __mid = __first;
		__deque_detail::__advance(__mid, _S_buffer_size());
		cxx14::detail::container::__uninitialized_copy_a(__first, __mid, *__cur_node,
					    _M_get_Tp_allocator());
		__first = __mid;
	      }
            cxx14::detail::container::__uninitialized_copy_a(__first, __last,
					this->_M_impl._M_finish._M_first,
					_M_get_Tp_allocator());
          }
        catch(...)
          {
            __deque_detail::_Destroy(this->_M_impl._M_start,
			  iterator(*__cur_node, __cur_node),
			  _M_get_Tp_allocator());
            throw;
          }
      }

  template<typename _Tp, typename _Alloc>
      void
      deque<_Tp, _Alloc>::
      _M_push_back_aux(const value_type& __t)
      {
	_M_reserve_map_at_back();
	*(this->_M_impl._M_finish._M_node + 1) = this->_M_allocate_node();
	try
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish._M_cur, __t);
	    this->_M_impl._M_finish._M_set_node(this->_M_impl._M_finish._M_node
						+ 1);
	    this->_M_impl._M_finish._M_cur = this->_M_impl._M_finish._M_first;
	  }
	catch(...)
	  {
	    _M_deallocate_node(*(this->_M_impl._M_finish._M_node + 1));
	    throw;
	  }
      }

  template<typename _Tp, typename _Alloc>
    template<typename _Ctor>
      void
      deque<_Tp, _Alloc>::
      _M_push_back_aux_ctor(const _Ctor& __ctor)
      {
	_M_reserve_map_at_back();
	*(this->_M_impl._M_finish._M_node + 1) = this->_M_allocate_node();
	try
	  {
	    __ctor(this->_M_impl._M_finish._M_cur);
	    this->_M_impl._M_finish._M_set_node(this->_M_impl._M_finish._M_node
						+ 1);
	    this->_M_impl._M_finish._M_cur = this->_M_impl._M_finish._M_first;
	  }
	catch(...)
	  {
	    _M_deallocate_node(*(this->_M_impl._M_finish._M_node + 1));
	    throw;
	  }
      }

  template<typename _Tp, typename _Alloc>
      void
      deque<_Tp, _Alloc>::
      _M_push_front_aux(const value_type& __t)
      {
	_M_reserve_map_at_front();
	*(this->_M_impl._M_start._M_node - 1) = this->_M_allocate_node();
	try
	  {
	    this->_M_impl._M_start._M_set_node(this->_M_impl._M_start._M_node
					       - 1);
	    this->_M_impl._M_start._M_cur = this->_M_impl._M_start._M_last - 1;
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_start._M_cur, __t);
	  }
	catch(...)
	  {
	    ++this->_M_impl._M_start;
	    _M_deallocate_node(*(this->_M_impl._M_start._M_node - 1));
	    throw;
	  }
      }

  template<typename _Tp, typename _Alloc>
    template<typename _Ctor>
      void
      deque<_Tp, _Alloc>::
      _M_push_front_aux_ctor(const _Ctor& __ctor)
      {
	_M_reserve_map_at_front();
	*(this->_M_impl._M_start._M_node - 1) = this->_M_allocate_node();
	try
	  {
	    this->_M_impl._M_start._M_set_node(this->_M_impl._M_start._M_node
					       - 1);
	    this->_M_impl._M_start._M_cur = this->_M_impl._M_start._M_last - 1;
	    __ctor(this->_M_impl._M_start._M_cur);
	  }
	catch(...)
	  {
	    ++this->_M_impl._M_start;
	    _M_deallocate_node(*(this->_M_impl._M_start._M_node - 1));
	    throw;
	  }
      }

  template <typename _Tp, typename _Alloc>
    void deque<_Tp, _Alloc>::
    _M_pop_back_aux()
    {
      _M_deallocate_node(this->_M_impl._M_finish._M_first);
      this->_M_impl._M_finish._M_set_node(this->_M_impl._M_finish._M_node - 1);
      this->_M_impl._M_finish._M_cur = this->_M_impl._M_finish._M_last - 1;
      _Alloc_traits::destroy(_M_get_Tp_allocator(),
			     this->_M_impl._M_finish._M_cur);
    }

  template <typename _Tp, typename _Alloc>
    void deque<_Tp, _Alloc>::
    _M_pop_front_aux()
    {
      _Alloc_traits::destroy(_M_get_Tp_allocator(),
			     this->_M_impl._M_start._M_cur);
      _M_deallocate_node(this->_M_impl._M_start._M_first);
      this->_M_impl._M_start._M_set_node(this->_M_impl._M_start._M_node + 1);
      this->_M_impl._M_start._M_cur = this->_M_impl._M_start._M_first;
    }

  template <typename _Tp, typename _Alloc>
    template <typename _InputIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_insert_aux(iterator __pos,
                          _InputIterator __first, _InputIterator __last,
                          cxx14::input_iterator_tag)
      { cxx14::copy(__first, __last, cxx14::inserter(*this, __pos)); }

  template <typename _Tp, typename _Alloc>
    template <typename _ForwardIterator>
      void
      deque<_Tp, _Alloc>::
      _M_range_insert_aux(iterator __pos,
                          _ForwardIterator __first, _ForwardIterator __last,
                          cxx14::forward_iterator_tag)
      {
        const size_type __n = __deque_detail::__distance(__first, __last);
        if (__pos._M_cur == this->_M_impl._M_start._M_cur)
	  {
	    iterator __new_start = _M_reserve_elements_at_front(__n);
	    try
	      {
		cxx14::detail::container::__uninitialized_copy_a(__first, __last, __new_start,
					    _M_get_Tp_allocator());
		this->_M_impl._M_start = __new_start;
	      }
	    catch(...)
	      {
		_M_destroy_nodes(__new_start._M_node,
				 this->_M_impl._M_start._M_node);
		throw;
	      }
	  }
        else if (__pos._M_cur == this->_M_impl._M_finish._M_cur)
	  {
	    iterator __new_finish = _M_reserve_elements_at_back(__n);
	    try
	      {
		cxx14::detail::container::__uninitialized_copy_a(__first, __last,
					    this->_M_impl._M_finish,
					    _M_get_Tp_allocator());
		this->_M_impl._M_finish = __new_finish;
	      }
	    catch(...)
	      {
		_M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
				 __new_finish._M_node + 1);
		throw;
	      }
	  }
        else
          _M_insert_aux(__pos, __first, __last, __n);
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_aux(iterator __pos, const value_type& __x)
      {
	value_type __x_copy = __x;
	return _M_insert_aux_value(__pos, __x_copy);
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_aux_value(iterator __pos, value_type& __x)
      {
	difference_type __index = __pos - this->_M_impl._M_start;
	if (static_cast<size_type>(__index) < size() / 2)
	  {
	    push_front(cxx14::move_if_noexcept(front()));
	    iterator __front1 = this->_M_impl._M_start;
	    ++__front1;
	    iterator __front2 = __front1;
	    ++__front2;
	    __pos = this->_M_impl._M_start + __index;
	    iterator __pos1 = __pos;
	    ++__pos1;
	    __deque_detail::__move_a(__front2, __pos1, __front1);
	  }
	else
	  {
	    push_back(cxx14::move_if_noexcept(back()));
	    iterator __back1 = this->_M_impl._M_finish;
	    --__back1;
	    iterator __back2 = __back1;
	    --__back2;
	    __pos = this->_M_impl._M_start + __index;
	    __deque_detail::__move_backward_a(__pos, __back2, __back1);
	  }
	__deque_detail::__assign_arg(*__pos, cxx14::move_if_noexcept(__x));
	return __pos;
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_tag(iterator __pos, const cxx14::tag<value_type>& __x)
      {
	if (__pos == begin())
	  { push_front(__x); return begin(); }
	if (__pos == end())
	  { push_back(__x); return end() - 1; }
	return _M_insert_tag_impl(
	    __pos, __x,
	    cxx14::integral_constant<bool,
		cxx14::move_detail::has_tag_ctor<value_type>::value != 0>());
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::true_type)
      {
	value_type __tmp(__x);
	return _M_insert_aux_value(__pos, __tmp);
      }

  template<typename _Tp, typename _Alloc>
    typename deque<_Tp, _Alloc>::iterator
      deque<_Tp, _Alloc>::
      _M_insert_tag_impl(iterator __pos, const cxx14::tag<value_type>& __x,
			 cxx14::false_type)
      { return _M_insert_aux(__pos, __x.get()); }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_insert_aux(iterator __pos, size_type __n, const value_type& __x)
    {
      const difference_type __elems_before = __pos - this->_M_impl._M_start;
      const size_type __length = this->size();
      value_type __x_copy = __x;
      if (__elems_before < difference_type(__length / 2))
	{
	  iterator __new_start = _M_reserve_elements_at_front(__n);
	  iterator __old_start = this->_M_impl._M_start;
	  __pos = this->_M_impl._M_start + __elems_before;
	  try
	    {
	      if (__elems_before >= difference_type(__n))
		{
		  iterator __start_n = (this->_M_impl._M_start
					+ difference_type(__n));
		  __deque_detail::__uninitialized_move_a(this->_M_impl._M_start,
					      __start_n, __new_start,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_start = __new_start;
		  cxx14::copy(__start_n, __pos, __old_start);
		  cxx14::fill(__pos - difference_type(__n), __pos, __x_copy);
		}
	      else
		{
		  __deque_detail::__uninitialized_move_fill(this->_M_impl._M_start,
						 __pos, __new_start,
						 this->_M_impl._M_start,
						 __x_copy,
						 _M_get_Tp_allocator());
		  this->_M_impl._M_start = __new_start;
		  cxx14::fill(__old_start, __pos, __x_copy);
		}
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(__new_start._M_node,
			       this->_M_impl._M_start._M_node);
	      throw;
	    }
	}
      else
	{
	  iterator __new_finish = _M_reserve_elements_at_back(__n);
	  iterator __old_finish = this->_M_impl._M_finish;
	  const difference_type __elems_after =
	    difference_type(__length) - __elems_before;
	  __pos = this->_M_impl._M_finish - __elems_after;
	  try
	    {
	      if (__elems_after > difference_type(__n))
		{
		  iterator __finish_n = (this->_M_impl._M_finish
					 - difference_type(__n));
		  __deque_detail::__uninitialized_move_a(__finish_n,
					      this->_M_impl._M_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::copy_backward(__pos, __finish_n, __old_finish);
		  cxx14::fill(__pos, __pos + difference_type(__n), __x_copy);
		}
	      else
		{
		  __deque_detail::__uninitialized_fill_move(this->_M_impl._M_finish,
						 __pos + difference_type(__n),
						 __x_copy, __pos,
						 this->_M_impl._M_finish,
						 _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::fill(__pos, __old_finish, __x_copy);
		}
	    }
	  catch(...)
	    {
	      _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
	      throw;
	    }
	}
    }

  template <typename _Tp, typename _Alloc>
    template <typename _ForwardIterator>
      void
      deque<_Tp, _Alloc>::
      _M_insert_aux(iterator __pos,
                    _ForwardIterator __first, _ForwardIterator __last,
                    size_type __n)
      {
        const difference_type __elemsbefore = __pos - this->_M_impl._M_start;
        const size_type __length = size();
        if (static_cast<size_type>(__elemsbefore) < __length / 2)
	  {
	    iterator __new_start = _M_reserve_elements_at_front(__n);
	    iterator __old_start = this->_M_impl._M_start;
	    __pos = this->_M_impl._M_start + __elemsbefore;
	    try
	      {
		if (__elemsbefore >= difference_type(__n))
		  {
		    iterator __start_n = (this->_M_impl._M_start
					  + difference_type(__n));
		    __deque_detail::__uninitialized_move_a(this->_M_impl._M_start,
						__start_n, __new_start,
						_M_get_Tp_allocator());
		    this->_M_impl._M_start = __new_start;
		    cxx14::copy(__start_n, __pos, __old_start);
		    cxx14::copy(__first, __last, __pos - difference_type(__n));
		  }
		else
		  {
		    _ForwardIterator __mid = __first;
		    __deque_detail::__advance(__mid, difference_type(__n) - __elemsbefore);
		    __deque_detail::__uninitialized_move_copy(this->_M_impl._M_start,
						   __pos, __first, __mid,
						   __new_start,
						   _M_get_Tp_allocator());
		    this->_M_impl._M_start = __new_start;
		    cxx14::copy(__mid, __last, __old_start);
		  }
	      }
	    catch(...)
	      {
		_M_destroy_nodes(__new_start._M_node,
				 this->_M_impl._M_start._M_node);
		throw;
	      }
	  }
        else
        {
          iterator __new_finish = _M_reserve_elements_at_back(__n);
          iterator __old_finish = this->_M_impl._M_finish;
          const difference_type __elemsafter =
            difference_type(__length) - __elemsbefore;
          __pos = this->_M_impl._M_finish - __elemsafter;
          try
            {
              if (__elemsafter > difference_type(__n))
		{
		  iterator __finish_n = (this->_M_impl._M_finish
					 - difference_type(__n));
		  __deque_detail::__uninitialized_move_a(__finish_n,
					      this->_M_impl._M_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::copy_backward(__pos, __finish_n, __old_finish);
		  cxx14::copy(__first, __last, __pos);
		}
              else
		{
		  _ForwardIterator __mid = __first;
		  __deque_detail::__advance(__mid, __elemsafter);
		  __deque_detail::__uninitialized_copy_move(__mid, __last, __pos,
						 this->_M_impl._M_finish,
						 this->_M_impl._M_finish,
						 _M_get_Tp_allocator());
		  this->_M_impl._M_finish = __new_finish;
		  cxx14::copy(__first, __mid, __pos);
		}
            }
          catch(...)
            {
              _M_destroy_nodes(this->_M_impl._M_finish._M_node + 1,
			       __new_finish._M_node + 1);
              throw;
            }
        }
      }

   template<typename _Tp, typename _Alloc>
     void
     deque<_Tp, _Alloc>::
     _M_destroy_data_aux(iterator __first, iterator __last)
     {
       for (_Map_pointer __node = __first._M_node + 1;
	    __node < __last._M_node; ++__node)
	 __deque_detail::_Destroy(*__node, *__node + _S_buffer_size(),
		       _M_get_Tp_allocator());

       if (__first._M_node != __last._M_node)
	 {
	   __deque_detail::_Destroy(__first._M_cur, __first._M_last,
			 _M_get_Tp_allocator());
	   __deque_detail::_Destroy(__last._M_first, __last._M_cur,
			 _M_get_Tp_allocator());
	 }
       else
	 __deque_detail::_Destroy(__first._M_cur, __last._M_cur,
		       _M_get_Tp_allocator());
     }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_new_elements_at_front(size_type __new_elems)
    {
      if (this->max_size() - this->size() < __new_elems)
	::cxx14::detail::container::__throw_length_error(
	    "deque::_M_new_elements_at_front");

      const size_type __new_nodes = ((__new_elems + _S_buffer_size() - 1)
				     / _S_buffer_size());
      _M_reserve_map_at_front(__new_nodes);
      size_type __i;
      try
        {
          for (__i = 1; __i <= __new_nodes; ++__i)
            *(this->_M_impl._M_start._M_node - __i) = this->_M_allocate_node();
        }
      catch(...)
        {
          for (size_type __j = 1; __j < __i; ++__j)
            _M_deallocate_node(*(this->_M_impl._M_start._M_node - __j));
          throw;
        }
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_new_elements_at_back(size_type __new_elems)
    {
      if (this->max_size() - this->size() < __new_elems)
	::cxx14::detail::container::__throw_length_error(
	    "deque::_M_new_elements_at_back");

      const size_type __new_nodes = ((__new_elems + _S_buffer_size() - 1)
				     / _S_buffer_size());
      _M_reserve_map_at_back(__new_nodes);
      size_type __i;
      try
        {
          for (__i = 1; __i <= __new_nodes; ++__i)
            *(this->_M_impl._M_finish._M_node + __i) = this->_M_allocate_node();
        }
      catch(...)
        {
          for (size_type __j = 1; __j < __i; ++__j)
            _M_deallocate_node(*(this->_M_impl._M_finish._M_node + __j));
          throw;
        }
    }

  template <typename _Tp, typename _Alloc>
    void
    deque<_Tp, _Alloc>::
    _M_reallocate_map(size_type __nodes_to_add, bool __add_at_front)
    {
      const size_type __old_num_nodes
	= this->_M_impl._M_finish._M_node - this->_M_impl._M_start._M_node + 1;
      const size_type __new_num_nodes = __old_num_nodes + __nodes_to_add;

      _Map_pointer __new_nstart;
      if (this->_M_impl._M_map_size > 2 * __new_num_nodes)
	{
	  __new_nstart = this->_M_impl._M_map + (this->_M_impl._M_map_size
					 - __new_num_nodes) / 2
	                 + (__add_at_front ? __nodes_to_add : 0);
	  if (__new_nstart < this->_M_impl._M_start._M_node)
	    cxx14::copy(this->_M_impl._M_start._M_node,
		      this->_M_impl._M_finish._M_node + 1,
		      __new_nstart);
	  else
	    cxx14::copy_backward(this->_M_impl._M_start._M_node,
			       this->_M_impl._M_finish._M_node + 1,
			       __new_nstart + __old_num_nodes);
	}
      else
	{
	  size_type __new_map_size = this->_M_impl._M_map_size
	                             + (cxx14::max)(this->_M_impl._M_map_size,
						__nodes_to_add) + 2;

	  _Map_pointer __new_map = this->_M_allocate_map(__new_map_size);
	  __new_nstart = __new_map + (__new_map_size - __new_num_nodes) / 2
	                 + (__add_at_front ? __nodes_to_add : 0);
	  cxx14::copy(this->_M_impl._M_start._M_node,
		    this->_M_impl._M_finish._M_node + 1,
		    __new_nstart);
	  _M_deallocate_map(this->_M_impl._M_map, this->_M_impl._M_map_size);

	  this->_M_impl._M_map = __new_map;
	  this->_M_impl._M_map_size = __new_map_size;
	}

      this->_M_impl._M_start._M_set_node(__new_nstart);
      this->_M_impl._M_finish._M_set_node(__new_nstart + __old_num_nodes - 1);
    }

  template<typename _Tp>
    void
    fill(const _Deque_iterator<_Tp, _Tp&, _Tp*>& __first,
	 const _Deque_iterator<_Tp, _Tp&, _Tp*>& __last, const _Tp& __value)
    {
      typedef typename _Deque_iterator<_Tp, _Tp&, _Tp*>::_Self _Self;

      for (typename _Self::_Map_pointer __node = __first._M_node + 1;
           __node < __last._M_node; ++__node)
	cxx14::fill(*__node, *__node + _Self::_S_buffer_size(), __value);

      if (__first._M_node != __last._M_node)
	{
	  cxx14::fill(__first._M_cur, __first._M_last, __value);
	  cxx14::fill(__last._M_first, __last._M_cur, __value);
	}
      else
	cxx14::fill(__first._M_cur, __last._M_cur, __value);
    }

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy(_Deque_iterator<_Tp, const _Tp&, const _Tp*> __first,
	 _Deque_iterator<_Tp, const _Tp&, const _Tp*> __last,
	 _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    {
      typedef typename _Deque_iterator<_Tp, _Tp&, _Tp*>::_Self _Self;
      typedef typename _Self::difference_type difference_type;

      difference_type __len = __last - __first;
      while (__len > 0)
	{
	  const difference_type __clen
	    = (cxx14::min)(__len, (cxx14::min)(__first._M_last - __first._M_cur,
				       __result._M_last - __result._M_cur));
	  cxx14::copy(__first._M_cur, __first._M_cur + __clen, __result._M_cur);
	  __first += __clen;
	  __result += __clen;
	  __len -= __clen;
	}
      return __result;
    }

  template<typename _Tp>
    _Deque_iterator<_Tp, _Tp&, _Tp*>
    copy_backward(_Deque_iterator<_Tp, const _Tp&, const _Tp*> __first,
		  _Deque_iterator<_Tp, const _Tp&, const _Tp*> __last,
		  _Deque_iterator<_Tp, _Tp&, _Tp*> __result)
    {
      typedef typename _Deque_iterator<_Tp, _Tp&, _Tp*>::_Self _Self;
      typedef typename _Self::difference_type difference_type;

      difference_type __len = __last - __first;
      while (__len > 0)
	{
	  difference_type __llen = __last._M_cur - __last._M_first;
	  _Tp* __lend = __last._M_cur;

	  difference_type __rlen = __result._M_cur - __result._M_first;
	  _Tp* __rend = __result._M_cur;

	  if (!__llen)
	    {
	      __llen = _Self::_S_buffer_size();
	      __lend = *(__last._M_node - 1) + __llen;
	    }
	  if (!__rlen)
	    {
	      __rlen = _Self::_S_buffer_size();
	      __rend = *(__result._M_node - 1) + __rlen;
	    }

	  const difference_type __clen = (cxx14::min)(__len,
						  (cxx14::min)(__llen, __rlen));
	  cxx14::copy_backward(__lend - __clen, __lend, __rend);
	  __last -= __clen;
	  __result -= __clen;
	  __len -= __clen;
	}
      return __result;
    }

}

#endif
