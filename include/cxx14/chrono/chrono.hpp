// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <chrono>（third_party 只读参考），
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

#ifndef CXX14_CHRONO_HPP
#define CXX14_CHRONO_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cxx14/detail/platform/platform.hpp>
CXX14_SYSTEM_HEADER

#include <cxx14/chrono/ratio.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <ctime>
#include <limits>

#include <cxx14/detail/platform/platform.hpp>

#if !defined(CXX14_CHRONO_HAS_STEADY_CLOCK)
# define CXX14_CHRONO_HAS_STEADY_CLOCK CXX14_CHRONO_HAS_MONOTONIC_CLOCK
#endif

#if CXX14_CHRONO_HAS_STEADY_CLOCK && !CXX14_CHRONO_HAS_MONOTONIC_CLOCK
# error "steady_clock: 当前平台没有单调时钟源，无法诚实提供（CXX14_CHRONO_HAS_STEADY_CLOCK=1 无实现）"
#endif

# if CXX14_COMPILER_KNOWN
#  pragma push_macro("constexpr")
#  pragma push_macro("noexcept")
# endif
# undef constexpr
# undef noexcept
# define constexpr constexpr
# define noexcept CXX14_DETAIL_NOEXCEPT

namespace cxx14
{

namespace chrono
{

    template<typename _Rep, typename _Period = ratio<1> >
      struct duration;

    template<typename _Clock, typename _Dur = typename _Clock::duration>
      struct time_point;

  template<bool>
    struct __chrono_assert_rep_not_duration;
  template<>
    struct __chrono_assert_rep_not_duration<true>
    { typedef int type; };

  template<bool>
    struct __chrono_assert_period_is_ratio;
  template<>
    struct __chrono_assert_period_is_ratio<true>
    { typedef int type; };

  template<bool _B1, bool _B2, bool _B3>
    struct __duration_convert_ok
    { static const bool value = _B1 && (_B2 || _B3); };

  template<bool _B1, bool _B2, bool _B3>
    struct __duration_dur_convert_ok
    { static const bool value = _B1 || (_B2 && _B3); };

  template<bool>
    struct __chrono_assert_period_positive;
  template<>
    struct __chrono_assert_period_positive<true>
    { typedef int type; };

  template<bool>
    struct __chrono_assert_clock_min_check;
  template<>
    struct __chrono_assert_clock_min_check<true>
    { typedef int type; };

  struct __chrono_ctor_pass
  {
  };

  template<typename _Tp>
    _Tp& __declval_rep();

  template<typename _Tp, typename _Up>
    struct __rep_common_type
    {
      typedef typename decay<
	CXX14_TYPEOF(false ? __declval_rep<_Tp>()
			   : __declval_rep<_Up>())>::type type;
    };

  template<typename _ToRep, typename _Rep>
    struct __cast_common_rep
    {
      typedef typename __rep_common_type<
	typename __rep_common_type<_ToRep, _Rep>::type,
	intmax_t>::type type;
    };

  template<typename _Dur1, typename _Dur2>
    struct __duration_common_type
    {
    private:
      typedef typename _Dur1::rep _Rep1;
      typedef typename _Dur1::period _Period1;
      typedef typename _Dur2::rep _Rep2;
      typedef typename _Dur2::period _Period2;
      typedef __static_gcd<_Period1::num, _Period2::num> __gcd_num;
      typedef __static_gcd<_Period1::den, _Period2::den> __gcd_den;
      typedef typename __rep_common_type<_Rep1, _Rep2>::type __cr;
      typedef ratio<__gcd_num::value,
	(_Period1::den / __gcd_den::value) * _Period2::den> __r;
    public:
      typedef duration<__cr, __r> type;
    };

  template<typename _Clock, typename _Dur1, typename _Dur2>
    struct __timepoint_common_type
    {
      typedef time_point<_Clock,
	typename __duration_common_type<_Dur1, _Dur2>::type> type;
    };

  template<typename _D1, typename _D2, typename _D3>
    struct __duration_common_type3
    : __duration_common_type<typename __duration_common_type<_D1, _D2>::type,
			     _D3>
    { };

