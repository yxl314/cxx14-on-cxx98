#ifndef _CXX14_CHRONO_HPP
#define _CXX14_CHRONO_HPP 1

// 与 GCC 6.4 原文一致：库头声明为 system header，抑制编译器在库内部
// 实现细节（如模板 enable_if 条件、long long 扩展类型）上的诊断噪音；
// C++14 libstdc++ 的每个公共头都有这一行。
#if defined(__GNUC__)
# pragma GCC system_header
#endif

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <chrono>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2008-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/chrono/chrono.hpp —— 时间库（GCC 6.4 C++14 源码改造，C++98 实现）
//
// 本文件按 docs/STL与并发_缺口盘点.md §0 的硬性口径，**逐段拷贝** GCC 6.4
// libstdc++ `<chrono>`（890 行）的 C++14 分支，只做 C++98 词汇替换：
//
//   GCC 6.4 原文（C++14）                       本文件（C++98）
//   ---------------------------------------     ---------------------------------
//   constexpr（函数/构造/成员）               -> 去掉（C++98 无）
//   noexcept                                  -> throw()
//   static_assert(C, "msg")                   -> typedef typename __chrono_assert_*
//                                                 <C>::type（false 特化未定义 →
//                                                 "invalid use of incomplete type"）
//   common_type<duration...> / <rep...>       -> __duration_common_type /
//                                                 __rep_common_type（__typeof__ 推导）
//   inline namespace _V2                      -> 去掉（C++98 无 inline namespace；
//                                                 system_clock/steady_clock 直接定义）
//   duration() = default / ~duration() = default
//                                             -> 默认构造/析构保持隐式语义（默认构造
//                                                 对 rep 做零初始化，见文档"近似"）
//   template<..., typename = enable_if<...>>   -> 追加一个带默认实参的
//                                                 enable_if<...>::type* 形参
//   template<typename _Rep2 = rep>            -> 普通成员（约束移到文档；对浮点 rep
//                                                 调用 %= 的拒绝从"无此重载"变为
//                                                 函数体实例化错误，见矩阵）
//   chrono_literals（operator""ns 等）        -> 跳过（C++98 无用户定义字面量）
//   __duration_cast_impl 四路分派/ratio 运算  -> 逐字保留
//
// 移动语义/可变参数：GCC 6.4 `<chrono>` 的 duration/time_point 只声明拷贝构造与
// 算术，无 T&& 重载、无变参模板，故本文件无 cxx14::tag/rvalue 载体需求，也不引入
// 任何 C++11 标准设施（<chrono>/<ratio> 正是本模块要实现的对象）。
//
// "GCC 源 → 保留/改写/跳过"矩阵见 docs/chrono_ratio_对齐.md。
// ===========================================================================

#include <cxx14/chrono/ratio.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <ctime>
#include <limits>

/* 平台三分支（深度扫描 T3；探测宏见 detail/platform.hpp）：
 *   * Windows（_WIN32，非 Cygwin）：<windows.h> 的 FILETIME/QueryPerformanceCounter；
 *   * POSIX：<sys/time.h> 的 gettimeofday +（有 syscall 时）syscall(SYS_clock_gettime)；
 *   * 其他（无 POSIX 的裸平台）：仅 C89 <time.h>，now() 退化为 time() 的秒级
 *     墙钟（steady_clock 仍保持 is_steady 口径，见文件末尾"已知边界"）。
 * 这样本头在没有 <sys/time.h>/<windows.h> 的平台上也能编译。 */
#include <cxx14/detail/platform.hpp>

#if CXX14_PLATFORM_WINDOWS
# include <windows.h>
#elif CXX14_PLATFORM_POSIX
# include <sys/time.h>
# include <time.h>
# if CXX14_PLATFORM_HAS_SYSCALL
#  include <sys/syscall.h>
#  include <unistd.h>
# endif
#else
/* 非 POSIX / 非 Windows：只有 C89 <time.h>（time()）。 */
# include <time.h>
#endif

// GCC 6.4 原文的 constexpr/noexcept 在 C++98 不存在；与 detail/ext_shim.hpp 的
// nullptr→0 / final→空 同一手法，用空宏 / throw() 逐字保留原文关键字
// （C++11+ 模式不定义，保留原生语义）。本头末尾 #undef。
#if defined(__cplusplus) && __cplusplus < 201103L
# define constexpr
# define noexcept throw()
#endif

namespace cxx14
{

using ::std::numeric_limits;

namespace chrono
{

    template<typename _Rep, typename _Period = ratio<1> >
      struct duration;

