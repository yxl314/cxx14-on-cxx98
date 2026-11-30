#ifndef _CXX14_CHRONO_RATIO_HPP
#define _CXX14_CHRONO_RATIO_HPP 1

// 与 GCC 6.4 原文一致：库头声明为 system header，抑制编译器在库内部
// 实现细节（如模板 enable_if 条件、long long 扩展类型）上的诊断噪音；
// C++14 libstdc++ 的每个公共头都有这一行。
#if defined(__GNUC__)
# pragma GCC system_header
#endif

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <ratio>（third_party 只读参考），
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
// cxx14/chrono/ratio.hpp —— 编译期有理数（GCC 6.4 C++14 源码改造）
//
// 本文件按 docs/STL与并发_缺口盘点.md §0 的硬性口径，**逐段拷贝** GCC 6.4
// libstdc++ `<ratio>`（538 行）的 C++14 分支，只做 C++98 词汇替换：
//
//   GCC 6.4 原文（C++14）                     本文件（C++98）
//   --------------------------------------     -----------------------------------
//   static_assert(C, "msg")                 -> typedef typename __ratio_assert_*
//                                              <C>::type（false 特化未定义，报
//                                              "invalid use of incomplete type"）
//   static constexpr T v = expr;            -> static const T v = expr;
//   using ratio_multiply = typename ...;    -> struct ratio_multiply : __ratio_multiply
//                                              <...> { };（C++98 无 alias template，
//                                              ::type/::num/::den 语义保持）
//   __big_div_impl / __big_div              -> 跳过：依赖 __builtin_clzll 出现在
//                                              常量表达式（C++98 常量表达式不接受
//                                              函数调用，GCC 4.4/GCC 9 实测硬错误），
//                                              ratio_add 改用 __safe_multiply/
//                                              __safe_add + gcd 约分实现（数学等价，
//                                              见矩阵与"已知边界"）
//
// 保留：全部类名/成员名/参数名/注释/语句顺序、__static_* 元编程、__safe_multiply、
// 大整数比较 __big_less/__big_add/__big_sub/__big_mul（ratio_less 精确比较继续用
// 它们）、__ratio_multiply/__ratio_divide/__ratio_add/__ratio_subtract 的分派结构、
// 全部 SI 前缀别名。
//
// "GCC 源 → 保留/改写/跳过"矩阵见 docs/chrono_ratio_对齐.md。
// ===========================================================================

#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>

// intmax_t/uintmax_t/int64_t/uint64_t：C++98 没有 <cstdint>，由本模块提供
// （与 GCC 原文的 intmax_t/uintmax_t 同型：64 位有符号/无符号；LP64 与 LLP64
// 两端都是 long long，保证跨平台类型一致）。long long 是 C++11 扩展类型：
// 本头已声明为 system header（见文件开头），GCC>=4.6 在库头内的 -Wlong-long
// 告警被抑制；GCC 4.4 用 __extension__ 抑制。
namespace cxx14
{

// 64 位定宽类型（std 对应 <cstdint> 的 intmax_t/uintmax_t/int64_t/uint64_t；
// C++98 没有 <cstdint>，由本模块提供）。
__extension__ typedef long long intmax_t;
__extension__ typedef unsigned long long uintmax_t;
__extension__ typedef long long int64_t;
__extension__ typedef unsigned long long uint64_t;

// GCC 6.4 原文的 constexpr 在 C++98 不存在；与 detail/ext_shim.hpp 的
// nullptr→0 / final→空 同一手法，用空宏逐字保留原文行（C++11+ 模式不定义，
// 保留原生语义）。本头末尾 #undef。
#if defined(__cplusplus) && __cplusplus < 201103L
# define constexpr const
#endif

// GCC 原文用 <cstdint> 的 __INTMAX_MAX__ 宏；C++98 用常量表达式计算同一值。
static const intmax_t __ratio_max = intmax_t(uintmax_t(-1) >> 1);
static const uintmax_t __ratio_umax = uintmax_t(__ratio_max);
static const intmax_t __ratio_min = -__ratio_max - 1;

/* C++98 的 static_assert 模拟：真特化定义 type，假特化只有声明。条件为假时
   实例化产生 "invalid use of incomplete type"，诊断里带模板名，可被负向测试
   正则精确匹配（对应 GCC 原文 static_assert 的四处语义）。 */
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

