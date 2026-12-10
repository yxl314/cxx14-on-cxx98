#ifndef CXX14_DETAIL_PLATFORM_COMPILER_ATOMIC_BACKEND_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_ATOMIC_BACKEND_HPP 1

// cxx14/detail/platform/compiler/atomic_backend.hpp —— 原子后端探测与选择
//
// 把原子后端探测 + 选择 + C++14 无锁属性宏收进 compiler 轴后端（探测允许读原始
// 编译器宏）。命名按平台层统一模型：
//   * 能力宏：CXX14_HAS_ATOMIC_BUILTINS / CXX14_HAS_SYNC_BUILTINS /
//     CXX14_HAS_MSVC_ATOMIC / CXX14_HAS_ALWAYS_LOCK_FREE（按实际探测；
//     允许 -D 覆盖）；
//   * 单值选择：CXX14_ATOMIC_BACKEND_ID ∈ {atomic, sync, msvc, lock}
//     （-DCXX14_FORCE_{ATOMIC,SYNC,LOCK}_BACKEND 显式覆盖优先）；
//   * 派生使用名：CXX14_ATOMIC_USE_{BUILTINS,SYNC,MSVC,ALWAYS_LOCK_FREE}
//     （= 对应能力宏，消费点不动）、ATOMIC_*_LOCK_FREE、CXX14_DETAIL_CPU_RELAX。
// 选择规则：__atomic_* > __sync_* > MSVC _Interlocked* > 锁池。
// 本文件是 compiler 轴后端：允许读编译器原始宏/写扩展拼写；业务头与 select/
// 不得模仿。

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/detail/platform/compiler/types.hpp>

/* 0. 编译器与内建能力探测（非 GCC <atomic> 原文；C++98 后端基础设施） */

/* ---- 单序政策特性宏（供使用方条件编译探测）---- */
#define CXX14_ATOMIC_SEQ_CST_ONLY 1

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
#if defined(CXX14_HAS_ALWAYS_LOCK_FREE)
  /* 允许构建方显式覆盖。 */
#elif CXX14_HAS_ATOMIC_BUILTINS \
      && (CXX14_HAS_BUILTIN(__atomic_always_lock_free) \
          || (defined(__GNUC__) && !defined(__clang__) \
              && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 700)))
# define CXX14_HAS_ALWAYS_LOCK_FREE 1
#else
# define CXX14_HAS_ALWAYS_LOCK_FREE 0
#endif

/* ---- MSVC intrinsics 后端（MSVC 19.51 / x86 与 x64；见 msvc_atomic.hpp）---- */
#if defined(CXX14_HAS_MSVC_ATOMIC)
  /* 允许构建方显式覆盖。 */
#elif defined(_MSC_VER)
# define CXX14_HAS_MSVC_ATOMIC 1
#else
# define CXX14_HAS_MSVC_ATOMIC 0
#endif

/* MSVC 无 __atomic_* 或 __sync_* 内建，其 seq_cst 后端为
 * platform/compiler/msvc_atomic.hpp 的 _Interlocked* 内建；本头在该分支下
 * 不包含任何 GCC 扩展。 */
#if CXX14_HAS_MSVC_ATOMIC
# include <cxx14/detail/platform/compiler/msvc_atomic.hpp>
#endif

/* 既无 __atomic_* / __sync_* 也无 MSVC intrinsics 后端时无法保证原子性：明确报错。 */
#if !CXX14_HAS_ATOMIC_BUILTINS && !CXX14_HAS_SYNC_BUILTINS \
    && !CXX14_HAS_MSVC_ATOMIC
# error "cxx14/atomic/atomic.hpp: 当前编译器既不提供 __atomic_* 也不提供 __sync_*，也没有 MSVC intrinsics 后端，无法实现原子操作与自旋锁。"
#endif

/* ---- 后端标识（单值选择，唯一 owner）---- */
#define CXX14_ATOMIC_BACKEND_ID_LOCK   0
#define CXX14_ATOMIC_BACKEND_ID_SYNC   1
#define CXX14_ATOMIC_BACKEND_ID_ATOMIC 2
#define CXX14_ATOMIC_BACKEND_ID_MSVC   3