    template<typename _Clock, typename _Dur = typename _Clock::duration>
      struct time_point;

  // C++98 的 static_assert 模拟（与 ratio.hpp 同一手法）：真特化定义 type，
  // 假特化只有声明；实例化错误文本里带模板名，便于负向测试精确匹配。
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

  // 转换构造约束的真值组合。GCC 原文直接写在 enable_if 实参里；GCC 4.4 对
  // 函数模板默认实参中的 `A && (B || C)` / `A || (B && C)` 会误报
  // -Wparentheses 于实例化点，这里把组合下沉到类模板（语义不变，零告警）。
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

  // C++98 没有 decltype/common_type；用 __typeof__ 在未求值表达式上推导 C++14
  // common_type<Rep1, Rep2> 的等价结果（算术类型上就是 usual arithmetic
  // conversions 的结果类型）。GCC 原文的 common_type 还承担 SFINAE 包装，本库
  // 对 duration 自己的运算已用 __duration_common_type 直接给出。
  template<typename _Tp>
    _Tp& __declval_rep();

  template<typename _Tp, typename _Up>
    struct __rep_common_type
    {
      typedef __typeof__(__declval_rep<_Tp>() + __declval_rep<_Up>()) type;
    };

  template<typename _ToRep, typename _Rep>
    struct __cast_common_rep
    {
      typedef typename __rep_common_type<
	typename __rep_common_type<_ToRep, _Rep>::type,
	intmax_t>::type type;
    };

  // 20.11.4.3 specialization of common_type (for duration)；GCC 原文经
  // __success_type/__failure_type 做 SFINAE 包装，C++98 直接给出 type
  // （非法 rep/period 组合的报错点从重载决议后移，见文档矩阵）。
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

  // 20.11.4.3 specialization of common_type (for time_point)
  template<typename _Clock, typename _Dur1, typename _Dur2>
    struct __timepoint_common_type
    {
      typedef time_point<_Clock,
	typename __duration_common_type<_Dur1, _Dur2>::type> type;
    };

    // Primary template for duration_cast impl.
    template<typename _ToDur, typename _CF, typename _CR,
	     bool _NumIsOne = false, bool _DenIsOne = false>
      struct __duration_cast_impl
      {
	template<typename _Rep, typename _Period>
	  static constexpr _ToDur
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
	  static constexpr _ToDur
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
	  static constexpr _ToDur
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
	  static constexpr _ToDur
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

    /// duration_cast
    template<typename _ToDur, typename _Rep, typename _Period>
      constexpr typename enable_if<__is_duration<_ToDur>::value,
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

    /// treat_as_floating_point
    template<typename _Rep>
      struct treat_as_floating_point
      : is_floating_point<_Rep>
      { };

    // C++14 numeric_limits<T>::lowest()（C++11 起）的等价物：浮点取 -max，
    // 整型取 min（与 lowest 同值）。
    template<typename _Rep, bool = is_floating_point<_Rep>::value>
      struct __rep_lowest
      {
	static _Rep
	get()
	{ return numeric_limits<_Rep>::min(); }
      };

    template<typename _Rep>
      struct __rep_lowest<_Rep, true>
      {
	static _Rep
	get()
	{ return -numeric_limits<_Rep>::max(); }
      };

    /// duration_values
    template<typename _Rep>
      struct duration_values
      {
	static constexpr _Rep
	zero()
	{ return _Rep(0); }

	static constexpr _Rep
	max()
	{ return numeric_limits<_Rep>::max(); }

	static constexpr _Rep
	min()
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

    /// duration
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

	// 20.11.5.1 construction / copy / destroy
	// GCC 原文：constexpr duration() = default;（rep 不初始化）
	// C++98 取确定初始化的等价做法（rep 零初始化），差异见文档"近似"。
	duration() : __r() { }

	// NB: Make constexpr implicit. This cannot be explicitly
	// constexpr, as any UDT that is not a literal type with a
	// constexpr copy constructor will be ill-formed.
	// C++98：拷贝构造/拷贝赋值/析构保持隐式。

	template<typename _Rep2>
	  explicit duration(const _Rep2& __rep,
	    typename enable_if<__duration_convert_ok<
	      is_convertible<_Rep2, rep>::value,
	      treat_as_floating_point<rep>::value,
	      !treat_as_floating_point<_Rep2>::value>::value>::type* = 0)
	  : __r(static_cast<rep>(__rep)) { }

