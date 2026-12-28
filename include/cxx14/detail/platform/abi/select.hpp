// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
#define CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP 1

#include <cxx14/detail/platform/platform.hpp>

#ifndef CXX14_HAS_ITANIUM_EH
# if CXX14_COMPILER_MSVC
#  define CXX14_HAS_ITANIUM_EH 0
# elif CXX14_ABI_ITANIUM && defined(__EXCEPTIONS)
#  define CXX14_HAS_ITANIUM_EH 1
#  else
#  define CXX14_HAS_ITANIUM_EH 0
# endif
#endif

#ifndef CXX14_HAS_MSVC_EH
# if CXX14_ABI_MSVC && defined(_CPPUNWIND)
#  define CXX14_HAS_MSVC_EH 1
# else
#  define CXX14_HAS_MSVC_EH 0
# endif
#endif

#define CXX14_EP_BACKEND_HOST_LIBSTDCXX 0
#define CXX14_EP_BACKEND_LIBCXXABI      1
#define CXX14_EP_BACKEND_MSVC_VCRUNTIME 2
#define CXX14_EP_BACKEND_UNAVAILABLE    3

#if CXX14_HAS_ITANIUM_EH
# if defined(_LIBCPP_VERSION) || defined(__LLVM_LIBCPP_VERSION__)
#  define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_LIBCXXABI
# else
#  define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_HOST_LIBSTDCXX
# endif
#elif CXX14_HAS_MSVC_EH
# define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_MSVC_VCRUNTIME
#else
# define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_UNAVAILABLE
#endif

#define CXX14_EP_LIBCXX_ABI_OLD 0
#define CXX14_EP_LIBCXX_ABI_NEW 1

#ifndef CXX14_EP_LIBCXX_ABI_ID
# if defined(__has_include)
#  if __has_include(<__exception/exception_ptr.h>)
#   define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_NEW
#  elif __has_include(<__exception_ptr/exception_ptr.h>)
#   define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_OLD
#  endif
# endif
#endif
#ifndef CXX14_EP_LIBCXX_ABI_ID
# if defined(_LIBCPP_VERSION) && (_LIBCPP_VERSION >= 190000)
#  define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_NEW
# else
#  define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_OLD
# endif
#endif

#endif
