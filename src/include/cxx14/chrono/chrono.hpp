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
// 依据：docs/cxx14差分-05-时间.md（差分清单）、docs/cxx14模拟-05-时间.md
// （A/B/C/D 判定）、docs/cxx14兼容说明.md §10（平台层约束）。本文件按 GCC 6.4
// libstdc++ `<chrono>`（890 行）的 C++14 分支逐段改造，只做 C++98 词汇替换：
//
//   GCC 6.4 原文（C++14）                       本文件（C++98）
//   ---------------------------------------     ---------------------------------
//   constexpr（函数/构造/成员）               -> 去掉（C++98 无）
//   noexcept                                  -> throw()
//   static_assert(C, "msg")                   -> typedef typename __chrono_assert_*
//                                                 <C>::type（false 特化未定义 →
//                                                 "invalid use of incomplete type"）
//   common_type<duration...> / <rep...>       -> 内部运算用 __duration_common_type /
//                                                 __rep_common_type（__typeof__ 推导）；
//                                                 公开 cxx14::common_type 特化在
//                                                 本头末尾（20.11.4.3，逐项等价）
//   inline namespace _V2                      -> 去掉（C++98 无 inline namespace；
//                                                 system_clock/steady_clock 直接定义）
//   duration() = default / ~duration() = default
//                                             -> 默认构造/析构保持隐式语义（默认构造
//                                                 对 rep 做零初始化，见"已知边界"）
//   template<..., typename = enable_if<...>>   -> 追加一个带默认实参的
//                                                 enable_if<...>::type* 形参
//   template<typename _Rep2 = rep>            -> 普通成员（约束移到文档；对浮点 rep
//                                                 调用 %= 的拒绝从"无此重载"变为
//                                                 函数体实例化错误）
//   chrono_literals（operator""ns 等）        -> 跳过（C 类：C++98 无用户定义
//                                                 字面量语法，见"已知边界"）
//   __duration_cast_impl 四路分派/ratio 运算  -> 逐字保留
//
// 平台层三分支：POSIX / Windows / 其它。时钟后端、steady_clock 的提供前提
// （无单调时钟平台的 C 类诚实降级）以及表示/溢出行为见本头"时钟后端"与文件
// 末尾"已知边界"两节。
//
// 移动语义/可变参数：GCC 6.4 `<chrono>` 的 duration/time_point 只声明拷贝构造与
// 算术，无 T&& 重载、无变参模板，故本文件无 cxx14::tag/rvalue 载体需求，也不引入
// 任何 C++11 标准设施（<chrono>/<ratio> 正是本模块要实现的对象）。
//
// "GCC 源 → 保留/改写/跳过"逐项状态见 docs/cxx14模拟-05-时间.md 的 A/B/C/D 判定；
// 与 C++14 标准库的差异边界集中在文件末尾"已知边界"。
// ===========================================================================

#include <cxx14/chrono/ratio.hpp>
#include <cxx14/detail/compiler/compiler.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <ctime>
#include <limits>

/* 平台三分支（探测宏见 cxx14/detail/platform.hpp）：
 *   * Windows（_WIN32，非 Cygwin）：<windows.h> 的 FILETIME（墙钟）/
 *     QueryPerformanceCounter（单调时钟）；
 *   * POSIX：<sys/time.h> 的 gettimeofday（墙钟）+ clock_gettime(CLOCK_MONOTONIC)
 *     取单调时间（Linux 优先走 syscall(SYS_clock_gettime)，避免 el6 的 librt 链接
 *     依赖；否则调 libc 包装）；
 *   * 其他（非 POSIX/非 Windows）：只有 C89 <time.h> 的 time()（秒级墙钟），
 *     **没有单调时钟源 → 不提供 steady_clock**（C 类诚实降级，不拿墙钟冒充）。
 * 这样本头在没有 <sys/time.h>/<windows.h> 的平台上也能编译。 */
#include <cxx14/detail/platform.hpp>