	template<typename _Rep2, typename _Period2>
	  duration(const duration<_Rep2, _Period2>& __d,
	    typename enable_if<__duration_dur_convert_ok<
	      treat_as_floating_point<rep>::value,
	      (ratio_divide<_Period2, period>::den == 1),
	      !treat_as_floating_point<_Rep2>::value>::value>::type* = 0)
	  : __r(duration_cast<duration>(__d).count()) { }

	// 20.11.5.2 observer
	rep
	count() const
	{ return __r; }

	// 20.11.5.3 arithmetic
	duration
	operator+() const
	{ return *this; }

	duration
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

	// DR 934.
	// GCC 原文为 template<typename _Rep2 = rep> + enable_if 约束；C++98 的
	// 函数模板没有默认模板实参，这里保留为普通成员（约束在文档中说明：
	// 浮点 rep 调用 %= 时在成员函数体内报 invalid operands）。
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

	// 20.11.5.4 special values
	static constexpr duration
	zero()
	{ return duration(duration_values<rep>::zero()); }

	static constexpr duration
	min()
	{ return duration(duration_values<rep>::min()); }

	static constexpr duration
	max()
	{ return duration(duration_values<rep>::max()); }

      private:
	rep __r;
      };

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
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
      duration<typename __common_rep_type<_Rep1, _Rep2>::type, _Period>
      operator*(const duration<_Rep1, _Period>& __d, const _Rep2& __s)
      {
	typedef duration<typename __common_rep_type<_Rep1, _Rep2>::type, _Period>
	  __cd;
	return __cd(__cd(__d).count() * __s);
      }

    template<typename _Rep1, typename _Rep2, typename _Period>
      duration<typename __common_rep_type<_Rep2, _Rep1>::type, _Period>
      operator*(const _Rep1& __s, const duration<_Rep2, _Period>& __d)
      { return __d * __s; }

    template<typename _Rep1, typename _Period, typename _Rep2>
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

    // DR 934.
    template<typename _Rep1, typename _Period, typename _Rep2>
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

    // comparisons
    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      bool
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
      bool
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
      bool
      operator!=(const duration<_Rep1, _Period1>& __lhs,
		 const duration<_Rep2, _Period2>& __rhs)
      { return !(__lhs == __rhs); }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      bool
      operator<=(const duration<_Rep1, _Period1>& __lhs,
		 const duration<_Rep2, _Period2>& __rhs)
      { return !(__rhs < __lhs); }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      bool
      operator>(const duration<_Rep1, _Period1>& __lhs,
		const duration<_Rep2, _Period2>& __rhs)
      { return __rhs < __lhs; }

    template<typename _Rep1, typename _Period1,
	     typename _Rep2, typename _Period2>
      bool
      operator>=(const duration<_Rep1, _Period1>& __lhs,
		 const duration<_Rep2, _Period2>& __rhs)
      { return !(__lhs < __rhs); }

    /// nanoseconds
    typedef duration<int64_t, nano> 	    nanoseconds;

    /// microseconds
    typedef duration<int64_t, micro> 	    microseconds;

    /// milliseconds
    typedef duration<int64_t, milli> 	    milliseconds;

    /// seconds
    typedef duration<int64_t> 		    seconds;

    /// minutes
    typedef duration<int64_t, ratio< 60> >   minutes;

    /// hours
    typedef duration<int64_t, ratio<3600> >  hours;

    /// time_point
    template<typename _Clock, typename _Dur>
      struct time_point
      {
	typedef _Clock			  			clock;
	typedef _Dur		  				duration;
	typedef typename duration::rep	  			rep;
	typedef typename duration::period			period;

	time_point() : __d(duration::zero())
	{ }

	explicit time_point(const duration& __dur)
	: __d(__dur)
	{ }

	// conversions
	template<typename _Dur2>
	  time_point(const time_point<clock, _Dur2>& __t,
	    typename enable_if<is_convertible<_Dur2, _Dur>::value>::type* = 0)
	  : __d(__t.time_since_epoch())
	  { }

	// observer
	duration
	time_since_epoch() const
	{ return __d; }

	// arithmetic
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

	// special values
	static constexpr time_point
	min()
	{ return time_point(duration::min()); }

	static constexpr time_point
	max()
	{ return time_point(duration::max()); }

      private:
	duration __d;
      };

    /// time_point_cast
    template<typename _ToDur, typename _Clock, typename _Dur>
      constexpr typename enable_if<__is_duration<_ToDur>::value,
			 time_point<_Clock, _ToDur> >::type
      time_point_cast(const time_point<_Clock, _Dur>& __t)
      {
	typedef time_point<_Clock, _ToDur> 			__time_point;
	return __time_point(duration_cast<_ToDur>(__t.time_since_epoch()));
      }

