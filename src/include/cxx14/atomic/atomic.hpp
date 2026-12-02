// -*- C++ -*- header.

// Copyright (C) 2008-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

#ifndef CXX14_ATOMIC_HPP
#define CXX14_ATOMIC_HPP 1

// GCC 4.4 的 -Wstrict-aliasing 对 GCC 原始 atomic_base.h 的指针类型双关
// （__atomic_fetch_add 等把 _PTp** 视作 char** 做指针算术）会误报；GCC 6.4 源码
// 本身如此（其头作为系统头屏蔽该告警）。本移植头是用户头，故仅在 GCC < 4.6 上
// 把本文件标记为 system header 定点屏蔽（与 functional/function.hpp、
// container/priority_queue.hpp 的既有做法一致；GCC 4.6+ / clang 不受影响）。
#if defined(__GNUC__) && (__GNUC__ < 4 || (__GNUC__ == 4 && __GNUC_MINOR__ < 6))
# pragma GCC system_header
#endif

// ===========================================================================
// cxx14/atomic/atomic.hpp —— C++98 版 <atomic>（GCC 6.4 libstdc++ C++14 分支改造）
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - <atomic>（1256 行）                ：atomic<T>/atomic<T*>/整型特化/别名/自由函数
//   - bits/atomic_base.h（796 行）       ：__atomic_base/atomic_flag/内建分派
//   - bits/atomic_lockfree_defines.h（63）：ATOMIC_*_LOCK_FREE 宏
//
// 口径（docs/cxx14差分-02-STL.md §0）：按 __cplusplus == 201402L 求值 GCC 源，
// 逐段拷贝 C++14 分支；保留类名/成员名/参数名/注释/语句顺序/__atomic_* 内建分派，
// 只做 C++98 词汇替换。
//
// ★ 公开面判定（权威：docs/cxx14差分-04-并发套件.md §6、
//   docs/cxx14模拟-04-并发套件.md §2–§4；单一 seq_cst 政策另见
//   docs/cxx14差分-04-并发套件.md）：
//
//   提供（A/B）：
//     * atomic_flag；atomic<bool>；
//     * 整型特化：char / signed char / unsigned char / short / unsigned short /
//       int / unsigned int / long / unsigned long / long long / unsigned long long /
//       wchar_t（经 __atomic_base，含 fetch_*/++/--/复合赋值）；
//     * 指针特化 atomic<T*>（含指针算术 fetch_add/fetch_sub）；
//     * 非 explicit 自由函数族（atomic_is_lock_free/store/load/exchange/
//       compare_exchange_weak/strong/fetch_*/atomic_flag_*）；
//     * atomic_* 类型别名（剔除了 char16_t/char32_t 两项 C 类别名）；
//     * ATOMIC_*_LOCK_FREE 宏（取值与后端一致，见「0b」节与文件末 B 边界）。
//
//   C 类不提供（C++98 无法诚实兑现；负向用例 neg_atomic_* 固化）：
//     * memory_order 枚举/弱序族、全部 *_explicit、atomic_thread_fence /
//       atomic_signal_fence 公开接口、kill_dependency；
//     * **泛型 atomic<T>**：C++98 无法判定 trivially-copyable，泛化会破坏原子性
//       保证 → 只保留主模板声明（供特化语法），**不给定义**；可用的只有上列
//       整型/指针/bool 特化；
//     * atomic_char16_t / atomic_char32_t（C++98 无 char16_t/char32_t 类型）。
//
//   D 类不提供（C++14 之后废弃/移除）：atomic_init、ATOMIC_VAR_INIT、
//     ATOMIC_FLAG_INIT、volatile 原子操作。
//
//   语义偏差（有意、文档化）：默认构造零初始化（C++14 的 atomic<T> 默认构造
//   不初始化，本库给确定值）；atomic_flag 默认构造即 clear（C++14 依赖
//   ATOMIC_FLAG_INIT，该宏已按 D 类删除，故默认构造必须给出确定状态）。
//   `__atomic_base<>` / `cxx14::spinlock` / `__atomic_lock_guard` 是内部/兼容
//   设施，不属 C++14 公开面。
//
//   特性宏 `CXX14_ATOMIC_SEQ_CST_ONLY`（=1）明示「只有单一 seq_cst、无 order
//   形参」。保真度让位于「好 API + 单一强序」：与 GCC 原文的逐行同源率因此
//   下降（见 docs/cxx14差分-04-并发套件.md 的偏差预算 D20–D27）。
//
// C++98 词汇映射（源码行内另有标注）：
//   * 关键字/属性：本头在 C++98 模式下把 `noexcept`、`constexpr`、`alignas(x)`、
//     `alignof(x)` 定义为宏（C++98 里它们都还是普通标识符），于是 GCC 原文的
//     这些 token 可以**逐字保留**；文件末尾 #undef 还原，不污染包含方。
//   * `= delete`：C++98 无该语法且 `delete` 是关键字无法宏化 → 改为同形的
//     「私有未定义拷贝构造/赋值」，可见行为仍为「用即编译失败」（形制差异）。
//   * `= default`：C++98 无该语法 → 改为等价的显式空体/成员初始化。
//   * `template<typename...>`：本模块无变参模板（GCC <atomic> 也没有），无适配。
//   * 右值引用/完美转发：本模块 GCC 源里没有（atomic 的接口全是值/引用形参），
//     无需 move 模块介入。
//   * `auto`/`decltype`：GCC 源本文件未使用。
//
// 后端分派（detail 层，旧自研三后端复用为 GCC `__atomic_*` 内建的 C++98 替身）：
//   __atomic_*（GCC>=4.7/Clang） > __sync_*（GCC>=4.1） > MSVC _Interlocked* > 锁池。
//   检测到 `__atomic_*` 时，类体里的 `__atomic_load_n(...)` 等名字直接落到编译器
//   内建（与 GCC 原文一致）；没有内建时（el6 g++ 4.4.7），本头在
//   `detail::atomic_builtin_shim` 里提供**同名**函数并经 using-directive 引入，
//   类体源码不变。MSVC（_MSC_VER，x86/x64）没有 __atomic_*，走
//   <cxx14/detail/atomic/msvc_atomic.hpp> 的 _Interlocked* 后端，同样经 shim 路由；
//   要求 /std:c++14（库本身仍保持 C++98 词汇），实测 19.51 x64/x86。详细矩阵见
//   docs/cxx14差分-04-并发套件.md。
//
// C++17+/C++20 不实现（文档化）：is_always_lock_free、atomic_ref、
// atomic<T>::wait/notify_*。C++14 的 `atomic<T>::value_type`/`difference_type`
// 也非 GCC 6.4 头所提供（C++17 才标准化），但**旧自研版已公开、测试与使用方
// 依赖**，故保留为「非 GCC 原文的兼容成员」并在类内标注。
// ===========================================================================

#include <cstddef>
#include <cstring>
/* 深度扫描 T3：不直接依赖 C99 <stdint.h>——定宽类型由 detail 头统一提供
 * （优先编译器内建宏 __INT8_TYPE__…，无则回退 <stdint.h>；见该头注释）。 */
#include <cxx14/detail/bitset/stdint.hpp>
#include <cxx14/detail/platform.hpp>

/* GCC < 4.7（CentOS 6 的 4.4.7 等）补齐 __ATOMIC_* 常量与 __is_final；
 * 必须在能力探测/后端实现之前包含。 */
#include <cxx14/detail/pre47_compat.hpp>

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/detail/cxx98_vocab.hpp>

/* ======================================================================
 * 0. 编译器与内建能力探测（非 GCC <atomic> 原文；C++98 后端基础设施）
 * ====================================================================== */

/* ---- 单序政策特性宏（task-54；供使用方条件编译探测）---- */
#define CXX14_ATOMIC_SEQ_CST_ONLY 1

/* ---- 编译器品牌（只用于诊断输出，后端一律按能力判据分派）---- */
#if defined(__clang__)
# define CXX14_DETAIL_COMPILER_CLANG __clang_major__
#elif defined(__GNUC__)
# define CXX14_DETAIL_COMPILER_GCC __GNUC__
#endif

/* ---- CXX14_HAS_BUILTIN(x)：__has_builtin 的统一封装 ---- */
#if defined(__has_builtin)
# define CXX14_HAS_BUILTIN(x) __has_builtin(x)
#else
# define CXX14_HAS_BUILTIN(x) 0
#endif

/* ---- CXX14_HAS_FEATURE(x)：__has_feature 的统一封装 ---- */
#if defined(__has_feature)
# define CXX14_HAS_FEATURE(x) __has_feature(x)
#else
# define CXX14_HAS_FEATURE(x) 0
#endif

/* ---- __sync_*：GCC 4.1 引入，Clang 全系支持 ---- */
#if defined(CXX14_HAS_SYNC_BUILTINS)
  /* 允许构建方显式覆盖。 */
#elif defined(__clang__) \
      || (defined(__GNUC__) && ((__GNUC__ > 4) || (__GNUC__ == 4 && __GNUC_MINOR__ >= 1)))
# define CXX14_HAS_SYNC_BUILTINS 1
#else
# define CXX14_HAS_SYNC_BUILTINS 0
#endif

/* ---- __atomic_*：GCC 4.7 引入，Clang 3.1 起提供 ---- */
#if defined(CXX14_HAS_ATOMIC_BUILTINS)
  /* 允许构建方显式覆盖。 */