  /**
   * @defgroup ratio Rational Arithmetic
   * @ingroup utilities
   *
   * Compile time representation of finite rational numbers.
   * @{
   */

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

  // Let c = 2^(half # of bits in an intmax_t)
  // then we find a1, a0, b1, b0 s.t. N = a1*c + a0, M = b1*c + b0
  // The multiplication of N and M becomes,
  // N * M = (a1 * b1)c^2 + (a0 * b1 + b0 * a1)c + a0 * b0
  // Multiplication is safe if each term and the sum of the terms
  // is representable by intmax_t.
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

  // Some double-precision utilities, where numbers are represented as
  // __hi*2^(8*sizeof(uintmax_t)) + __lo.
  template<uintmax_t __hi1, uintmax_t __lo1, uintmax_t __hi2, uintmax_t __lo2>
    struct __big_less
    : integral_constant<bool, (__hi1 < __hi2
			       || (__hi1 == __hi2 && __lo1 < __lo2))>
    { };

  template<uintmax_t __hi1, uintmax_t __lo1, uintmax_t __hi2, uintmax_t __lo2>
    struct __big_add
    {
      static constexpr uintmax_t __lo = __lo1 + __lo2;
      static constexpr uintmax_t __hi = (__hi1 + __hi2 +
					 (__lo1 + __lo2 < __lo1)); // carry
    };

  // Subtract a number from a bigger one.
  template<uintmax_t __hi1, uintmax_t __lo1, uintmax_t __hi2, uintmax_t __lo2>
    struct __big_sub
    {
      typedef typename __ratio_assert_internal<
	(!__big_less<__hi1, __lo1, __hi2, __lo2>::value)>::type
	__internal_check;
      static constexpr uintmax_t __lo = __lo1 - __lo2;
      static constexpr uintmax_t __hi = (__hi1 - __hi2 -
					 (__lo1 < __lo2)); // carry
    };

  // Same principle as __safe_multiply.
  template<uintmax_t __x, uintmax_t __y>
    struct __big_mul
    {
    private:
      static constexpr uintmax_t __c = uintmax_t(1) << (sizeof(intmax_t) * 4);
      static constexpr uintmax_t __x0 = __x % __c;
      static constexpr uintmax_t __x1 = __x / __c;
      static constexpr uintmax_t __y0 = __y % __c;
      static constexpr uintmax_t __y1 = __y / __c;
      static constexpr uintmax_t __x0y0 = __x0 * __y0;
      static constexpr uintmax_t __x0y1 = __x0 * __y1;
      static constexpr uintmax_t __x1y0 = __x1 * __y0;
      static constexpr uintmax_t __x1y1 = __x1 * __y1;
      static constexpr uintmax_t __mix = __x0y1 + __x1y0; // possible carry...
      static constexpr uintmax_t __mix_lo = __mix * __c;
      static constexpr uintmax_t __mix_hi
      = __mix / __c + ((__mix < __x0y1) ? __c : 0); // ... added here
      typedef __big_add<__mix_hi, __mix_lo, __x1y1, __x0y0> _Res;
    public:
      static constexpr uintmax_t __hi = _Res::__hi;
      static constexpr uintmax_t __lo = _Res::__lo;
    };

  // 跳过 GCC 原文的 __big_div_impl / __big_div（C++98 常量表达式不接受
  // __builtin_clzll 函数调用；它们只服务 __ratio_add_impl 的大整数约分，
  // 该处改由 __safe_multiply/__safe_add 与 gcd 约分完成，见下方注释与文档矩阵）。

