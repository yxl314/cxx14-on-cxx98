// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_SMART_PTR_COMPARE_OPS_HPP
#define CXX14_DETAIL_SMART_PTR_COMPARE_OPS_HPP 1

#include <functional>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/iterator/addressof.hpp>

namespace cxx14
{
namespace detail
{
namespace smart_ptr_compare
{

template<typename _P1, typename _P2>
inline bool
eq(const _P1& __a, const _P2& __b)
{ return __a.get() == __b.get(); }

template<typename _P1, typename _P2>
inline bool
ne(const _P1& __a, const _P2& __b)
{ return __a.get() != __b.get(); }

template<typename _P1, typename _P2>
inline bool
lt_common(const _P1& __a, const _P2& __b)
{
  typedef typename cxx14::common_type<
      typename _P1::element_type*, typename _P2::element_type*>::type _CT;
  return ::std::less<_CT>()(__a.get(), __b.get());
}

template<typename _P1, typename _P2>
inline bool
lt_pointer(const _P1& __a, const _P2& __b)
{
#if CXX14_COMPILER_MSVC
  return __a.get() < __b.get();
#else
  typedef typename cxx14::common_type<_P1, _P2>::type _CT;
  return std::less<_CT>()(__a.get(), __b.get());
#endif
}

template<typename _P1, typename _P2>
inline bool
le(const _P1& __a, const _P2& __b)
{ return !lt_common(__b, __a); }

template<typename _P1, typename _P2>
inline bool
gt(const _P1& __a, const _P2& __b)
{ return lt_common(__b, __a); }

template<typename _P1, typename _P2>
inline bool
ge(const _P1& __a, const _P2& __b)
{ return !lt_common(__a, __b); }

template<typename _P1, typename _P2>
inline bool
le_pointer(const _P1& __a, const _P2& __b)
{ return !lt_pointer(__b, __a); }

template<typename _P1, typename _P2>
inline bool
gt_pointer(const _P1& __a, const _P2& __b)
{ return lt_pointer(__b, __a); }

template<typename _P1, typename _P2>
inline bool
ge_pointer(const _P1& __a, const _P2& __b)
{ return !lt_pointer(__a, __b); }

template<typename _P, typename _N>
inline bool
eq_null(const _P& __p, const _N&)
{ return !__p; }

template<typename _P, typename _N>
inline bool
ne_null(const _P& __p, const _N&)
{ return (bool)__p; }

template<typename _P, typename _N>
inline bool
lt_null(const _P& __p, const _N&)
{ return ::std::less<_P>()(__p, _P()); }

template<typename _P, typename _N>
inline bool
lt_null_rev(const _P& __p, const _N&)
{ return ::std::less<_P>()(_P(), __p); }

template<typename _P, typename _N>
inline bool
le_null(const _P& __p, const _N& __n)
{ return !lt_null_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
le_null_rev(const _P& __p, const _N& __n)
{ return !lt_null(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null(const _P& __p, const _N& __n)
{ return lt_null_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null_rev(const _P& __p, const _N& __n)
{ return lt_null(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null(const _P& __p, const _N& __n)
{ return !lt_null(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null_rev(const _P& __p, const _N& __n)
{ return !lt_null_rev(__p, __n); }


template<typename _P1, typename _P2>
inline bool
eq_ptr(const _P1& __a, const _P2& __b)
{ return __a == __b; }

template<typename _P1, typename _P2>
inline bool
ne_ptr(const _P1& __a, const _P2& __b)
{ return __a != __b; }

template<typename _P1, typename _P2>
inline bool
lt_ptr(const _P1& __a, const _P2& __b)
{
#if CXX14_COMPILER_MSVC
  return __a < __b;
#else
  typedef typename cxx14::common_type<_P1, _P2>::type _CT;
  return std::less<_CT>()(__a, __b);
#endif
}

template<typename _P1, typename _P2>
inline bool
le_ptr(const _P1& __a, const _P2& __b)
{ return !lt_ptr(__b, __a); }

template<typename _P1, typename _P2>
inline bool
gt_ptr(const _P1& __a, const _P2& __b)
{ return lt_ptr(__b, __a); }

template<typename _P1, typename _P2>
inline bool
ge_ptr(const _P1& __a, const _P2& __b)
{ return !lt_ptr(__a, __b); }

template<typename _P, typename _N>
inline bool
eq_null_ptr(const _P& __p, const _N&)
{ return __p == _P(); }

template<typename _P, typename _N>
inline bool
ne_null_ptr(const _P& __p, const _N&)
{ return !(__p == _P()); }

template<typename _P, typename _N>
inline bool
lt_null_ptr(const _P& __p, const _N&)
{ return ::std::less<_P>()(__p, _P()); }

template<typename _P, typename _N>
inline bool
lt_null_ptr_rev(const _P& __p, const _N&)
{ return ::std::less<_P>()(_P(), __p); }

template<typename _P, typename _N>
inline bool
le_null_ptr(const _P& __p, const _N& __n)
{ return !lt_null_ptr_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
le_null_ptr_rev(const _P& __p, const _N& __n)
{ return !lt_null_ptr(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null_ptr(const _P& __p, const _N& __n)
{ return lt_null_ptr_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null_ptr_rev(const _P& __p, const _N& __n)
{ return lt_null_ptr(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null_ptr(const _P& __p, const _N& __n)
{ return !lt_null_ptr(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null_ptr_rev(const _P& __p, const _N& __n)
{ return !lt_null_ptr_rev(__p, __n); }

}
}
}

#endif