#elif defined(__clang__)
# if defined(__i386__) && __clang_major__ < 4
/* clang 3.x 在 i386 上没有 8 字节 __atomic 的代码生成（报
   “cannot compile this atomic library call yet”），退回 __sync 后端。 */
#  define CXX14_HAS_ATOMIC_BUILTINS 0
# elif CXX14_HAS_BUILTIN(__atomic_load_n) \
  && CXX14_HAS_BUILTIN(__atomic_store_n) \
  && CXX14_HAS_BUILTIN(__atomic_exchange_n) \
  && CXX14_HAS_BUILTIN(__atomic_compare_exchange_n) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_add) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_sub) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_and) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_or) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_xor)
#  define CXX14_HAS_ATOMIC_BUILTINS 1
# else
#  define CXX14_HAS_ATOMIC_BUILTINS 0
# endif
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 407)
# define CXX14_HAS_ATOMIC_BUILTINS 1
#else
# define CXX14_HAS_ATOMIC_BUILTINS 0
#endif

/* ---- __atomic_always_lock_free(尺寸, 地址)：编译期判断宽度是否恒无锁 ---- */
#if defined(CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE)
  /* 允许构建方显式覆盖。 */
#elif CXX14_HAS_ATOMIC_BUILTINS \
      && (CXX14_HAS_BUILTIN(__atomic_always_lock_free) \
          || (defined(__GNUC__) && !defined(__clang__) \
              && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 700)))
# define CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE 1
#else
# define CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE 0
#endif

/* ---- MSVC intrinsics 后端（MSVC 19.51 / x86 与 x64；见 msvc_atomic.hpp）---- */
#if defined(CXX14_HAS_MSVC_ATOMIC)
  /* 允许构建方显式覆盖。 */
#elif defined(_MSC_VER)
# define CXX14_HAS_MSVC_ATOMIC 1
#else
# define CXX14_HAS_MSVC_ATOMIC 0
#endif

/* ---- 短别名（既有对外宏，保持兼容）---- */
#define CXX14_HAS_ATOMIC CXX14_HAS_ATOMIC_BUILTINS
#define CXX14_HAS_SYNC   CXX14_HAS_SYNC_BUILTINS

/* MSVC 无 __atomic_* 或 __sync_* 内建，其 seq_cst 后端为
 * detail/atomic/msvc_atomic.hpp 的 _Interlocked* 内建；本头在该分支下
 * 不包含任何 GCC 扩展。 */
#if CXX14_HAS_MSVC_ATOMIC
# include <cxx14/detail/atomic/msvc_atomic.hpp>
#endif

/* 既无 __atomic_* / __sync_* 也无 MSVC intrinsics 后端时无法保证原子性：明确报错。 */
#if !CXX14_HAS_ATOMIC_BUILTINS && !CXX14_HAS_SYNC_BUILTINS \
    && !CXX14_HAS_MSVC_ATOMIC
# error "cxx14/atomic/atomic.hpp: 当前编译器既不提供 __atomic_* 也不提供 __sync_*，也没有 MSVC intrinsics 后端，无法实现原子操作与自旋锁。"
#endif

/* ---- 后端标识 ---- */
#define CXX14_ATOMIC_BACKEND_LOCK   0
#define CXX14_ATOMIC_BACKEND_SYNC   1
#define CXX14_ATOMIC_BACKEND_ATOMIC 2
#define CXX14_ATOMIC_BACKEND_MSVC   3

/* ---- 默认后端：__atomic_* > __sync_* > MSVC _Interlocked* > 锁 ---- */
#if defined(CXX14_FORCE_LOCK_BACKEND)
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_LOCK
#elif defined(CXX14_FORCE_SYNC_BACKEND)
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_SYNC
#elif defined(CXX14_FORCE_ATOMIC_BACKEND)
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_ATOMIC
#elif CXX14_HAS_ATOMIC_BUILTINS
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_ATOMIC
#elif CXX14_HAS_MSVC_ATOMIC
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_MSVC
#else
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_SYNC
#endif

#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC) && !CXX14_HAS_SYNC_BUILTINS
# error "CXX14_FORCE_SYNC_BACKEND: 目标编译器没有 __sync_* 内建，无法启用 sync 后端。"
#endif
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_ATOMIC) && !CXX14_HAS_ATOMIC_BUILTINS
# error "CXX14_FORCE_ATOMIC_BACKEND: 目标编译器没有 __atomic_* 内建，无法启用 atomic 后端。"
#endif
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_MSVC) && !CXX14_HAS_MSVC_ATOMIC
# error "CXX14_ATOMIC_BACKEND_MSVC: 目标编译器没有 MSVC intrinsics 后端（非 MSVC）。"
#endif

/* ---- 自旋等待提示：x86 用 pause，ARM 用 yield，其他架构空转 ---- */
#if defined(__i386__) || defined(__x86_64__)
# define CXX14_DETAIL_CPU_RELAX() __asm__ __volatile__("pause" ::: "memory")
#elif defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
# define CXX14_DETAIL_CPU_RELAX() _mm_pause()
#elif defined(__aarch64__) || defined(__arm__)
# define CXX14_DETAIL_CPU_RELAX() __asm__ __volatile__("yield" ::: "memory")
#else
# define CXX14_DETAIL_CPU_RELAX() ((void)0)
#endif

/* ======================================================================
 * 0b. C++14 无锁属性宏（GCC: bits/atomic_lockfree_defines.h 原文宏名）
 *
 * 0 = 永不无锁，1 = 有时无锁，2 = 恒无锁。有 __GCC_ATOMIC_*_LOCK_FREE 时照抄
 * 编译器对当前目标的权威答案；GCC 4.4.7 等没有这组宏时按后端给保守值。
 * ====================================================================== */

/* B 边界：宏取值与后端实现一致。
 *   * LOCK 后端：所有原子类型都由自旋锁池实现 → 恒非无锁（0），且不使用
 *     编译器 __GCC_ATOMIC_*_LOCK_FREE（那是 __atomic_* 内建的答案）；
 *   * 其余后端：有 __GCC_ATOMIC_*_LOCK_FREE（GCC >= 4.7 / Clang）时取编译器
 *     权威答案（0 = 永不无锁 / 1 = 有时 / 2 = 恒无锁），没有（GCC 4.4 等）时
 *     按 __sync_* 可用性给保守值 1。运行期以 is_lock_free() 为准。 */
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_LOCK)
# define CXX14_ATOMIC_FALLBACK_LOCK_FREE 0
# define CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS 0
#elif (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_MSVC)
/* MSVC 后端：1/2/4/8 字节在 x86/x64 上恒无锁（对齐由类型布局保证）。 */
# define CXX14_ATOMIC_FALLBACK_LOCK_FREE 2
# define CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS 0
#elif CXX14_HAS_SYNC_BUILTINS
# define CXX14_ATOMIC_FALLBACK_LOCK_FREE 1
# define CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS 1
#else
# define CXX14_ATOMIC_FALLBACK_LOCK_FREE 0
# define CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS 1
#endif

#ifndef ATOMIC_BOOL_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_BOOL_LOCK_FREE)
#  define ATOMIC_BOOL_LOCK_FREE __GCC_ATOMIC_BOOL_LOCK_FREE
# else
#  define ATOMIC_BOOL_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_CHAR_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_CHAR_LOCK_FREE)
#  define ATOMIC_CHAR_LOCK_FREE __GCC_ATOMIC_CHAR_LOCK_FREE
# else
#  define ATOMIC_CHAR_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_CHAR16_T_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_CHAR16_T_LOCK_FREE)
#  define ATOMIC_CHAR16_T_LOCK_FREE __GCC_ATOMIC_CHAR16_T_LOCK_FREE
# else
#  define ATOMIC_CHAR16_T_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_CHAR32_T_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_CHAR32_T_LOCK_FREE)
#  define ATOMIC_CHAR32_T_LOCK_FREE __GCC_ATOMIC_CHAR32_T_LOCK_FREE
# else
#  define ATOMIC_CHAR32_T_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_WCHAR_T_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_WCHAR_T_LOCK_FREE)
#  define ATOMIC_WCHAR_T_LOCK_FREE __GCC_ATOMIC_WCHAR_T_LOCK_FREE
# else
#  define ATOMIC_WCHAR_T_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_SHORT_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_SHORT_LOCK_FREE)
#  define ATOMIC_SHORT_LOCK_FREE __GCC_ATOMIC_SHORT_LOCK_FREE
# else
#  define ATOMIC_SHORT_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_INT_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_INT_LOCK_FREE)
#  define ATOMIC_INT_LOCK_FREE __GCC_ATOMIC_INT_LOCK_FREE
# else
#  define ATOMIC_INT_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_LONG_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_LONG_LOCK_FREE)
#  define ATOMIC_LONG_LOCK_FREE __GCC_ATOMIC_LONG_LOCK_FREE
# else
#  define ATOMIC_LONG_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_LLONG_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_LLONG_LOCK_FREE)
#  define ATOMIC_LLONG_LOCK_FREE __GCC_ATOMIC_LLONG_LOCK_FREE
# else
#  define ATOMIC_LLONG_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_POINTER_LOCK_FREE
# if CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS && defined(__GCC_ATOMIC_POINTER_LOCK_FREE)
#  define ATOMIC_POINTER_LOCK_FREE __GCC_ATOMIC_POINTER_LOCK_FREE
# else
#  define ATOMIC_POINTER_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif

