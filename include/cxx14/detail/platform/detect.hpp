// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_DETECT_HPP
#define CXX14_DETAIL_PLATFORM_DETECT_HPP 1

#if defined(_WIN32) && !defined(__CYGWIN__)
# define CXX14_PLATFORM_WINDOWS 1
#else
# define CXX14_PLATFORM_WINDOWS 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX)
# define CXX14_PLATFORM_POSIX 0
#elif defined(__unix__) || defined(__linux__) || defined(__APPLE__) \
    || defined(__FreeBSD__) || defined(__CYGWIN__)
# define CXX14_PLATFORM_POSIX 1
#else
# define CXX14_PLATFORM_POSIX 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX)
# define CXX14_PLATFORM_HAS_PTHREAD 0
#elif CXX14_PLATFORM_POSIX || defined(__MINGW32__)
# define CXX14_PLATFORM_HAS_PTHREAD 1
#else
# define CXX14_PLATFORM_HAS_PTHREAD 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX) || !defined(__linux__) \
    || defined(CXX14_ATOMIC_FUTEX_NO_LINUX)
# define CXX14_PLATFORM_HAS_FUTEX 0
#else
# define CXX14_PLATFORM_HAS_FUTEX 1
#endif

#if defined(CXX14_PLATFORM_NO_POSIX) || defined(CXX14_PLATFORM_NO_SYSCALL)
# define CXX14_PLATFORM_HAS_SYSCALL 0
#elif defined(__linux__)
# define CXX14_PLATFORM_HAS_SYSCALL 1
#else
# define CXX14_PLATFORM_HAS_SYSCALL 0
#endif

#if defined(CXX14_PLATFORM_NO_POSIX)
# define CXX14_PLATFORM_HAS_CLOCK_GETTIME 0
#elif defined(__linux__) || defined(__APPLE__) || defined(__FreeBSD__) \
    || defined(__MINGW32__) || (defined(_POSIX_TIMERS) && _POSIX_TIMERS > 0)
# define CXX14_PLATFORM_HAS_CLOCK_GETTIME 1
#else
# define CXX14_PLATFORM_HAS_CLOCK_GETTIME 0
#endif

#if defined(CXX14_GTHREAD_SINGLE)
# ifdef CXX14_GTHREAD_PTHREAD
#  undef CXX14_GTHREAD_PTHREAD
# endif
# ifdef CXX14_GTHREAD_WIN32
#  undef CXX14_GTHREAD_WIN32
# endif
#elif CXX14_PLATFORM_HAS_PTHREAD && !defined(CXX14_GTHREAD_PTHREAD)
# define CXX14_GTHREAD_PTHREAD 1
#elif CXX14_PLATFORM_WINDOWS && defined(_MSC_VER) \
      && !defined(CXX14_GTHREAD_WIN32)
# define CXX14_GTHREAD_WIN32 1
#endif

#if !defined(CXX14_GTHREAD_PTHREAD) && !defined(CXX14_GTHREAD_SINGLE) \
    && !defined(CXX14_GTHREAD_WIN32)
# define CXX14_GTHREAD_SINGLE 1
#endif

#if defined(_MSC_VER)
# define CXX14_COMPILER_MSVC 1
# define CXX14_COMPILER_CLANG 0
# define CXX14_COMPILER_GNU 0
#elif defined(__clang__)
# define CXX14_COMPILER_MSVC 0
# define CXX14_COMPILER_CLANG 1
# define CXX14_COMPILER_GNU 0
#elif defined(__GNUC__)
# define CXX14_COMPILER_MSVC 0
# define CXX14_COMPILER_CLANG 0
# define CXX14_COMPILER_GNU 1
#else
# define CXX14_COMPILER_MSVC 0
# define CXX14_COMPILER_CLANG 0
# define CXX14_COMPILER_GNU 0
#endif

#if defined(__x86_64__) || defined(_M_X64)
# define CXX14_ARCH_X86_64 1
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 0
#elif defined(__i386__) || defined(_M_IX86)
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 1
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 0
#elif defined(__aarch64__) || defined(_M_ARM64)
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 1
#elif defined(__arm__) || defined(_M_ARM)
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 1
# define CXX14_ARCH_ARM64 0
#else
# define CXX14_ARCH_X86_64 0
# define CXX14_ARCH_X86 0
# define CXX14_ARCH_ARM 0
# define CXX14_ARCH_ARM64 0
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG 1
#else
# define CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG 0
#endif

#if defined(_MSC_VER)
# define CXX14_ABI_MSVC 1
# define CXX14_ABI_ITANIUM 0
#elif defined(__GNUC__)
# define CXX14_ABI_MSVC 0
# define CXX14_ABI_ITANIUM 1
#else
# define CXX14_ABI_MSVC 0
# define CXX14_ABI_ITANIUM 0
#endif

#if defined(CXX14_GTHREAD_WIN32)
# define CXX14_PLATFORM_ID ::cxx14::detail::platform::id_win32
#elif defined(CXX14_GTHREAD_PTHREAD)
# define CXX14_PLATFORM_ID ::cxx14::detail::platform::id_posix
#else
# define CXX14_PLATFORM_ID ::cxx14::detail::platform::id_single
#endif

#endif
