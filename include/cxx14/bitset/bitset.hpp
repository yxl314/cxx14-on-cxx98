// ===========================================================================
// cxx14/bitset/bitset.hpp —— <bitset> 的 C++98 改造版
//
// 源：GCC 6.4 libstdc++ `bitset`（1594 行，按 __cplusplus == 201402L 取 C++14
// 分支），逐段拷贝改造，保留 _Base_bitset/_WordT/_Sanitize/_Sanitize_val/
// reference 代理/位运算/移位/比较/to_ulong/to_ullong/to_string 的结构、命名、
// 注释与语句顺序。
//
// C++98 词汇替换（详见 docs/cxx14差分-02-STL.md）
//   - namespace std → cxx14；constexpr/noexcept/花括号初始化/`= default` 去除；
//   - C++14 分支的 unsigned long long → detail::uint64_t（宿主 <stdint.h> 定宽
//     别名，见 detail/platform/compiler/stdint.hpp；避免 C++98 -pedantic 的 long long 警告）；
//   - 异常助手 __throw_*（GCC bits/functexcept.h）→ detail::bitset::__throw_*
//     （std::out_of_range/invalid_argument/overflow_error/logic_error 抛出）；
//   - 流运算符使用宿主 C++98 iostream（本库不重写 iostream；GCC 原文的
//     __catch/__cxxabiv1::__forced_unwind/__ios_base 内部设施替换为公共流接口）；
//   - hash<bitset> 特化（C++11 分支）使用本库 ::cxx14::container::_Hash_impl
//     （FNV-1a，等价 std::_Hash_impl::hash 的位置哈希）。
// ===========================================================================
//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) to_ullong/to_ulong 在值超出目标类型时抛 ::std::overflow_error
//      （GCC 6.4 语义；C++11 起标准规定），调用点需保证位宽；
//   2) 无 initializer_list 构造（C 类）；容器级 constexpr 求值不提供
//      （operator[] 返回 reference 代理是运行时语义，逐位读写与 C++14 一致）；
//   3) iostream 受限：本库未移植 <iostream>，operator<< / to_string 依赖
//      调用点自行提供的流类型（模板化实现，模板参数推导后才需完整类型）。
#ifndef CXX14_BITSET_BITSET_HPP
#define CXX14_BITSET_BITSET_HPP 1

/* BUG-CXX14-003 修复（task-127）：libstdc++ 词汇宏窗口。聚合头 include 前
 * 诸宏状态由本头 push，末尾经对称 end 头 pop 恢复（libc++/MSVC 宿主不再
 * 永久泄漏 __try/__glibcxx_* 等宏；GNU 宿主窗口内行为不变）。 */
#include <cxx14/bitset/detail/cxx98_vocab_begin_include.hpp>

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

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/bitset/detail/cxx98_vocab_include.hpp>

// GCC: CXX14_BITSET_BITS_PER_WORD / CXX14_BITSET_WORDS /
//      CXX14_BITSET_BITS_PER_ULL。GCC 用 __CHAR_BIT__/__SIZEOF_LONG__*
// 内建宏；C++98 移植改用 <climits> 的 CHAR_BIT 与 sizeof 常量表达式
// （均可用作数组界/模板实参）。
#define CXX14_BITSET_BITS_PER_WORD  (CHAR_BIT * sizeof(unsigned long))
#define CXX14_BITSET_WORDS(__n) \
  ((__n) / CXX14_BITSET_BITS_PER_WORD + \
   ((__n) % CXX14_BITSET_BITS_PER_WORD == 0 ? 0 : 1))
#define CXX14_BITSET_BITS_PER_ULL (CHAR_BIT * sizeof(cxx14::detail::uint64_t))

