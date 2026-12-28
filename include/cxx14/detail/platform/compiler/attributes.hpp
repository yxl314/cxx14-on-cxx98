// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP 1

#include <cxx14/detail/platform/detect.hpp>
#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

#if CXX14_COMPILER_MSVC

# if CXX14_TT_CXX14
#  define CXX14_ALIGNAS(n) alignas(n)
#  define CXX14_ALIGNOF(T) alignof(T)
#  define CXX14_ALIGNOF_DIRECT(T) alignof(T)
#  define CXX14_NORETURN [[noreturn]]
# else
#  define CXX14_ALIGNAS(n) __declspec(align(n))
#  define CXX14_ALIGNOF(T) __alignof(T)
#  define CXX14_ALIGNOF_DIRECT(T) __alignof(T)
#  define CXX14_NORETURN __declspec(noreturn)
# endif
# define CXX14_FORCE_INLINE __forceinline
# define CXX14_ATTRIBUTE_UNUSED
# define CXX14_ATTRIBUTE_MAY_ALIAS
# define CXX14_PURE

#else

# if CXX14_TT_CXX14
#  define CXX14_ALIGNAS(n) alignas(n)
#  define CXX14_ALIGNOF(T) alignof(T)
#  define CXX14_ALIGNOF_DIRECT(T) alignof(T)
#  define CXX14_NORETURN [[noreturn]]
# else
#  define CXX14_ALIGNAS(n) __attribute__((aligned(n)))

#if defined(__i386__)
namespace cxx14
{
namespace detail
{
namespace platform
{
namespace compiler
{
template <typename T>
struct alignof_abi
{
	struct probe
	{
		char __cxx14_alignof_pad;
		T __cxx14_alignof_value;
	};
	enum { value = __alignof__(probe) };
};
}
}
}
}

# define CXX14_ALIGNOF(T)                                                     \
	(static_cast<unsigned long>(                                          \
		::cxx14::detail::platform::compiler::alignof_abi<T>::value))
#else
# define CXX14_ALIGNOF(T) __alignof__(T)
#endif

# define CXX14_ALIGNOF_DIRECT(T) __alignof__(T)

#  define CXX14_NORETURN __attribute__((noreturn))
# endif

# define CXX14_FORCE_INLINE inline __attribute__((always_inline))
# define CXX14_ATTRIBUTE_UNUSED __attribute__((unused))
# define CXX14_ATTRIBUTE_MAY_ALIAS __attribute__((__may_alias__))
# define CXX14_PURE __attribute__((pure))

#endif

#if CXX14_COMPILER_MSVC
# define CXX14_ALIGNED_TYPE(T, n) T
#else
# define CXX14_ALIGNED_TYPE(T, n) T __attribute__((aligned(n)))
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_DIAGNOSTIC_PUSH_MSVC() __pragma(warning(push))
# define CXX14_DIAGNOSTIC_POP_MSVC() __pragma(warning(pop))
# define CXX14_DIAGNOSTIC_IGNORE_MSVC(n) __pragma(warning(disable : n))
#else
# define CXX14_DIAGNOSTIC_PUSH_MSVC()
# define CXX14_DIAGNOSTIC_POP_MSVC()
# define CXX14_DIAGNOSTIC_IGNORE_MSVC(n)
#endif

#if CXX14_COMPILER_CLANG
# if defined(__has_warning)
#  if __has_warning("-Waligned-new")
#   define CXX14_HAS_ALIGNED_NEW_DIAG 1
#  endif
# endif
#endif
#if defined(CXX14_HAS_ALIGNED_NEW_DIAG)
# define CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW() _Pragma("clang diagnostic push")
# define CXX14_DIAGNOSTIC_IGNORE_ALIGNED_NEW() \
	_Pragma("clang diagnostic ignored \"-Waligned-new\"")
# define CXX14_DIAGNOSTIC_POP_ALIGNED_NEW() _Pragma("clang diagnostic pop")
# undef CXX14_HAS_ALIGNED_NEW_DIAG
#else
# define CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW()
# define CXX14_DIAGNOSTIC_IGNORE_ALIGNED_NEW()
# define CXX14_DIAGNOSTIC_POP_ALIGNED_NEW()
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_TYPEOF(x) decltype(x)
#else
# define CXX14_TYPEOF(x) __typeof__(x)
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_SYSTEM_HEADER
#else
# define CXX14_SYSTEM_HEADER _Pragma("GCC system_header")
#endif

#endif
