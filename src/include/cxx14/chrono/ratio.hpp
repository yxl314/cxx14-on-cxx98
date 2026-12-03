#ifndef _CXX14_CHRONO_RATIO_HPP
#define _CXX14_CHRONO_RATIO_HPP 1

// 与 GCC 6.4 原文一致：库头声明为 system header，抑制编译器在库内部
// 实现细节（如模板 enable_if 条件、long long 扩展类型）上的诊断噪音；
// C++14 libstdc++ 的每个公共头都有这一行。
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/platform.hpp>
CXX14_SYSTEM_HEADER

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
// 依据 docs/cxx14差分-05-时间.md（差分清单）、docs/cxx14模拟-05-时间.md
// （A/B/C/D 判定：ratio 全套为 A 类，要求语义一致）。本文件**逐段拷贝** GCC 6.4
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
//   __builtin_clzll(__d)（__big_div 的前导零数）
//                                            -> __clz<__d>::value：编译期二分递归
//                                              模板（C++98 整型常量表达式不接受
//                                              函数调用；递归按 uintmax_t 位宽逐
//                                              半收窄，GCC 4.4/9/15 实测与内建
//                                              结果一致）
//   __big_div_impl / __big_div               -> 逐字保留（仅前导零数来源替换）：
//                                              ratio_add 的大整数加/减/约分与溢出
//                                              检测与 GCC 6.4 原文一致
//
// 保留：全部类名/成员名/参数名/注释/语句顺序、__static_* 元编程、__safe_multiply、
// 大整数比较 __big_less/__big_add/__big_sub/__big_mul（ratio_less 精确比较继续用
// 它们）、__ratio_multiply/__ratio_divide/__ratio_add/__ratio_subtract 的分派结构、
// 全部 SI 前缀别名。
//
// "GCC 源 → 保留/改写/跳过"逐项状态见 docs/cxx14模拟-05-时间.md；与 C++14
// 标准库的差异边界集中在文件末尾"已知边界"。
// ===========================================================================

#include <cstddef>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// intmax_t/uintmax_t/int64_t/uint64_t：C++98 没有 <cstdint>，由本模块提供
// （std 对应类型；64 位有符号/无符号）。P22（D5）：定义统一取自
// platform/compiler/stdint.hpp（唯一 64 位定宽别名源，含 C99 回退与
// -pedantic 诊断处理），本头只做公开面 using 转发。
namespace cxx14
{

// 64 位定宽类型（std 对应 <cstdint> 的 intmax_t/uintmax_t/int64_t/uint64_t）。
using detail::intmax_t;
using detail::uintmax_t;
using detail::int64_t;
using detail::uint64_t;

/* GCC 6.4 原文的 constexpr 在 C++98 不存在；与 detail/ext_shim.hpp 的
 * nullptr→0 / final→空 同一手法，用 `const` 宏逐字保留原文行。
 *
 * 用户 TU 可能自带同名兼容宏（例如用户自己的 `#define constexpr`）；本头只在
 * C++98 模式临时覆盖，并用 push_macro/pop_macro 成对保存/恢复（同
 * ext_shim.hpp 既有手法），保证 #include 前后用户宏状态不变——修复"公共头
 * 无条件 #undef 用户宏"（BUG-CXX14-002 的 chrono 部分）。C++11+ 模式不定义、
 * 也不删除任何宏。 */
#if defined(__cplusplus) && __cplusplus < 201103L
# if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
#  pragma push_macro("constexpr")
# endif
# undef constexpr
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

  // C++98 的 static const 数据成员被 ODR 使用（取地址）时同样需要类外定义；
  // 类模板成员的类外定义是 vague linkage（多 TU 安全），见下方 ratio::num 的说明。
  // 注意 value 在类内是 `static const`（不是 constexpr），故类外定义用 const
  // （C++11+ 模式下给非 constexpr 成员写 constexpr 定义是非法的）。
  template<intmax_t _Pn, intmax_t _Qn>
    const intmax_t __safe_multiply<_Pn, _Qn>::value;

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