/* ======================================================================
 * 0c. C++98 词法适配宏（文件末尾 #undef 还原，不污染包含方）
 *
 * C++98 里 noexcept/constexpr/alignas/alignof/static_assert 都还不是关键字，
 * 因此可以把它们定义成宏，让 GCC 6.4 原文里的这些 token **逐字保留**。
 * 语义映射：noexcept→throw()、constexpr→空、alignas(x)→空（C++98 无对齐指定，
 * 本库锁路/内建路都不要求该对齐）、alignof(x)→__alignof__(x)（GNU 扩展）。
 *
 * MSVC 例外（_MSC_VER）：本库在 MSVC 上以 /std:c++14 编译，但 MSVC 默认
 * __cplusplus == 199711L（未开 /Zc:__cplusplus），若照样宏化会把真关键字
 * noexcept/constexpr/alignas/alignof 覆盖成宏。MSVC 本身已支持这些 C++11
 * 关键字，故该分支整体跳过（alignas 因此真正生效，正好满足 msvc_atomic.hpp
 * 的 8 字节对齐要求）；GCC 原文两处 `-__alignof(_M_i)` 的 token 改经
 * CXX14_DETAIL_ALIGNOF 宏（MSVC 上补 int 转换，消除 C4146 告警）。
 * ====================================================================== */
#if __cplusplus < 201103L && !defined(_MSC_VER)
/* C++98 档：关键字还是普通标识符，故可宏化，让 GCC 原文 token 逐字保留。 */
# define noexcept throw()
/* GCC 的 constexpr 函数隐含 inline；C++98 宏化的同时补 inline，避免命名空间
 * 作用域函数多 TU 重复定义。 */
# define constexpr inline
# define alignas(x)
# define alignof(x) __alignof__(x)
#endif
#if defined(_MSC_VER)
/* MSVC 的 __alignof 返回无符号值，直接取负会触发 C4146；本头只拿它构造
 * "最小对齐的假指针"，加一级 int 转换既保持 GCC 原义又零告警。 */
# define CXX14_DETAIL_ALIGNOF(x) (static_cast<int>(__alignof(x)))
# define CXX14_ALWAYS_INLINE __forceinline
#else
# define CXX14_DETAIL_ALIGNOF(x) __alignof(x)
# define CXX14_ALWAYS_INLINE inline __attribute__((__always_inline__))
#endif
/* cxx14 适配：libstdc++ 的 __glibcxx_assert 在非 _GLIBCXX_ASSERTIONS 档是空宏，
 * GCC 原文里被断言的局部变量会变成"未使用"（-Wextra 警告）。本头内改成
 * "只做 sizeof 引用、不求值"的断言：零开销、无副作用、变量视为已使用。 */
#ifdef __glibcxx_assert
# undef __glibcxx_assert
#endif
#define __glibcxx_assert(_Condition) ((void)sizeof(_Condition))
/* C 类不提供 atomic_char16_t/atomic_char32_t：C++98 没有 char16_t/char32_t
 * 类型，本库也不用 __CHAR16_TYPE__/__CHAR32_TYPE__ 宏伪造标准类型名
 * （红线「不用 #define 伪造标准库类型」）。 */

namespace cxx14
{

/* 定宽整型别名（GCC 6.4 <atomic> 别名族用 int_least8_t…、int_fast8_t…、
 * intptr_t/uintptr_t/intmax_t/uintmax_t；C++98 无 <cstdint>，由 detail 头提供）。
 * 这里把名字提到 cxx14 作用域，让 GCC 原文的未限定拼写逐字保留。
 * 注：intmax_t/uintmax_t 不在此列——<chrono>/ratio.hpp 在 cxx14 作用域给了
 * 它们 long long 形制（本库既有公开面），而 <atomic> 别名族要的是 C++14
 * <cstdint> 的 __INTMAX_TYPE__ 形制；两处同名不同类型会在伞头下冲突，故
 * atomic_uintmax_t/atomic_intmax_t 两行改用 detail:: 限定（非 GCC 原文的
 * 2 行差异，已记入 docs/cxx14差分-04-并发套件.md 偏差预算）。 */
using detail::int_least8_t;
using detail::int_least16_t;
using detail::int_least32_t;
using detail::int_least64_t;
using detail::uint_least8_t;
using detail::uint_least16_t;
using detail::uint_least32_t;
using detail::uint_least64_t;
using detail::int_fast8_t;
using detail::int_fast16_t;
using detail::int_fast32_t;
using detail::int_fast64_t;
using detail::uint_fast8_t;
using detail::uint_fast16_t;
using detail::uint_fast32_t;
using detail::uint_fast64_t;
using detail::intptr_t;
using detail::uintptr_t;

/* ======================================================================
 * 2. C++98 基础设施（非 GCC <atomic> 原文；C++98 后端 + 编译期断言）
 *
 * GCC 原文直接使用 libstdc++ 的 type_traits / 内建原语；本库在 detail 里给出
 * C++98 等价物，供三后端分派与"用即编译失败"的约束使用。
 * ====================================================================== */
namespace detail
{

template <bool B>
struct bool_constant
{
	enum { value = B ? 1 : 0 };
};

typedef bool_constant<true> true_type;
typedef bool_constant<false> false_type;

template <typename T, typename U>
struct is_same : false_type
{
};

template <typename T>
struct is_same<T, T> : true_type
{
};

template <typename T>
struct remove_const
{
	typedef T type;
};

template <typename T>
struct remove_const<const T>
{
	typedef T type;
};

template <typename T>
struct remove_volatile
{
	typedef T type;
};

template <typename T>
struct remove_volatile<volatile T>
{
	typedef T type;
};

template <typename T>
struct remove_cv
{
	typedef typename remove_const<typename remove_volatile<T>::type>::type type;
};

/* 是否为"完整对象类型"：指针算术 T* + n 的准入条件。
 * void / 函数类型 / 不完整类型都不能做指针算术（std 同样 ill-formed），
 * 用 sizeof(U) 的 SFINAE 探测；三端（GCC 4.4.7 / GCC 9 / GCC 15）一致。 */
template <typename T>
struct is_complete_object_type
{
	template <typename U>
	static char probe(char (*)[sizeof(U)]);
	template <typename U>
	static long probe(...);
	enum { value = sizeof(probe<T>(0)) == 1 };
};

/* C++98 没有 `long long` 的 ISO 拼写许可（-pedantic 会告警）：__extension__ 别名。
 * MSVC 无 __extension__ 关键字，且 /std:c++14 下 long long 是标准拼写，直接 typedef。 */
#if defined(_MSC_VER)
typedef long long cxx14_long_long;
typedef unsigned long long cxx14_unsigned_long_long;
#else
#if defined(__clang__)
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wc++11-long-long"
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wlong-long"
#endif
__extension__ typedef long long cxx14_long_long;
__extension__ typedef unsigned long long cxx14_unsigned_long_long;
#if defined(__clang__)
# pragma clang diagnostic pop
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic pop
#endif
#endif // !_MSC_VER

/* 编译期断言：false 档主模板不完整，sizeof 处给出含 static_check 的诊断。 */
template <bool B>
struct static_check;

template <>
struct static_check<true>
{
};

} // namespace detail

/* ======================================================================
 * 3. 自旋锁与 lock_guard（非 GCC <atomic> 原文；锁后端与兼容层使用）
 * ====================================================================== */

/**
 * @brief 不可重入、不可拷贝的自旋锁。
 *
 * 优先 __atomic_test_and_set/__atomic_clear（acquire/release），退化到
 * __sync_lock_test_and_set/__sync_lock_release（全栅栏）。自旋体按架构插入
 * pause（x86）或 yield（ARM）。用途：锁后端、非原生类型原子操作、ext_shim 的
 * __gnu_cxx::__mutex。局限：不保证异步信号安全；可抢占单核上会空转。
 */
class spinlock
{
public:
	spinlock() : _M_lock(0) { }
	~spinlock() { }

	/// 获得锁；已被占用时忙等。
	void lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		while (__atomic_test_and_set(&_M_lock, __ATOMIC_ACQUIRE))
			CXX14_DETAIL_CPU_RELAX();
#elif CXX14_HAS_MSVC_ATOMIC
		while (detail::msvc_atomic::flag_test_and_set(&_M_lock))
			CXX14_DETAIL_CPU_RELAX();
#else
		while (__sync_lock_test_and_set(&_M_lock, 1))
			CXX14_DETAIL_CPU_RELAX();
#endif
	}

	/// 尝试获得锁；成功返回 true。
	bool try_lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		return !__atomic_test_and_set(&_M_lock, __ATOMIC_ACQUIRE);
#elif CXX14_HAS_MSVC_ATOMIC
		return !detail::msvc_atomic::flag_test_and_set(&_M_lock);
#else
		return __sync_lock_test_and_set(&_M_lock, 1) == 0;
#endif
	}

	/// 释放锁（release 语义）。
	void unlock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		__atomic_clear(&_M_lock, __ATOMIC_RELEASE);
#elif CXX14_HAS_MSVC_ATOMIC
		// 单序政策：clear 用 seq_cst 全栅栏实现（比 GCC 原文的 release 更强，合法）。
		detail::msvc_atomic::flag_clear(&_M_lock);
#else
		__sync_lock_release(&_M_lock);
#endif
	}

private:
	spinlock(const spinlock&);
	spinlock& operator=(const spinlock&);

	unsigned char _M_lock; // 0 = 空闲，1 = 已占用
};