/* 旧 GCC（4.4/4.5）不支持 #pragma GCC diagnostic push/pop；这两类告警
 * 在实例化点触发、无法用 push/pop 限定作用域 → 对包含本头的 TU 关闭
 * 该单类告警（仅 GCC<4.6；gcc5+/clang/MSVC 不受影响）。来源：bitset<0> 实例化的无符号<0 比较在 gcc4.4 的 -Wtype-limits 假阳性 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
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

// GCC: bits/functexcept.h 的 __throw_* 助手（C++98 词汇替换为宿主 std 异常）。
// P22（D4）：唯一实现见 <detail/error/throw_helpers.hpp>，这里只做 using 转发
// （含 __throw_out_of_range_fmt / __throw_overflow_error）。
using ::cxx14::detail::error::__throw_out_of_range;
using ::cxx14::detail::error::__throw_invalid_argument;
using ::cxx14::detail::error::__throw_overflow_error;
using ::cxx14::detail::error::__throw_logic_error;
using ::cxx14::detail::error::__throw_length_error;
using ::cxx14::detail::error::__throw_out_of_range_fmt;

// GCC 的 bitset<_Nb> 用 `if (__position >= _Nb)` 做越界检查；_Nb == 0 时该比较
// 恒真，C++98 下 -Wtype-limits（-Wextra）会告警（GCC 头是 system header
// 故不告警）。用 tag 分派保持同一行为且 0 警告（C++98 词汇替换，语义不变）。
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

/* 移位越界判定：`_Nb == 0` 时 `__position < _Nb` 恒假；GCC 4.4 的
   -Wtype-limits（-Wextra）对无符号<0 的比较告警（GCC 头是 system header
   故不告警）。用 tag 分派保持语义（_Nb==0 走 reset 分支）且 0 告警
   （与 __check_position 同手法；C++98 词汇替换，语义不变）。 */
template<size_t _Nb>
struct __shift_position
{
  static bool _S_in_range(size_t __position)
  { return __position < _Nb; }
};

