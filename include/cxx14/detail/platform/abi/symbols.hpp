// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP
#define CXX14_DETAIL_PLATFORM_ABI_SYMBOLS_HPP 1

#ifndef CXX14_ABI_SYMBOL_PREFIX
# if (defined(__MINGW32__) && !defined(__x86_64__)) || defined(__APPLE__)
#  define CXX14_ABI_SYMBOL_PREFIX 1
# else
#  define CXX14_ABI_SYMBOL_PREFIX 0
# endif
#endif

#ifndef CXX14_DETAIL_ABI_ASM_SYMBOL
# if CXX14_ABI_SYMBOL_PREFIX
#  define CXX14_DETAIL_ABI_ASM_SYMBOL(s) "_" s
# else
#  define CXX14_DETAIL_ABI_ASM_SYMBOL(s) s
# endif
#endif

#ifndef CXX14_DETAIL_ABI_THIS_CALL
# if defined(__MINGW32__) && !defined(__x86_64__)
#  define CXX14_DETAIL_ABI_THIS_CALL __attribute__((__thiscall__))
# else
#  define CXX14_DETAIL_ABI_THIS_CALL
# endif
#endif

#ifndef CXX14_DETAIL_ABI_SRET_CALLEE_POPS
# if defined(__i386__) && !defined(_WIN32) \
     && (defined(__GNUC__) || defined(__clang__))
#  define CXX14_DETAIL_ABI_SRET_CALLEE_POPS __attribute__((__stdcall__))
# else
#  define CXX14_DETAIL_ABI_SRET_CALLEE_POPS
# endif
#endif

#endif