/* ---- 默认后端：__atomic_* > __sync_* > MSVC _Interlocked* > 锁池 ---- */
#if defined(CXX14_FORCE_LOCK_BACKEND)
# define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_LOCK
#elif defined(CXX14_FORCE_SYNC_BACKEND)
# define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_SYNC
#elif defined(CXX14_FORCE_ATOMIC_BACKEND)
# define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_ATOMIC
#elif CXX14_HAS_ATOMIC_BUILTINS
# define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_ATOMIC
#elif CXX14_HAS_MSVC_ATOMIC
# define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_MSVC
#else
# define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_SYNC
#endif

#if (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC) && !CXX14_HAS_SYNC_BUILTINS
# error "CXX14_FORCE_SYNC_BACKEND: 目标编译器没有 __sync_* 内建，无法启用 sync 后端。"
#endif
#if (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_ATOMIC) && !CXX14_HAS_ATOMIC_BUILTINS
# error "CXX14_FORCE_ATOMIC_BACKEND: 目标编译器没有 __atomic_* 内建，无法启用 atomic 后端。"
#endif
#if (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC) && !CXX14_HAS_MSVC_ATOMIC
# error "CXX14_ATOMIC_BACKEND_ID_MSVC: 目标编译器没有 MSVC intrinsics 后端（非 MSVC）。"
#endif

/* ---- SYNC 后端内联可用性 → 无 486+ RMW 目标降级锁池 ----
 *
 * `__sync_*` 内建只在目标支持对应原子 RMW 指令时内联展开；在没有 `cmpxchg` 的
 * i386 等目标上 GCC 会生成对 **libatomic** 的调用，而本库 header-only、**不链接
 * libatomic**，此时 SYNC 后端会链接失败。判据：目标支持 4 字节原子 RMW 时定义
 * `__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4`，未定义即「__sync_* 只能走 libatomic」。
 *
 * 处理：SYNC 后端（默认或 `-DCXX14_FORCE_SYNC_BACKEND`）在判据不满足时**整体
 * 降级为锁池**：不产生 libatomic 引用（链接成功）、语义仍为 seq_cst（自旋锁临界
 * 区）、`is_lock_free()` 为 false、`ATOMIC_*_LOCK_FREE` 全 0（与 LOCK 后端一致，
 * 宏与运行期不矛盾）。这是平台边界（无 486 RMW 的 i386），登记
 * docs/test-contract/atomic.md B5；有 486+ RMW 的目标（el6 i686、x86_64、ARMv7+）
 * 行为不变。MSVC 走 _Interlocked* 后端、与 __sync_* 无关；非 SYNC 后端不受影响。 */
#if (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC) \
    && !defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4)
# undef CXX14_ATOMIC_BACKEND_ID
# define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_LOCK
#endif

/* 旧名兼容：历史调用方/测试按 CXX14_ATOMIC_BACKEND / _LOCK / _SYNC / _ATOMIC /
 * _MSVC 读取后端选择（本库既有名字），这里前向映射到单值 ID，取值/语义不变。
 * 消费点无需改动；新代码应使用 CXX14_ATOMIC_BACKEND_ID*。 */
#define CXX14_ATOMIC_BACKEND           CXX14_ATOMIC_BACKEND_ID
#define CXX14_ATOMIC_BACKEND_LOCK      CXX14_ATOMIC_BACKEND_ID_LOCK
#define CXX14_ATOMIC_BACKEND_SYNC      CXX14_ATOMIC_BACKEND_ID_SYNC
#define CXX14_ATOMIC_BACKEND_ATOMIC    CXX14_ATOMIC_BACKEND_ID_ATOMIC
#define CXX14_ATOMIC_BACKEND_MSVC      CXX14_ATOMIC_BACKEND_ID_MSVC

/* 供测试/消费方门控：最终是否真的运行在 __sync_* 内联可用的 SYNC 后端
 * （由 ATOMIC_BACKEND_ID 派生的兼容/测试读取名；FORCE_LOCK/FORCE_ATOMIC 或
 * i386 降级后为 0）。 */
#define CXX14_ATOMIC_SYNC_ACTIVE \
    (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC)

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