/**
 * @brief 作用域锁：构造时 lock()，析构时 unlock()。不可拷贝。
 *
 * cxx14 适配（task-40，与并发套件 T9 <mutex> 模块协同）：<mutex> 模块
 * （GCC 6.4 bits/std_mutex.h 移植）已提供公开的 `cxx14::lock_guard<_Mutex>`；
 * atomic 内部自旋锁 guard 若继续用 `cxx14::lock_guard`，伞头同址包含时会重定义。
 * 故内部 guard 改名为 `cxx14::__atomic_lock_guard`（保留在 cxx14 作用域，供
 * `atomic_test.cpp` 等直接引用；等价语义、纯内部设施）。公开的
 * `cxx14::spinlock` 与 atomic 全部公开接口保持不变。
 */
template <typename Lock>
class __atomic_lock_guard
{
public:
	explicit __atomic_lock_guard(Lock& lock) : _M_lock(lock) { _M_lock.lock(); }
	~__atomic_lock_guard() { _M_lock.unlock(); }

private:
	__atomic_lock_guard(const __atomic_lock_guard&);
	__atomic_lock_guard& operator=(const __atomic_lock_guard&);

	Lock& _M_lock;
};

namespace detail
{

/* ======================================================================
 * 4. 后端原语（非 GCC <atomic> 原文；GCC __atomic_* / __sync_* 的 C++98 替身）
 * ====================================================================== */

enum atomic_backend_id
{
	atomic_backend_lock = 0,
	atomic_backend_sync = 1,
	atomic_backend_atomic = 2,
	atomic_backend_msvc = 3
};

/**
 * @brief 锁后端使用的自旋锁池：按对象地址散列到 64 把锁。
 *
 * 不在每个原子对象内嵌锁（否则 sizeof(atomic<T>) 不再是 sizeof(T)）。
 * 静态存储期对象先零初始化，锁字在池构造前已是 0（空闲）。
 */
template <typename Tag>
struct spinlock_pool
{
	enum { lock_count = 64 };

	static spinlock& select(const void* address)
	{
		::std::size_t index = reinterpret_cast< ::std::size_t>(address) >> 4;
		return locks_[index & (lock_count - 1)];
	}

private:
	static spinlock locks_[lock_count];
};

template <typename Tag>
spinlock spinlock_pool<Tag>::locks_[spinlock_pool<Tag>::lock_count];

struct atomic_lock_pool_tag
{
};

typedef spinlock_pool<atomic_lock_pool_tag> atomic_lock_pool;

/**
 * @brief 编译期"该类型原子宽度是否恒定无锁"的判据。
 *
 * 有 __atomic_always_lock_free 时直接问编译器（避免 8 字节原子拖进 libatomic
 * 导致链接失败）；没有时按"不宽于指针"的保守判据近似。
 */
#if CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE
template <typename T>
struct compile_time_lock_free
{
	enum { value = __atomic_always_lock_free(sizeof(T), 0) ? 1 : 0 };
};
#elif CXX14_HAS_MSVC_ATOMIC
/* MSVC 后端覆盖的宽度（1/2/4/8 字节）在 x86/x64 上恒无锁。 */
template <typename T>
struct compile_time_lock_free
{
	enum { value = msvc_atomic::is_lock_free_size<sizeof(T)>::value };
};
#else
template <typename T>
struct compile_time_lock_free
{
	enum { value = (sizeof(T) <= sizeof(void*)) ? 1 : 0 };
};
#endif

/**
 * @brief 单个类型 T 的后端选择：默认后端 + 非恒定无锁时降级到锁后端。
 */
template <typename T>
struct selected_backend
{
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_ATOMIC) \
    && CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_ATOMIC
		            : CXX14_ATOMIC_BACKEND_LOCK
	};
#elif CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC
	/* __sync_* 没有原子的 load/store。32 位平台上 8 字节类型的普通
	   读写会分两次 32 位访问；用锁池而不是普通读写冒充原子访问。
	   该降级同时让 is_lock_free() 的 false 与实际后端一致。 */
	enum
	{
		value = (sizeof(T) <= sizeof(void *))
		            ? CXX14_ATOMIC_BACKEND_SYNC

		            : CXX14_ATOMIC_BACKEND_LOCK
	};
#elif (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_MSVC) \
    && CXX14_HAS_MSVC_ATOMIC
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_MSVC

		            : CXX14_ATOMIC_BACKEND_LOCK
	};
#else
	enum { value = CXX14_ATOMIC_BACKEND };
#endif
};

/**
 * @brief 后端原语表：Backend 为 atomic_backend_id，T 为整型（或指针）。
 *
 * 每个后端提供同一组静态函数（T1 单序政策：无 order 形参，语义固定 seq_cst）：
 *   load(const T*) -> T
 *   store(T*, T)
 *   exchange(T*, T) -> T
 *   compare_exchange(T*, T&, T) -> bool（失败序同为 seq_cst）
 *   fetch_add/fetch_sub/fetch_and/fetch_or/fetch_xor(T*, T) -> T（旧值）
 */
template <int Backend, typename T>
struct atomic_ops;

#if CXX14_HAS_ATOMIC_BUILTINS
/// __atomic_* 后端：一律 `__ATOMIC_SEQ_CST`（T1：单一强序）。
template <typename T>
struct atomic_ops<atomic_backend_atomic, T>
{
	static T load(const T* address)
	{
		return __atomic_load_n(const_cast<T*>(address), __ATOMIC_SEQ_CST);
	}

	static void store(T* address, T value)
	{
		__atomic_store_n(address, value, __ATOMIC_SEQ_CST);
	}

	static T exchange(T* address, T value)
	{
		return __atomic_exchange_n(address, value, __ATOMIC_SEQ_CST);
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		return __atomic_compare_exchange_n(address, &expected, desired, 0,
		                                   __ATOMIC_SEQ_CST,
		                                   __ATOMIC_SEQ_CST);
	}

	static T fetch_add(T* address, T value)
	{
		return __atomic_fetch_add(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_sub(T* address, T value)
	{
		return __atomic_fetch_sub(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_and(T* address, T value)
	{
		return __atomic_fetch_and(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_or(T* address, T value)
	{
		return __atomic_fetch_or(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_xor(T* address, T value)
	{
		return __atomic_fetch_xor(address, value, __ATOMIC_SEQ_CST);
	}
};
#endif // CXX14_HAS_ATOMIC_BUILTINS

#if CXX14_HAS_SYNC_BUILTINS
/// __sync_* 后端：__sync_* 本身即全栅栏，前后补 __sync_synchronize()；语义 seq_cst。
template <typename T>
struct atomic_ops<atomic_backend_sync, T>
{
	static T load(const T* address)
	{
		__sync_synchronize();
		T value = *address;
		__sync_synchronize();
		return value;
	}

	static void store(T* address, T value)
	{
		__sync_synchronize();
		*address = value;
		__sync_synchronize();
	}

	static T exchange(T* address, T value)
	{
		T old = load(address);
		while (!compare_exchange(address, old, value))
		{
			// compare_exchange 失败时已把最新值写回 old，直接重试。
		}
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		__sync_synchronize();
		T old = __sync_val_compare_and_swap(address, expected, desired);
		__sync_synchronize();
		if (old == expected)
			return true;
		expected = old; // 失败：按 C++11 语义把当前值写回 expected
		return false;
	}

	static T fetch_add(T* address, T value)
	{
		__sync_synchronize();
		T old = __sync_fetch_and_add(address, value);
		__sync_synchronize();
		return old;
	}

	static T fetch_sub(T* address, T value)
	{
		__sync_synchronize();
		T old = __sync_fetch_and_sub(address, value);
		__sync_synchronize();
		return old;
	}

	static T fetch_and(T* address, T value)
	{
		__sync_synchronize();
		T old = __sync_fetch_and_and(address, value);
		__sync_synchronize();
		return old;
	}

	static T fetch_or(T* address, T value)
	{
		__sync_synchronize();
		T old = __sync_fetch_and_or(address, value);
		__sync_synchronize();
		return old;
	}

	static T fetch_xor(T* address, T value)
	{
		__sync_synchronize();
		T old = __sync_fetch_and_xor(address, value);
		__sync_synchronize();
		return old;
	}
};
#endif // CXX14_HAS_SYNC_BUILTINS

#if CXX14_HAS_MSVC_ATOMIC
/// MSVC xxx_Interlocked* 后端：全部操作 seq_cst（见 detail/atomic/msvc_atomic.hpp）。
/// 只覆盖 1/2/4/8 字节整型与指针；selected_backend 会把其它宽度降级到锁后端。
template <typename T>
struct atomic_ops<atomic_backend_msvc, T>
{
	typedef msvc_atomic::ops<T> _Ops;

	static T load(const T* address)
	{
		return _Ops::load(address);
	}

	static void store(T* address, T value)
	{
		_Ops::store(address, value);
	}

	static T exchange(T* address, T value)
	{
		return _Ops::exchange(address, value);
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		return _Ops::compare_exchange(address, expected, desired);
	}

	static T fetch_add(T* address, T value)
	{
		return _Ops::fetch_add(address, value);
	}

	static T fetch_sub(T* address, T value)
	{
		return _Ops::fetch_sub(address, value);
	}

	static T fetch_and(T* address, T value)
	{
		return _Ops::fetch_and(address, value);
	}

	static T fetch_or(T* address, T value)
	{
		return _Ops::fetch_or(address, value);
	}

	static T fetch_xor(T* address, T value)
	{
		return _Ops::fetch_xor(address, value);
	}
};
#endif // CXX14_HAS_MSVC_ATOMIC

/// 锁后端：用全局自旋锁池保护普通读写；临界区即 full barrier，语义 seq_cst。
template <typename T>
struct atomic_ops<atomic_backend_lock, T>
{
	static spinlock& mutex_for(const void* address)
	{
		return atomic_lock_pool::select(address);
	}

	static T load(const T* address)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		return *address;
	}

	static void store(T* address, T value)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		*address = value;
	}

	static T exchange(T* address, T value)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = value;
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		if (*address == expected)
		{
			*address = desired;
			return true;
		}
		expected = *address;
		return false;
	}

	static T fetch_add(T* address, T value)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old + value);
		return old;
	}

	static T fetch_sub(T* address, T value)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old - value);
		return old;
	}

	static T fetch_and(T* address, T value)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old & value);
		return old;
	}

	static T fetch_or(T* address, T value)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old | value);
		return old;
	}

	static T fetch_xor(T* address, T value)
	{
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old ^ value);
		return old;
	}
};