  template<typename _D1, typename _D2, typename _D3, typename _D4>
    struct __duration_common_type4
    : __duration_common_type<
	typename __duration_common_type3<_D1, _D2, _D3>::type, _D4>
    { };

  template<typename _D1, typename _D2, typename _D3, typename _D4,
	   typename _D5>
    struct __duration_common_type5
    : __duration_common_type<
	typename __duration_common_type4<_D1, _D2, _D3, _D4>::type, _D5>
    { };

  template<typename _D1, typename _D2, typename _D3, typename _D4,
	   typename _D5, typename _D6>
    struct __duration_common_type6
    : __duration_common_type<
	typename __duration_common_type5<_D1, _D2, _D3, _D4, _D5>::type, _D6>
    { };

  template<typename _D1, typename _D2, typename _D3, typename _D4,
	   typename _D5, typename _D6, typename _D7>
    struct __duration_common_type7
    : __duration_common_type<
	typename __duration_common_type6<_D1, _D2, _D3, _D4, _D5, _D6>::type,
	_D7>
    { };

  template<typename _D1, typename _D2, typename _D3, typename _D4,
	   typename _D5, typename _D6, typename _D7, typename _D8>
    struct __duration_common_type8
    : __duration_common_type<
	typename __duration_common_type7<_D1, _D2, _D3, _D4, _D5, _D6,
					 _D7>::type,
	_D8>
    { };

    template<typename _ToDur, typename _CF, typename _CR,
	     bool _NumIsOne = false, bool _DenIsOne = false>
      struct __duration_cast_impl
      {
	template<typename _Rep, typename _Period>
	  static CXX14_DETAIL_CONSTEXPR _ToDur
	  __cast(const duration<_Rep, _Period>& __d)
	  {
	    typedef typename _ToDur::rep			__to_rep;
	    return _ToDur(static_cast<__to_rep>(static_cast<_CR>(__d.count())
	      * static_cast<_CR>(_CF::num)
	      / static_cast<_CR>(_CF::den)));
	  }
      };

    template<typename _ToDur, typename _CF, typename _CR>
      struct __duration_cast_impl<_ToDur, _CF, _CR, true, true>
      {
	template<typename _Rep, typename _Period>
	  static CXX14_DETAIL_CONSTEXPR _ToDur
	  __cast(const duration<_Rep, _Period>& __d)
	  {
	    typedef typename _ToDur::rep			__to_rep;
	    return _ToDur(static_cast<__to_rep>(__d.count()));
	  }
      };

    template<typename _ToDur, typename _CF, typename _CR>
      struct __duration_cast_impl<_ToDur, _CF, _CR, true, false>
      {
	template<typename _Rep, typename _Period>
	  static CXX14_DETAIL_CONSTEXPR _ToDur
	  __cast(const duration<_Rep, _Period>& __d)
	  {
	    typedef typename _ToDur::rep			__to_rep;
	    return _ToDur(static_cast<__to_rep>(
	      static_cast<_CR>(__d.count()) / static_cast<_CR>(_CF::den)));
	  }
      };

    template<typename _ToDur, typename _CF, typename _CR>
      struct __duration_cast_impl<_ToDur, _CF, _CR, false, true>
      {
	template<typename _Rep, typename _Period>
	  static CXX14_DETAIL_CONSTEXPR _ToDur
	  __cast(const duration<_Rep, _Period>& __d)
	  {
	    typedef typename _ToDur::rep			__to_rep;
	    return _ToDur(static_cast<__to_rep>(
	      static_cast<_CR>(__d.count()) * static_cast<_CR>(_CF::num)));
	  }
      };

    template<typename _Tp>
      struct __is_duration
      : false_type
      { };

    template<typename _Rep, typename _Period>
      struct __is_duration<duration<_Rep, _Period> >
      : true_type
      { };

    template<typename _ToDur, typename _Rep, typename _Period>
      CXX14_DETAIL_CONSTEXPR typename enable_if<__is_duration<_ToDur>::value,
			 _ToDur>::type
      duration_cast(const duration<_Rep, _Period>& __d)
      {
	typedef typename _ToDur::period				__to_period;
	typedef typename _ToDur::rep				__to_rep;
	typedef ratio_divide<_Period, __to_period> 		__cf;
	typedef typename __cast_common_rep<__to_rep, _Rep>::type
	  							__cr;
	typedef  __duration_cast_impl<_ToDur, __cf, __cr,
				      __cf::num == 1, __cf::den == 1> __dc;
	return __dc::__cast(__d);
      }