template<>
struct __shift_position<0>
{
  static bool _S_in_range(size_t) { return false; }
};

} // namespace bitset
} // namespace detail



  /**
   *  Base class, general case.  It is a class invariant that _Nw will be
   *  nonnegative.
   *
   *  See documentation for bitset.
  */
  template<size_t _Nw>
    struct _Base_bitset
    {
      typedef unsigned long _WordT;

      /// 0 is the least significant word.
      _WordT 		_M_w[_Nw];

       _Base_bitset() 
      : _M_w() { }

      _Base_bitset(detail::uint64_t __val)
      : _M_w()
      {
	_M_w[0] = _WordT(__val);
	// BUG-BITSET-001 修复：GCC 6.4 的 C++14 分支在
	// __SIZEOF_LONG_LONG__ > __SIZEOF_LONG__ 时把 __val 的高半字写入
	// _M_w[1]；C++98 移植必须保持同一语义，否则 32 位 unsigned long 平台
	// （Windows LLP64 / Linux -m32）上 bitset<N≥33>(64 位值) 会静默丢弃
	// 32..63 位。LP64 上 __dw 恒为 false、该分支不求值；移位量经函数形参
	// 传递（非整型常量表达式），避免 LP64 上把 `>> 64` 折叠成常量移位而
	// 触发 -Wshift-count-overflow 或产生 UB。
	_S_init_hi_word(_M_w, __val, CXX14_BITSET_BITS_PER_WORD,
			sizeof(detail::uint64_t) > sizeof(unsigned long));
      }

      static void
      _S_init_hi_word(_WordT* __w, detail::uint64_t __val,
		      size_t __shift, bool __dw)
      {
	if (__dw)
	  __w[1] = _WordT(__val >> __shift);
      }

      static  size_t
      _S_whichword(size_t __pos) 
      { return __pos / CXX14_BITSET_BITS_PER_WORD; }

      static  size_t
      _S_whichbyte(size_t __pos) 
      { return (__pos % CXX14_BITSET_BITS_PER_WORD) / 8; }

      static  size_t
      _S_whichbit(size_t __pos) 
      { return __pos % CXX14_BITSET_BITS_PER_WORD; }

      static  _WordT
      _S_maskbit(size_t __pos) 
      { return (static_cast<_WordT>(1)) << _S_whichbit(__pos); }

      _WordT&
      _M_getword(size_t __pos) 
      { return _M_w[_S_whichword(__pos)]; }

       _WordT
      _M_getword(size_t __pos) const 
      { return _M_w[_S_whichword(__pos)]; }

      const _WordT*
      _M_getdata() const
      { return _M_w; }

      _WordT&
      _M_hiword() 
      { return _M_w[_Nw - 1]; }

       _WordT
      _M_hiword() const 
      { return _M_w[_Nw - 1]; }

      void
      _M_do_and(const _Base_bitset<_Nw>& __x) 
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] &= __x._M_w[__i];
      }

      void
      _M_do_or(const _Base_bitset<_Nw>& __x) 
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] |= __x._M_w[__i];
      }

      void
      _M_do_xor(const _Base_bitset<_Nw>& __x) 
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] ^= __x._M_w[__i];
      }

      void
      _M_do_left_shift(size_t __shift) ;

      void
      _M_do_right_shift(size_t __shift) ;

      void
      _M_do_flip() 
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] = ~_M_w[__i];
      }

      void
      _M_do_set() 
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  _M_w[__i] = ~static_cast<_WordT>(0);
      }

      void
      _M_do_reset() 
      { CXX14_BUILTIN_MEMSET(_M_w, 0, _Nw * sizeof(_WordT)); }

      bool
      _M_is_equal(const _Base_bitset<_Nw>& __x) const 
      {
	for (size_t __i = 0; __i < _Nw; ++__i)
	  if (_M_w[__i] != __x._M_w[__i])
	    return false;
	return true;
      }

      template<size_t _Nb>
        bool
        _M_are_all() const 
        {
	  for (size_t __i = 0; __i < _Nw - 1; __i++)
	    if (_M_w[__i] != ~static_cast<_WordT>(0))
	      return false;
	  return _M_hiword() == (~static_cast<_WordT>(0)
				 >> (_Nw * CXX14_BITSET_BITS_PER_WORD
				     - _Nb));
	}

      bool
      _M_is_any() const 
      {
	for (size_t __i = 0; __i < _Nw; __i++)
	  if (_M_w[__i] != static_cast<_WordT>(0))
	    return true;
	return false;
      }

      size_t
      _M_do_count() const 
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

      // find first "on" bit
      size_t
      _M_do_find_first(size_t) const ;

      // find the next "on" bit that follows "prev"
      size_t
      _M_do_find_next(size_t, size_t) const ;
    };

  // Definitions of non-inline functions from _Base_bitset.
  template<size_t _Nw>
    void
    _Base_bitset<_Nw>::_M_do_left_shift(size_t __shift) 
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
    _Base_bitset<_Nw>::_M_do_right_shift(size_t __shift) 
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
    _M_do_find_first(size_t __not_found) const 
    {
      for (size_t __i = 0; __i < _Nw; __i++)
	{
	  _WordT __thisword = _M_w[__i];
	  if (__thisword != static_cast<_WordT>(0))
	    return (__i * CXX14_BITSET_BITS_PER_WORD
		    + CXX14_BUILTIN_CTZL(__thisword));
	}
      // not found, so return an indication of failure.
      return __not_found;
    }

  template<size_t _Nw>
    size_t
    _Base_bitset<_Nw>::
    _M_do_find_next(size_t __prev, size_t __not_found) const 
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
      // not found, so return an indication of failure.
      return __not_found;
    } // end _M_do_find_next

  /**
   *  Base class, specialization for a single word.
   *
   *  See documentation for bitset.
  */
  template<>
    struct _Base_bitset<1>
    {
      typedef unsigned long _WordT;
      _WordT _M_w;

       _Base_bitset() 
      : _M_w(0)
      { }

      _Base_bitset(detail::uint64_t __val)
      : _M_w(static_cast<_WordT>(__val))   /* 截断到字宽：_WordT 即本特化字型 */
      { }

      static  size_t
      _S_whichword(size_t __pos) 
      { return __pos / CXX14_BITSET_BITS_PER_WORD; }

      static  size_t
      _S_whichbyte(size_t __pos) 
      { return (__pos % CXX14_BITSET_BITS_PER_WORD) / 8; }

      static  size_t
      _S_whichbit(size_t __pos) 
      {  return __pos % CXX14_BITSET_BITS_PER_WORD; }

      static  _WordT
      _S_maskbit(size_t __pos) 
      { return (static_cast<_WordT>(1)) << _S_whichbit(__pos); }

      _WordT&
      _M_getword(size_t) 
      { return _M_w; }

       _WordT
      _M_getword(size_t) const 
      { return _M_w; }

      const _WordT*
      _M_getdata() const
      { return &_M_w; }

      _WordT&
      _M_hiword() 
      { return _M_w; }

       _WordT
      _M_hiword() const 
      { return _M_w; }

      void
      _M_do_and(const _Base_bitset<1>& __x) 
      { _M_w &= __x._M_w; }

      void
      _M_do_or(const _Base_bitset<1>& __x) 
      { _M_w |= __x._M_w; }

      void
      _M_do_xor(const _Base_bitset<1>& __x) 
      { _M_w ^= __x._M_w; }

      void
      _M_do_left_shift(size_t __shift) 
      { _M_w <<= __shift; }

      void
      _M_do_right_shift(size_t __shift) 
      { _M_w >>= __shift; }

      void
      _M_do_flip() 
      { _M_w = ~_M_w; }

      void
      _M_do_set() 
      { _M_w = ~static_cast<_WordT>(0); }

      void
      _M_do_reset() 
      { _M_w = 0; }

      bool
      _M_is_equal(const _Base_bitset<1>& __x) const 
      { return _M_w == __x._M_w; }

      template<size_t _Nb>
        bool
        _M_are_all() const 
        { return _M_w == (~static_cast<_WordT>(0)
			  >> (CXX14_BITSET_BITS_PER_WORD - _Nb)); }

      bool
      _M_is_any() const 
      { return _M_w != 0; }

      size_t
      _M_do_count() const 
      { return CXX14_BUILTIN_POPCOUNTL(_M_w); }

      unsigned long
      _M_do_to_ulong() const 
      { return _M_w; }

      detail::uint64_t
      _M_do_to_ullong() const
      { return _M_w; }

      size_t
      _M_do_find_first(size_t __not_found) const 
      {
        if (_M_w != 0)
          return CXX14_BUILTIN_CTZL(_M_w);
        else
          return __not_found;
      }

      // find the next "on" bit that follows "prev"
      size_t
      _M_do_find_next(size_t __prev, size_t __not_found) const
	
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
   *
   *  See documentation for bitset.
  */
  template<>
    struct _Base_bitset<0>
    {
      typedef unsigned long _WordT;

       _Base_bitset() 
      { }

      _Base_bitset(detail::uint64_t)
      { }

      static  size_t
      _S_whichword(size_t __pos) 
      { return __pos / CXX14_BITSET_BITS_PER_WORD; }

      static  size_t
      _S_whichbyte(size_t __pos) 
      { return (__pos % CXX14_BITSET_BITS_PER_WORD) / 8; }

      static  size_t
      _S_whichbit(size_t __pos) 
      {  return __pos % CXX14_BITSET_BITS_PER_WORD; }

      static  _WordT
      _S_maskbit(size_t __pos) 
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

       _WordT
      _M_getword(size_t) const 
      { return 0; }

       _WordT
      _M_hiword() const 
      { return 0; }

      void
      _M_do_and(const _Base_bitset<0>&) 
      { }

      void
      _M_do_or(const _Base_bitset<0>&) 
      { }

      void
      _M_do_xor(const _Base_bitset<0>&) 
      { }

      void
      _M_do_left_shift(size_t) 
      { }

      void
      _M_do_right_shift(size_t) 
      { }

      void
      _M_do_flip() 
      { }

      void
      _M_do_set() 
      { }

      void
      _M_do_reset() 
      { }

      // Are all empty bitsets equal to each other?  Are they equal to
      // themselves?  How to compare a thing which has no state?  What is
      // the sound of one zero-length bitset clapping?
      bool
      _M_is_equal(const _Base_bitset<0>&) const 
      { return true; }

      template<size_t _Nb>
        bool
        _M_are_all() const 
        { return true; }

      bool
      _M_is_any() const 
      { return false; }

      size_t
      _M_do_count() const 
      { return 0; }

      unsigned long
      _M_do_to_ulong() const 
      { return 0; }

      detail::uint64_t
      _M_do_to_ullong() const
      { return 0; }

      // Normally "not found" is the size, but that could also be
      // misinterpreted as an index in this corner case.  Oh well.
      size_t
      _M_do_find_first(size_t) const 
      { return 0; }

      size_t
      _M_do_find_next(size_t, size_t) const 
      { return 0; }
    };


  // Helper class to zero out the unused high-order bits in the highest word.
  template<size_t _Extrabits>
    struct _Sanitize
    {
      typedef unsigned long _WordT;

      static void
      _S_do_sanitize(_WordT& __val) 
      { __val &= ~((~static_cast<_WordT>(0)) << _Extrabits); }
    };

  template<>
    struct _Sanitize<0>
    {
      typedef unsigned long _WordT;

      static void
      _S_do_sanitize(_WordT)  { } 
    };

  template<size_t _Nb, bool = (_Nb < CXX14_BITSET_BITS_PER_ULL)>
    struct _Sanitize_val
    {
      static detail::uint64_t
      _S_do_sanitize_val(detail::uint64_t __val)
      { return __val; }
    };

  template<size_t _Nb>
    struct _Sanitize_val<_Nb, true>
    {
      static detail::uint64_t
      _S_do_sanitize_val(detail::uint64_t __val)
      { return __val & ~((~static_cast<detail::uint64_t>(0)) << _Nb); }
    };

  /**
   *  @brief The %bitset class represents a @e fixed-size sequence of bits.
   *  @ingroup utilities
   *
   *  (Note that %bitset does @e not meet the formal requirements of a
   *  <a href="tables.html#65">container</a>.  Mainly, it lacks iterators.)
   *
   *  The template argument, @a Nb, may be any non-negative number,
   *  specifying the number of bits (e.g., "0", "12", "1024*1024").
   *
   *  In the general unoptimized case, storage is allocated in word-sized
   *  blocks.  Let B be the number of bits in a word, then (Nb+(B-1))/B
   *  words will be used for storage.  B - Nb%B bits are unused.  (They are
   *  the high-order bits in the highest word.)  It is a class invariant
   *  that those unused bits are always zero.
   *
   *  If you think of %bitset as <em>a simple array of bits</em>, be
   *  aware that your mental picture is reversed: a %bitset behaves
   *  the same way as bits in integers do, with the bit at index 0 in
   *  the <em>least significant / right-hand</em> position, and the bit at
   *  index Nb-1 in the <em>most significant / left-hand</em> position.
   *  Thus, unlike other containers, a %bitset's index <em>counts from
   *  right to left</em>, to put it very loosely.
   *
   *  This behavior is preserved when translating to and from strings.  For
   *  example, the first line of the following program probably prints
   *  <em>b(&apos;a&apos;) is 0001100001</em> on a modern ASCII system.
   *
   *  @code
   *     #include <bitset>
   *     #include <iostream>
   *     #include <sstream>
   *
   *     using namespace std;
   *
   *     int main()
   *     {
   *         long         a = 'a';
   *         bitset<10>   b(a);
   *
   *         cout << "b('a') is " << b << endl;
   *
   *         ostringstream s;
   *         s << b;
   *         string  str = s.str();
   *         cout << "index 3 in the string is " << str[3] << " but\n"
   *              << "index 3 in the bitset is " << b[3] << endl;
   *     }
   *  @endcode
   *
   *  Also see:
   *  https://gcc.gnu.org/onlinedocs/libstdc++/manual/ext_containers.html
   *  for a description of extensions.
   *
   *  Most of the actual code isn't contained in %bitset<> itself, but in the
   *  base class _Base_bitset.  The base class works with whole words, not with
   *  individual bits.  This allows us to specialize _Base_bitset for the
   *  important special case where the %bitset is only a single word.
   *
   *  Extra confusion can result due to the fact that the storage for
   *  _Base_bitset @e is a regular array, and is indexed as such.  This is
   *  carefully encapsulated.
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
       *  This encapsulates the concept of a single bit.  An instance of this
       *  class is a proxy for an actual bit; this way the individual bit
       *  operations are done as faster word-size bitwise instructions.
       *
       *  Most users will never need to use this class directly; conversions
       *  to and from bool are automatic and should be transparent.  Overloaded
       *  operators help to preserve the illusion.
       *
       *  (On a typical system, this <em>bit %reference</em> is 64
       *  times the size of an actual bit.  Ha.)
       */
      class reference
      {
	friend class bitset;

	_WordT*	_M_wp;
	size_t 	_M_bpos;
	
	// left undefined
	reference();
	
      public:
	reference(bitset& __b, size_t __pos) 
	{
	  _M_wp = &__b._M_getword(__pos);
	  _M_bpos = _Base::_S_whichbit(__pos);
	}

	~reference() 
	{ }

	// For b[i] = __x;
	reference&
	operator=(bool __x) 
	{
	  if (__x)
	    *_M_wp |= _Base::_S_maskbit(_M_bpos);
	  else
	    *_M_wp &= ~_Base::_S_maskbit(_M_bpos);
	  return *this;
	}

	// For b[i] = b[__j];
	reference&
	operator=(const reference& __j) 
	{
	  if ((*(__j._M_wp) & _Base::_S_maskbit(__j._M_bpos)))
	    *_M_wp |= _Base::_S_maskbit(_M_bpos);
	  else
	    *_M_wp &= ~_Base::_S_maskbit(_M_bpos);
	  return *this;
	}

	// Flips the bit
	bool
	operator~() const 
	{ return (*(_M_wp) & _Base::_S_maskbit(_M_bpos)) == 0; }

	// For __x = b[i];
	operator bool() const 
	{ return (*(_M_wp) & _Base::_S_maskbit(_M_bpos)) != 0; }

	// For b[i].flip();
	reference&
	flip() 
	{
	  *_M_wp ^= _Base::_S_maskbit(_M_bpos);
	  return *this;
	}
      };
      friend class reference;

      // 23.3.5.1 constructors:
      /// All bits set to zero.
       bitset() 
      { }

      /// Initial bits bitwise-copied from a single word (others set to zero).
      bitset(detail::uint64_t __val)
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

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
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
      /**
       *  Operations on bitsets.
       *  @param  __rhs  A same-sized bitset.
       *
       *  These should be self-explanatory.
       */
      bitset<_Nb>&
      operator&=(const bitset<_Nb>& __rhs) 
      {
	this->_M_do_and(__rhs);
	return *this;
      }

      bitset<_Nb>&
      operator|=(const bitset<_Nb>& __rhs) 
      {
	this->_M_do_or(__rhs);
	return *this;
      }

      bitset<_Nb>&
      operator^=(const bitset<_Nb>& __rhs) 
      {
	this->_M_do_xor(__rhs);
	return *this;
      }
      //@}
      
      //@{
      /**
       *  Operations on bitsets.
       *  @param  __position  The number of places to shift.
       *
       *  These should be self-explanatory.
       */
      bitset<_Nb>&
      operator<<=(size_t __position) 
      {
	/* _Nb == 0 时 `__position < _Nb` 恒假；GCC 4.4 的 -Wtype-limits
	   （-Wextra）会报"无符号表达式永远不小于 0"（GCC 头是 system header
	   故不告警）。显式短路保持语义（_Nb==0 走 reset）且 0 告警。 */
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
      operator>>=(size_t __position) 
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
       *  These versions of single-bit set, reset, flip, and test are
       *  extensions from the SGI version.  They do no range checking.
       *  @ingroup SGIextensions
       */
      bitset<_Nb>&
      _Unchecked_set(size_t __pos) 
      {
	this->_M_getword(__pos) |= _Base::_S_maskbit(__pos);
	return *this;
      }

      bitset<_Nb>&
      _Unchecked_set(size_t __pos, int __val) 
      {
	if (__val)
	  this->_M_getword(__pos) |= _Base::_S_maskbit(__pos);
	else
	  this->_M_getword(__pos) &= ~_Base::_S_maskbit(__pos);
	return *this;
      }

      bitset<_Nb>&
      _Unchecked_reset(size_t __pos) 
      {
	this->_M_getword(__pos) &= ~_Base::_S_maskbit(__pos);
	return *this;
      }

      bitset<_Nb>&
      _Unchecked_flip(size_t __pos) 
      {
	this->_M_getword(__pos) ^= _Base::_S_maskbit(__pos);
	return *this;
      }

       bool
      _Unchecked_test(size_t __pos) const 
      { return ((this->_M_getword(__pos) & _Base::_S_maskbit(__pos))
		!= static_cast<_WordT>(0)); }
      //@}
      
      // Set, reset, and flip.
      /**
       *  @brief Sets every bit to true.
       */
      bitset<_Nb>&
      set() 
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

      /**
       *  @brief Sets every bit to false.
       */
      bitset<_Nb>&
      reset() 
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
      
      /**
       *  @brief Toggles every bit to its opposite value.
       */
      bitset<_Nb>&
      flip() 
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
      operator~() const 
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
       *  _GLIBCXX_RESOLVE_LIB_DEFECTS Note that this implementation already
       *  resolves DR 11 (items 1 and 2), but does not do the range-checking
       *  required by that DR's resolution.  -pme
       *  The DR has since been changed:  range-checking is a precondition
       *  (users' responsibility), and these functions must not throw.  -pme
       */
      reference
      operator[](size_t __position)
      { return reference(*this, __position); }

       bool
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

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 396. what are characters zero and one.
      template<class _CharT, class _Traits, class _Alloc>
	::std::basic_string<_CharT, _Traits, _Alloc>
	to_string(_CharT __zero, _CharT __one = _CharT('1')) const
	{
	  ::std::basic_string<_CharT, _Traits, _Alloc> __result;
	  _M_copy_to_string(__result, __zero, __one);
	  return __result;
	}

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 434. bitset::to_string() hard to use.
      template<class _CharT, class _Traits>
	::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> >
	to_string() const
	{ return to_string<_CharT, _Traits, ::std::allocator<_CharT> >(); }

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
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

      /// Returns the number of bits which are set.
      size_t
      count() const 
      { return this->_M_do_count(); }

      /// Returns the total number of bits.
       size_t
      size() const 
      { return _Nb; }

      //@{
      /// These comparisons for equality/inequality are, well, @e bitwise.
      bool
      operator==(const bitset<_Nb>& __rhs) const 
      { return this->_M_is_equal(__rhs); }

      bool
      operator!=(const bitset<_Nb>& __rhs) const 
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

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // DR 693. std::bitset::all() missing.
      /**
       *  @brief Tests whether all the bits are on.
       *  @return  True if all the bits are set.
       */
      bool
      all() const 
      { return this->template _M_are_all<_Nb>(); }

      /**
       *  @brief Tests whether any of the bits are on.
       *  @return  True if at least one bit is set.
       */
      bool
      any() const 
      { return this->_M_is_any(); }

      /**
       *  @brief Tests whether any of the bits are on.
       *  @return  True if none of the bits are set.
       */
      bool
      none() const 
      { return !this->_M_is_any(); }

      //@{
      /// Self-explanatory.
      bitset<_Nb>
      operator<<(size_t __position) const 
      { return bitset<_Nb>(*this) <<= __position; }

      bitset<_Nb>
      operator>>(size_t __position) const 
      { return bitset<_Nb>(*this) >>= __position; }
      //@}
      
      /**
       *  @brief  Finds the index of the first "on" bit.
       *  @return  The index of the first bit set, or size() if not found.
       *  @ingroup SGIextensions
       *  @sa  _Find_next
       */
      size_t
      _Find_first() const 
      { return this->_M_do_find_first(_Nb); }

      /**
       *  @brief  Finds the index of the next "on" bit after prev.
       *  @return  The index of the next bit set, or size() if not found.
       *  @param  __prev  Where to start searching.
       *  @ingroup SGIextensions
       *  @sa  _Find_first
       */
      size_t
      _Find_next(size_t __prev) const 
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
  /**
   *  @brief  Global bitwise operations on bitsets.
   *  @param  __x  A bitset.
   *  @param  __y  A bitset of the same size as @a __x.
   *  @return  A new bitset.
   *
   *  These should be self-explanatory.
  */
  template<size_t _Nb>
    inline bitset<_Nb>
    operator&(const bitset<_Nb>& __x, const bitset<_Nb>& __y) 
    {
      bitset<_Nb> __result(__x);
      __result &= __y;
      return __result;
    }

  template<size_t _Nb>
    inline bitset<_Nb>
    operator|(const bitset<_Nb>& __x, const bitset<_Nb>& __y) 
    {
      bitset<_Nb> __result(__x);
      __result |= __y;
      return __result;
    }

  template <size_t _Nb>
    inline bitset<_Nb>
    operator^(const bitset<_Nb>& __x, const bitset<_Nb>& __y) 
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
      // GCC 原文用 __catch/__cxxabiv1::__forced_unwind/__ios_base 等 libstdc++
      // 内部设施；C++98 词汇替换为公共流接口（行为：提取至多 _Nb 个 0/1
      // 字符；遇非 0/1 字符时只终止提取、字符留在流中，不置 failbit；
      // 仅当"一个字符都没提取到"时才由末尾 __tmp.empty() && _Nb 置 failbit
      // —— 与 C++14 [bitset.operators] 及 GCC 6.4 实现一致）。
      typedef ::std::basic_string<_CharT, _Traits> __string_type;
      typedef typename __string_type::size_type __size_type;
      typedef typename _Traits::int_type __int_type;
      __string_type __tmp;
      typename ::std::ios_base::iostate __state = ::std::ios_base::goodbit;
      const typename ::std::basic_istream<_CharT, _Traits>::sentry __sentry(__is);
      if (__sentry)
	{
	  __try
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
		      // BUG-BITSET-002 修复：非 0/1 字符只终止提取（不消费、
		      // 不置 failbit）；failbit 仅在"一个字符都没提取到"时由
		      // 后面的 __tmp.empty() && _Nb 统一设置（GCC 6.4 语义）。
		      break;
		    }
		}
	    }
	  catch( ...)
	    {
	      __is.setstate(::std::ios_base::badbit);
	    }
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

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 396. what are characters zero and one.
      const ::std::ctype<_CharT>& __ct = ::std::use_facet< ::std::ctype<_CharT> >(__os.getloc());
      __x._M_copy_to_string(__tmp, __ct.widen('0'), __ct.widen('1'));
      return __os << __tmp;
    }
  //@}


