// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

#define CXX14_BITSET_BITS_PER_WORD  (CHAR_BIT * sizeof(unsigned long))
#define CXX14_BITSET_WORDS(__n) \
  ((__n) / CXX14_BITSET_BITS_PER_WORD + \
   ((__n) % CXX14_BITSET_BITS_PER_WORD == 0 ? 0 : 1))
#define CXX14_BITSET_BITS_PER_ULL (CHAR_BIT * sizeof(cxx14::detail::uint64_t))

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

using ::cxx14::detail::error::__throw_out_of_range;
using ::cxx14::detail::error::__throw_invalid_argument;
using ::cxx14::detail::error::__throw_overflow_error;
using ::cxx14::detail::error::__throw_logic_error;
using ::cxx14::detail::error::__throw_length_error;
using ::cxx14::detail::error::__throw_out_of_range_fmt;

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

}
}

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
      ++__prev;

      if (__prev >= _Nw * CXX14_BITSET_BITS_PER_WORD)
	return __not_found;

      size_t __i = _S_whichword(__prev);
      _WordT __thisword = _M_w[__i];

      __thisword &= (~static_cast<_WordT>(0)) << _S_whichbit(__prev);

      if (__thisword != static_cast<_WordT>(0))
	return (__i * CXX14_BITSET_BITS_PER_WORD
		+ CXX14_BUILTIN_CTZL(__thisword));

      __i++;
      for (; __i < _Nw; __i++)
	{
	  __thisword = _M_w[__i];
	  if (__thisword != static_cast<_WordT>(0))
	    return (__i * CXX14_BITSET_BITS_PER_WORD
		    + CXX14_BUILTIN_CTZL(__thisword));
	}
      return __not_found;
    }

  template<>
    struct _Base_bitset<1>
    {
      typedef unsigned long _WordT;
      _WordT _M_w;

      CXX14_DETAIL_CONSTEXPR _Base_bitset() CXX14_DETAIL_NOEXCEPT
      : _M_w(0)
      { }

      CXX14_DETAIL_CONSTEXPR _Base_bitset(detail::uint64_t __val) CXX14_DETAIL_NOEXCEPT
      : _M_w(static_cast<_WordT>(__val))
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

      size_t
      _M_do_find_first(size_t) const CXX14_DETAIL_NOEXCEPT
      { return 0; }

      size_t
      _M_do_find_next(size_t, size_t) const CXX14_DETAIL_NOEXCEPT
      { return 0; }
    };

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
      class reference
      {
	friend class bitset;

	_WordT*	_M_wp;
	size_t 	_M_bpos;
	
	reference();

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

      CXX14_DETAIL_CONSTEXPR bitset() CXX14_DETAIL_NOEXCEPT
      { }

      CXX14_DETAIL_CONSTEXPR bitset(detail::uint64_t __val) CXX14_DETAIL_NOEXCEPT
      : _Base(_Sanitize_val<_Nb>::_S_do_sanitize_val(__val)) { }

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

      template<class _CharT, class _Traits, class _Alloc>
	bitset(const ::std::basic_string<_CharT, _Traits, _Alloc>& __s,
	       size_t __position, size_t __n)
	: _Base()
	{
	  _M_check_initial_position(__s, __position);
	  _M_copy_from_string(__s, __position, __n, _CharT('0'), _CharT('1'));
	}

      template<class _CharT, class _Traits, class _Alloc>
	bitset(const ::std::basic_string<_CharT, _Traits, _Alloc>& __s,
	       size_t __position, size_t __n,
	       _CharT __zero, _CharT __one = _CharT('1'))
	: _Base()
	{
	  _M_check_initial_position(__s, __position);
	  _M_copy_from_string(__s, __position, __n, __zero, __one);
	}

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
      
      bitset<_Nb>&
      operator<<=(size_t __position) CXX14_DETAIL_NOEXCEPT
      {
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
      
      bitset<_Nb>&
      set() CXX14_DETAIL_NOEXCEPT
      {
	this->_M_do_set();
	this->_M_do_sanitize();
	return *this;
      }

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

      bitset<_Nb>&
      flip(size_t __position)
      {
	this->_M_check(__position, ("bitset::flip"));
	return _Unchecked_flip(__position);
      }
      
      bitset<_Nb>
      operator~() const CXX14_DETAIL_NOEXCEPT
      { return bitset<_Nb>(*this).flip(); }

      reference
      operator[](size_t __position)
      { return reference(*this, __position); }

      CXX14_DETAIL_CONSTEXPR bool
      operator[](size_t __position) const
      { return _Unchecked_test(__position); }
      
      unsigned long
      to_ulong() const
      { return this->_M_do_to_ulong(); }

      detail::uint64_t
      to_ullong() const
      { return this->_M_do_to_ullong(); }

      template<class _CharT, class _Traits, class _Alloc>
	::std::basic_string<_CharT, _Traits, _Alloc>
	to_string() const
	{
	  ::std::basic_string<_CharT, _Traits, _Alloc> __result;
	  _M_copy_to_string(__result, _CharT('0'), _CharT('1'));
	  return __result;
	}

      template<class _CharT, class _Traits, class _Alloc>
	::std::basic_string<_CharT, _Traits, _Alloc>
	to_string(_CharT __zero, _CharT __one = _CharT('1')) const
	{
	  ::std::basic_string<_CharT, _Traits, _Alloc> __result;
	  _M_copy_to_string(__result, __zero, __one);
	  return __result;
	}

      template<class _CharT, class _Traits>
	::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> >
	to_string() const
	{ return to_string<_CharT, _Traits, ::std::allocator<_CharT> >(); }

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

      bool
      operator==(const bitset<_Nb>& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return this->_M_is_equal(__rhs); }

      bool
      operator!=(const bitset<_Nb>& __rhs) const CXX14_DETAIL_NOEXCEPT
      { return !this->_M_is_equal(__rhs); }
      
      bool
      test(size_t __position) const
      {
	this->_M_check(__position, ("bitset::test"));
	return _Unchecked_test(__position);
      }

      bool
      all() const CXX14_DETAIL_NOEXCEPT
      { return this->template _M_are_all<_Nb>(); }

      bool
      any() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_is_any(); }

      bool
      none() const CXX14_DETAIL_NOEXCEPT
      { return !this->_M_is_any(); }

      bitset<_Nb>
      operator<<(size_t __position) const CXX14_DETAIL_NOEXCEPT
      { return bitset<_Nb>(*this) <<= __position; }

      bitset<_Nb>
      operator>>(size_t __position) const CXX14_DETAIL_NOEXCEPT
      { return bitset<_Nb>(*this) >>= __position; }
      
      size_t
      _Find_first() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_do_find_first(_Nb); }

      size_t
      _Find_next(size_t __prev) const CXX14_DETAIL_NOEXCEPT
      { return this->_M_do_find_next(__prev, _Nb); }
    };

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

  template<class _CharT, class _Traits, size_t _Nb>
    ::std::basic_istream<_CharT, _Traits>&
    operator>>(::std::basic_istream<_CharT, _Traits>& __is,
	       bitset<_Nb>& __x)
    {
      typedef ::std::basic_string<_CharT, _Traits> __string_type;
      typedef typename __string_type::size_type __size_type;
      typedef typename _Traits::int_type __int_type;
      __string_type __tmp;
      typename ::std::ios_base::iostate __state = ::std::ios_base::goodbit;
      try
	{
	  const typename ::std::basic_istream<_CharT, _Traits>::sentry __sentry(__is);
	  if (__sentry)
	    {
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

      const ::std::ctype<_CharT>& __ct = ::std::use_facet< ::std::ctype<_CharT> >(__os.getloc());
      __x._M_copy_to_string(__tmp, __ct.widen('0'), __ct.widen('1'));
      return __os << __tmp;
    }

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

}

#undef CXX14_BITSET_WORDS
#undef CXX14_BITSET_BITS_PER_WORD
#undef CXX14_BITSET_BITS_PER_ULL

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