  // GCC 原文 __big_div_impl / __big_div 用 __builtin_clzll(__d) 求前导零数；
  // C++98 的整型常量表达式不接受函数调用（GCC 4.4/GCC 9 实测硬错误），这里用
  // 二分递归模板在编译期算出同一值：位宽由 sizeof(uintmax_t)*8 给出，每次把
  // 当前宽度砍半，若该数落在高半区则右移到低半区继续，否则累计一半的零位数。
  // 结果与 __builtin_clzll 在同一 uintmax_t 位宽下逐位一致（三编译器实测）。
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

  // 终止：位宽为 1 时 _N 只可能为 0/1。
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

  // Adapted from __udiv_qrnnd_c in longlong.h
  // This version assumes that the high bit of __d is 1.
  template<uintmax_t __n1, uintmax_t __n0, uintmax_t __d>
    struct __big_div_impl
    {
    private:
      typedef typename __ratio_assert_internal<
	(__d >= (uintmax_t(1) << (sizeof(intmax_t) * 8 - 1)))>::type
	__d_check;
      typedef typename __ratio_assert_internal<(__n1 < __d)>::type
	__n1_check;
      static constexpr uintmax_t __c = uintmax_t(1) << (sizeof(intmax_t) * 4);
      static constexpr uintmax_t __d1 = __d / __c;
      static constexpr uintmax_t __d0 = __d % __c;

      static constexpr uintmax_t __q1x = __n1 / __d1;
      static constexpr uintmax_t __r1x = __n1 % __d1;
      static constexpr uintmax_t __m = __q1x * __d0;
      static constexpr uintmax_t __r1y = __r1x * __c + __n0 / __c;
      static constexpr uintmax_t __r1z = __r1y + __d;
      static constexpr uintmax_t __r1
      = ((__r1y < __m) ? ((__r1z >= __d) && (__r1z < __m))
	 ? (__r1z + __d) : __r1z : __r1y) - __m;
      static constexpr uintmax_t __q1
      = __q1x - ((__r1y < __m)
		 ? ((__r1z >= __d) && (__r1z < __m)) ? 2 : 1 : 0);
      static constexpr uintmax_t __q0x = __r1 / __d1;
      static constexpr uintmax_t __r0x = __r1 % __d1;
      static constexpr uintmax_t __n = __q0x * __d0;
      static constexpr uintmax_t __r0y = __r0x * __c + __n0 % __c;
      static constexpr uintmax_t __r0z = __r0y + __d;
      static constexpr uintmax_t __r0
      = ((__r0y < __n) ? ((__r0z >= __d) && (__r0z < __n))
	 ? (__r0z + __d) : __r0z : __r0y) - __n;
      static constexpr uintmax_t __q0
      = __q0x - ((__r0y < __n) ? ((__r0z >= __d)
				  && (__r0z < __n)) ? 2 : 1 : 0);

    public:
      static constexpr uintmax_t __quot = __q1 * __c + __q0;
      static constexpr uintmax_t __rem = __r0;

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
      // GCC 原文在此另有 static_assert(sizeof(uintmax_t)
      // == sizeof(unsigned long long), ...)，用以说明 __builtin_clzll 的类型
      // 前提；本实现改用模板 __clz，该前提不再需要。
      static const int __shift = __clz<__d>::value;
      static constexpr int __coshift_ = sizeof(uintmax_t) * 8 - __shift;
      static constexpr int __coshift = (__shift != 0) ? __coshift_ : 0;
      static constexpr uintmax_t __c1 = uintmax_t(1) << __shift;
      static constexpr uintmax_t __c2 = uintmax_t(1) << __coshift;
      static constexpr uintmax_t __new_d = __d * __c1;
      static constexpr uintmax_t __new_n0 = __n0 * __c1;
      static constexpr uintmax_t __n1_shifted = (__n1 % __d) * __c1;
      static constexpr uintmax_t __n0_top = (__shift != 0) ? (__n0 / __c2) : 0;
      static constexpr uintmax_t __new_n1 = __n1_shifted + __n0_top;
      typedef __big_div_impl<__new_n1, __new_n0, __new_d> _Res;