#if CXX14_PLATFORM_WINDOWS
/* <windows.h> 会定义 min/max 函数式宏，破坏 std::numeric_limits<T>::min()/
 * max() 这类写法（MSVC 实测 C4003/C2059）；NOMINMAX 避免污染，LEAN_AND_MEAN
 * 只拉最小 API 面（只需 FILETIME/QueryPerformanceCounter）。 */
# ifndef NOMINMAX
#  define NOMINMAX
# endif
# ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
# endif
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

/* steady_clock 可用性（特性宏；C 类诚实降级的判定入口）：
 *   * Windows：QueryPerformanceCounter 提供单调计数 → 提供；
 *   * POSIX：需要 clock_gettime(CLOCK_MONOTONIC)（经 Linux syscall(SYS_*) 或
 *     libc 包装，探测宏见 detail/platform.hpp）→ 有则提供；
 *   * 其它平台（非 POSIX/非 Windows，或 POSIX 但既无 syscall 又无
 *     clock_gettime）：没有已知的单调时钟源 → **不提供 steady_clock**。
 * 允许 -DCXX14_CHRONO_HAS_STEADY_CLOCK=0 强制关闭（测试/裁剪；在单调时钟平台上
 * 也可用源码内 #define 复现"无单调时钟平台"的降级路径）。强行定义成 1 而平台
 * 无单调时钟源时本头会以 #error 明确拒绝（不做假实现）。 */
#if !defined(CXX14_CHRONO_HAS_STEADY_CLOCK)
# if CXX14_PLATFORM_WINDOWS \
     || (CXX14_PLATFORM_POSIX \
	 && (CXX14_PLATFORM_HAS_SYSCALL || CXX14_PLATFORM_HAS_CLOCK_GETTIME))
#  define CXX14_CHRONO_HAS_STEADY_CLOCK 1
# else
#  define CXX14_CHRONO_HAS_STEADY_CLOCK 0
# endif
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
      typedef CXX14_TYPEOF(__declval_rep<_Tp>() + __declval_rep<_Up>()) type;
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


