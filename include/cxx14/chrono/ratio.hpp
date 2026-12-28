// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <ratio>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_CHRONO_RATIO_HPP
#define CXX14_CHRONO_RATIO_HPP 1

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/platform.hpp>
CXX14_SYSTEM_HEADER

#include <cstddef>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{

using detail::intmax_t;
using detail::uintmax_t;
using detail::int64_t;
using detail::uint64_t;

# if CXX14_COMPILER_KNOWN
#  pragma push_macro("constexpr")
# endif
# undef constexpr
# define constexpr constexpr

static const intmax_t __ratio_max = intmax_t(uintmax_t(-1) >> 1);
static const uintmax_t __ratio_umax = uintmax_t(__ratio_max);
static const intmax_t __ratio_min = -__ratio_max - 1;

template<bool>
struct __ratio_assert_denominator_nonzero;

template<>
struct __ratio_assert_denominator_nonzero<true>
{ typedef int type; };

template<bool>
struct __ratio_assert_no_overflow;

template<>
struct __ratio_assert_no_overflow<true>
{ typedef int type; };

template<bool>
struct __ratio_assert_divisor_nonzero;

template<>
struct __ratio_assert_divisor_nonzero<true>
{ typedef int type; };

template<bool>
struct __ratio_assert_internal;

template<>
struct __ratio_assert_internal<true>
{ typedef int type; };

template<bool>
struct __ratio_assert_in_range;