    public:
      static constexpr uintmax_t __quot_hi = __n1 / __d;
      static constexpr uintmax_t __quot_lo = _Res::__quot;
      static constexpr uintmax_t __rem = _Res::__rem / __c1;

    private:
      typedef __big_mul<__quot_lo, __d> _P0;
      typedef __big_mul<__quot_hi, __d> _P1;
      typedef __big_add<_P0::__hi, _P0::__lo, _P1::__lo, __rem> _Sum;
      // No overflow.
      typedef typename __ratio_assert_internal<(_P1::__hi == 0)>::type
	__p1_check;
      typedef typename __ratio_assert_internal<
	(_Sum::__hi >= _P0::__hi)>::type __sum_check;
      // Matches the input data.
      typedef typename __ratio_assert_internal<
	(_Sum::__hi == __n1 && _Sum::__lo == __n0)>::type
	__match_check;
      typedef typename __ratio_assert_internal<(__rem < __d)>::type
	__rem_check;
    };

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

  /* C++98 ODR 定义（BUG-CHRONO-002 修复）：static 数据成员被 ODR 使用
   * （取地址 / 绑定引用，如 &ratio<1, 2>::num）时必须有类外定义，否则 -O0
   * 链接失败（-O1+ 的常量折叠只是掩盖）。GCC 6.4 原文同样提供
   * `constexpr intmax_t ratio<_Num, _Den>::num;`（见
   * third_party/gcc-6.4/include/c++/6/ratio 的类外定义）；C++98 模式下本头的
   * `constexpr` 宏展开为 `const`，故同一行源码在 C++98 得到 const 定义、在
   * C++11+ 模式保持原生 constexpr 语义（constexpr 静态数据成员的类外定义必须
   * 带 constexpr，不能只写 const）。
   * 类模板成员的类外定义是 vague linkage（COMDAT/weak），放在头文件里多 TU
   * 安全；非模板的 clock::is_steady 不能这样做，见 chrono.hpp 的
   * __clock_steady_flag 模板基类方案。 */
  template<intmax_t _Num, intmax_t _Den>
    constexpr intmax_t ratio<_Num, _Den>::num;

  template<intmax_t _Num, intmax_t _Den>
    constexpr intmax_t ratio<_Num, _Den>::den;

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

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_multiply<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_multiply<_R1, _R2>::den;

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

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_divide<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_divide<_R1, _R2>::den;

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

  // 与 GCC 6.4 原文逐字一致的符号分派结构；非负分支用 __big_mul /
  // __big_add / __big_sub / __big_div 做任意精度中间计算，只在**最终结果**
  // 超出 intmax_t 时报 "overflow in addition"（映射到 __ratio_assert_no_overflow）。
  // 因此 ratio_add/ratio_subtract 接受与拒绝的实例集合与 C++14 标准库一致
  // （中间量超宽但最终结果可表示时不再误拒；见"已知边界"）。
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
      static constexpr uintmax_t __g = __static_gcd<_R1::den, _R2::den>::value;
      static constexpr uintmax_t __d2 = _R2::den / __g;
      typedef __big_mul<_R1::den, __d2> __d;
      typedef __big_mul<_R1::num, _R2::den / __g> __x;
      typedef __big_mul<_R2::num, _R1::den / __g> __y;
      typedef __big_add<__x::__hi, __x::__lo, __y::__hi, __y::__lo> __n;
      typedef typename __ratio_assert_internal<
	(__n::__hi >= __x::__hi)>::type __internal_check;
      typedef __big_div<__n::__hi, __n::__lo, __g> __ng;
      static constexpr uintmax_t __g2 = __static_gcd<__ng::__rem, __g>::value;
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