    template<typename _Clock, typename _Dur1,
	     typename _Rep2, typename _Period2>
      time_point<_Clock,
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
      time_point<_Clock,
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
      time_point<_Clock,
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
      typename __duration_common_type<_Dur1, _Dur2>::type
      operator-(const time_point<_Clock, _Dur1>& __lhs,
		const time_point<_Clock, _Dur2>& __rhs)
      { return __lhs.time_since_epoch() - __rhs.time_since_epoch(); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      bool
      operator==(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return __lhs.time_since_epoch() == __rhs.time_since_epoch(); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      bool
      operator!=(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return !(__lhs == __rhs); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      bool
      operator<(const time_point<_Clock, _Dur1>& __lhs,
		const time_point<_Clock, _Dur2>& __rhs)
      { return  __lhs.time_since_epoch() < __rhs.time_since_epoch(); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      bool
      operator<=(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return !(__rhs < __lhs); }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      bool
      operator>(const time_point<_Clock, _Dur1>& __lhs,
		const time_point<_Clock, _Dur2>& __rhs)
      { return __rhs < __lhs; }

    template<typename _Clock, typename _Dur1, typename _Dur2>
      bool
      operator>=(const time_point<_Clock, _Dur1>& __lhs,
		 const time_point<_Clock, _Dur2>& __rhs)
      { return !(__lhs < __rhs); }


    // Clocks. 

    // Why nanosecond resolution as the default?  
    // Why have std::system_clock always count in the higest
    // resolution (ie nanoseconds), even if on some OSes the low 3
    // or 9 decimal digits will be always zero? This allows later
    // implementations to change the system_clock::now()
    // implementation any time to provide better resolution without
    // changing function signature or units.

    // To support the (forward) evolution of the library's defined
    // clocks, wrap inside inline namespace so that the current
    // defintions of system_clock, steady_clock, and
    // high_resolution_clock types are uniquely mangled. This way, new
    // code can use the latests clocks, while the library can contain
    // compatibility definitions for previous versions.  At some
    // point, when these clocks settle down, the inlined namespaces
    // can be removed.  XXX GLIBCXX_ABI Deprecated
    // C++98 没有 inline namespace：命名空间版本化标注（_V2）跳过，两个 clock
    // 直接定义在 cxx14::chrono（差异见文档矩阵）。

    /**
     *  @brief System clock.
     *
     *  Time returned represents wall time from the system-wide clock.
    */
    struct system_clock
    {
      typedef chrono::nanoseconds     				duration;
      typedef duration::rep    					rep;
      typedef duration::period 					period;
      typedef chrono::time_point<system_clock, duration> 	time_point;

      // GCC 原文：static_assert(duration::min() < duration::zero(), ...)；
      // constexpr 函数值在 C++98 不是常量表达式，改用 rep 的有符号性判定
      // （本库 clock 的 rep 是 int64_t，有符号 ⇒ 该断言成立；见文档矩阵）。
      typedef __chrono_assert_clock_min_check<
	is_signed<rep>::value>::type			__min_check;

      static const bool is_steady = false;

      static time_point
      now() noexcept;

      // Map to C API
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


    /**
     *  @brief Monotonic clock
     *
     *  Time returned has the property of only increasing at a uniform rate.
    */
    struct steady_clock
    {
      typedef chrono::nanoseconds 				duration;
      typedef duration::rep	  				rep;
      typedef duration::period	  				period;
      typedef chrono::time_point<steady_clock, duration> 	time_point;

      static const bool is_steady = true;

      static time_point
      now() noexcept;
    };


    /**
     *  @brief Highest-resolution clock
     *
     *  This is the clock "with the shortest tick period." Alias to
     *  std::system_clock until higher-than-nanosecond definitions
     *  become feasible.
    */
    typedef system_clock high_resolution_clock;

  // ---------------------------------------------------------------------------
  // 时钟后端（GCC 原文 now() 定义在 src/c++11/chrono.cc；本库为纯头文件实现，
  // 定义放在本头末尾，仍保持"类内声明 + 类外定义"的原文结构）。
  // 三分支（深度扫描 T3，宏见 detail/platform.hpp）：
  //   Windows（CXX14_PLATFORM_WINDOWS）：
  //     system_clock 用 GetSystemTimeAsFileTime（1601 纪元减去 Unix 纪元偏移）；
  //     steady_clock 用 QueryPerformanceCounter。
  //   POSIX（CXX14_PLATFORM_POSIX）：
  //     system_clock 用 gettimeofday；
  //     steady_clock 用 CLOCK_MONOTONIC——有 syscall(SYS_*) 时走
  //     syscall(SYS_clock_gettime)（el6 的 clock_gettime 在 librt，直接调用
  //     需 -lrt；走 libc 的 syscall() 可免链接依赖），否则调用 libc 包装。
  //   其他（非 POSIX/非 Windows）：
  //     仅 <time.h> 的 time()，秒级墙钟退化；steady_clock 退化为 system_clock。
  // ---------------------------------------------------------------------------

#if CXX14_PLATFORM_WINDOWS
  inline system_clock::time_point
  system_clock::now() noexcept
  {
    typedef system_clock::duration __dur;
    FILETIME __ft;
    GetSystemTimeAsFileTime(&__ft);
    ULARGE_INTEGER __u;
    __u.LowPart = __ft.dwLowDateTime;
    __u.HighPart = __ft.dwHighDateTime;
    // 100ns 单位；Unix 纪元偏移 116444736000000000（100ns）= 116444736 s。
    return time_point(__dur((__u.QuadPart
	- __dur::rep(116444736) * __dur::rep(1000000000)) * __dur::rep(100)));
  }

  inline steady_clock::time_point
  steady_clock::now() noexcept
  {
    typedef steady_clock::duration __dur;
    LARGE_INTEGER __c, __f;
    QueryPerformanceCounter(&__c);
    QueryPerformanceFrequency(&__f);
    __dur::rep __sec =
	__dur::rep(__c.QuadPart / __f.QuadPart) * __dur::rep(1000000000);
    __dur::rep __frac =
	__dur::rep(__c.QuadPart % __f.QuadPart) * __dur::rep(1000000000)
	/ __dur::rep(__f.QuadPart);
    return time_point(__dur(__sec + __frac));
  }
#elif CXX14_PLATFORM_POSIX
  inline system_clock::time_point
  system_clock::now() noexcept
  {
    typedef system_clock::duration __dur;
    struct timeval __tv;
    gettimeofday(&__tv, 0);
    return time_point(__dur(
	__dur::rep(__tv.tv_sec) * __dur::rep(1000000000)
	+ __dur::rep(__tv.tv_usec) * __dur::rep(1000)));
  }

  inline steady_clock::time_point
  steady_clock::now() noexcept
  {
# if CXX14_PLATFORM_HAS_SYSCALL
    typedef steady_clock::duration __dur;
    struct timespec __ts;
    syscall(SYS_clock_gettime, CLOCK_MONOTONIC, &__ts);
    return time_point(__dur(
	__dur::rep(__ts.tv_sec) * __dur::rep(1000000000)
	+ __dur::rep(__ts.tv_nsec)));
# elif CXX14_PLATFORM_HAS_CLOCK_GETTIME
    typedef steady_clock::duration __dur;
    struct timespec __ts;
    ::clock_gettime(CLOCK_MONOTONIC, &__ts);
    return time_point(__dur(
	__dur::rep(__ts.tv_sec) * __dur::rep(1000000000)
	+ __dur::rep(__ts.tv_nsec)));
# else
    // 无 CLOCK_MONOTONIC 的 POSIX 平台退化为墙钟（is_steady 仍为 true 以
    // 保持 C++14 接口形状；见文档"已知边界"）。
    return time_point(system_clock::now().time_since_epoch());
# endif
  }
#else
  /* 其他平台（非 POSIX/非 Windows，例如无系统线程的裸机/RTOS）：只有 C89
   * <time.h> 的 time()，退化为**秒级墙钟**（system_clock 与 steady_clock 同源；
   * steady_clock::is_steady 按 C++14 接口形状保持 true，属文档化近似）。 */
  inline system_clock::time_point
  system_clock::now() noexcept
  {
    typedef system_clock::duration __dur;
    return time_point(__dur(__dur::rep(::time(0)) * __dur::rep(1000000000)));
  }

  inline steady_clock::time_point
  steady_clock::now() noexcept
  {
    return time_point(system_clock::now().time_since_epoch());
  }
#endif

  // C++14 chrono_literals（operator""ns 等）依赖用户定义字面量（C++11 语法）
  // 与 <bits/parse_numbers.h>，C++98 无法表达 → 不实现（文档化）；请用
  // chrono::seconds(3) / duration 显式构造形式。

  } // namespace chrono
} // namespace cxx14

#if defined(__cplusplus) && __cplusplus < 201103L
# undef constexpr
# undef noexcept
#endif

#endif // _CXX14_CHRONO_HPP