#if CXX14_CHRONO_HAS_STEADY_CLOCK
    /**
     *  @brief Monotonic clock
     *
     *  Time returned has the property of only increasing at a uniform rate.
     *
     *  C++98 移植的平台前提（B 类边界，见"已知边界"）：只在能提供单调时钟源
     *  的平台定义——POSIX 的 CLOCK_MONOTONIC 或 Windows 的
     *  QueryPerformanceCounter；无单调时钟平台**不提供**（C 类诚实降级，
     *  不拿 system_clock 墙钟冒充 is_steady==true）。可用
     *  CXX14_CHRONO_HAS_STEADY_CLOCK 判断本头是否提供了它。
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
#endif // CXX14_CHRONO_HAS_STEADY_CLOCK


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
  //
  // 平台时钟来源（B 类边界；探测宏见 detail/platform.hpp）：
  //   Windows（CXX14_PLATFORM_WINDOWS）：
  //     system_clock  = GetSystemTimeAsFileTime（墙钟，1601 纪元减 Unix 纪元偏移）；
  //     steady_clock  = QueryPerformanceCounter（单调，QPC 频率换算成 ns）。
  //   POSIX（CXX14_PLATFORM_POSIX）：
  //     system_clock  = gettimeofday（墙钟，微秒级；不做单调保证——NTP/管理员
  //                     调时会让它跳变，这正是 system_clock 与 steady_clock 的
  //                     标准语义差别）；
  //     steady_clock  = clock_gettime(CLOCK_MONOTONIC)：有 syscall() 时走
  //                     syscall(SYS_clock_gettime)（el6 的 clock_gettime 在 librt，
  //                     直接调用需 -lrt；走 libc 的 syscall() 可免链接依赖），
  //                     否则调用 libc 包装。
  //   其他（非 POSIX/非 Windows）：
  //     system_clock  = time()（秒级墙钟，文档化近似）；
  //     没有单调时钟源 → steady_clock 不定义（CXX14_CHRONO_HAS_STEADY_CLOCK==0）。
  //
  // 定义既保证"不倒退"，也保证 is_steady 的语义诚实：只有真正单调的后端才会
  // 存在 steady_clock 类型；不存在时使用 CXX14_CHRONO_HAS_STEADY_CLOCK 分支。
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

# if CXX14_CHRONO_HAS_STEADY_CLOCK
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
# endif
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

# if CXX14_CHRONO_HAS_STEADY_CLOCK
  inline steady_clock::time_point
  steady_clock::now() noexcept
  {
#  if CXX14_PLATFORM_HAS_SYSCALL
    typedef steady_clock::duration __dur;
    struct timespec __ts;
    syscall(SYS_clock_gettime, CLOCK_MONOTONIC, &__ts);
    return time_point(__dur(
	__dur::rep(__ts.tv_sec) * __dur::rep(1000000000)
	+ __dur::rep(__ts.tv_nsec)));
#  elif CXX14_PLATFORM_HAS_CLOCK_GETTIME
    typedef steady_clock::duration __dur;
    struct timespec __ts;
    ::clock_gettime(CLOCK_MONOTONIC, &__ts);
    return time_point(__dur(
	__dur::rep(__ts.tv_sec) * __dur::rep(1000000000)
	+ __dur::rep(__ts.tv_nsec)));
#  else
#   error "steady_clock: POSIX 平台既无 syscall 也无 clock_gettime，无法诚实提供（CXX14_CHRONO_HAS_STEADY_CLOCK=1 无实现）"
#  endif
  }
# endif
#else
  /* 其他平台（非 POSIX/非 Windows，例如无系统线程的裸机/RTOS）：只有 C89
   * <time.h> 的 time()，退化为**秒级墙钟**；没有单调时钟源，steady_clock 不
   * 定义（CXX14_CHRONO_HAS_STEADY_CLOCK==0）。 */
  inline system_clock::time_point
  system_clock::now() noexcept
  {
    typedef system_clock::duration __dur;
    return time_point(__dur(__dur::rep(::time(0)) * __dur::rep(1000000000)));
  }