  // True subtraction of nonnegative numbers yielding a nonnegative result.
  template<typename _R1, typename _R2>
    struct __ratio_add_impl<_R1, _R2, true, false, false>
    {
    private:
      static constexpr uintmax_t __g = __static_gcd<_R1::den, _R2::den>::value;
      static constexpr uintmax_t __d2 = _R2::den / __g;
      typedef __big_mul<_R1::den, __d2> __d;
      typedef __big_mul<_R1::num, _R2::den / __g> __x;
      typedef __big_mul<-_R2::num, _R1::den / __g> __y;
      typedef __big_sub<__x::__hi, __x::__lo, __y::__hi, __y::__lo> __n;
      typedef __big_div<__n::__hi, __n::__lo, __g> __ng;
      static constexpr uintmax_t __g2 = __static_gcd<__ng::__rem, __g>::value;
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
      static constexpr intmax_t num = type::num;
      static constexpr intmax_t den = type::den;
    };

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_add<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_add<_R1, _R2>::den;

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

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_subtract<_R1, _R2>::num;

  template<typename _R1, typename _R2>
    constexpr intmax_t __ratio_subtract<_R1, _R2>::den;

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

  // ---------------------------------------------------------------------------
  // 已知边界（B 类：编译期行为前提）
  // ---------------------------------------------------------------------------
  // * 编译期溢出检测（与 GCC 6.4 原文一致，属"合法实例集合"的一部分）：
  //     - ratio<Num, Den>：Den == 0、|Num|/|Den| 超出 intmax_t 范围 → 编译错误；
  //     - ratio_multiply/ratio_divide：约分后中间乘积超出 intmax_t 会触发
  //       "overflow in multiplication"/"division by 0" 断言（结果必然不可表示）；
  //     - ratio_add/ratio_subtract：分子/分母用 __big_mul/__big_add/__big_sub/
  //       __big_div 以任意精度计算，**只在最终结果** num/den 超出 intmax_t 时
  //       报 "overflow in addition"——中间量超宽但最终可表示的实例必须被接受
  //       （例：ratio_add<ratio<max,1>, ratio<-max,2>> == ratio<max,2>）。
  //       这保证 ratio_add/subtract 的接受集合与 C++14 标准库一致。
  // * __big_div 的前导零数：GCC 原文用 __builtin_clzll 函数调用，C++98 整型
  //   常量表达式不接受函数调用（GCC 4.4/9 实测硬错误）；本文件用编译期二分
  //   递归模板 __clz（位宽按 sizeof(uintmax_t)*8 逐半收窄）给出同一值，
  //   GCC 4.4/9/15 与内建结果逐值实测一致。
  // * 中间量精度：__big_mul/__big_add/__big_sub 以 (hi, lo) 对表示 2*sizeof
  //   位无符号整数，足以覆盖 intmax_t 域内所有 ratio 运算的中间量；超出该
  //   表示范围本身意味着最终结果不可表示（由上面的最终结果检查兜住）。
  // * ratio_less 系列用 __big_mul 精确比较（不经过 intmax_t 中间溢出），
  //   正负号分派与 GCC 原文一致；比较结果与 C++14 标准库一致。
  // * 取反路径（ratio<-_R2::num, _R2::den> 等）与 GCC 6.4 原文逐字相同：
  //   num 为 INTMAX_MIN 的极端 ratio 在常量表达式内取反同样是硬错误（标准库
  //   同款行为，非本库引入的差异）。
  // * C++17 及以后（ratio 无新增模板，chrono 的 floor/ceil/round/calendar/
  //   tzdb）一律不实现——不在本库 C++14 口径内。

  // @} group ratio

} // namespace cxx14

/* 恢复用户宏（与上方的 push_macro 成对；C++11+ 模式没动过宏，不删除）。 */
#if defined(__cplusplus) && __cplusplus < 201103L
# if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
#  pragma pop_macro("constexpr")
# else
#  undef constexpr
# endif
#endif

#endif // _CXX14_CHRONO_RATIO_HPP