/* 0b. C++14 无锁属性宏（GCC: bits/atomic_lockfree_defines.h 原文宏名）
 * 0 = 永不无锁，1 = 有时无锁，2 = 恒无锁。有 __GCC_ATOMIC_*_LOCK_FREE 时照抄
 * 编译器对当前目标的权威答案；GCC 4.4.7 等没有这组宏时按后端给保守值。 */

/* B 边界：宏取值与后端实现一致。
 *   * LOCK 后端：所有原子类型都由自旋锁池实现 → 恒非无锁（0），且不使用
 *     编译器 __GCC_ATOMIC_*_LOCK_FREE（那是 __atomic_* 内建的答案）；
 *   * 其余后端：有 __GCC_ATOMIC_*_LOCK_FREE（GCC >= 4.7 / Clang）时取编译器
 *     权威答案（0 = 永不无锁 / 1 = 有时 / 2 = 恒无锁），没有（GCC 4.4 等）时
 *     按 __sync_* 可用性给保守值 1。运行期以 is_lock_free() 为准。 */
/* CXX14_ATOMIC_FALLBACK_LOCK_FREE：无编译器权威宏时的保守无锁值（测试/消费方
 * 按名读取，保留兼容名）。 */
#if (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_LOCK)
# define CXX14_ATOMIC_FALLBACK_LOCK_FREE 0
# define CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS 0
#elif (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC)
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

/* MSVC 的 <atomic> 会**无条件**定义 ATOMIC_*_LOCK_FREE；若本头先定义，宿主
   <atomic> 之后再被包含（gtest/用户代码）就会 C4005 宏重定义，并且实质是
   "伞头污染宿主宏环境"。MSVC 恒为 C++14 模式，直接先
   包含宿主 <atomic> 让宿主拥有这些宏；下列 #ifndef 保护随即自动跳过。
   GCC/Clang 侧 <atomic> 的定义与本头取值一致（同为 __GCC_ATOMIC_*），无冲突。 */
#if defined(_MSC_VER)
# include <atomic>
/* cxx14 适配（非 GCC 原文）：FORCE_LOCK 后端覆盖与宿主宏的冲突。
   MSVC 的 <atomic> 无条件定义 ATOMIC_*_LOCK_FREE；先包含宿主 <atomic> 后，在
   `-DCXX14_FORCE_LOCK_BACKEND` 下 #ifndef 保护全部跳过、宏仍报宿主值（恒 2），
   与 is_lock_free()==false 矛盾。故强制锁后端下 undef 宿主宏，让下面的 #ifndef
   用 CXX14_ATOMIC_FALLBACK_LOCK_FREE（锁后端=0）重建；include guard 保证宿主
   <atomic> 不会再次定义，不产生 C4005。 */
# if defined(CXX14_FORCE_LOCK_BACKEND)
#  undef ATOMIC_BOOL_LOCK_FREE
#  undef ATOMIC_CHAR_LOCK_FREE
#  undef ATOMIC_CHAR16_T_LOCK_FREE
#  undef ATOMIC_CHAR32_T_LOCK_FREE
#  undef ATOMIC_WCHAR_T_LOCK_FREE
#  undef ATOMIC_SHORT_LOCK_FREE
#  undef ATOMIC_INT_LOCK_FREE
#  undef ATOMIC_LONG_LOCK_FREE
#  undef ATOMIC_LLONG_LOCK_FREE
#  undef ATOMIC_POINTER_LOCK_FREE
# endif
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

/* 业务头归一化消费名（由能力宏派生；消费点不动）：能力事实仍由本后端探测，
 * 业务头只用这些名字。 */
#define CXX14_ATOMIC_USE_BUILTINS          CXX14_HAS_ATOMIC_BUILTINS
#define CXX14_ATOMIC_USE_SYNC              CXX14_HAS_SYNC_BUILTINS
#define CXX14_ATOMIC_USE_MSVC              CXX14_HAS_MSVC_ATOMIC
#define CXX14_ATOMIC_USE_ALWAYS_LOCK_FREE  CXX14_HAS_ALWAYS_LOCK_FREE

#endif // CXX14_DETAIL_PLATFORM_COMPILER_ATOMIC_BACKEND_HPP