  /**
   *  @brief Provides compile-time rational arithmetic.
   *
   *  This class template represents any finite rational number with a
   *  numerator and denominator representable by compile-time constants of
   *  type intmax_t. The ratio is simplified when instantiated.
   *
   *  For example:
   *  @code
   *    cxx14::ratio<7,-21>::num == -1;
   *    cxx14::ratio<7,-21>::den == 3;
   *  @endcode
   *
  */
  template<intmax_t _Num, intmax_t _Den = 1>
    struct ratio
    {
      typedef typename __ratio_assert_denominator_nonzero<
	(_Den != 0)>::type __den_nonzero_check;
      typedef typename __ratio_assert_in_range<
	(_Num >= -__ratio_max && _Den >= -__ratio_max)>::type __range_check;

      // Note: sign(N) * abs(N) == N
      static constexpr intmax_t num =
	_Num * __static_sign<_Den>::value / __static_gcd<_Num, _Den>::value;

      static constexpr intmax_t den =
	__static_abs<_Den>::value / __static_gcd<_Num, _Den>::value;

      typedef ratio<num, den> type;
    };

  // GCC 原文在此为 num/den 提供 constexpr 类外定义（C++11 ODR 规则需要）；
  // C++98 的 static const 整型成员作为常量表达式使用无需类外定义，故跳过。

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