// ---------------------------------------------------------------------------
// hash<bitset> 特化（GCC: bitset 尾部 C++11 分支，DR 1182）
//   C++98 词汇替换：__hash_base → ::cxx14::container::__hash_base；
//   std::_Hash_impl::hash → ::cxx14::container::_Hash_impl::hash（FNV-1a）。
// ---------------------------------------------------------------------------
template<size_t _Nb>
  struct hash< bitset<_Nb> >
  : public ::cxx14::container::__hash_base< ::std::size_t, bitset<_Nb> >
  {
    ::std::size_t
    operator()(const bitset<_Nb>& __b) const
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
    operator()(const bitset<0>&) const
    { return 0; }
  };

} // namespace cxx14

// BUG-BITSET-003 修复：内部宏在头末尾清理（GCC 6.4 原文同样 #undef 这 3 个宏），
// 避免泄漏到包含本头的用户 TU 的预处理命名空间。
#undef CXX14_BITSET_WORDS
#undef CXX14_BITSET_BITS_PER_WORD
#undef CXX14_BITSET_BITS_PER_ULL


/* BUG-CXX14-003：恢复本聚合头 include 之前的 libstdc++ 词汇宏状态。 */
#include <cxx14/bitset/detail/cxx98_vocab_end_include.hpp>
#endif // CXX14_BITSET_BITSET_HPP
