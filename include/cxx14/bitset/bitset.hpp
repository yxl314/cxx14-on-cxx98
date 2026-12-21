// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/bitset/bitset.hpp —— <bitset> 的 C++98 改造版（GCC 6.4 libstdc++ 移植）。
//
// 保留 _Base_bitset/_WordT/_Sanitize/reference 代理/位运算/移位/比较/
// to_ulong/to_ullong/to_string 的结构、命名与语句顺序。
// C++98 词汇替换：namespace std→cxx14；C++14 constexpr 以 CXX14_DETAIL_CONSTEXPR 保留（1.1.6 常量表达式轮）；花括号初始化/`= default` 去除；
//   异常规范：GCC 6.4 的**无条件 noexcept** 以 C++98 兼容的 `CXX14_DETAIL_NOEXCEPT` 保留（1.1.5 异常规范审计）；
//   unsigned long long → detail::uint64_t；__throw_* → detail::bitset::__throw_*；
//   流运算符使用宿主 C++98 iostream（不重写 iostream）；
//   hash<bitset> 用本库 container::_Hash_impl（FNV-1a）。
// B 类边界（必须按此使用才可移植）：
//   1) to_ullong/to_ulong 值超出目标类型时抛 std::overflow_error，调用点需保证位宽；
//   2) 无 initializer_list 构造（C 类）；C++14 仅提供 GCC 6.4 的 constexpr 子集
//      （默认/值构造、operator[] const、size、_Unchecked_test），C++11 档 constexpr
//      不可承诺（B 类边界，1.1.6 登记）；
//   3) 未移植 <iostream>：operator<< / to_string 依赖调用点自行提供的流类型。
#ifndef CXX14_BITSET_BITSET_HPP
#define CXX14_BITSET_BITSET_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <climits>
#include <cstddef>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ios>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/error/error.hpp>
/* R18：MSVC /W4 的「模板实例化点 / 异常规范」专有告警面（C4702 不可达
 * 代码、C4244 同型转换、C4121 联合体成员对齐、C4290 忽略异常规范）。
 * 这些站点在 GCC/Clang 下无对应告警，且是 MSVC 的模板实例化产物而非库代码
 * 缺陷；按「库头不产生 MSVC 告警」边界，在本头作用域内定点关闭后恢复
 * （宏在非 MSVC 展开为空，公共头不含平台分支）。 */
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

/* BITS_PER_WORD/WORDS/BITS_PER_ULL：GCC 用内建宏，C++98 改用 <climits> 的 CHAR_BIT
 * 与 sizeof 常量表达式（均可用作数组界/模板实参）。 */
#define CXX14_BITSET_BITS_PER_WORD  (CHAR_BIT * sizeof(unsigned long))
#define CXX14_BITSET_WORDS(__n) \
  ((__n) / CXX14_BITSET_BITS_PER_WORD + \
   ((__n) % CXX14_BITSET_BITS_PER_WORD == 0 ? 0 : 1))
#define CXX14_BITSET_BITS_PER_ULL (CHAR_BIT * sizeof(cxx14::detail::uint64_t))

/* 旧 GCC（4.4/4.5）不支持 diagnostic push/pop，故对包含本头的 TU 关闭 -Wtype-limits
 * （仅 GCC<4.6；gcc5+/clang/MSVC 不受影响）。 */
#if CXX14_COMPILER_GNU_BEFORE_4006
# pragma GCC diagnostic ignored "-Wtype-limits"
#endif
namespace cxx14
{

using ::std::size_t;
using ::std::ptrdiff_t;

namespace detail
{
namespace bitset
{

// __throw_* 助手：唯一实现在 detail/error/throw_helpers.hpp，这里只做 using 转发。
using ::cxx14::detail::error::__throw_out_of_range;
using ::cxx14::detail::error::__throw_invalid_argument;
using ::cxx14::detail::error::__throw_overflow_error;
using ::cxx14::detail::error::__throw_logic_error;
using ::cxx14::detail::error::__throw_length_error;
using ::cxx14::detail::error::__throw_out_of_range_fmt;

// bitset<_Nb> 的越界检查：_Nb==0 时 `__position >= _Nb` 恒真（C++98 -Wtype-limits 告警），
// 用 tag 分派保持同一行为且 0 告警。
template<size_t _Nb>
struct __check_position
{
  static void _S_check(size_t __position, const char* __s)
  {
    if (__position >= _Nb)
      __throw_out_of_range_fmt(("%s: __position (which is %zu) "
				">= _Nb (which is %zu)"),
			       __s, __position, _Nb);
  }
};

template<>
struct __check_position<0>
{
  static void _S_check(size_t __position, const char* __s)
  {
    __throw_out_of_range_fmt(("%s: __position (which is %zu) "
			      ">= _Nb (which is %zu)"),
			     __s, __position, size_t(0));
  }
};

/* 移位越界判定同 __check_position：_Nb==0 时 `__position < _Nb` 恒假，
   tag 分派保持语义（_Nb==0 走 reset 分支）且 0 告警。 */
template<size_t _Nb>
struct __shift_position
{
  static bool _S_in_range(size_t __position) CXX14_DETAIL_NOEXCEPT
  { return __position < _Nb; }
};

template<>
struct __shift_position<0>
{
  static bool _S_in_range(size_t) CXX14_DETAIL_NOEXCEPT { return false; }
};

} // namespace bitset
} // namespace detail

  /**
   *  Base class, general case.  It is a class invariant that _Nw will be
   *  nonnegative.  See documentation for bitset.
   */
  template<size_t _Nw>
    struct _Base_bitset
    {
      typedef unsigned long _WordT;

      _WordT 		_M_w[_Nw];

      CXX14_DETAIL_CONSTEXPR _Base_bitset() CXX14_DETAIL_NOEXCEPT
      : _M_w() { }

      CXX14_DETAIL_CONSTEXPR _Base_bitset(detail::uint64_t __val) CXX14_DETAIL_NOEXCEPT
      : _M_w()
      {
	_M_w[0] = _WordT(__val);
	/* 32 位 unsigned long 平台（Windows LLP64 / Linux -m32）上必须把 __val 的高半字
	 * 写入 _M_w[1]，否则 bitset<N>=33 的 64 位值会静默丢弃高 32 位；移位量经函数
	 * 形参传递，避免 LP64 上把 `>> 64` 折叠成常量移位（-Wshift-count-overflow/UB）。 */
	_S_init_hi_word(_M_w, __val, CXX14_BITSET_BITS_PER_WORD,
			sizeof(detail::uint64_t) > sizeof(unsigned long));
      }

