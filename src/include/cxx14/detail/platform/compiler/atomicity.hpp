// -*- C++ -*-
// 原子字（_Atomic_word）与 portable atomic 访问 —— 由 GCC 6.4 libstdc++ 改造。
//
// 参考源（只读，C++14 分支）：
//   src/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/atomic_word.h
//   src/third_party/gcc-6.4/include/c++/6/ext/atomicity.h
//
// 改造口径（task-38 §0）：
//   * 保留 `_Atomic_word`、`__exchange_and_add`、`__atomic_add`、
//     `__exchange_and_add_dispatch`、`__atomic_add_dispatch`、
//     `CXX14_READ_MEM_BARRIER`、`CXX14_WRITE_MEM_BARRIER` 的命名与
//     控制流；
//   * C++11 设施 C++98 化：
//       - `__atomic_fetch_add(..., __ATOMIC_ACQ_REL)`（C++11 内建）→
//         `__sync_fetch_and_add`（GCC 4.4 起可用，el6 g++4.4.7 支持）；
//       - `__atomic_thread_fence`→`__sync_synchronize`（全屏障，语义强于
//         acquire/release 但保守正确；el6 无 __atomic 内建）；
//       - `CXX14_GTHREADS`/`__gthread_active_p` 来自 detail/concurrency/gthread.hpp；
//       - 单线程 fallback 与 GCC 原文一致。
//   * 本头**不** include 公开 <atomic> 头（避免循环依赖）；只依赖 gthread
//     垫片。后续 atomic/mutex 任务只读使用。
//
// MSVC（cl 19.51）分支（本组新增）：
//   * `__sync_fetch_and_add` / `__sync_synchronize` / `__attribute__` 都是
//     GCC 扩展，cl 不认识。MSVC 走 atomic 组的 seq_cst 原子后端
//     `detail/platform/compiler/msvc_atomic.hpp`：`_InterlockedExchangeAdd`（x86/x64 上
//     带 lock 前缀 = 全栅栏，与 __sync_* 的 seq_cst 语义一致）与
//     `thread_fence()`（`_ReadWriteBarrier` + `_mm_mfence`，等价
//     `MemoryBarrier()`）。GCC/Clang 路径**逐字保留**，不受影响。
//   * 该分支只在 `_MSC_VER` 下编译；msvc_atomic.hpp 自身也是自包含 detail 后端。

#ifndef _CXX14_DETAIL_CONCURRENCY_ATOMICITY_HPP
#define _CXX14_DETAIL_CONCURRENCY_ATOMICITY_HPP 1

#include <cxx14/detail/concurrency/gthread.hpp>

#if defined(_MSC_VER)
# include <cxx14/detail/platform/compiler/msvc_atomic.hpp>
#endif

// MSVC 没有 __attribute__((unused))：静态内联函数本身不告警，宏置空。
#if defined(_MSC_VER)
# define CXX14_ATOMICITY_UNUSED
#else
# define CXX14_ATOMICITY_UNUSED __attribute__ ((__unused__))
#endif

// Low-level type for atomic operations（GCC: bits/atomic_word.h）
typedef int _Atomic_word;

// 本库 C++98：GCC 6.4 的 __atomic_* 内建在 el6 g++4.4.7 不存在，统一改用
// __sync_* 内建；语义为 full barrier 的 fetch-add（保守正确）。
//
// T1 单序/去 volatile 政策（task-54）：并发底层不再提供 volatile 接口——
// 去掉 `volatile _Atomic_word*` 形参（调用方本来就传普通成员地址）；语义仍为
// seq_cst 全屏障（__sync_* 本身即全屏障）。
static inline _Atomic_word
__exchange_and_add(_Atomic_word *__mem, int __val)
{
#if defined(_MSC_VER)
  // MSVC: _InterlockedExchangeAdd 在 x86/x64 上是全栅栏（lock xadd），返回旧值；
  // 与 __sync_fetch_and_add 的 seq_cst fetch-add 语义一致。
  return cxx14::detail::msvc_atomic::ops<_Atomic_word>::fetch_add(
      __mem, static_cast<_Atomic_word>(__val));
#else
  return __sync_fetch_and_add (__mem, __val);
#endif
}

static inline void
__atomic_add(_Atomic_word *__mem, int __val)
{
#if defined(_MSC_VER)
  (void)cxx14::detail::msvc_atomic::ops<_Atomic_word>::fetch_add(
      __mem, static_cast<_Atomic_word>(__val));
#else
  __sync_fetch_and_add (__mem, __val);
#endif
}

static inline _Atomic_word
__exchange_and_add_single(_Atomic_word *__mem, int __val)
{
  _Atomic_word __result = *__mem;
  *__mem += __val;
  return __result;
}

static inline void
__atomic_add_single(_Atomic_word *__mem, int __val)
{ *__mem += __val; }

static inline _Atomic_word
CXX14_ATOMICITY_UNUSED
__exchange_and_add_dispatch(_Atomic_word *__mem, int __val)
{
#ifdef CXX14_GTHREADS
  if (cxx14::detail::concurrency::__gthread_active_p())
    return __exchange_and_add(__mem, __val);
  else
    return __exchange_and_add_single(__mem, __val);
#else
  return __exchange_and_add_single(__mem, __val);
#endif
}

static inline void
CXX14_ATOMICITY_UNUSED
__atomic_add_dispatch(_Atomic_word *__mem, int __val)
{
#ifdef CXX14_GTHREADS
  if (cxx14::detail::concurrency::__gthread_active_p())
    __atomic_add(__mem, __val);
  else
    __atomic_add_single(__mem, __val);
#else
  __atomic_add_single(__mem, __val);
#endif
}

// Even if the CPU doesn't need a memory barrier, we need to ensure
// that the compiler doesn't reorder memory accesses across the
// barriers.
#ifndef CXX14_READ_MEM_BARRIER
# if defined(_MSC_VER)
#  define CXX14_READ_MEM_BARRIER cxx14::detail::msvc_atomic::thread_fence()
# else
#  define CXX14_READ_MEM_BARRIER __sync_synchronize ()
# endif
#endif
#ifndef CXX14_WRITE_MEM_BARRIER
# if defined(_MSC_VER)
#  define CXX14_WRITE_MEM_BARRIER cxx14::detail::msvc_atomic::thread_fence()
# else
#  define CXX14_WRITE_MEM_BARRIER __sync_synchronize ()
# endif
#endif

#undef CXX14_ATOMICITY_UNUSED

#endif // _CXX14_DETAIL_CONCURRENCY_ATOMICITY_HPP