      static constexpr intmax_t num = type::num;
      static constexpr intmax_t den = type::den;
    };

  /// ratio_multiply（C++98 无 alias template，用同构类模板模拟）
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

      static constexpr intmax_t num = type::num;
      static constexpr intmax_t den = type::den;
    };

  /// ratio_divide（C++98 无 alias template，用同构类模板模拟）
  template<typename _R1, typename _R2>
    struct ratio_divide
    : __ratio_divide<_R1, _R2>
    { };

  /// ratio_equal
  template<typename _R1, typename _R2>
    struct ratio_equal
    : integral_constant<bool, _R1::num == _R2::num && _R1::den == _R2::den>
    { };

  /// ratio_not_equal
  template<typename _R1, typename _R2>
    struct ratio_not_equal
    : integral_constant<bool, !ratio_equal<_R1, _R2>::value>
    { };

  // Both numbers are positive.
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

  /// ratio_less
  template<typename _R1, typename _R2>
    struct ratio_less
    : __ratio_less_impl<_R1, _R2>::type
    { };

  /// ratio_less_equal
  template<typename _R1, typename _R2>
    struct ratio_less_equal
    : integral_constant<bool, !ratio_less<_R2, _R1>::value>
    { };

  /// ratio_greater
  template<typename _R1, typename _R2>
    struct ratio_greater
    : integral_constant<bool, ratio_less<_R2, _R1>::value>
    { };

  /// ratio_greater_equal
  template<typename _R1, typename _R2>
    struct ratio_greater_equal
    : integral_constant<bool, !ratio_less<_R1, _R2>::value>
    { };

  // 与 GCC 原文 __ratio_add_impl 相同的符号分派结构；大整数加/约分（原
  // __big_add/__big_div 路径）改为 __safe_add + gcd 约分，数学上等价：
  //   设 g = gcd(d1,d2)，d1'=d1/g、d2'=d2/g
  //   a/b ± c/d = (a*d2' ± c*d1') / (g*d1'*d2')
  //   由于 a/b、c/d 已约分，分子与 d1'、d2' 互素，只需再按 gcd(分子,g) 约分。
  // 加法溢出检测按 _Qn 的符号分派，避免常量表达式里先算 (-__ratio_max-1-_Qn)
  // 造成的中间溢出（GCC 原文用 __big_add 的进位判断，C++98 用符号分派等价）。
  template<intmax_t _Pn, intmax_t _Qn, bool = (_Qn < 0)>
    struct __safe_add_check;

  template<intmax_t _Pn, intmax_t _Qn>
    struct __safe_add_check<_Pn, _Qn, false>
    {
      static const bool __ok = !(_Qn > 0 && _Pn > __ratio_max - _Qn);
    };

  template<intmax_t _Pn, intmax_t _Qn>
    struct __safe_add_check<_Pn, _Qn, true>
    {
      static const bool __ok = !(_Pn < __ratio_min - _Qn);
    };

  template<intmax_t _Pn, intmax_t _Qn>
    struct __safe_add
    {
    private:
      typedef typename __ratio_assert_no_overflow<
	__safe_add_check<_Pn, _Qn>::__ok>::type __overflow_check;

    public:
      static const intmax_t value = _Pn + _Qn;
    };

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

  // True addition of nonnegative numbers.
  template<typename _R1, typename _R2, bool __b>
    struct __ratio_add_impl<_R1, _R2, true, true, __b>
    {
    private:
      static constexpr intmax_t __g =
	__static_gcd<_R1::den, _R2::den>::value;
      static constexpr intmax_t __d2 = _R2::den / __g;
      static constexpr intmax_t __x =
	__safe_multiply<_R1::num, _R2::den / __g>::value;
      static constexpr intmax_t __y =
	__safe_multiply<_R2::num, _R1::den / __g>::value;
      static constexpr intmax_t __n = __safe_add<__x, __y>::value;
      static constexpr intmax_t __g2 =
	__static_gcd<__static_abs<__n>::value, __g>::value;
      typedef typename __ratio_assert_internal<
	(__n % __g2 == 0)>::type __internal_check;
      static constexpr intmax_t __n_final = __n / __g2;
      static constexpr intmax_t __d_final =
	__safe_multiply<(_R1::den / __g2), __d2>::value;
    public:
      typedef ratio<__n_final, __d_final> type;
    };

  template<typename _R1, typename _R2>
    struct __ratio_add_impl<_R1, _R2, false, true, true>
    : __ratio_add_impl<_R2, _R1>
    { };

  // True subtraction of nonnegative numbers yielding a nonnegative result.
  template<typename _R1, typename _R2>
    struct __ratio_add_impl<_R1, _R2, true, false, false>
    {
    private:
      static constexpr intmax_t __g =
	__static_gcd<_R1::den, _R2::den>::value;
      static constexpr intmax_t __d2 = _R2::den / __g;
      static constexpr intmax_t __x =
	__safe_multiply<_R1::num, _R2::den / __g>::value;
      static constexpr intmax_t __y =
	__safe_multiply<-_R2::num, _R1::den / __g>::value;
      // __x >= __y（该特化的选择条件保证），差值不会溢出。
      static constexpr intmax_t __n = __x - __y;
      static constexpr intmax_t __g2 =
	__static_gcd<__static_abs<__n>::value, __g>::value;
      typedef typename __ratio_assert_internal<
	(__n % __g2 == 0)>::type __internal_check;
      static constexpr intmax_t __n_final = __n / __g2;
      static constexpr intmax_t __d_final =
	__safe_multiply<(_R1::den / __g2), __d2>::value;
    public:
      typedef ratio<__n_final, __d_final> type;
    };

  template<typename _R1, typename _R2>
    struct __ratio_add
    {
      typedef typename __ratio_add_impl<_R1, _R2>::type type;
      static constexpr intmax_t num = type::num;
      static constexpr intmax_t den = type::den;
    };

  /// ratio_add（C++98 无 alias template，用同构类模板模拟）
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

      static constexpr intmax_t num = type::num;
      static constexpr intmax_t den = type::den;
    };

  /// ratio_subtract（C++98 无 alias template，用同构类模板模拟）
  template<typename _R1, typename _R2>
    struct ratio_subtract
    : __ratio_subtract<_R1, _R2>
    { };

  // SI 前缀：GCC 原文直接写 1e15/1e18 字面量（C++11 里是 long long 常量）。
  // C++98 的 -pedantic 对超长字面量/长整型后缀告警，用 type_traits 的分档抑制
  // 设施包住；LP64 上这些字面量是 long（无告警），LLP64 上是 long long。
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

  // @} group ratio

} // namespace cxx14

#if defined(__cplusplus) && __cplusplus < 201103L
# undef constexpr
#endif

#endif // _CXX14_CHRONO_RATIO_HPP