      static CXX14_DETAIL_CONSTEXPR void
      _S_init_hi_word(_WordT* __w, detail::uint64_t __val,
		      size_t __shift, bool __dw) CXX14_DETAIL_NOEXCEPT
      {
	if (__dw)
	  __w[1] = _WordT(__val >> __shift);
      }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichword(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return __pos / CXX14_BITSET_BITS_PER_WORD; }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichbyte(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return (__pos % CXX14_BITSET_BITS_PER_WORD) / 8; }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichbit(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return __pos % CXX14_BITSET_BITS_PER_WORD; }

      static CXX14_DETAIL_CONSTEXPR _WordT
      _S_maskbit(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return (static_cast<_WordT>(1)) << _S_whichbit(__pos); }

      _WordT&
      _M_getword(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return _M_w[_S_whichword(__pos)]; }

      CXX14_DETAIL_CONSTEXPR _WordT
      _M_getword(size_t __pos) const CXX14_DETAIL_NOEXCEPT
      { return _M_w[_S_whichword(__pos)]; }

      const _WordT*
      _M_getdata() const CXX14_DETAIL_NOEXCEPT
      { return _M_w; }

      _WordT&
      _M_hiword() CXX14_DETAIL_NOEXCEPT
      { return _M_w[_Nw - 1]; }

      CXX14_DETAIL_CONSTEXPR _WordT
      _M_hiword() const CXX14_DETAIL_NOEXCEPT
      { return _M_w[_Nw - 1]; }