    template<typename _Rep>
      struct treat_as_floating_point
      : is_floating_point<_Rep>
      { };

    template<typename _Rep, bool = is_floating_point<_Rep>::value>
      struct __rep_lowest
      {
	static CXX14_DETAIL_CONSTEXPR _Rep
	get()
	{ return (::std::numeric_limits<_Rep>::min)(); }
      };

    template<typename _Rep>
      struct __rep_lowest<_Rep, true>
      {
	static CXX14_DETAIL_CONSTEXPR _Rep
	get()
	{ return -(::std::numeric_limits<_Rep>::max)(); }
      };

    template<typename _Rep>
      struct duration_values
      {
	static CXX14_DETAIL_CONSTEXPR _Rep
	zero()
	{ return _Rep(0); }

	static CXX14_DETAIL_CONSTEXPR _Rep
	(max)()
	{ return (::std::numeric_limits<_Rep>::max)(); }

	static CXX14_DETAIL_CONSTEXPR _Rep
	(min)()
	{ return __rep_lowest<_Rep>::get(); }
      };

    template<typename _Tp>
      struct __is_ratio
      : false_type
      { };

    template<intmax_t _Num, intmax_t _Den>
      struct __is_ratio<ratio<_Num, _Den> >
      : true_type
      { };

    template<typename _Rep, typename _Period>
      struct duration
      {
	typedef _Rep						rep;
	typedef _Period 					period;

	typedef typename __chrono_assert_rep_not_duration<
	  (!__is_duration<_Rep>::value)>::type		__rep_check;
	typedef typename __chrono_assert_period_is_ratio<
	  (__is_ratio<_Period>::value)>::type		__period_check;
	typedef typename __chrono_assert_period_positive<
	  (_Period::num > 0)>::type			__period_positive_check;

	CXX14_DETAIL_CONSTEXPR duration() : __r() { }

	template<typename _Rep2>
	  CXX14_DETAIL_CONSTEXPR explicit duration(const _Rep2& __rep,
	    __chrono_ctor_pass = __chrono_ctor_pass(),
	    typename enable_if<__duration_convert_ok<
	      is_convertible<_Rep2, rep>::value,
	      treat_as_floating_point<rep>::value,
	      !treat_as_floating_point<_Rep2>::value>::value>::type* = 0)
	  : __r(static_cast<rep>(__rep)) { }

	template<typename _Rep2, typename _Period2>
	  CXX14_DETAIL_CONSTEXPR duration(const duration<_Rep2, _Period2>& __d,
	    __chrono_ctor_pass = __chrono_ctor_pass(),
	    typename enable_if<__duration_dur_convert_ok<
	      treat_as_floating_point<rep>::value,
	      (ratio_divide<_Period2, period>::den == 1),
	      !treat_as_floating_point<_Rep2>::value>::value>::type* = 0)
	  : __r(duration_cast<duration>(__d).count()) { }

	CXX14_DETAIL_CONSTEXPR rep
	count() const
	{ return __r; }

	CXX14_DETAIL_CONSTEXPR duration
	operator+() const
	{ return *this; }

	CXX14_DETAIL_CONSTEXPR duration
	operator-() const
	{ return duration(-__r); }

	duration&
	operator++()
	{
	  ++__r;
	  return *this;
	}

	duration
	operator++(int)
	{ return duration(__r++); }

	duration&
	operator--()
	{
	  --__r;
	  return *this;
	}

	duration
	operator--(int)
	{ return duration(__r--); }

	duration&
	operator+=(const duration& __d)
	{
	  __r += __d.count();
	  return *this;
	}

	duration&
	operator-=(const duration& __d)
	{
	  __r -= __d.count();
	  return *this;
	}

	duration&
	operator*=(const rep& __rhs)
	{
	  __r *= __rhs;
	  return *this;
	}

