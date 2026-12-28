// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_SMART_PTR_UNWRAP_REF_HPP
#define CXX14_DETAIL_SMART_PTR_UNWRAP_REF_HPP 1

#include <cxx14/detail/platform/compiler/version.hpp>

namespace cxx14
{

template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace smart_ptr
{

template <typename _Tp>
class _Ref_arg
{
public:
  explicit _Ref_arg(_Tp& __t) : _M_p(&__t) { }

  operator _Tp&() const { return *_M_p; }

private:
  _Tp *_M_p;
};

#if CXX14_COMPILER_MSVC
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template <typename _A>
struct _Unwrap_ref
{
  typedef _A type;

  static const _A &
  apply(const _A &__a)
  {
    return __a;
  }
};

#if CXX14_COMPILER_MSVC
# pragma warning(pop)
#endif
template <typename _Tp>
struct _Unwrap_ref<reference_wrapper<_Tp> >
{
  typedef _Ref_arg<_Tp> type;

  static type
  apply(const reference_wrapper<_Tp> &__r)
  {
    return type(__r.get());
  }
};

}
}
}

#endif