/* ======================================================================
 * 5. 编译器 __atomic_* 内建名的 C++98 替身（仅无内建的编译器需要）
 *
 * GCC 源码在类体里直接写 __atomic_load_n / __atomic_store_n / ... 本库在
 * 有内建时原样交给编译器；没有内建时（g++ 4.4.7）在同名 shim 里用三后端实现，
 * 再经 using-directive 引入 cxx14，使类体源码不变。
 * ====================================================================== */
#if !CXX14_HAS_ATOMIC_BUILTINS
namespace atomic_builtin_shim
{

/* 形参写成「指针模板参数 + remove_cv」形态：GCC 类体里 load() 是 const 成员，
 * 会把 `const T*` 传给内建；C++98 的普通模板无法同时推导 const 指针与值，
 * 故把类型退化到 remove_cv 后再走三后端（语义不变；不带运行期断言）。 */

template <typename _PTp>
inline typename remove_cv<_PTp>::type
__atomic_load_n_shim(const _PTp* __p, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::load(
      const_cast<_Tp*>(__p));
}

template <typename _PTp>
inline void
__atomic_store_n_shim(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  atomic_ops<selected_backend<_Tp>::value, _Tp>::store(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
__atomic_exchange_n(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::exchange(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline bool
__atomic_compare_exchange_n_shim(_PTp* __p,
                                 typename remove_cv<_PTp>::type* __expected,
                                 typename remove_cv<_PTp>::type __desired,
                                 bool __weak, int __success, int __failure)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  // __weak：允许伪失败的内建形态；本实现不主动制造伪失败（合法）。
  (void)__weak;
  (void)__success;
  (void)__failure;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::compare_exchange(
      const_cast<_Tp*>(__p), *__expected, __desired);
}

#define CXX14_DETAIL_FETCH_SHIM(_Name)                                        \
  template <typename _PTp>                                                    \
  inline typename remove_cv<_PTp>::type                                       \
  __atomic_##_Name(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order) \
  {                                                                           \
    typedef typename remove_cv<_PTp>::type _Tp;                               \
    (void)__order;                                                            \
    return atomic_ops<selected_backend<_Tp>::value, _Tp>::_Name(              \
        const_cast<_Tp*>(__p), __v);      \
  }

CXX14_DETAIL_FETCH_SHIM(fetch_add)
CXX14_DETAIL_FETCH_SHIM(fetch_sub)
CXX14_DETAIL_FETCH_SHIM(fetch_and)
CXX14_DETAIL_FETCH_SHIM(fetch_or)
CXX14_DETAIL_FETCH_SHIM(fetch_xor)

#undef CXX14_DETAIL_FETCH_SHIM

/* 指针变量的 +/-：GCC 内建的 __atomic_fetch_add(指针地址, 元素偏移, 序) 形式
 * 第二实参是整数偏移（不是指针值），C++98 用"按字节指针 CAS 循环"等价实现。 */
template <typename _PTp, typename _Diff>
inline _PTp*
__atomic_fetch_add(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old + static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__old);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
__atomic_fetch_sub(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old - static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__old);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
__atomic_add_fetch(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old + static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__new);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
__atomic_sub_fetch(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old - static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__new);
    }
}

/* 整型的 add/sub/or/and/xor_fetch（GCC 内建语义：返回新值）。 */
template <typename _PTp>
inline typename remove_cv<_PTp>::type
__atomic_add_fetch(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_add(
             const_cast<_Tp*>(__p), __v)
         + __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
__atomic_sub_fetch(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_sub(
             const_cast<_Tp*>(__p), __v)
         - __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
__atomic_and_fetch(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_and(
             const_cast<_Tp*>(__p), __v)
         & __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
__atomic_or_fetch(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_or(
             const_cast<_Tp*>(__p), __v)
         | __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
__atomic_xor_fetch(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_xor(
             const_cast<_Tp*>(__p), __v)
         ^ __v;
}

inline bool
__atomic_is_lock_free(::std::size_t __size, const void* __p)
{
  (void)__p;
#if CXX14_HAS_MSVC_ATOMIC
  return msvc_atomic::is_lock_free(__size);
#else
  return __size <= sizeof(void*) && __size <= 8;
#endif
}

/* atomic_flag 的内建替身（GCC 类体直接调用 __atomic_test_and_set/__atomic_clear）。
 * T1 去 volatile：形参改为普通 void*（类体传 &_M_i，POD 成员地址）；语义 seq_cst。 */
inline bool
__atomic_test_and_set(void* __p, int __order)
{
  (void)__order;
  unsigned char* __q = static_cast<unsigned char*>(__p);
#if CXX14_HAS_MSVC_ATOMIC
  return msvc_atomic::flag_test_and_set(__q);
#elif CXX14_HAS_SYNC_BUILTINS
  __sync_synchronize();
  unsigned char __old
      = __sync_lock_test_and_set(__q, static_cast<unsigned char>(1));
  __sync_synchronize();
  return __old != 0;
#else
  unsigned char __old = *__q;
  *__q = 1;
  __asm__ __volatile__("" ::: "memory");
  return __old != 0;
#endif
}

inline void
__atomic_clear(void* __p, int __order)
{
  (void)__order;
  unsigned char* __q = static_cast<unsigned char*>(__p);
#if CXX14_HAS_MSVC_ATOMIC
  msvc_atomic::flag_clear(__q);
#elif CXX14_HAS_SYNC_BUILTINS
  __sync_synchronize();
  *__q = 0;
  __sync_synchronize();
#else
  *__q = 0;
  __asm__ __volatile__("" ::: "memory");
#endif
}





} // namespace atomic_builtin_shim
#endif // !CXX14_HAS_ATOMIC_BUILTINS

} // namespace detail

#if !CXX14_HAS_ATOMIC_BUILTINS
/* GCC 源码里的 __atomic_* 名字在无内建的编译器上解析到 detail 的同名 shim。
 * 其余名字（__atomic_exchange_n / fetch_* 族 / test_and_set / clear /
 * is_lock_free）用 using-directive 引入即可；下面 3 个与 ext_shim.hpp 在
 * cxx14 顶层重名的名字改用宏路由（否则两套同名函数会形成二义）。 */
using namespace detail::atomic_builtin_shim;

# define __atomic_load_n(__p, __order) \
    ::cxx14::detail::atomic_builtin_shim::__atomic_load_n_shim((__p), (__order))
# define __atomic_store_n(__p, __v, __order) \
    ::cxx14::detail::atomic_builtin_shim::__atomic_store_n_shim((__p), (__v), (__order))
# define __atomic_compare_exchange_n(__p, __e, __d, __w, __s, __f) \
    ::cxx14::detail::atomic_builtin_shim::__atomic_compare_exchange_n_shim( \
        (__p), (__e), (__d), (__w), (__s), (__f))
#endif

  // C 类不提供：kill_dependency 只配合 memory_order_consume 有意义（consume
  // 不提供，见 docs/cxx14模拟-04-并发套件.md §3）；D 类不提供：ATOMIC_VAR_INIT
  // 与 atomic_init（C++20 移除）。负向用例 neg_atomic_* 固化「不存在」。

  // Base types for atomics.
  template<typename _IntTp>
    struct __atomic_base;

  /* 泛型 atomic<T> 主模板只声明、不定义（C 类不提供，见文件头「公开面判定」）；
   * 下列整型/指针/bool 特化是唯一可实例化的原子类型。 */
  template<typename _Tp>
    struct atomic;

  template<typename _Tp>
    struct atomic<_Tp*>;

    /* The target's "set" value for test-and-set may not be exactly 1.  */
#ifndef __GCC_ATOMIC_TEST_AND_SET_TRUEVAL
# define __GCC_ATOMIC_TEST_AND_SET_TRUEVAL 1
#endif
#if __GCC_ATOMIC_TEST_AND_SET_TRUEVAL == 1
    typedef bool __atomic_flag_data_type;
#else
    typedef unsigned char __atomic_flag_data_type;
#endif

  /**
   * @brief Base type for atomic_flag.
   *
   * Base type is POD with data, allowing atomic_flag to derive from
   * it and meet the standard layout type requirement. In addition to
   * compatibility with a C interface, this allows different
   * implementations of atomic_flag to use the same atomic operation
   * functions, via a standard conversion to the __atomic_flag_base
   * argument.
   */
  struct __atomic_flag_base
  {
    __atomic_flag_data_type _M_i;
  };


  /// atomic_flag
  //
  // cxx14 适配（D 类）：ATOMIC_FLAG_INIT 及其配套的 `atomic_flag(bool)` 转换
  // 构造（GCC 6.4 为 ATOMIC_FLAG_INIT 提供的非标准扩展）整体删除。默认构造
  // **显式清零**，因此 `atomic_flag f;` 可直接 test_and_set/clear（有意偏离
  // C++14 的「默认构造未初始化、必须用 ATOMIC_FLAG_INIT」；文档化差异）。
  struct atomic_flag : public __atomic_flag_base
  {
    atomic_flag() noexcept : __atomic_flag_base() { }
    ~atomic_flag() noexcept { }

    CXX14_ALWAYS_INLINE bool
    test_and_set() noexcept
    {
      return __atomic_test_and_set (&_M_i, __ATOMIC_SEQ_CST);
    }


    CXX14_ALWAYS_INLINE void
    clear() noexcept
    {

      __atomic_clear (&_M_i, __ATOMIC_SEQ_CST);
    }


  private:
    // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
    atomic_flag(const atomic_flag&);
    atomic_flag& operator=(const atomic_flag&);
  };

  /// Base class for atomic integrals.
  //
  // For each of the integral types, define atomic_[integral type] struct
  //
  // atomic_bool     bool
  // atomic_char     char
  // atomic_schar    signed char
  // atomic_uchar    unsigned char
  // atomic_short    short
  // atomic_ushort   unsigned short
  // atomic_int      int
  // atomic_uint     unsigned int
  // atomic_long     long
  // atomic_ulong    unsigned long
  // atomic_llong    long long
  // atomic_ullong   unsigned long long
  // atomic_wchar_t  wchar_t
  // （C 类：atomic_char16_t / atomic_char32_t 不提供，见文件头「公开面判定」）
  //
  // NB: Assuming _ITp is an integral scalar type that is 1, 2, 4, or
  // 8 bytes, since that is what GCC built-in functions for atomic
  // memory access expect.
  template<typename _ITp>
    struct __atomic_base
    {
    private:
      typedef _ITp 	__int_type;

      // cxx14 适配：GCC 原文是 `static constexpr int _S_alignment = ...`；C++98
      // 不允许类内初始化依赖模板形参的静态数据成员，改等价 enum 常量（只被
      // alignas 使用，而 alignas 在本档为空）。
      enum
      {
	_S_alignment = sizeof(_ITp) > alignof(_ITp) ? sizeof(_ITp) : alignof(_ITp)
      };

      alignas(_S_alignment) __int_type _M_i;

    public:
      // 非 GCC 6.4 原文：C++17 才给 value_type/difference_type；旧自研版已公开、
      // 测试与使用方依赖，保留（整型特化的 difference_type = value_type）。
      typedef _ITp value_type;
      typedef _ITp difference_type;

      // cxx14 适配：`= default` → 显式值初始化（本库默认零初始化，文档化差异）；
      // `= delete` 的拷贝封印下移到 atomic<> 特化（C++98 的 using-declaration
      // 不能取私有基类成员，故基类不封印）。
      __atomic_base() noexcept : _M_i() { }
      ~__atomic_base() noexcept { }

      // Requires __int_type convertible to _M_i.
      constexpr __atomic_base(__int_type __i) noexcept : _M_i (__i) { }

      operator __int_type() const noexcept
      { return load(); }


      __int_type
      operator=(__int_type __i) noexcept
      {
	store(__i);
	return __i;
      }


      __int_type
      operator++(int) noexcept
      { return fetch_add(1); }


      __int_type
      operator--(int) noexcept
      { return fetch_sub(1); }


      __int_type
      operator++() noexcept
      { return __atomic_add_fetch(&_M_i, 1, __ATOMIC_SEQ_CST); }


      __int_type
      operator--() noexcept
      { return __atomic_sub_fetch(&_M_i, 1, __ATOMIC_SEQ_CST); }


      __int_type
      operator+=(__int_type __i) noexcept
      { return __atomic_add_fetch(&_M_i, __i, __ATOMIC_SEQ_CST); }


      __int_type
      operator-=(__int_type __i) noexcept
      { return __atomic_sub_fetch(&_M_i, __i, __ATOMIC_SEQ_CST); }


      __int_type
      operator&=(__int_type __i) noexcept
      { return __atomic_and_fetch(&_M_i, __i, __ATOMIC_SEQ_CST); }


      __int_type
      operator|=(__int_type __i) noexcept
      { return __atomic_or_fetch(&_M_i, __i, __ATOMIC_SEQ_CST); }


      __int_type
      operator^=(__int_type __i) noexcept
      { return __atomic_xor_fetch(&_M_i, __i, __ATOMIC_SEQ_CST); }


      bool
      is_lock_free() const noexcept
      {
return static_cast<int>(detail::selected_backend<__int_type>::value)
	           != static_cast<int>(detail::atomic_backend_lock)
	       && __atomic_is_lock_free(sizeof(_M_i),
	           reinterpret_cast<void *>(-CXX14_DETAIL_ALIGNOF(_M_i)));
      }


      CXX14_ALWAYS_INLINE void
      store(__int_type __i) noexcept
      {

	__atomic_store_n(&_M_i, __i, __ATOMIC_SEQ_CST);
      }


      CXX14_ALWAYS_INLINE __int_type
      load() const noexcept
      {

	return __atomic_load_n(&_M_i, __ATOMIC_SEQ_CST);
      }


      CXX14_ALWAYS_INLINE __int_type
      exchange(__int_type __i) noexcept
      {
	return __atomic_exchange_n(&_M_i, __i, __ATOMIC_SEQ_CST);
      }



      CXX14_ALWAYS_INLINE bool
      compare_exchange_weak(__int_type& __i1, __int_type __i2) noexcept
      {

	return __atomic_compare_exchange_n(&_M_i, &__i1, __i2, 1, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
      }




      CXX14_ALWAYS_INLINE bool
      compare_exchange_strong(__int_type& __i1, __int_type __i2) noexcept
      {

	return __atomic_compare_exchange_n(&_M_i, &__i1, __i2, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
      }




      CXX14_ALWAYS_INLINE __int_type
      fetch_add(__int_type __i) noexcept
      { return __atomic_fetch_add(&_M_i, __i, __ATOMIC_SEQ_CST); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_sub(__int_type __i) noexcept
      { return __atomic_fetch_sub(&_M_i, __i, __ATOMIC_SEQ_CST); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_and(__int_type __i) noexcept
      { return __atomic_fetch_and(&_M_i, __i, __ATOMIC_SEQ_CST); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_or(__int_type __i) noexcept
      { return __atomic_fetch_or(&_M_i, __i, __ATOMIC_SEQ_CST); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_xor(__int_type __i) noexcept
      { return __atomic_fetch_xor(&_M_i, __i, __ATOMIC_SEQ_CST); }

    };


  /// Partial specialization for pointer types.
  //
  // cxx14 适配（T1）：不再有 volatile 成员函数，`&_M_p` 直接就是
  // `__pointer_type*`，GCC 原文的 6 处 const_cast 已不需要（已删）。
  template<typename _PTp>
    struct __atomic_base<_PTp*>
    {
    private:
      typedef _PTp* 	__pointer_type;

      __pointer_type 	_M_p;

      // Factored out to facilitate explicit specialization.
      // cxx14 适配：静态断言"指针算术需要完整对象类型"（std 同样 ill-formed；
      // C++98 无 static_assert，用含 static_check 的编译期断言，负向用例依赖）。
      constexpr ptrdiff_t
      _M_type_size(ptrdiff_t __d) const
      {
	enum
	{
	  __cxx14_atomic_pointer_arithmetic_requires_complete_object_type
	  = sizeof(detail::static_check<
		   detail::is_complete_object_type<_PTp>::value>)
	    - 1
	};
	return __d * sizeof(_PTp);
      }


    public:
      // cxx14 适配：同整型基类——`= default` 改显式值初始化、拷贝封印下移。
      __atomic_base() noexcept : _M_p() { }
      ~__atomic_base() noexcept { }

      // Requires __pointer_type convertible to _M_p.
      constexpr __atomic_base(__pointer_type __p) noexcept : _M_p (__p) { }

      operator __pointer_type() const noexcept
      { return load(); }


      __pointer_type
      operator=(__pointer_type __p) noexcept
      {
	store(__p);
	return __p;
      }


      __pointer_type
      operator++(int) noexcept
      { return fetch_add(1); }


      __pointer_type
      operator--(int) noexcept
      { return fetch_sub(1); }


      __pointer_type
      operator++() noexcept
      { return __atomic_add_fetch(&_M_p, _M_type_size(1),
				  __ATOMIC_SEQ_CST); }


      __pointer_type
      operator--() noexcept
      { return __atomic_sub_fetch(&_M_p, _M_type_size(1),
				  __ATOMIC_SEQ_CST); }


      __pointer_type
      operator+=(ptrdiff_t __d) noexcept
      { return __atomic_add_fetch(&_M_p, _M_type_size(__d),
				  __ATOMIC_SEQ_CST); }


      __pointer_type
      operator-=(ptrdiff_t __d) noexcept
      { return __atomic_sub_fetch(&_M_p, _M_type_size(__d),
				  __ATOMIC_SEQ_CST); }


      bool
      is_lock_free() const noexcept
      {
return static_cast<int>(detail::selected_backend<__pointer_type>::value)
	           != static_cast<int>(detail::atomic_backend_lock)
	       && __atomic_is_lock_free(sizeof(_M_p),
	           reinterpret_cast<void *>(-CXX14_DETAIL_ALIGNOF(_M_p)));
      }


      CXX14_ALWAYS_INLINE void
      store(__pointer_type __p) noexcept
      {


	__atomic_store_n(&_M_p, __p, __ATOMIC_SEQ_CST);
      }


      CXX14_ALWAYS_INLINE __pointer_type
      load() const noexcept
      {

	return __atomic_load_n(&_M_p, __ATOMIC_SEQ_CST);
      }


      CXX14_ALWAYS_INLINE __pointer_type
      exchange(__pointer_type __p) noexcept
      {
	return __atomic_exchange_n(&_M_p, __p, __ATOMIC_SEQ_CST);
      }



      CXX14_ALWAYS_INLINE bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) noexcept
      {

	return __atomic_compare_exchange_n(&_M_p, &__p1, __p2, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
      }


      CXX14_ALWAYS_INLINE __pointer_type
      fetch_add(ptrdiff_t __d) noexcept
      { return __atomic_fetch_add(&_M_p, _M_type_size(__d), __ATOMIC_SEQ_CST); }


      CXX14_ALWAYS_INLINE __pointer_type
      fetch_sub(ptrdiff_t __d) noexcept
      { return __atomic_fetch_sub(&_M_p, _M_type_size(__d), __ATOMIC_SEQ_CST); }

    };

  /// atomic<bool>
  // NB: No operators or fetch-operations for this type.
  template<>
  struct atomic<bool>
  {
  private:
    __atomic_base<bool>	_M_base;

  public:
    // cxx14 适配：= default → 显式值初始化（本库默认零初始化）；
    atomic() noexcept : _M_base() { }
    ~atomic() noexcept { }

    constexpr atomic(bool __i) noexcept : _M_base(__i) { }

    // 非 GCC 6.4 原文：C++17 才给 value_type；旧自研版已公开，测试依赖。
    typedef bool value_type;

    bool
    operator=(bool __i) noexcept
    { return _M_base.operator=(__i); }


    operator bool() const noexcept
    { return _M_base.load(); }


    bool
    is_lock_free() const noexcept { return _M_base.is_lock_free(); }


    void
    store(bool __i) noexcept
    { _M_base.store(__i); }


    bool
    load() const noexcept
    { return _M_base.load(); }


    bool
    exchange(bool __i) noexcept
    { return _M_base.exchange(__i); }


    bool
    compare_exchange_weak(bool& __i1, bool __i2) noexcept
    { return _M_base.compare_exchange_weak(__i1, __i2); }




    bool
    compare_exchange_strong(bool& __i1, bool __i2) noexcept
    { return _M_base.compare_exchange_strong(__i1, __i2); }




  private:
    // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
    atomic(const atomic&);
    atomic& operator=(const atomic&);
  };


  /* ====================================================================
   * C 类不提供：泛型 atomic<T>（主模板）**只声明、不定义**。
   *
   * docs/cxx14差分-04-并发套件.md §6 与 docs/cxx14模拟-04-并发套件.md §3：
   * C++98 无法判定 trivially-copyable，对任意 T 泛化（锁 + memcpy/memcmp）
   * 会破坏原子性保证，故不提供。`atomic<X>` 对未特化的 X 是**不完整类型**，
   * 任何实例化/成员访问都是编译错误（负向用例 neg_atomic_generic_type.cpp
   * 固化）。可用的只有：atomic<bool>、上列整型特化、atomic<T*> 指针偏特化。
   *
   * D 类不提供的初始化族（atomic_init / ATOMIC_VAR_INIT / ATOMIC_FLAG_INIT）
   * 已在上面相应位置删除；默认构造即可给出确定值（见文件头「语义偏差」）。
   * ==================================================================== */

  /// Partial specialization for pointer types.
  template<typename _Tp>
    struct atomic<_Tp*>
    {
      typedef _Tp* 			__pointer_type;
      typedef __atomic_base<_Tp*>	__base_type;
      __base_type			_M_b;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : _M_b() { }
      ~atomic() noexcept { }

      constexpr atomic(__pointer_type __p) noexcept : _M_b(__p) { }

      // 非 GCC 6.4 原文：C++17 才给 value_type/difference_type；旧版已公开。
      typedef _Tp* value_type;
      typedef ::std::ptrdiff_t difference_type;

      operator __pointer_type() const noexcept
      { return __pointer_type(_M_b); }


      __pointer_type
      operator=(__pointer_type __p) noexcept
      { return _M_b.operator=(__p); }


      __pointer_type
      operator++(int) noexcept
      { return _M_b++; }


      __pointer_type
      operator--(int) noexcept
      { return _M_b--; }


      __pointer_type
      operator++() noexcept
      { return ++_M_b; }


      __pointer_type
      operator--() noexcept
      { return --_M_b; }


      __pointer_type
      operator+=(ptrdiff_t __d) noexcept
      { return _M_b.operator+=(__d); }


      __pointer_type
      operator-=(ptrdiff_t __d) noexcept
      { return _M_b.operator-=(__d); }


      bool
      is_lock_free() const noexcept
      { return _M_b.is_lock_free(); }


      void
      store(__pointer_type __p) noexcept
      { return _M_b.store(__p); }


      __pointer_type
      load() const noexcept
      { return _M_b.load(); }


      __pointer_type
      exchange(__pointer_type __p) noexcept
      { return _M_b.exchange(__p); }


      bool
      compare_exchange_weak(__pointer_type& __p1, __pointer_type __p2) noexcept
      { return _M_b.compare_exchange_strong(__p1, __p2); }




      bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) noexcept
      { return _M_b.compare_exchange_strong(__p1, __p2); }




      __pointer_type
      fetch_add(ptrdiff_t __d) noexcept
      { return _M_b.fetch_add(__d); }


      __pointer_type
      fetch_sub(ptrdiff_t __d) noexcept
      { return _M_b.fetch_sub(__d); }

    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for char.
  template<>
    struct atomic<char> : __atomic_base<char>
    {
      typedef char 			__integral_type;
      typedef __atomic_base<char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for signed char.
  template<>
    struct atomic<signed char> : __atomic_base<signed char>
    {
      typedef signed char 			__integral_type;
      typedef __atomic_base<signed char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned char.
  template<>
    struct atomic<unsigned char> : __atomic_base<unsigned char>
    {
      typedef unsigned char 			__integral_type;
      typedef __atomic_base<unsigned char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for short.
  template<>
    struct atomic<short> : __atomic_base<short>
    {
      typedef short 			__integral_type;
      typedef __atomic_base<short> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned short.
  template<>
    struct atomic<unsigned short> : __atomic_base<unsigned short>
    {
      typedef unsigned short 			__integral_type;
      typedef __atomic_base<unsigned short> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for int.
  template<>
    struct atomic<int> : __atomic_base<int>
    {
      typedef int 			__integral_type;
      typedef __atomic_base<int> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned int.
  template<>
    struct atomic<unsigned int> : __atomic_base<unsigned int>
    {
      typedef unsigned int 			__integral_type;
      typedef __atomic_base<unsigned int> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for long.
  template<>
    struct atomic<long> : __atomic_base<long>
    {
      typedef long 			__integral_type;
      typedef __atomic_base<long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned long.
  template<>
    struct atomic<unsigned long> : __atomic_base<unsigned long>
    {
      typedef unsigned long 			__integral_type;
      typedef __atomic_base<unsigned long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  // cxx14 适配：C++98 无 `long long` 的 ISO 拼写（-pedantic 报错），
  // 用 __extension__ typedef 别名；特化与别名的 token 与 GCC 原文不同（4~6 行）。
  /// Explicit specialization for long long.
  template<>
    struct atomic<detail::cxx14_long_long> : __atomic_base<detail::cxx14_long_long>
    {
      typedef detail::cxx14_long_long 		__integral_type;
      typedef __atomic_base<detail::cxx14_long_long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned long long.
  template<>
    struct atomic<detail::cxx14_unsigned_long_long>
      : __atomic_base<detail::cxx14_unsigned_long_long>
    {
      typedef detail::cxx14_unsigned_long_long       	__integral_type;
      typedef __atomic_base<detail::cxx14_unsigned_long_long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for wchar_t.
  template<>
    struct atomic<wchar_t> : __atomic_base<wchar_t>
    {
      typedef wchar_t 			__integral_type;
      typedef __atomic_base<wchar_t> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }
      ~atomic() noexcept { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };


  /// atomic_bool
  typedef atomic<bool>			atomic_bool;

  /// atomic_char
  typedef atomic<char>			atomic_char;

  /// atomic_schar
  typedef atomic<signed char>		atomic_schar;

  /// atomic_uchar
  typedef atomic<unsigned char>		atomic_uchar;

  /// atomic_short
  typedef atomic<short>			atomic_short;

  /// atomic_ushort
  typedef atomic<unsigned short>	atomic_ushort;

  /// atomic_int
  typedef atomic<int>			atomic_int;

  /// atomic_uint
  typedef atomic<unsigned int>		atomic_uint;

  /// atomic_long
  typedef atomic<long>			atomic_long;

  /// atomic_ulong
  typedef atomic<unsigned long>		atomic_ulong;

  /// atomic_llong
  typedef atomic<detail::cxx14_long_long>		atomic_llong;

  /// atomic_ullong
  typedef atomic<detail::cxx14_unsigned_long_long>	atomic_ullong;

  /// atomic_wchar_t
  typedef atomic<wchar_t>		atomic_wchar_t;


  /// atomic_int_least8_t
  typedef atomic<int_least8_t>		atomic_int_least8_t;

  /// atomic_uint_least8_t
  typedef atomic<uint_least8_t>		atomic_uint_least8_t;

  /// atomic_int_least16_t
  typedef atomic<int_least16_t>		atomic_int_least16_t;

  /// atomic_uint_least16_t
  typedef atomic<uint_least16_t>	atomic_uint_least16_t;

  /// atomic_int_least32_t
  typedef atomic<int_least32_t>		atomic_int_least32_t;

  /// atomic_uint_least32_t
  typedef atomic<uint_least32_t>	atomic_uint_least32_t;

  /// atomic_int_least64_t
  typedef atomic<int_least64_t>		atomic_int_least64_t;

  /// atomic_uint_least64_t
  typedef atomic<uint_least64_t>	atomic_uint_least64_t;


  /// atomic_int_fast8_t
  typedef atomic<int_fast8_t>		atomic_int_fast8_t;

  /// atomic_uint_fast8_t
  typedef atomic<uint_fast8_t>		atomic_uint_fast8_t;

  /// atomic_int_fast16_t
  typedef atomic<int_fast16_t>		atomic_int_fast16_t;

  /// atomic_uint_fast16_t
  typedef atomic<uint_fast16_t>		atomic_uint_fast16_t;

  /// atomic_int_fast32_t
  typedef atomic<int_fast32_t>		atomic_int_fast32_t;

  /// atomic_uint_fast32_t
  typedef atomic<uint_fast32_t>		atomic_uint_fast32_t;

  /// atomic_int_fast64_t
  typedef atomic<int_fast64_t>		atomic_int_fast64_t;

  /// atomic_uint_fast64_t
  typedef atomic<uint_fast64_t>		atomic_uint_fast64_t;


  /// atomic_intptr_t
  typedef atomic<intptr_t>		atomic_intptr_t;

  /// atomic_uintptr_t
  typedef atomic<uintptr_t>		atomic_uintptr_t;

  /// atomic_size_t
  typedef atomic<size_t>		atomic_size_t;

  /// atomic_intmax_t
  typedef atomic<detail::intmax_t>	atomic_intmax_t;

  /// atomic_uintmax_t
  typedef atomic<detail::uintmax_t>	atomic_uintmax_t;

  /// atomic_ptrdiff_t
  typedef atomic<ptrdiff_t>		atomic_ptrdiff_t;


  // Function definitions, atomic_flag operations.
  //
  // cxx14 单序政策（T1）：本库不再有 order 形参，也不再提供 *_explicit 家族。
  // 下列非 explicit 自由函数即唯一入口，语义固定 seq_cst；函数体直接调用
  // 类成员（成员实现自身即 seq_cst），不再像 GCC 原文那样转调 explicit 版本。

  inline bool
  atomic_flag_test_and_set(atomic_flag* __a) noexcept
  { return __a->test_and_set(); }

  inline void
  atomic_flag_clear(atomic_flag* __a) noexcept
  { __a->clear(); }

  // Function templates generally applicable to atomic types.
  template<typename _ITp>
    inline bool
    atomic_is_lock_free(const atomic<_ITp>* __a) noexcept
    { return __a->is_lock_free(); }

  template<typename _ITp>
    inline void
    atomic_store(atomic<_ITp>* __a, _ITp __i) noexcept
    { __a->store(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_load(const atomic<_ITp>* __a) noexcept
    { return __a->load(); }

  template<typename _ITp>
    inline _ITp
    atomic_exchange(atomic<_ITp>* __a, _ITp __i) noexcept
    { return __a->exchange(__i); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_weak(atomic<_ITp>* __a,
				 _ITp* __i1, _ITp __i2) noexcept
    { return __a->compare_exchange_weak(*__i1, __i2); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_strong(atomic<_ITp>* __a,
				   _ITp* __i1, _ITp __i2) noexcept
    { return __a->compare_exchange_strong(*__i1, __i2); }

  // Function templates for atomic_integral operations only, using
  // __atomic_base. Template argument should be constricted to
  // intergral types as specified in the standard, excluding address
  // types.

  template<typename _ITp>
    inline _ITp
    atomic_fetch_add(__atomic_base<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_add(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_sub(__atomic_base<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_sub(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_and(__atomic_base<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_and(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_or(__atomic_base<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_or(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_xor(__atomic_base<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_xor(__i); }

  // Partial specializations for pointers.

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_add(atomic<_ITp*>* __a, ptrdiff_t __d) noexcept
    { return __a->fetch_add(__d); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_sub(atomic<_ITp*>* __a, ptrdiff_t __d) noexcept
    { return __a->fetch_sub(__d); }

/* ======================================================================
 * 6. shared_ptr 控制块底层接口（detail；非 GCC <atomic> 原文，旧版公开面）
 *
 * 语义对齐 libstdc++ _Sp_counted_base::_M_add_ref_copy / _M_release /
 * _M_add_ref_lock：increment 计数 +1；decrement_and_test 用 fetch_sub 的旧值
 * 判断归零；add_ref_lock 用 CAS 循环实现"非 0 才 +1"。ext_shim.hpp 依赖这些
 * 名字，签名保持向后兼容。
 * ====================================================================== */
namespace detail
{

template <typename T>
struct refcount_ops
{
private:
	typedef atomic_ops<selected_backend<T>::value, T> _Ops;

public:
	/// acquire 语义读计数。
	static T load(const T* address)
	{
		return _Ops::load(address);
	}

	/// relaxed 语义读计数（对应 _M_get_use_count 的取值口径）。
	static T load_relaxed(const T* address)
	{
		return _Ops::load(address);
	}

	/// 计数 +1（add_ref 语义，全栅栏以保证发布后被其他线程看见）。
	static void increment(T* address)
	{
		_Ops::fetch_add(address, T(1));
	}

	/// 计数 -1；返回 true 表示本次递减把计数归零（旧值 == 1）。
	static bool decrement_and_test(T* address)
	{
		return _Ops::fetch_sub(address, T(1)) == T(1);
	}

	/**
	 * @brief "若引用计数非 0 则 +1"（add_ref_lock 语义）。
	 * @return true 表示成功 +1；false 表示计数为 0（未修改计数）。
	 */
	static bool add_ref_lock(T* address)
	{
		T expected = _Ops::load(address);
		for (;;)
		{
			if (expected == T(0))
				return false;
			if (_Ops::compare_exchange(address, expected, T(expected + 1)))
				return true;
			// CAS 失败：expected 已被写回最新值，直接重试。
		}
	}
};

} // namespace detail

/* ======================================================================
 * 7. B 边界（平台层 / 后端 / ATOMIC_*_LOCK_FREE 的一致性）
 *
 * 平台层（docs/cxx14兼容说明.md §10、模拟-04 §2）：
 *   * 后端优先级：编译器 `__atomic_*` 内建（GCC >= 4.7 / Clang）→ `__sync_*`
 *     （GCC >= 4.1）→ 自旋锁池。探测宏由本头顶部给出，平台族判定见
 *     detail/platform.hpp；atomic 层**不依赖 pthread**，无 pthread/单线程平台
 *     也可编译（锁池只用 __atomic_test_and_set / __sync_lock_test_and_set 或
 *     内存栅栏）。
 *   * 非原生宽度的整型/指针在 ATOMIC 后端下按 __atomic_always_lock_free 判据
 *     降级到锁池（selected_backend，避免拖进 libatomic 导致链接失败）；
 *     强制档：-DCXX14_FORCE_ATOMIC_BACKEND / _FORCE_SYNC_BACKEND /
 *     _FORCE_LOCK_BACKEND（测试三后端矩阵用）。
 *
 *   ATOMIC_*_LOCK_FREE 与后端实现一致（「0b」节）：
 *     * LOCK 后端一律 0（全部类型由自旋锁池实现）；
 *     * 其余后端有 __GCC_ATOMIC_*_LOCK_FREE 时取编译器权威值（0/1/2），
 *       无该宏的老编译器（GCC 4.4）按 __sync_* 可用性给保守值 1；
 *     * 运行期以 `is_lock_free()` 为权威。已知 B 边界：ATOMIC 后端对
 *       "非恒定无锁"的宽度降级到锁池时，宏可能报 1（"有时无锁"）而运行期
 *       is_lock_free() 返回 false——两者不矛盾（1 的语义即"取决于运行期"），
 *       文档化于此。
 *
 * 语义：所有公开操作固定 seq_cst（CXX14_ATOMIC_SEQ_CST_ONLY==1）。C++98 无
 * std::atomic 可逐项对照，seq_cst 的可观察性由 stress_atomic_seq_cst.cpp
 * （发布订阅/Dekker/计数器）在三后端矩阵下验证。
 * ====================================================================== */

} // namespace cxx14

/* 内部宏清理（不污染包含方）：词法适配宏、CPU relax、后端判据宏。 */
#if __cplusplus < 201103L && !defined(_MSC_VER)
# undef noexcept
# undef constexpr
# undef alignas
# undef alignof
#endif
#undef CXX14_DETAIL_ALIGNOF
#undef CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS
#undef CXX14_DETAIL_CPU_RELAX
#undef CXX14_ALWAYS_INLINE
/* 见文件中部：无 __atomic_* 内建时按名路由到 detail shim 的 4 个宏。 */
#if !CXX14_HAS_ATOMIC_BUILTINS
# undef __atomic_load_n
# undef __atomic_store_n
# undef __atomic_compare_exchange_n
#endif

#endif // CXX14_ATOMIC_HPP