	duration&
	operator/=(const rep& __rhs)
	{
	  __r /= __rhs;
	  return *this;
	}

	duration&
	operator%=(const rep& __rhs)
	{
	  __r %= __rhs;
	  return *this;
	}

	duration&
	operator%=(const duration& __d)
	{
	  __r %= __d.count();
	  return *this;
	}

	static CXX14_DETAIL_CONSTEXPR duration
	zero()
	{ return duration(duration_values<rep>::zero()); }

	static CXX14_DETAIL_CONSTEXPR duration
	(min)()
	{ return duration((duration_values<rep>::min)()); }

	static CXX14_DETAIL_CONSTEXPR duration
	(max)()
	{ return duration((duration_values<rep>::max)()); }

      private:
	rep __r;
      };

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR
      typename __duration_common_type<duration<_Rep1, _Period1>,
				     duration<_Rep2, _Period2> >::type
      operator+(const duration<_Rep1, _Period1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep1, _Period1>			__dur1;
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<__dur1,__dur2>::type
								__cd;
	return __cd(__cd(__lhs).count() + __cd(__rhs).count());
      }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR
      typename __duration_common_type<duration<_Rep1, _Period1>,
				     duration<_Rep2, _Period2> >::type
      operator-(const duration<_Rep1, _Period1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep1, _Period1>			__dur1;
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<__dur1,__dur2>::type
								__cd;
	return __cd(__cd(__lhs).count() - __cd(__rhs).count());
      }

    template<typename _Rep1, typename _Rep2, bool =
	     is_convertible<_Rep2,
			    typename __rep_common_type<_Rep1, _Rep2>::type>::value>
      struct __common_rep_type { };

    template<typename _Rep1, typename _Rep2>
      struct __common_rep_type<_Rep1, _Rep2, true>
      { typedef typename __rep_common_type<_Rep1, _Rep2>::type type; };

    template<typename _Rep1, typename _Period, typename _Rep2>
      CXX14_DETAIL_CONSTEXPR
      duration<typename __common_rep_type<_Rep1, _Rep2>::type, _Period>
      operator*(const duration<_Rep1, _Period>& __d, const _Rep2& __s)
      {
	typedef duration<typename __common_rep_type<_Rep1, _Rep2>::type, _Period>
	  __cd;
	return __cd(__cd(__d).count() * __s);
      }

    template<typename _Rep1, typename _Rep2, typename _Period>
      CXX14_DETAIL_CONSTEXPR
      duration<typename __common_rep_type<_Rep2, _Rep1>::type, _Period>
      operator*(const _Rep1& __s, const duration<_Rep2, _Period>& __d)
      { return __d * __s; }

    template<typename _Rep1, typename _Period, typename _Rep2>
      CXX14_DETAIL_CONSTEXPR
      duration<typename __common_rep_type<_Rep1, typename
	enable_if<!__is_duration<_Rep2>::value, _Rep2>::type>::type, _Period>
      operator/(const duration<_Rep1, _Period>& __d, const _Rep2& __s)
      {
	typedef duration<typename __rep_common_type<_Rep1, _Rep2>::type, _Period>
	  __cd;
	return __cd(__cd(__d).count() / __s);
      }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR
      typename __rep_common_type<_Rep1, _Rep2>::type
      operator/(const duration<_Rep1, _Period1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep1, _Period1>			__dur1;
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<__dur1,__dur2>::type
								__cd;
	return __cd(__lhs).count() / __cd(__rhs).count();
      }