# if CXX14_CHRONO_HAS_STEADY_CLOCK
#  error "steady_clock: 该平台没有单调时钟源，无法诚实提供（CXX14_CHRONO_HAS_STEADY_CLOCK=1 无实现）"
# endif
#endif

  // C++14 chrono_literals（operator""ns 等）依赖用户定义字面量（C++11 语法）
  // 与 <bits/parse_numbers.h> → **不提供**（C 类：C++98 语法层无法表达
  // 2s/500ms 这样的字面量，任何"近似"都只能是宏或非字面量的假接口，因此不做）。
  // 等价写法：chrono::seconds(3)、chrono::milliseconds(500)。

  // ---------------------------------------------------------------------------
  // 已知边界（B 类：平台前提 / 表示与溢出 / 文档化近似）
  // ---------------------------------------------------------------------------
  // 1) 时钟来源与单调性前提
  //    * system_clock 是墙钟：POSIX 用 gettimeofday、Windows 用
  //      GetSystemTimeAsFileTime、其他平台用 time()（秒级）。会随系统调时
  //      （NTP/管理员）跳变，**不保证**单调；is_steady == false。
  //    * steady_clock 只在有单调时钟源的平台提供（CXX14_CHRONO_HAS_STEADY_CLOCK
  //      == 1）：POSIX 用 CLOCK_MONOTONIC（syscall(SYS_clock_gettime) 或 libc
  //      clock_gettime），Windows 用 QueryPerformanceCounter。两者都是"不倒退"
  //      的单调计数；不保证跨 suspend/休眠、重启后的连续性（重启后归零是正常
  //      语义：steady_clock 的 epoch 未指定）。
  //    * steady_clock 的单调性只在**同一进程、同一平台后端**下成立；虚拟化/容器
  //      环境若宿主不提供 CLOCK_MONOTONIC 语义（极少见）由平台方负责。
  //    * 无单调时钟源平台（非 POSIX/非 Windows，或 POSIX 但既无 syscall 又无
  //      clock_gettime）：steady_clock 类型**不存在**（C 类不提供），不做"退化为
  //      墙钟 + is_steady=true"的假实现。用 #if CXX14_CHRONO_HAS_STEADY_CLOCK
  //      分支；也可显式 -DCXX14_CHRONO_HAS_STEADY_CLOCK=0 关闭（测试用）。
  // 2) 表示与溢出（duration/time_point 与 C++14 相同：无运行时检查）
  //    * system_clock/steady_clock 的 duration 都是 duration<int64_t, nano>，
  //      rep = int64_t（long long）；ns 计数在 int64_t 下约可表示 ±292 年。
  //    * system_clock 的 epoch 是 Unix 纪元（1970-01-01T00:00:00Z）；
  //      steady_clock 的 epoch 未指定（Linux 上为开机以来，Windows 上为 QPC 计数
  //      基准换算值），只能用于同一时钟内的差值/比较。
  //    * duration/time_point 的算术（+ - * / %、duration_cast、time_point_cast）
  //      不做溢出检测，与 C++14 标准一致（标准未规定溢出行为，溢出属未定义/
  //      实现定义）；需要检测请由使用者自行前提约束。
  //    * duration_cast 的精度截断方向与 C++14 一致：整数除法向零取整
  //      （例：-1500ms → -1s）。
  // 3) 文档化近似（与 C++14 的差异）
  //    * duration 默认构造：C++14 为 `= default`（rep 不初始化，值不确定）；
  //      本实现在 rep 上做零初始化（值确定），属"更确定的近似"，不影响合法程序。
  //    * duration::operator%=(rep/duration) 的 enable_if 约束：C++14 对浮点 rep
  //      是"无此重载"（SFINAE 软失败），本实现是普通成员（调用时函数体实例化
  //      错误，硬错误）；合法程序行为一致。
  //    * common_type<duration...>/<time_point...>：提供 20.11.4.3 的 2 元特化
  //      （见本头末尾），语义与 C++14 一致；但当两个 rep 没有公共类型时，本库
  //      的 common_type 主体是硬错误而非"无 type 成员"（type_traits 文档化边界），
  //      依赖 SFINAE 的代码不适用。
  // 4) C 类不提供：chrono_literals（operator""ns 等）——C++98 无 UDL 语法。
  // 5) D 类（废弃/移除）：时间库为 C++11 全新引入，C++14 无废弃项；C++17 及以后
  //    的 floor/ceil/round、calendar、tzdb 等**不实现**（不在本库口径内）。

  } // namespace chrono

  // 20.11.4.3 specialization of common_type (for duration / time_point)
  // GCC 6.4 原文经 __success_type/__failure_type 做 SFINAE 包装（无公共类型时
  // 无 type 成员）；本库 common_type 主体无 SFINAE 能力（C++98 无表达式 SFINAE），
  // 这里直接给出 type，语义（有公共类型时）与 C++14 一致，边界见"已知边界"。
  template<typename _Rep1, typename _Period1,
	   typename _Rep2, typename _Period2>
    struct common_type<chrono::duration<_Rep1, _Period1>,
		       chrono::duration<_Rep2, _Period2>,
		       detail::none, detail::none, detail::none>
    {
      typedef typename chrono::__duration_common_type<
	chrono::duration<_Rep1, _Period1>,
	chrono::duration<_Rep2, _Period2> >::type type;
    };

  template<typename _Clock, typename _Dur1, typename _Dur2>
    struct common_type<chrono::time_point<_Clock, _Dur1>,
		       chrono::time_point<_Clock, _Dur2>,
		       detail::none, detail::none, detail::none>
    {
      typedef typename chrono::__timepoint_common_type<
	_Clock, _Dur1, _Dur2>::type type;
    };
} // namespace cxx14

#if defined(__cplusplus) && __cplusplus < 201103L
# undef constexpr
# undef noexcept
#endif

#endif // _CXX14_CHRONO_HPP