template<>
struct __ratio_assert_in_range<true>
{ typedef int type; };

  template<intmax_t _Pn>
    struct __static_sign
    : integral_constant<intmax_t, (_Pn < 0) ? -1 : 1>
    { };

  template<intmax_t _Pn>
    struct __static_abs
    : integral_constant<intmax_t, _Pn * __static_sign<_Pn>::value>
    { };

  template<intmax_t _Pn, intmax_t _Qn>
    struct __static_gcd
    : __static_gcd<_Qn, (_Pn % _Qn)>
    { };

  template<intmax_t _Pn>
    struct __static_gcd<_Pn, 0>
    : integral_constant<intmax_t, __static_abs<_Pn>::value>
    { };

  template<intmax_t _Qn>
    struct __static_gcd<0, _Qn>
    : integral_constant<intmax_t, __static_abs<_Qn>::value>
    { };

  template<intmax_t _Pn, intmax_t _Qn>
    struct __safe_multiply
    {
    private:
      static const uintmax_t __c = uintmax_t(1) << (sizeof(intmax_t) * 4);

      static const uintmax_t __a0 = __static_abs<_Pn>::value % __c;
      static const uintmax_t __a1 = __static_abs<_Pn>::value / __c;
      static const uintmax_t __b0 = __static_abs<_Qn>::value % __c;
      static const uintmax_t __b1 = __static_abs<_Qn>::value / __c;

      typedef typename __ratio_assert_no_overflow<
	(__a1 == 0 || __b1 == 0)>::type __overflow_check_1;
      typedef typename __ratio_assert_no_overflow<
	(__a0 * __b1 + __b0 * __a1 < (__c >> 1))>::type __overflow_check_2;
      typedef typename __ratio_assert_no_overflow<
	(__b0 * __a0 <= __ratio_umax)>::type __overflow_check_3;
      typedef typename __ratio_assert_no_overflow<
	((__a0 * __b1 + __b0 * __a1) * __c
	 <= __ratio_umax - __b0 * __a0)>::type __overflow_check_4;

    public:
      static const intmax_t value = _Pn * _Qn;
    };

  template<intmax_t _Pn, intmax_t _Qn>
    const intmax_t __safe_multiply<_Pn, _Qn>::value;

  template<uintmax_t __hi1, uintmax_t __lo1, uintmax_t __hi2, uintmax_t __lo2>
    struct __big_less
    : integral_constant<bool, (__hi1 < __hi2
			       || (__hi1 == __hi2 && __lo1 < __lo2))>
    { };

  template<uintmax_t __hi1, uintmax_t __lo1, uintmax_t __hi2, uintmax_t __lo2>
    struct __big_add
    {
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __lo = __lo1 + __lo2;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __hi =
	(__hi1 + __hi2 + (__lo1 + __lo2 < __lo1));
    };

  template<uintmax_t __hi1, uintmax_t __lo1, uintmax_t __hi2, uintmax_t __lo2>
    struct __big_sub
    {
      typedef typename __ratio_assert_internal<
	(!__big_less<__hi1, __lo1, __hi2, __lo2>::value)>::type
	__internal_check;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __lo = __lo1 - __lo2;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __hi =
	(__hi1 - __hi2 - (__lo1 < __lo2));
    };

  template<uintmax_t __x, uintmax_t __y>
    struct __big_mul
    {
    private:
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __c = uintmax_t(1) << (sizeof(intmax_t) * 4);
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __x0 = __x % __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __x1 = __x / __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __y0 = __y % __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __y1 = __y / __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __x0y0 = __x0 * __y0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __x0y1 = __x0 * __y1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __x1y0 = __x1 * __y0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __x1y1 = __x1 * __y1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __mix = __x0y1 + __x1y0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __mix_lo = __mix * __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __mix_hi
      = __mix / __c + ((__mix < __x0y1) ? __c : 0);
      typedef __big_add<__mix_hi, __mix_lo, __x1y1, __x0y0> _Res;
    public:
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __hi = _Res::__hi;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __lo = _Res::__lo;
    };

  template<uintmax_t _N, int _Width,
	   bool _High = (_N >= (uintmax_t(1) << (_Width / 2)))>
    struct __clz_step;

  template<uintmax_t _N, int _Width>
    struct __clz_step<_N, _Width, true>
    : __clz_step<(_N >> (_Width / 2)), _Width / 2>
    { };

  template<uintmax_t _N, int _Width>
    struct __clz_step<_N, _Width, false>
    {
      static const int value =
	_Width / 2 + __clz_step<_N, _Width / 2>::value;
    };

  template<uintmax_t _N>
    struct __clz_step<_N, 1, true>
    { static const int value = 0; };

  template<uintmax_t _N>
    struct __clz_step<_N, 1, false>
    { static const int value = 1; };

  template<uintmax_t _N>
    struct __clz
    : __clz_step<_N, static_cast<int>(sizeof(uintmax_t) * 8)>
    { };

  template<uintmax_t __n1, uintmax_t __n0, uintmax_t __d>
    struct __big_div_impl
    {
    private:
      typedef typename __ratio_assert_internal<
	(__d >= (uintmax_t(1) << (sizeof(intmax_t) * 8 - 1)))>::type
	__d_check;
      typedef typename __ratio_assert_internal<(__n1 < __d)>::type
	__n1_check;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __c = uintmax_t(1) << (sizeof(intmax_t) * 4);
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __d1 = __d / __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __d0 = __d % __c;

      static const CXX14_DETAIL_CONSTEXPR uintmax_t __q1x = __n1 / __d1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r1x = __n1 % __d1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __m = __q1x * __d0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r1y = __r1x * __c + __n0 / __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r1z = __r1y + __d;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r1
      = ((__r1y < __m) ? ((__r1z >= __d) && (__r1z < __m))
	 ? (__r1z + __d) : __r1z : __r1y) - __m;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __q1
      = __q1x - ((__r1y < __m)
		 ? ((__r1z >= __d) && (__r1z < __m)) ? 2 : 1 : 0);
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __q0x = __r1 / __d1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r0x = __r1 % __d1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __n = __q0x * __d0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r0y = __r0x * __c + __n0 % __c;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r0z = __r0y + __d;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __r0
      = ((__r0y < __n) ? ((__r0z >= __d) && (__r0z < __n))
	 ? (__r0z + __d) : __r0z : __r0y) - __n;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __q0
      = __q0x - ((__r0y < __n) ? ((__r0z >= __d)
				  && (__r0z < __n)) ? 2 : 1 : 0);

    public:
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __quot = __q1 * __c + __q0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __rem = __r0;

    private:
      typedef __big_mul<__quot, __d> _Prod;
      typedef __big_add<_Prod::__hi, _Prod::__lo, 0, __rem> _Sum;
      typedef typename __ratio_assert_internal<
	(_Sum::__hi == __n1 && _Sum::__lo == __n0)>::type
	__internal_check;
    };

  template<uintmax_t __n1, uintmax_t __n0, uintmax_t __d>
    struct __big_div
    {
    private:
      typedef typename __ratio_assert_internal<(__d != 0)>::type
	__d_nonzero_check;
      static const CXX14_DETAIL_CONSTEXPR int __shift = __clz<__d>::value;
      static const CXX14_DETAIL_CONSTEXPR int __coshift_ = sizeof(uintmax_t) * 8 - __shift;
      static const CXX14_DETAIL_CONSTEXPR int __coshift = (__shift != 0) ? __coshift_ : 0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __c1 = uintmax_t(1) << __shift;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __c2 = uintmax_t(1) << __coshift;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __new_d = __d * __c1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __new_n0 = __n0 * __c1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __n1_shifted = (__n1 % __d) * __c1;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __n0_top = (__shift != 0) ? (__n0 / __c2) : 0;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __new_n1 = __n1_shifted + __n0_top;
      typedef __big_div_impl<__new_n1, __new_n0, __new_d> _Res;

    public:
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __quot_hi = __n1 / __d;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __quot_lo = _Res::__quot;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __rem = _Res::__rem / __c1;

    private:
      typedef __big_mul<__quot_lo, __d> _P0;
      typedef __big_mul<__quot_hi, __d> _P1;
      typedef __big_add<_P0::__hi, _P0::__lo, _P1::__lo, __rem> _Sum;
      typedef typename __ratio_assert_internal<(_P1::__hi == 0)>::type
	__p1_check;
      typedef typename __ratio_assert_internal<
	(_Sum::__hi >= _P0::__hi)>::type __sum_check;
      typedef typename __ratio_assert_internal<
	(_Sum::__hi == __n1 && _Sum::__lo == __n0)>::type
	__match_check;
      typedef typename __ratio_assert_internal<(__rem < __d)>::type
	__rem_check;
    };

  template<intmax_t _Num, intmax_t _Den = 1>
    struct ratio
    {
      typedef typename __ratio_assert_denominator_nonzero<
	(_Den != 0)>::type __den_nonzero_check;
      typedef typename __ratio_assert_in_range<
	(_Num >= -__ratio_max && _Den >= -__ratio_max)>::type __range_check;

      static const CXX14_DETAIL_CONSTEXPR intmax_t num =
	_Num * __static_sign<_Den>::value / __static_gcd<_Num, _Den>::value;

      static const CXX14_DETAIL_CONSTEXPR intmax_t den =
	__static_abs<_Den>::value / __static_gcd<_Num, _Den>::value;

      typedef ratio<num, den> type;
    };

  template<intmax_t _Num, intmax_t _Den>
    const CXX14_DETAIL_CONSTEXPR intmax_t ratio<_Num, _Den>::num;

  template<intmax_t _Num, intmax_t _Den>
    const CXX14_DETAIL_CONSTEXPR intmax_t ratio<_Num, _Den>::den;

  template<typename _R1, typename _R2>
    struct __ratio_multiply
    {
    private:
      static const intmax_t __gcd1 =
	__static_gcd<_R1::num, _R2::den>::value;
      static const intmax_t __gcd2 =
	__static_gcd<_R2::num, _R1::den>::value;

    public:
      typedef ratio<
	__safe_multiply<(_R1::num / __gcd1),
			(_R2::num / __gcd2)>::value,
	__safe_multiply<(_R1::den / __gcd2),
			(_R2::den / __gcd1)>::value> type;

      static const CXX14_DETAIL_CONSTEXPR intmax_t num = type::num;
      static const CXX14_DETAIL_CONSTEXPR intmax_t den = type::den;
    };

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_multiply<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_multiply<_R1, _R2>::den;

  template<typename _R1, typename _R2>
    struct ratio_multiply
    : __ratio_multiply<_R1, _R2>
    { };

  template<typename _R1, typename _R2>
    struct __ratio_divide
    {
      typedef typename __ratio_assert_divisor_nonzero<
	(_R2::num != 0)>::type __divisor_nonzero_check;

      typedef typename __ratio_multiply<
	_R1,
	ratio<_R2::den, _R2::num> >::type type;

      static const CXX14_DETAIL_CONSTEXPR intmax_t num = type::num;
      static const CXX14_DETAIL_CONSTEXPR intmax_t den = type::den;
    };

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_divide<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_divide<_R1, _R2>::den;

  template<typename _R1, typename _R2>
    struct ratio_divide
    : __ratio_divide<_R1, _R2>
    { };

  template<typename _R1, typename _R2>
    struct ratio_equal
    : integral_constant<bool, _R1::num == _R2::num && _R1::den == _R2::den>
    { };

  template<typename _R1, typename _R2>
    struct ratio_not_equal
    : integral_constant<bool, !ratio_equal<_R1, _R2>::value>
    { };

  template<typename _R1, typename _R2,
	   typename _Left = __big_mul<_R1::num, _R2::den>,
	   typename _Right = __big_mul<_R2::num, _R1::den> >
    struct __ratio_less_impl_1
    : integral_constant<bool, __big_less<_Left::__hi, _Left::__lo,
	   _Right::__hi, _Right::__lo>::value>
    { };

  template<typename _R1, typename _R2,
	   bool = (_R1::num == 0 || _R2::num == 0
		   || (__static_sign<_R1::num>::value
		       != __static_sign<_R2::num>::value)),
	   bool = (__static_sign<_R1::num>::value == -1
		   && __static_sign<_R2::num>::value == -1)>
    struct __ratio_less_impl
    : __ratio_less_impl_1<_R1, _R2>::type
    { };

  template<typename _R1, typename _R2>
    struct __ratio_less_impl<_R1, _R2, true, false>
    : integral_constant<bool, _R1::num < _R2::num>
    { };

  template<typename _R1, typename _R2>
    struct __ratio_less_impl<_R1, _R2, false, true>
    : __ratio_less_impl_1<ratio<-_R2::num, _R2::den>,
	   ratio<-_R1::num, _R1::den> >::type
    { };

  template<typename _R1, typename _R2>
    struct ratio_less
    : __ratio_less_impl<_R1, _R2>::type
    { };

  template<typename _R1, typename _R2>
    struct ratio_less_equal
    : integral_constant<bool, !ratio_less<_R2, _R1>::value>
    { };

  template<typename _R1, typename _R2>
    struct ratio_greater
    : integral_constant<bool, ratio_less<_R2, _R1>::value>
    { };

  template<typename _R1, typename _R2>
    struct ratio_greater_equal
    : integral_constant<bool, !ratio_less<_R1, _R2>::value>
    { };

  template<typename _R1, typename _R2,
      bool = (_R1::num >= 0),
      bool = (_R2::num >= 0),
      bool = ratio_less<ratio<__static_abs<_R1::num>::value, _R1::den>,
	ratio<__static_abs<_R2::num>::value, _R2::den> >::value>
    struct __ratio_add_impl
    {
    private:
      typedef typename __ratio_add_impl<
	ratio<-_R1::num, _R1::den>,
	ratio<-_R2::num, _R2::den> >::type __t;
    public:
      typedef ratio<-__t::num, __t::den> type;
    };

  template<typename _R1, typename _R2, bool __b>
    struct __ratio_add_impl<_R1, _R2, true, true, __b>
    {
    private:
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __g = __static_gcd<_R1::den, _R2::den>::value;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __d2 = _R2::den / __g;
      typedef __big_mul<_R1::den, __d2> __d;
      typedef __big_mul<_R1::num, _R2::den / __g> __x;
      typedef __big_mul<_R2::num, _R1::den / __g> __y;
      typedef __big_add<__x::__hi, __x::__lo, __y::__hi, __y::__lo> __n;
      typedef typename __ratio_assert_internal<
	(__n::__hi >= __x::__hi)>::type __internal_check;
      typedef __big_div<__n::__hi, __n::__lo, __g> __ng;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __g2 = __static_gcd<__ng::__rem, __g>::value;
      typedef __big_div<__n::__hi, __n::__lo, __g2> __n_final;
      typedef typename __ratio_assert_internal<
	(__n_final::__rem == 0)>::type __rem_check;
      typedef typename __ratio_assert_no_overflow<
	(__n_final::__quot_hi == 0
	 && __n_final::__quot_lo <= uintmax_t(__ratio_max))>::type
	__n_overflow_check;
      typedef __big_mul<_R1::den / __g2, __d2> __d_final;
      typedef typename __ratio_assert_no_overflow<
	(__d_final::__hi == 0
	 && __d_final::__lo <= uintmax_t(__ratio_max))>::type
	__d_overflow_check;
    public:
      typedef ratio<__n_final::__quot_lo, __d_final::__lo> type;
    };

  template<typename _R1, typename _R2>
    struct __ratio_add_impl<_R1, _R2, false, true, true>
    : __ratio_add_impl<_R2, _R1>
    { };

  template<typename _R1, typename _R2>
    struct __ratio_add_impl<_R1, _R2, true, false, false>
    {
    private:
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __g = __static_gcd<_R1::den, _R2::den>::value;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __d2 = _R2::den / __g;
      typedef __big_mul<_R1::den, __d2> __d;
      typedef __big_mul<_R1::num, _R2::den / __g> __x;
      typedef __big_mul<-_R2::num, _R1::den / __g> __y;
      typedef __big_sub<__x::__hi, __x::__lo, __y::__hi, __y::__lo> __n;
      typedef __big_div<__n::__hi, __n::__lo, __g> __ng;
      static const CXX14_DETAIL_CONSTEXPR uintmax_t __g2 = __static_gcd<__ng::__rem, __g>::value;
      typedef __big_div<__n::__hi, __n::__lo, __g2> __n_final;
      typedef typename __ratio_assert_internal<
	(__n_final::__rem == 0)>::type __rem_check;
      typedef typename __ratio_assert_no_overflow<
	(__n_final::__quot_hi == 0
	 && __n_final::__quot_lo <= uintmax_t(__ratio_max))>::type
	__n_overflow_check;
      typedef __big_mul<_R1::den / __g2, __d2> __d_final;
      typedef typename __ratio_assert_no_overflow<
	(__d_final::__hi == 0
	 && __d_final::__lo <= uintmax_t(__ratio_max))>::type
	__d_overflow_check;
    public:
      typedef ratio<__n_final::__quot_lo, __d_final::__lo> type;
    };

  template<typename _R1, typename _R2>
    struct __ratio_add
    {
      typedef typename __ratio_add_impl<_R1, _R2>::type type;
      static const CXX14_DETAIL_CONSTEXPR intmax_t num = type::num;
      static const CXX14_DETAIL_CONSTEXPR intmax_t den = type::den;
    };

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_add<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_add<_R1, _R2>::den;

  template<typename _R1, typename _R2>
    struct ratio_add
    : __ratio_add<_R1, _R2>
    { };

  template<typename _R1, typename _R2>
    struct __ratio_subtract
    {
      typedef typename __ratio_add<
	_R1,
	ratio<-_R2::num, _R2::den> >::type type;

      static const CXX14_DETAIL_CONSTEXPR intmax_t num = type::num;
      static const CXX14_DETAIL_CONSTEXPR intmax_t den = type::den;
    };

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_subtract<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    const CXX14_DETAIL_CONSTEXPR intmax_t __ratio_subtract<_R1, _R2>::den;

  template<typename _R1, typename _R2>
    struct ratio_subtract
    : __ratio_subtract<_R1, _R2>
    { };

  typedef ratio<1,       1000000000000000000> atto;
  typedef ratio<1,          1000000000000000> femto;
  typedef ratio<1,             1000000000000> pico;
  typedef ratio<1,                1000000000> nano;
  typedef ratio<1,                   1000000> micro;
  typedef ratio<1,                      1000> milli;
  typedef ratio<1,                       100> centi;
  typedef ratio<1,                        10> deci;
  typedef ratio<                       10, 1> deca;
  typedef ratio<                      100, 1> hecto;
  typedef ratio<                     1000, 1> kilo;
  typedef ratio<                  1000000, 1> mega;
  typedef ratio<               1000000000, 1> giga;
  typedef ratio<            1000000000000, 1> tera;
  typedef ratio<         1000000000000000, 1> peta;
  typedef ratio<      1000000000000000000, 1> exa;

}

# if CXX14_COMPILER_KNOWN
#  pragma pop_macro("constexpr")
# else
#  undef constexpr
# endif

#endif