    template<typename _Rep1, typename _Period, typename _Rep2>
      CXX14_DETAIL_CONSTEXPR
      duration<typename __common_rep_type<_Rep1, typename
	enable_if<!__is_duration<_Rep2>::value, _Rep2>::type>::type, _Period>
      operator%(const duration<_Rep1, _Period>& __d, const _Rep2& __s)
      {
	typedef duration<typename __rep_common_type<_Rep1, _Rep2>::type, _Period>
	  __cd;
	return __cd(__cd(__d).count() % __s);
      }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR
      typename __duration_common_type<duration<_Rep1, _Period1>,
				     duration<_Rep2, _Period2> >::type
      operator%(const duration<_Rep1, _Period1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep1, _Period1>			__dur1;
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<__dur1,__dur2>::type
								__cd;
	return __cd(__cd(__lhs).count() % __cd(__rhs).count());
      }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR bool
      operator==(const duration<_Rep1, _Period1>& __lhs,
		 const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep1, _Period1>			__dur1;
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<__dur1,__dur2>::type
								__ct;
	return __ct(__lhs).count() == __ct(__rhs).count();
      }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR bool
      operator<(const duration<_Rep1, _Period1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep1, _Period1>			__dur1;
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<__dur1,__dur2>::type
								__ct;
	return __ct(__lhs).count() < __ct(__rhs).count();
      }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR bool
      operator!=(const duration<_Rep1, _Period1>& __lhs,
		 const duration<_Rep2, _Period2>& __rhs)
      { return !(__lhs == __rhs); }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR bool
      operator<=(const duration<_Rep1, _Period1>& __lhs,
		 const duration<_Rep2, _Period2>& __rhs)
      { return !(__rhs < __lhs); }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR bool
      operator>(const duration<_Rep1, _Period1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      { return __rhs < __lhs; }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR bool
      operator>=(const duration<_Rep1, _Period1>& __lhs,
		 const duration<_Rep2, _Period2>& __rhs)
      { return !(__lhs < __rhs); }

    typedef duration<int64_t, nano> 	    nanoseconds;

    typedef duration<int64_t, micro> 	    microseconds;

    typedef duration<int64_t, milli> 	    milliseconds;

    typedef duration<int64_t> 		    seconds;

    typedef duration<int64_t, ratio< 60> >   minutes;

    typedef duration<int64_t, ratio<3600> >  hours;

    template<typename _Clock, typename _Dur>
      struct time_point
      {
	typedef _Clock			  			clock;
	typedef _Dur		  				duration;
	typedef typename duration::rep	  			rep;
	typedef typename duration::period			period;

	CXX14_DETAIL_CONSTEXPR time_point() : __d(duration::zero())
	{ }

	CXX14_DETAIL_CONSTEXPR explicit time_point(const duration& __dur)
	: __d(__dur)
	{ }

	template<typename _Dur2>
	  CXX14_DETAIL_CONSTEXPR time_point(const time_point<clock, _Dur2>& __t,
	    __chrono_ctor_pass = __chrono_ctor_pass(),
	    typename enable_if<is_convertible<_Dur2, _Dur>::value>::type* = 0)
	  : __d(__t.time_since_epoch())
	  { }

	CXX14_DETAIL_CONSTEXPR duration
	time_since_epoch() const
	{ return __d; }

	time_point&
	operator+=(const duration& __dur)
	{
	  __d += __dur;
	  return *this;
	}

	time_point&
	operator-=(const duration& __dur)
	{
	  __d -= __dur;
	  return *this;
	}

	static CXX14_DETAIL_CONSTEXPR time_point
	(min)()
	{ return time_point((duration::min)()); }

	static CXX14_DETAIL_CONSTEXPR time_point
	(max)()
	{ return time_point((duration::max)()); }

      private:
	duration __d;
      };

    template<typename _ToDur, typename _Clock, typename _Dur>
      CXX14_DETAIL_CONSTEXPR typename enable_if<__is_duration<_ToDur>::value,
			 time_point<_Clock, _ToDur> >::type
      time_point_cast(const time_point<_Clock, _Dur>& __t)
      {
	typedef time_point<_Clock, _ToDur> 			__time_point;
	return __time_point(duration_cast<_ToDur>(__t.time_since_epoch()));
      }

    template<typename _Clock, typename _Dur1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR time_point<_Clock,
	typename __duration_common_type<_Dur1,
	  duration<_Rep2, _Period2> >::type>
      operator+(const time_point<_Clock, _Dur1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<_Dur1,__dur2>::type __ct;
	typedef time_point<_Clock, __ct> 			__time_point;
	return __time_point(__lhs.time_since_epoch() + __rhs);
      }

    template<typename _Rep1, typename _Period1,
	     typename _Clock, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR time_point<_Clock,
	typename __duration_common_type<duration<_Rep1, _Period1>,
	  _Dur2>::type>
      operator+(const duration<_Rep1, _Period1>& __lhs,
		const time_point<_Clock, _Dur2>& __rhs)
      {
	typedef duration<_Rep1, _Period1>			__dur1;
	typedef typename __duration_common_type<__dur1,_Dur2>::type __ct;
	typedef time_point<_Clock, __ct> 			__time_point;
	return __time_point(__rhs.time_since_epoch() + __lhs);
      }

    template<typename _Clock, typename _Dur1,
	     typename _Rep2, typename _Period2>
      CXX14_DETAIL_CONSTEXPR time_point<_Clock,
	typename __duration_common_type<_Dur1,
	  duration<_Rep2, _Period2> >::type>
      operator-(const time_point<_Clock, _Dur1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      {
	typedef duration<_Rep2, _Period2>			__dur2;
	typedef typename __duration_common_type<_Dur1,__dur2>::type __ct;
	typedef time_point<_Clock, __ct> 			__time_point;
	return __time_point(__lhs.time_since_epoch() -__rhs);
      }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR
      typename __duration_common_type<_Dur1, _Dur2>::type
      operator-(const time_point<_Clock, _Dur1>& __lhs,
		const time_point<_Clock, _Dur2>& __rhs)
      { return __lhs.time_since_epoch() - __rhs.time_since_epoch(); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR bool
      operator==(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return __lhs.time_since_epoch() == __rhs.time_since_epoch(); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR bool
      operator!=(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return !(__lhs == __rhs); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR bool
      operator<(const time_point<_Clock, _Dur1>& __lhs,
		const time_point<_Clock, _Dur2>& __rhs)
      { return  __lhs.time_since_epoch() < __rhs.time_since_epoch(); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR bool
      operator<=(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return !(__rhs < __lhs); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR bool
      operator>(const time_point<_Clock, _Dur1>& __lhs,
		const time_point<_Clock, _Dur2>& __rhs)
      { return __rhs < __lhs; }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      CXX14_DETAIL_CONSTEXPR bool
      operator>=(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return !(__lhs < __rhs); }


    template<bool _IsSteady>
      struct __clock_steady_flag
      {
	static const CXX14_DETAIL_CONSTEXPR bool is_steady = _IsSteady;
      };

    template<bool _IsSteady>
      const CXX14_DETAIL_CONSTEXPR bool __clock_steady_flag<_IsSteady>::is_steady;

    struct system_clock : __clock_steady_flag<false>
    {
      typedef chrono::nanoseconds     				duration;
      typedef duration::rep    					rep;
      typedef duration::period 					period;
      typedef chrono::time_point<system_clock, duration> 	time_point;

      typedef __chrono_assert_clock_min_check<
	is_signed<rep>::value>::type			__min_check;

      static time_point
      now() noexcept;

      static ::std::time_t
      to_time_t(const time_point& __t) noexcept
      {
	return ::std::time_t(duration_cast<chrono::seconds>
			   (__t.time_since_epoch()).count());
      }

      static time_point
      from_time_t(::std::time_t __t) noexcept
      {
	typedef chrono::time_point<system_clock, seconds>	__from;
	return time_point_cast<system_clock::duration>
	       (__from(chrono::seconds(__t)));
      }
    };



#if CXX14_CHRONO_HAS_STEADY_CLOCK
    struct steady_clock : __clock_steady_flag<true>
    {
      typedef chrono::nanoseconds 				duration;
      typedef duration::rep	  				rep;
      typedef duration::period	  				period;
      typedef chrono::time_point<steady_clock, duration> 	time_point;

      static time_point
      now() noexcept;
    };
#endif


    typedef system_clock high_resolution_clock;

  inline system_clock::time_point
  system_clock::now() noexcept
  {
    typedef system_clock::duration __dur;
    return time_point(__dur(static_cast<__dur::rep>(
	::cxx14::detail::platform::backend_clock::now_wall_ns())));
  }

#if CXX14_CHRONO_HAS_STEADY_CLOCK
  inline steady_clock::time_point
  steady_clock::now() noexcept
  {
    typedef steady_clock::duration __dur;
    return time_point(__dur(static_cast<__dur::rep>(
	::cxx14::detail::platform::backend_clock::now_monotonic_ns())));
  }
#endif

  }

  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none>
    {
      typedef typename chrono::__duration_common_type<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2> >::type type;
    };

  template<typename _Clock, typename _Dur1, typename _Dur2>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none>
    {
      typedef typename chrono::__timepoint_common_type<
	_Clock, _Dur1, _Dur2>::type type;
    };

  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2,
	   typename _Rep3, typename _Period3>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       chrono::duration<_Rep3, _Period3>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none,
		       ::cxx14::none, ::cxx14::none>
    {
      typedef typename chrono::__duration_common_type3<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2>,
	chrono::duration<_Rep3, _Period3> >::type type;
    };

  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2,
	   typename _Rep3, typename _Period3,
	   typename _Rep4, typename _Period4>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       chrono::duration<_Rep3, _Period3>,
		       chrono::duration<_Rep4, _Period4>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none,
		       ::cxx14::none>
    {
      typedef typename chrono::__duration_common_type4<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2>,
	chrono::duration<_Rep3, _Period3>,
	chrono::duration<_Rep4, _Period4> >::type type;
    };

  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2,
	   typename _Rep3, typename _Period3,
	   typename _Rep4, typename _Period4,
	   typename _Rep5, typename _Period5>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       chrono::duration<_Rep3, _Period3>,
		       chrono::duration<_Rep4, _Period4>,
		       chrono::duration<_Rep5, _Period5>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none>
    {
      typedef typename chrono::__duration_common_type5<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2>,
	chrono::duration<_Rep3, _Period3>,
	chrono::duration<_Rep4, _Period4>,
	chrono::duration<_Rep5, _Period5> >::type type;
    };

  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2,
	   typename _Rep3, typename _Period3,
	   typename _Rep4, typename _Period4,
	   typename _Rep5, typename _Period5,
	   typename _Rep6, typename _Period6>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       chrono::duration<_Rep3, _Period3>,
		       chrono::duration<_Rep4, _Period4>,
		       chrono::duration<_Rep5, _Period5>,
		       chrono::duration<_Rep6, _Period6>,
		       ::cxx14::none, ::cxx14::none>
    {
      typedef typename chrono::__duration_common_type6<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2>,
	chrono::duration<_Rep3, _Period3>,
	chrono::duration<_Rep4, _Period4>,
	chrono::duration<_Rep5, _Period5>,
	chrono::duration<_Rep6, _Period6> >::type type;
    };

  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2,
	   typename _Rep3, typename _Period3,
	   typename _Rep4, typename _Period4,
	   typename _Rep5, typename _Period5,
	   typename _Rep6, typename _Period6,
	   typename _Rep7, typename _Period7>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       chrono::duration<_Rep3, _Period3>,
		       chrono::duration<_Rep4, _Period4>,
		       chrono::duration<_Rep5, _Period5>,
		       chrono::duration<_Rep6, _Period6>,
		       chrono::duration<_Rep7, _Period7>,
		       ::cxx14::none>
    {
      typedef typename chrono::__duration_common_type7<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2>,
	chrono::duration<_Rep3, _Period3>,
	chrono::duration<_Rep4, _Period4>,
	chrono::duration<_Rep5, _Period5>,
	chrono::duration<_Rep6, _Period6>,
	chrono::duration<_Rep7, _Period7> >::type type;
    };

  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2,
	   typename _Rep3, typename _Period3,
	   typename _Rep4, typename _Period4,
	   typename _Rep5, typename _Period5,
	   typename _Rep6, typename _Period6,
	   typename _Rep7, typename _Period7,
	   typename _Rep8, typename _Period8>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       chrono::duration<_Rep3, _Period3>,
		       chrono::duration<_Rep4, _Period4>,
		       chrono::duration<_Rep5, _Period5>,
		       chrono::duration<_Rep6, _Period6>,
		       chrono::duration<_Rep7, _Period7>,
		       chrono::duration<_Rep8, _Period8> >
    {
      typedef typename chrono::__duration_common_type8<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2>,
	chrono::duration<_Rep3, _Period3>,
	chrono::duration<_Rep4, _Period4>,
	chrono::duration<_Rep5, _Period5>,
	chrono::duration<_Rep6, _Period6>,
	chrono::duration<_Rep7, _Period7>,
	chrono::duration<_Rep8, _Period8> >::type type;
    };

  template<typename _Clock,
	   typename _Dur1, typename _Dur2, typename _Dur3>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       chrono::time_point<_Clock, _Dur3>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none,
		       ::cxx14::none, ::cxx14::none>
    {
      typedef chrono::time_point<_Clock,
	typename chrono::__duration_common_type3<_Dur1, _Dur2,
						 _Dur3>::type> type;
    };

  template<typename _Clock,
	   typename _Dur1, typename _Dur2, typename _Dur3, typename _Dur4>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       chrono::time_point<_Clock, _Dur3>,
		       chrono::time_point<_Clock, _Dur4>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none,
		       ::cxx14::none>
    {
      typedef chrono::time_point<_Clock,
	typename chrono::__duration_common_type4<_Dur1, _Dur2, _Dur3,
						 _Dur4>::type> type;
    };

  template<typename _Clock,
	   typename _Dur1, typename _Dur2, typename _Dur3, typename _Dur4,
	   typename _Dur5>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       chrono::time_point<_Clock, _Dur3>,
		       chrono::time_point<_Clock, _Dur4>,
		       chrono::time_point<_Clock, _Dur5>,
		       ::cxx14::none, ::cxx14::none, ::cxx14::none>
    {
      typedef chrono::time_point<_Clock,
	typename chrono::__duration_common_type5<_Dur1, _Dur2, _Dur3, _Dur4,
						 _Dur5>::type> type;
    };

  template<typename _Clock,
	   typename _Dur1, typename _Dur2, typename _Dur3, typename _Dur4,
	   typename _Dur5, typename _Dur6>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       chrono::time_point<_Clock, _Dur3>,
		       chrono::time_point<_Clock, _Dur4>,
		       chrono::time_point<_Clock, _Dur5>,
		       chrono::time_point<_Clock, _Dur6>,
		       ::cxx14::none, ::cxx14::none>
    {
      typedef chrono::time_point<_Clock,
	typename chrono::__duration_common_type6<_Dur1, _Dur2, _Dur3, _Dur4,
						 _Dur5, _Dur6>::type> type;
    };

  template<typename _Clock,
	   typename _Dur1, typename _Dur2, typename _Dur3, typename _Dur4,
	   typename _Dur5, typename _Dur6, typename _Dur7>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       chrono::time_point<_Clock, _Dur3>,
		       chrono::time_point<_Clock, _Dur4>,
		       chrono::time_point<_Clock, _Dur5>,
		       chrono::time_point<_Clock, _Dur6>,
		       chrono::time_point<_Clock, _Dur7>,
		       ::cxx14::none>
    {
      typedef chrono::time_point<_Clock,
	typename chrono::__duration_common_type7<_Dur1, _Dur2, _Dur3, _Dur4,
						 _Dur5, _Dur6,
						 _Dur7>::type> type;
    };

  template<typename _Clock,
	   typename _Dur1, typename _Dur2, typename _Dur3, typename _Dur4,
	   typename _Dur5, typename _Dur6, typename _Dur7, typename _Dur8>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       chrono::time_point<_Clock, _Dur3>,
		       chrono::time_point<_Clock, _Dur4>,
		       chrono::time_point<_Clock, _Dur5>,
		       chrono::time_point<_Clock, _Dur6>,
		       chrono::time_point<_Clock, _Dur7>,
		       chrono::time_point<_Clock, _Dur8> >
    {
      typedef chrono::time_point<_Clock,
	typename chrono::__duration_common_type8<_Dur1, _Dur2, _Dur3, _Dur4,
						 _Dur5, _Dur6, _Dur7,
						 _Dur8>::type> type;
    };
}

# if CXX14_COMPILER_KNOWN
#  pragma pop_macro("noexcept")
#  pragma pop_macro("constexpr")
# else
#  undef noexcept
#  undef constexpr
# endif

#endif