      void
      _M_do_and(const _Base_bitset<_Nw>& __x) CXX14_DETAIL_NOEXCEPT
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] &= __x._M_w[__i];
      }

      void
      _M_do_or(const _Base_bitset<_Nw>& __x) CXX14_DETAIL_NOEXCEPT
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] |= __x._M_w[__i];
      }

      void
      _M_do_xor(const _Base_bitset<_Nw>& __x) CXX14_DETAIL_NOEXCEPT
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] ^= __x._M_w[__i];
      }

      void
      _M_do_left_shift(size_t __shift) CXX14_DETAIL_NOEXCEPT;

      void
      _M_do_right_shift(size_t __shift) CXX14_DETAIL_NOEXCEPT;

      void
      _M_do_flip() CXX14_DETAIL_NOEXCEPT
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] = ~_M_w[__i];
      }

      void
      _M_do_set() CXX14_DETAIL_NOEXCEPT
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] = ~static_cast<_WordT>(0);
      }

      void
      _M_do_reset() CXX14_DETAIL_NOEXCEPT
      { CXX14_BUILTIN_MEMSET(_M_w, 0, _Nw * sizeof(_WordT)); }

      bool
      _M_is_equal(const _Base_bitset<_Nw>& __x) const CXX14_DETAIL_NOEXCEPT
      {
	for (size_t __i = 0; __i < _Nw; ++__i)
	  if (_M_w[__i] != __x._M_w[__i])
	    return false;
	return true;
      }

      template<size_t _Nb>
        bool
        _M_are_all() const CXX14_DETAIL_NOEXCEPT
        {
	  for (size_t __i = 0; __i < _Nw - 1; __i++)
	    if (_M_w[__i] != ~static_cast<_WordT>(0))
	      return false;
	  return _M_hiword() == (~static_cast<_WordT>(0)
				 >> (_Nw * CXX14_BITSET_BITS_PER_WORD
				     - _Nb));
	}

      bool
      _M_is_any() const CXX14_DETAIL_NOEXCEPT
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  if (_M_w[__i] != static_cast<_WordT>(0))
	    return true;
	return false;
      }

      size_t
      _M_do_count() const CXX14_DETAIL_NOEXCEPT
      {
	size_t __result = 0;
	for (size_t __i = 0; __i < _Nw; __i++)
	  __result += CXX14_BUILTIN_POPCOUNTL(_M_w[__i]);
	return __result;
      }

      unsigned long
      _M_do_to_ulong() const;

      detail::uint64_t
      _M_do_to_ullong() const;

      size_t
      _M_do_find_first(size_t) const CXX14_DETAIL_NOEXCEPT;

      size_t
      _M_do_find_next(size_t, size_t) const CXX14_DETAIL_NOEXCEPT;
    };

  // Definitions of non-inline functions from _Base_bitset.
  template<size_t _Nw>
    void
    _Base_bitset<_Nw>::_M_do_left_shift(size_t __shift) CXX14_DETAIL_NOEXCEPT
    {
      if (CXX14_BUILTIN_EXPECT(__shift != 0, 1))
	{
	  const size_t __wshift = __shift / CXX14_BITSET_BITS_PER_WORD;
	  const size_t __offset = __shift % CXX14_BITSET_BITS_PER_WORD;

	  if (__offset == 0)
	    for (size_t __n = _Nw - 1; __n >= __wshift; --__n)
	      _M_w[__n] = _M_w[__n - __wshift];
	  else
	    {
	      const size_t __sub_offset = (CXX14_BITSET_BITS_PER_WORD 
					   - __offset);
	      for (size_t __n = _Nw - 1; __n > __wshift; --__n)
		_M_w[__n] = ((_M_w[__n - __wshift] << __offset)
			     | (_M_w[__n - __wshift - 1] >> __sub_offset));
	      _M_w[__wshift] = _M_w[0] << __offset;
	    }

	  for (size_t __i = 0; __i < __wshift; ++__i)
	    _M_w[__i] = static_cast<_WordT>(0);
	}
    }

  template<size_t _Nw>
    void
    _Base_bitset<_Nw>::_M_do_right_shift(size_t __shift) CXX14_DETAIL_NOEXCEPT
    {
      if (CXX14_BUILTIN_EXPECT(__shift != 0, 1))
	{
	  const size_t __wshift = __shift / CXX14_BITSET_BITS_PER_WORD;
	  const size_t __offset = __shift % CXX14_BITSET_BITS_PER_WORD;
	  const size_t __limit = _Nw - __wshift - 1;

	  if (__offset == 0)
	    for (size_t __n = 0; __n <= __limit; ++__n)
	      _M_w[__n] = _M_w[__n + __wshift];
	  else
	    {
	      const size_t __sub_offset = (CXX14_BITSET_BITS_PER_WORD
					   - __offset);
	      for (size_t __n = 0; __n < __limit; ++__n)
		_M_w[__n] = ((_M_w[__n + __wshift] >> __offset)
			     | (_M_w[__n + __wshift + 1] << __sub_offset));
	      _M_w[__limit] = _M_w[_Nw-1] >> __offset;
	    }
	  
	  for (size_t __i = __limit + 1; __i < _Nw; ++__i)
	    _M_w[__i] = static_cast<_WordT>(0);
	}
    }

  template<size_t _Nw>
    unsigned long
    _Base_bitset<_Nw>::_M_do_to_ulong() const
    {
      for (size_t __i = 1; __i < _Nw; ++__i)
	if (_M_w[__i])
	  detail::bitset::__throw_overflow_error(("_Base_bitset::_M_do_to_ulong"));
      return _M_w[0];
    }

  template<size_t _Nw>
    detail::uint64_t
    _Base_bitset<_Nw>::_M_do_to_ullong() const
    {
      const bool __dw = sizeof(detail::uint64_t) > sizeof(unsigned long);
      for (size_t __i = 1 + __dw; __i < _Nw; ++__i)
	if (_M_w[__i])
	  detail::bitset::__throw_overflow_error(("_Base_bitset::_M_do_to_ullong"));

      if (__dw)
	{
	  // 该分支仅在 sizeof(unsigned long) < sizeof(detail::uint64_t) 时可达，
	  // 此时 CXX14_BITSET_BITS_PER_WORD 恒为 32；GCC 原头由系统头机制
	  // 屏蔽同类常量位移告警，本移植头是用户头，故直接写 32（避免 LP64 上
	  // 常量 64 触发 -Wshift-count-overflow；死分支不执行，行为不变）。
	  return _M_w[0] + (static_cast<detail::uint64_t>(_M_w[1]) << 32);
	}
      return _M_w[0];
    }

  template<size_t _Nw>
    size_t
    _Base_bitset<_Nw>::
    _M_do_find_first(size_t __not_found) const CXX14_DETAIL_NOEXCEPT
    {
      for (size_t __i = 0; __i < _Nw; __i++)
	{
	  _WordT __thisword = _M_w[__i];
	  if (__thisword != static_cast<_WordT>(0))
	    return (__i * CXX14_BITSET_BITS_PER_WORD
		    + CXX14_BUILTIN_CTZL(__thisword));
	}
      return __not_found;
    }

  template<size_t _Nw>
    size_t
    _Base_bitset<_Nw>::
    _M_do_find_next(size_t __prev, size_t __not_found) const CXX14_DETAIL_NOEXCEPT
    {
      // make bound inclusive
      ++__prev;

      // check out of bounds
      if (__prev >= _Nw * CXX14_BITSET_BITS_PER_WORD)
	return __not_found;

      // search first word
      size_t __i = _S_whichword(__prev);
      _WordT __thisword = _M_w[__i];

      // mask off bits below bound
      __thisword &= (~static_cast<_WordT>(0)) << _S_whichbit(__prev);

      if (__thisword != static_cast<_WordT>(0))
	return (__i * CXX14_BITSET_BITS_PER_WORD
		+ CXX14_BUILTIN_CTZL(__thisword));

      // check subsequent words
      __i++;
      for (; __i < _Nw; __i++)
	{
	  __thisword = _M_w[__i];
	  if (__thisword != static_cast<_WordT>(0))
	    return (__i * CXX14_BITSET_BITS_PER_WORD
		    + CXX14_BUILTIN_CTZL(__thisword));
	}
      return __not_found;
    } // end _M_do_find_next

  /**
   *  Base class, specialization for a single word.  See documentation for bitset.
   */
  template<>
    struct _Base_bitset<1>
    {
      typedef unsigned long _WordT;
      _WordT _M_w;

      CXX14_DETAIL_CONSTEXPR _Base_bitset() CXX14_DETAIL_NOEXCEPT
      : _M_w(0)
      { }

      CXX14_DETAIL_CONSTEXPR _Base_bitset(detail::uint64_t __val) CXX14_DETAIL_NOEXCEPT
      : _M_w(static_cast<_WordT>(__val))   /* 截断到字宽：_WordT 即本特化字型 */
      { }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichword(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return __pos / CXX14_BITSET_BITS_PER_WORD; }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichbyte(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return (__pos % CXX14_BITSET_BITS_PER_WORD) / 8; }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichbit(size_t __pos) CXX14_DETAIL_NOEXCEPT
      {  return __pos % CXX14_BITSET_BITS_PER_WORD; }

      static CXX14_DETAIL_CONSTEXPR _WordT
      _S_maskbit(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return (static_cast<_WordT>(1)) << _S_whichbit(__pos); }

      _WordT&
      _M_getword(size_t) CXX14_DETAIL_NOEXCEPT
      { return _M_w; }

      CXX14_DETAIL_CONSTEXPR _WordT
      _M_getword(size_t) const CXX14_DETAIL_NOEXCEPT
      { return _M_w; }

      const _WordT*
      _M_getdata() const CXX14_DETAIL_NOEXCEPT
      { return &_M_w; }

      _WordT&
      _M_hiword() CXX14_DETAIL_NOEXCEPT
      { return _M_w; }

      CXX14_DETAIL_CONSTEXPR _WordT
      _M_hiword() const CXX14_DETAIL_NOEXCEPT
      { return _M_w; }

      void
      _M_do_and(const _Base_bitset<1>& __x) CXX14_DETAIL_NOEXCEPT
      { _M_w &= __x._M_w; }

      void
      _M_do_or(const _Base_bitset<1>& __x) CXX14_DETAIL_NOEXCEPT
      { _M_w |= __x._M_w; }

      void
      _M_do_xor(const _Base_bitset<1>& __x) CXX14_DETAIL_NOEXCEPT
      { _M_w ^= __x._M_w; }

      void
      _M_do_left_shift(size_t __shift) CXX14_DETAIL_NOEXCEPT
      { _M_w <<= __shift; }

      void
      _M_do_right_shift(size_t __shift) CXX14_DETAIL_NOEXCEPT
      { _M_w >>= __shift; }

      void
      _M_do_flip() CXX14_DETAIL_NOEXCEPT
      { _M_w = ~_M_w; }

      void
      _M_do_set() CXX14_DETAIL_NOEXCEPT
      { _M_w = ~static_cast<_WordT>(0); }

      void
      _M_do_reset() CXX14_DETAIL_NOEXCEPT
      { _M_w = 0; }

      bool
      _M_is_equal(const _Base_bitset<1>& __x) const CXX14_DETAIL_NOEXCEPT
      { return _M_w == __x._M_w; }

      template<size_t _Nb>
        bool
        _M_are_all() const CXX14_DETAIL_NOEXCEPT
        { return _M_w == (~static_cast<_WordT>(0)
			  >> (CXX14_BITSET_BITS_PER_WORD - _Nb)); }

      bool
      _M_is_any() const CXX14_DETAIL_NOEXCEPT
      { return _M_w != 0; }

      size_t
      _M_do_count() const CXX14_DETAIL_NOEXCEPT
      { return CXX14_BUILTIN_POPCOUNTL(_M_w); }

      unsigned long
      _M_do_to_ulong() const CXX14_DETAIL_NOEXCEPT
      { return _M_w; }

      detail::uint64_t
      _M_do_to_ullong() const CXX14_DETAIL_NOEXCEPT
      { return _M_w; }

      size_t
      _M_do_find_first(size_t __not_found) const CXX14_DETAIL_NOEXCEPT
      {
        if (_M_w != 0)
          return CXX14_BUILTIN_CTZL(_M_w);
        else
          return __not_found;
      }

      size_t
      _M_do_find_next(size_t __prev, size_t __not_found) const CXX14_DETAIL_NOEXCEPT
	
      {
	++__prev;
	if (__prev >= ((size_t) CXX14_BITSET_BITS_PER_WORD))
	  return __not_found;

	_WordT __x = _M_w >> __prev;
	if (__x != 0)
	  return CXX14_BUILTIN_CTZL(__x) + __prev;
	else
	  return __not_found;
      }
    };

  /**
   *  Base class, specialization for no storage (zero-length %bitset).
   *  See documentation for bitset.
   */
  template<>
    struct _Base_bitset<0>
    {
      typedef unsigned long _WordT;

      CXX14_DETAIL_CONSTEXPR _Base_bitset() CXX14_DETAIL_NOEXCEPT
      { }

      CXX14_DETAIL_CONSTEXPR _Base_bitset(detail::uint64_t) CXX14_DETAIL_NOEXCEPT
      { }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichword(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return __pos / CXX14_BITSET_BITS_PER_WORD; }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichbyte(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return (__pos % CXX14_BITSET_BITS_PER_WORD) / 8; }

      static CXX14_DETAIL_CONSTEXPR size_t
      _S_whichbit(size_t __pos) CXX14_DETAIL_NOEXCEPT
      {  return __pos % CXX14_BITSET_BITS_PER_WORD; }

      static CXX14_DETAIL_CONSTEXPR _WordT
      _S_maskbit(size_t __pos) CXX14_DETAIL_NOEXCEPT
      { return (static_cast<_WordT>(1)) << _S_whichbit(__pos); }

      // This would normally give access to the data.  The bounds-checking
      // in the bitset class will prevent the user from getting this far,
      // but (1) it must still return an lvalue to compile, and (2) the
      // user might call _Unchecked_set directly, in which case this /needs/
      // to fail.  Let's not penalize zero-length users unless they actually
      // make an unchecked call; all the memory ugliness is therefore
      // localized to this single should-never-get-this-far function.
      _WordT&
      _M_getword(size_t) 
      {
	detail::bitset::__throw_out_of_range(("_Base_bitset::_M_getword")); 
	return *new _WordT;
      }

      CXX14_DETAIL_CONSTEXPR _WordT
      _M_getword(size_t) const CXX14_DETAIL_NOEXCEPT
      { return 0; }

      CXX14_DETAIL_CONSTEXPR _WordT
      _M_hiword() const CXX14_DETAIL_NOEXCEPT
      { return 0; }

      void
      _M_do_and(const _Base_bitset<0>&) CXX14_DETAIL_NOEXCEPT
      { }

      void
      _M_do_or(const _Base_bitset<0>&) CXX14_DETAIL_NOEXCEPT
      { }

      void
      _M_do_xor(const _Base_bitset<0>&) CXX14_DETAIL_NOEXCEPT
      { }

      void
      _M_do_left_shift(size_t) CXX14_DETAIL_NOEXCEPT
      { }

      void
      _M_do_right_shift(size_t) CXX14_DETAIL_NOEXCEPT
      { }

      void
      _M_do_flip() CXX14_DETAIL_NOEXCEPT
      { }

      void
      _M_do_set() CXX14_DETAIL_NOEXCEPT
      { }

      void
      _M_do_reset() CXX14_DETAIL_NOEXCEPT
      { }

      bool
      _M_is_equal(const _Base_bitset<0>&) const CXX14_DETAIL_NOEXCEPT
      { return true; }

      template<size_t _Nb>
        bool
        _M_are_all() const CXX14_DETAIL_NOEXCEPT
        { return true; }

      bool
      _M_is_any() const CXX14_DETAIL_NOEXCEPT
      { return false; }

      size_t
      _M_do_count() const CXX14_DETAIL_NOEXCEPT
      { return 0; }

      unsigned long
      _M_do_to_ulong() const CXX14_DETAIL_NOEXCEPT
      { return 0; }

      detail::uint64_t
      _M_do_to_ullong() const CXX14_DETAIL_NOEXCEPT
      { return 0; }

      // Normally "not found" is the size, but that could also be
      // misinterpreted as an index in this corner case.  Oh well.
      size_t
      _M_do_find_first(size_t) const CXX14_DETAIL_NOEXCEPT
      { return 0; }

      size_t
      _M_do_find_next(size_t, size_t) const CXX14_DETAIL_NOEXCEPT
      { return 0; }
    };

  // Helper class to zero out the unused high-order bits in the highest word.
  template<size_t _Extrabits>
    struct _Sanitize
    {
      typedef unsigned long _WordT;

      static void
      _S_do_sanitize(_WordT& __val) CXX14_DETAIL_NOEXCEPT
      { __val &= ~((~static_cast<_WordT>(0)) << _Extrabits); }
    };

  template<>
    struct _Sanitize<0>
    {
      typedef unsigned long _WordT;

      static void
      _S_do_sanitize(_WordT) CXX14_DETAIL_NOEXCEPT { }
    };

  template<size_t _Nb, bool = (_Nb < CXX14_BITSET_BITS_PER_ULL)>
    struct _Sanitize_val
    {
      static CXX14_DETAIL_CONSTEXPR detail::uint64_t
      _S_do_sanitize_val(detail::uint64_t __val) CXX14_DETAIL_NOEXCEPT
      { return __val; }
    };

  template<size_t _Nb>
    struct _Sanitize_val<_Nb, true>
    {
      static CXX14_DETAIL_CONSTEXPR detail::uint64_t
      _S_do_sanitize_val(detail::uint64_t __val) CXX14_DETAIL_NOEXCEPT
      { return __val & ~((~static_cast<detail::uint64_t>(0)) << _Nb); }
    };

  /**
   *  @brief bitset：固定长度位序列（不满足 container 正式要求，无迭代器）。
   *
   *  @tparam _Nb 位数（非负，可为 0）。
   *  存储按机器字分块；最高字中未使用的位恒为零（类不变量）。
   *  bit 0 在最低有效位（最右），位序号从右向左计；字符串转换保持该顺序。
   *  实际实现主要在基类 _Base_bitset（按整字工作，单字特化），本类只做封装。
   */
  template<size_t _Nb>
    class bitset
    : private _Base_bitset<CXX14_BITSET_WORDS(_Nb)>
    {
    private:
      typedef _Base_bitset<CXX14_BITSET_WORDS(_Nb)> _Base;
      typedef unsigned long _WordT;

      template<class _CharT, class _Traits, class _Alloc>
      void
      _M_check_initial_position(const ::std::basic_string<_CharT, _Traits, _Alloc>& __s,
				size_t __position) const
      {
	if (__position > __s.size())
	  detail::bitset::__throw_out_of_range_fmt(("bitset::bitset: __position "
				       "(which is %zu) > __s.size() "
				       "(which is %zu)"),
				   __position, __s.size());
      }

      void _M_check(size_t __position, const char *__s) const
      {
	// C++98 词汇替换：tag 分派避免 bitset<0> 下 `__position >= _Nb` 恒真告警。
	detail::bitset::__check_position<_Nb>::_S_check(__position, __s);
      }

      void
      _M_do_sanitize() 
      { 
	typedef _Sanitize<_Nb % CXX14_BITSET_BITS_PER_WORD> __sanitize_type;
	__sanitize_type::_S_do_sanitize(this->_M_hiword());
      }

      template<typename> friend struct hash;

    public:
      /**
       *  单个 bit 的 reference 代理：位操作走字宽位运算。
       *  大多数用户无需直接使用；与 bool 的转换自动完成。
       */
      class reference
      {
	friend class bitset;

	_WordT*	_M_wp;
	size_t 	_M_bpos;
	
	// left undefined
	reference();

	/* 1.1.3 P0 修复（访问控制）：C++14 [bitset.reference] 只规定公开成员
	 * （析构 / operator= / operator~ / operator bool / flip）；reference 由
	 * bitset::operator[] 产生，其 (bitset&, size_t) 构造**不是**公开接口：
	 * host libstdc++ 15 与 libc++ 均声明为非公开（private），GCC 6.4 的 public
	 * 构造是历史实现扩展。1.1.2 及更早沿用 GCC 6.4 公开构造，使
	 * is_constructible<reference, bitset&, size_t> 与 C++14 std 不一致
	 * （std=0 / cxx14=1）→ 收紧为 private（bitset 已是 friend，operator[]
	 * 仍可构造；reference 可拷贝构造仍为公开）。 */
	reference(bitset& __b, size_t __pos) CXX14_DETAIL_NOEXCEPT
	{
	  _M_wp = &__b._M_getword(__pos);
	  _M_bpos = _Base::_S_whichbit(__pos);
	}

      public:
	~reference() CXX14_DETAIL_NOEXCEPT
	{ }

	reference&
	operator=(bool __x) CXX14_DETAIL_NOEXCEPT
	{
	  if (__x)
	    *_M_wp |= _Base::_S_maskbit(_M_bpos);
	  else
	    *_M_wp &= ~_Base::_S_maskbit(_M_bpos);
	  return *this;
	}

	reference&
	operator=(const reference& __j) CXX14_DETAIL_NOEXCEPT
	{
	  if ((*(__j._M_wp) & _Base::_S_maskbit(__j._M_bpos)))
	    *_M_wp |= _Base::_S_maskbit(_M_bpos);
	  else
	    *_M_wp &= ~_Base::_S_maskbit(_M_bpos);
	  return *this;
	}

	bool
	operator~() const CXX14_DETAIL_NOEXCEPT
	{ return (*(_M_wp) & _Base::_S_maskbit(_M_bpos)) == 0; }

	operator bool() const CXX14_DETAIL_NOEXCEPT
	{ return (*(_M_wp) & _Base::_S_maskbit(_M_bpos)) != 0; }

	reference&
	flip() CXX14_DETAIL_NOEXCEPT
	{
	  *_M_wp ^= _Base::_S_maskbit(_M_bpos);
	  return *this;
	}
      };
      friend class reference;

      // 23.3.5.1 constructors:
      CXX14_DETAIL_CONSTEXPR bitset() CXX14_DETAIL_NOEXCEPT
      { }

      CXX14_DETAIL_CONSTEXPR bitset(detail::uint64_t __val) CXX14_DETAIL_NOEXCEPT
      : _Base(_Sanitize_val<_Nb>::_S_do_sanitize_val(__val)) { }

      /**
       *  Use a subset of a string.
       *  @param  __s  A string of @a 0 and @a 1 characters.
       *  @param  __position  Index of the first character in @a __s to use;
       *                    defaults to zero.
       *  @throw  ::std::out_of_range  If @a pos is bigger the size of @a __s.
       *  @throw  ::std::invalid_argument  If a character appears in the string
       *                                 which is neither @a 0 nor @a 1.
       */
      template<class _CharT, class _Traits, class _Alloc>
	explicit
	bitset(const ::std::basic_string<_CharT, _Traits, _Alloc>& __s,
	       size_t __position = 0)
	: _Base()
	{
	  _M_check_initial_position(__s, __position);
	  _M_copy_from_string(__s, __position,
			      ::std::basic_string<_CharT, _Traits, _Alloc>::npos,
			      _CharT('0'), _CharT('1'));
	}

      /**
       *  Use a subset of a string.
       *  @param  __s  A string of @a 0 and @a 1 characters.
       *  @param  __position  Index of the first character in @a __s to use.
       *  @param  __n    The number of characters to copy.
       *  @throw ::std::out_of_range If @a __position is bigger the size
       *  of @a __s.
       *  @throw  ::std::invalid_argument  If a character appears in the string
       *                                 which is neither @a 0 nor @a 1.
       */
      template<class _CharT, class _Traits, class _Alloc>
	bitset(const ::std::basic_string<_CharT, _Traits, _Alloc>& __s,
	       size_t __position, size_t __n)
	: _Base()
	{
	  _M_check_initial_position(__s, __position);
	  _M_copy_from_string(__s, __position, __n, _CharT('0'), _CharT('1'));
	}

      // LWG 缺陷
      // 396. what are characters zero and one.
      template<class _CharT, class _Traits, class _Alloc>
	bitset(const ::std::basic_string<_CharT, _Traits, _Alloc>& __s,
	       size_t __position, size_t __n,
	       _CharT __zero, _CharT __one = _CharT('1'))
	: _Base()
	{
	  _M_check_initial_position(__s, __position);
	  _M_copy_from_string(__s, __position, __n, __zero, __one);
	}

      /**
       *  Construct from a character %array.
       *  @param  __str  An %array of characters @a zero and @a one.
       *  @param  __n    The number of characters to use.
       *  @param  __zero The character corresponding to the value 0.
       *  @param  __one  The character corresponding to the value 1.
       *  @throw  ::std::invalid_argument If a character appears in the string
       *                                which is neither @a __zero nor @a __one.
       */
      template<typename _CharT>
        explicit
        bitset(const _CharT* __str,
	       typename ::std::basic_string<_CharT>::size_type __n
	       = ::std::basic_string<_CharT>::npos,
	       _CharT __zero = _CharT('0'), _CharT __one = _CharT('1'))
        : _Base()
        {
	  if (!__str)
	    detail::bitset::__throw_logic_error(("bitset::bitset(const _CharT*, ...)"));

	  if (__n == ::std::basic_string<_CharT>::npos)
	    __n = ::std::char_traits<_CharT>::length(__str);
	  _M_copy_from_ptr<_CharT, ::std::char_traits<_CharT> >(__str, __n, 0,
							     __n, __zero,
							     __one);
	}

      // 23.3.5.2 bitset operations:
      //@{
      bitset<_Nb>&
      operator&=(const bitset<_Nb>& __rhs) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_do_and(__rhs);
	return *this;
      }

      bitset<_Nb>&
      operator|=(const bitset<_Nb>& __rhs) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_do_or(__rhs);
	return *this;
      }

      bitset<_Nb>&
      operator^=(const bitset<_Nb>& __rhs) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_do_xor(__rhs);
	return *this;
      }
      //@}
      
      //@{
      bitset<_Nb>&
      operator<<=(size_t __position) CXX14_DETAIL_NOEXCEPT
      {
	/* _Nb == 0 时 `__position < _Nb` 恒假（GCC 4.4 -Wtype-limits 告警）；
	   显式短路保持语义（_Nb==0 走 reset）且 0 告警。 */
	if (CXX14_BUILTIN_EXPECT(
		detail::bitset::__shift_position<_Nb>::_S_in_range(__position), 1))
	  {
	    this->_M_do_left_shift(__position);
	    this->_M_do_sanitize();
	  }
	else
	  this->_M_do_reset();
	return *this;
      }

      bitset<_Nb>&
      operator>>=(size_t __position) CXX14_DETAIL_NOEXCEPT
      {
	if (CXX14_BUILTIN_EXPECT(
		detail::bitset::__shift_position<_Nb>::_S_in_range(__position), 1))
	  {
	    this->_M_do_right_shift(__position);
	    this->_M_do_sanitize();
	  }
	else
	  this->_M_do_reset();
	return *this;
      }
      //@}
      
      //@{
      /**
       *  SGI 扩展：单 bit 的 set/reset/flip/test，不做 range 检查。
       */
      bitset<_Nb>&
      _Unchecked_set(size_t __pos) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_getword(__pos) |= _Base::_S_maskbit(__pos);
	return *this;
      }

      bitset<_Nb>&
      _Unchecked_set(size_t __pos, int __val) CXX14_DETAIL_NOEXCEPT
      {
	if (__val)
	  this->_M_getword(__pos) |= _Base::_S_maskbit(__pos);
	else
	  this->_M_getword(__pos) &= ~_Base::_S_maskbit(__pos);
	return *this;
      }

      bitset<_Nb>&
      _Unchecked_reset(size_t __pos) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_getword(__pos) &= ~_Base::_S_maskbit(__pos);
	return *this;
      }

      bitset<_Nb>&
      _Unchecked_flip(size_t __pos) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_getword(__pos) ^= _Base::_S_maskbit(__pos);
	return *this;
      }

      CXX14_DETAIL_CONSTEXPR bool
      _Unchecked_test(size_t __pos) const CXX14_DETAIL_NOEXCEPT
      { return ((this->_M_getword(__pos) & _Base::_S_maskbit(__pos))
		!= static_cast<_WordT>(0)); }
      //@}
      
      // Set, reset, and flip.
      bitset<_Nb>&
      set() CXX14_DETAIL_NOEXCEPT
      {
	this->_M_do_set();
	this->_M_do_sanitize();
	return *this;
      }

      /**
       *  @brief Sets a given bit to a particular value.
       *  @param  __position  The index of the bit.
       *  @param  __val  Either true or false, defaults to true.
       *  @throw  ::std::out_of_range  If @a pos is bigger the size of the %set.
       */
      bitset<_Nb>&
      set(size_t __position, bool __val = true)
      {
	this->_M_check(__position, ("bitset::set"));
	return _Unchecked_set(__position, __val);
      }

      bitset<_Nb>&
      reset() CXX14_DETAIL_NOEXCEPT
      {
	this->_M_do_reset();
	return *this;
      }

      /**
       *  @brief Sets a given bit to false.
       *  @param  __position  The index of the bit.
       *  @throw  ::std::out_of_range  If @a pos is bigger the size of the %set.
       *
       *  Same as writing @c set(pos,false).
       */
      bitset<_Nb>&
      reset(size_t __position)
      {
	this->_M_check(__position, ("bitset::reset"));
	return _Unchecked_reset(__position);
      }
      
      bitset<_Nb>&
      flip() CXX14_DETAIL_NOEXCEPT
      {
	this->_M_do_flip();
	this->_M_do_sanitize();
	return *this;
      }

      /**
       *  @brief Toggles a given bit to its opposite value.
       *  @param  __position  The index of the bit.
       *  @throw  ::std::out_of_range  If @a pos is bigger the size of the %set.
       */
      bitset<_Nb>&
      flip(size_t __position)
      {
	this->_M_check(__position, ("bitset::flip"));
	return _Unchecked_flip(__position);
      }
      
      /// See the no-argument flip().
      bitset<_Nb>
      operator~() const CXX14_DETAIL_NOEXCEPT
      { return bitset<_Nb>(*this).flip(); }

      //@{
      /**
       *  @brief  Array-indexing support.
       *  @param  __position  Index into the %bitset.
       *  @return A bool for a <em>const %bitset</em>.  For non-const
       *           bitsets, an instance of the reference proxy class.
       *  @note  These operators do no range checking and throw no exceptions,
       *         as required by DR 11 to the standard.
       *
       *  LWG 缺陷 Note that this implementation already
       *  resolves DR 11 (items 1 and 2), but does not do the range-checking
       *  required by that DR's resolution.  -pme
       *  The DR has since been changed:  range-checking is a precondition
       *  (users' responsibility), and these functions must not throw.  -pme
       */
      reference
      operator[](size_t __position)
      { return reference(*this, __position); }

      CXX14_DETAIL_CONSTEXPR bool
      operator[](size_t __position) const
      { return _Unchecked_test(__position); }
      //@}
      
      /**
       *  @brief Returns a numerical interpretation of the %bitset.
       *  @return  The integral equivalent of the bits.
       *  @throw  ::std::overflow_error  If there are too many bits to be
       *                               represented in an @c unsigned @c long.
       */
      unsigned long
      to_ulong() const
      { return this->_M_do_to_ulong(); }

      detail::uint64_t
      to_ullong() const
      { return this->_M_do_to_ullong(); }

      /**
       *  @brief Returns a character interpretation of the %bitset.
       *  @return  The string equivalent of the bits.
       *
       *  Note the ordering of the bits:  decreasing character positions
       *  correspond to increasing bit positions (see the main class notes for
       *  an example).
       */
      template<class _CharT, class _Traits, class _Alloc>
	::std::basic_string<_CharT, _Traits, _Alloc>
	to_string() const
	{
	  ::std::basic_string<_CharT, _Traits, _Alloc> __result;
	  _M_copy_to_string(__result, _CharT('0'), _CharT('1'));
	  return __result;
	}

      // LWG 缺陷
      // 396. what are characters zero and one.
      template<class _CharT, class _Traits, class _Alloc>
	::std::basic_string<_CharT, _Traits, _Alloc>
	to_string(_CharT __zero, _CharT __one = _CharT('1')) const
	{
	  ::std::basic_string<_CharT, _Traits, _Alloc> __result;
	  _M_copy_to_string(__result, __zero, __one);
	  return __result;
	}

      // LWG 缺陷
      // 434. bitset::to_string() hard to use.
      template<class _CharT, class _Traits>
	::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> >
	to_string() const
	{ return to_string<_CharT, _Traits, ::std::allocator<_CharT> >(); }

      // LWG 缺陷
      // 853. to_string needs updating with zero and one.
      template<class _CharT, class _Traits>
	::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> >
	to_string(_CharT __zero, _CharT __one = _CharT('1')) const
	{ return to_string<_CharT, _Traits,
	                   ::std::allocator<_CharT> >(__zero, __one); }

      template<class _CharT>
	::std::basic_string<_CharT, ::std::char_traits<_CharT>,
	                  ::std::allocator<_CharT> >
	to_string() const
	{
	  return to_string<_CharT, ::std::char_traits<_CharT>,
	                   ::std::allocator<_CharT> >();
	}

      template<class _CharT>
	::std::basic_string<_CharT, ::std::char_traits<_CharT>,
	                  ::std::allocator<_CharT> >
	to_string(_CharT __zero, _CharT __one = _CharT('1')) const
	{
	  return to_string<_CharT, ::std::char_traits<_CharT>,
	                   ::std::allocator<_CharT> >(__zero, __one);
	}

      ::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> >
      to_string() const
      {
	return to_string<char, ::std::char_traits<char>,
	                 ::std::allocator<char> >();
      }

      ::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> >
      to_string(char __zero, char __one = '1') const
      {
	return to_string<char, ::std::char_traits<char>,
	                 ::std::allocator<char> >(__zero, __one);
      }

      // Helper functions for string operations.
      template<class _CharT, class _Traits>
        void
        _M_copy_from_ptr(const _CharT*, size_t, size_t, size_t,
			 _CharT, _CharT);

      template<class _CharT, class _Traits, class _Alloc>
	void
	_M_copy_from_string(const ::std::basic_string<_CharT,
			    _Traits, _Alloc>& __s, size_t __pos, size_t __n,
			    _CharT __zero, _CharT __one)
	{ _M_copy_from_ptr<_CharT, _Traits>(__s.data(), __s.size(), __pos, __n,
					    __zero, __one); }

      template<class _CharT, class _Traits, class _Alloc>
	void
        _M_copy_to_string(::std::basic_string<_CharT, _Traits, _Alloc>&,
			  _CharT, _CharT) const;

      // NB: Backward compat.
      template<class _CharT, class _Traits, class _Alloc>
	void
	_M_copy_from_string(const ::std::basic_string<_CharT,
			    _Traits, _Alloc>& __s, size_t __pos, size_t __n)
	{ _M_copy_from_string(__s, __pos, __n, _CharT('0'), _CharT('1')); }

      template<class _CharT, class _Traits, class _Alloc>
	void
        _M_copy_to_string(::std::basic_string<_CharT, _Traits,_Alloc>& __s) const
	{ _M_copy_to_string(__s, _CharT('0'), _CharT('1')); }

      size_t
      count() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_do_count(); }

      CXX14_DETAIL_CONSTEXPR size_t
      size() const CXX14_DETAIL_NOEXCEPT
      { return _Nb; }

      //@{
      bool
      operator==(const bitset<_Nb>& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return this->_M_is_equal(__rhs); }

      bool
      operator!=(const bitset<_Nb>& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return !this->_M_is_equal(__rhs); }
      //@}
      
      /**
       *  @brief Tests the value of a bit.
       *  @param  __position  The index of a bit.
       *  @return  The value at @a pos.
       *  @throw  ::std::out_of_range  If @a pos is bigger the size of the %set.
       */
      bool
      test(size_t __position) const
      {
	this->_M_check(__position, ("bitset::test"));
	return _Unchecked_test(__position);
      }

      // LWG 缺陷
      // DR 693. std::bitset::all() missing.
      bool
      all() const CXX14_DETAIL_NOEXCEPT
      { return this->template _M_are_all<_Nb>(); }

      bool
      any() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_is_any(); }

      bool
      none() const CXX14_DETAIL_NOEXCEPT
      { return !this->_M_is_any(); }

      //@{
      bitset<_Nb>
      operator<<(size_t __position) const CXX14_DETAIL_NOEXCEPT
      { return bitset<_Nb>(*this) <<= __position; }

      bitset<_Nb>
      operator>>(size_t __position) const CXX14_DETAIL_NOEXCEPT
      { return bitset<_Nb>(*this) >>= __position; }
      //@}
      
      /**
       *  @brief  Finds the index of the first "on" bit.
       *  @return  The index of the first bit set, or size() if not found.
       *  @ingroup SGIextensions
       *  @sa  _Find_next
       */
      size_t
      _Find_first() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_do_find_first(_Nb); }

      /**
       *  @brief  Finds the index of the next "on" bit after prev.
       *  @return  The index of the next bit set, or size() if not found.
       *  @param  __prev  Where to start searching.
       *  @ingroup SGIextensions
       *  @sa  _Find_first
       */
      size_t
      _Find_next(size_t __prev) const CXX14_DETAIL_NOEXCEPT
      { return this->_M_do_find_next(__prev, _Nb); }
    };

  // Definitions of non-inline member functions.
  template<size_t _Nb>
    template<class _CharT, class _Traits>
      void
      bitset<_Nb>::
      _M_copy_from_ptr(const _CharT* __s, size_t __len,
		       size_t __pos, size_t __n, _CharT __zero, _CharT __one)
      {
	reset();
	const size_t __nbits = _Nb < (__n < size_t(__len - __pos) ? __n : size_t(__len - __pos)) ? _Nb : (__n < size_t(__len - __pos) ? __n : size_t(__len - __pos));
	for (size_t __i = __nbits; __i > 0; --__i)
	  {
	    const _CharT __c = __s[__pos + __nbits - __i];
	    if (_Traits::eq(__c, __zero))
	      ;
	    else if (_Traits::eq(__c, __one))
	      _Unchecked_set(__i - 1);
	    else
	      detail::bitset::__throw_invalid_argument(("bitset::_M_copy_from_ptr"));
	  }
      }

  template<size_t _Nb>
    template<class _CharT, class _Traits, class _Alloc>
      void
      bitset<_Nb>::
      _M_copy_to_string(::std::basic_string<_CharT, _Traits, _Alloc>& __s,
			_CharT __zero, _CharT __one) const
      {
	__s.assign(_Nb, __zero);
	for (size_t __i = _Nb; __i > 0; --__i)
	  if (_Unchecked_test(__i - 1))
	    _Traits::assign(__s[_Nb - __i], __one);
      }

  // 23.3.5.3 bitset operations:
  //@{
  template<size_t _Nb>
    inline bitset<_Nb>
    operator&(const bitset<_Nb>& __x, const bitset<_Nb>& __y) CXX14_DETAIL_NOEXCEPT
    {
      bitset<_Nb> __result(__x);
      __result &= __y;
      return __result;
    }

  template<size_t _Nb>
    inline bitset<_Nb>
    operator|(const bitset<_Nb>& __x, const bitset<_Nb>& __y) CXX14_DETAIL_NOEXCEPT
    {
      bitset<_Nb> __result(__x);
      __result |= __y;
      return __result;
    }

  template <size_t _Nb>
    inline bitset<_Nb>
    operator^(const bitset<_Nb>& __x, const bitset<_Nb>& __y) CXX14_DETAIL_NOEXCEPT
    {
      bitset<_Nb> __result(__x);
      __result ^= __y;
      return __result;
    }
  //@}

  //@{
  /**
   *  @brief Global I/O operators for bitsets.
   *
   *  Direct I/O between streams and bitsets is supported.  Output is
   *  straightforward.  Input will skip whitespace, only accept @a 0 and @a 1
   *  characters, and will only extract as many digits as the %bitset will
   *  hold.
  */
  template<class _CharT, class _Traits, size_t _Nb>
    ::std::basic_istream<_CharT, _Traits>&
    operator>>(::std::basic_istream<_CharT, _Traits>& __is,
	       bitset<_Nb>& __x)
    {
      // 用公共流接口实现（GCC 原文用 libstdc++ 内部设施）：提取至多 _Nb 个 0/1 字符；
      // 遇非 0/1 字符只终止提取（留下字符、不置 failbit），仅当一个字符都没提取到时置 failbit。
      typedef ::std::basic_string<_CharT, _Traits> __string_type;
      typedef typename __string_type::size_type __size_type;
      typedef typename _Traits::int_type __int_type;
      __string_type __tmp;
      typename ::std::ios_base::iostate __state = ::std::ios_base::goodbit;
      /* A-7 / R20：sentry 构造必须在 try 内。标准 [istream.formatted.reqmts]
       * 要求「输入期间抛出异常就把 badbit 置位」；libc++ 的
       * basic_istream::sentry 构造会为跳过空白调用 rdbuf()->sgetc()，底层流
       * 抛异常时异常从 sentry 构造逸出。sentry 放在 try 外时该异常无人捕获
       * （libstdc++ 的 sentry 不读字符，故只在 libc++ 上暴露）。移入 try 后
       * 两端行为一致：异常一律转成 badbit。 */
      try
	{
	  const typename ::std::basic_istream<_CharT, _Traits>::sentry __sentry(__is);
	  if (__sentry)
	    {
	      /* `__i < _Nb` 在 _Nb == 0 时恒假（GCC 4.4 -Wtype-limits）。
		 `__i != _Nb` 语义等价（__i 从 0 递增到 _Nb，无回绕风险：
		 __i 只在 != _Nb 前递增，_Nb 为编译期常量）。 */
	      for (__size_type __i = 0; __i != _Nb; ++__i)
		{
		  __int_type __c1 = __is.rdbuf()->sgetc();
		  if (_Traits::eq_int_type(__c1, _Traits::eof()))
		    {
		      __state |= ::std::ios_base::eofbit;
		      break;
		    }
		  const _CharT __c2 = _Traits::to_char_type(__c1);
		  if (_Traits::eq(__c2, __is.widen('0')))
		    {
		      __tmp.push_back(__is.widen('0'));
		      __is.rdbuf()->sbumpc();
		    }
		  else if (_Traits::eq(__c2, __is.widen('1')))
		    {
		      __tmp.push_back(__is.widen('1'));
		      __is.rdbuf()->sbumpc();
		    }
		  else
		    {
		      // 非 0/1 字符只终止提取（不消费、不置 failbit）；failbit 由
		      // 末尾 __tmp.empty() && _Nb 统一设置（GCC 6.4 语义）。
		      break;
		    }
		}
	    }
	}
      catch( ...)
	{
	  __is.setstate(::std::ios_base::badbit);
	}
      if (__tmp.empty() && _Nb)
	__state |= ::std::ios_base::failbit;
      else
	__x._M_copy_from_string(__tmp, static_cast<size_t>(0), _Nb,
				__is.widen('0'), __is.widen('1'));
      if (__state)
	__is.setstate(__state);
      return __is;
    }

  template <class _CharT, class _Traits, size_t _Nb>
    ::std::basic_ostream<_CharT, _Traits>&
    operator<<(::std::basic_ostream<_CharT, _Traits>& __os,
	       const bitset<_Nb>& __x)
    {
      ::std::basic_string<_CharT, _Traits> __tmp;

      // LWG 缺陷
      // 396. what are characters zero and one.
      const ::std::ctype<_CharT>& __ct = ::std::use_facet< ::std::ctype<_CharT> >(__os.getloc());
      __x._M_copy_to_string(__tmp, __ct.widen('0'), __ct.widen('1'));
      return __os << __tmp;
    }
  //@}

// hash<bitset> 特化（DR 1182）：__hash_base / _Hash_impl 用本库 container 设施（FNV-1a）。
template<size_t _Nb>
  struct hash< bitset<_Nb> >
  : public ::cxx14::container::__hash_base< ::std::size_t, bitset<_Nb> >
  {
    ::std::size_t
    operator()(const bitset<_Nb>& __b) const CXX14_DETAIL_NOEXCEPT
    {
      const ::std::size_t __clength = (_Nb + CHAR_BIT - 1) / CHAR_BIT;
      return ::cxx14::container::_Hash_impl::hash(__b._M_getdata(), __clength);
    }
  };

template<>
  struct hash< bitset<0> >
  : public ::cxx14::container::__hash_base< ::std::size_t, bitset<0> >
  {
    ::std::size_t
    operator()(const bitset<0>&) const CXX14_DETAIL_NOEXCEPT
    { return 0; }
  };

} // namespace cxx14

// 内部宏在头末尾清理，避免泄漏到包含本头的用户 TU 的预处理命名空间。
#undef CXX14_BITSET_WORDS
#undef CXX14_BITSET_BITS_PER_WORD
#undef CXX14_BITSET_BITS_PER_ULL

CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_BITSET_BITSET_HPP
