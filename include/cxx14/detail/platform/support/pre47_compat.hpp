// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_PRE47_COMPAT_HPP
#define CXX14_PRE47_COMPAT_HPP 1

// GCC < 4.7 兼容垫片（例：CentOS 6 自带 GCC 4.4.7）。
//
// GCC 6.4 libstdc++ 的智能指针源码依赖两个 GCC 4.7 才引入的编译器设施：
//   1) __ATOMIC_* 内存序常量（本库原子后端按这些 token 传序，实际语义固定 seq_cst）；
//   2) __is_final 内建 trait（_Sp_ebo_helper 的 EBO 选择）。
// 本头在缺失时补齐，使源码行可以原样编译。
//
// 只做"名字可用"的补齐，运行语义由 atomic 模块的单一后端负责：
//   - __ATOMIC_* 取值与 cxx14::memory_order 的枚举值一一对应（0..5）；
//   - 老编译器一律把类型当作"不是 final"（C++98 本就没有 final 语义）。

// 注意：不依赖 CXX14_HAS_ATOMIC_BUILTINS 是否已定义（本头可能被任意顺序包含），
// 直接用 #ifndef 探测编译器是否已提供这些宏（GCC 4.7+ / Clang 预定义）。
#ifndef __ATOMIC_RELAXED
# define __ATOMIC_RELAXED 0
# define __ATOMIC_CONSUME 1
# define __ATOMIC_ACQUIRE 2
# define __ATOMIC_RELEASE 3
# define __ATOMIC_ACQ_REL 4
# define __ATOMIC_SEQ_CST 5
#endif

#if CXX14_COMPILER_GNU_BEFORE_4007
# ifndef __is_final
#  define __is_final(_Tp) 0
# endif
#endif

#endif // CXX14_PRE47_COMPAT_HPP
