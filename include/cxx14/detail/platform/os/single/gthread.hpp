// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/gthr-single.h（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
// -*- C++ -*-
// cxx14/detail/platform/os/single/gthread.hpp —— 单线程退化 gthread 后端
//
// 由 detail/concurrency/gthread.hpp 在未选中 pthread/Win32 后端时包含
// （CXX14_GTHREAD_SINGLE；薄转发层只做 include 选择）。内容为 GCC 6.4
// bits/gthr-single.h 的 C++98 改造；同目录兄弟文件 clock.hpp（has_monotonic==0，
// time() 秒级墙钟）与 wait_address.hpp（busy-wait 退化的 wait_address，值已变/
// 绝对 deadline）。本组文件只依赖 C 标准头（<time.h>/<cstddef>），不引入
// POSIX/Windows 头。
//
// 该分支必须能在**任意**编译器上编译（包括 MSVC 上 -DCXX14_GTHREAD_SINGLE 的
// 强制退化，用于验证无并发路径）：__attribute__((__unused__)) 在 MSVC 上不存在，
// 实现内用空宏 + MSVC 局部告警关闭处理。
//
// 本目录是 OS 后端轴：允许原始平台宏、系统头与内建；业务头/select/ 不得模仿。

#ifndef CXX14_DETAIL_PLATFORM_OS_SINGLE_GTHREAD_HPP
#define CXX14_DETAIL_PLATFORM_OS_SINGLE_GTHREAD_HPP 1

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace concurrency
{

// 单线程退化（GCC: bits/gthr-single.h）
#if defined(_MSC_VER)
# pragma warning(push)
# pragma warning(disable: 4100) /* 未引用的形参（CXX14_UNUSED 为空） */
# pragma warning(disable: 4505) /* 未引用的本地 static 函数 */
# define CXX14_UNUSED
#else
# define CXX14_UNUSED __attribute__((__unused__))
#endif

/* Just provide compatibility for mutex handling.  */

typedef int __gthread_key_t;
typedef int __gthread_once_t;
typedef int __gthread_mutex_t;
typedef int __gthread_recursive_mutex_t;
typedef int __gthread_cond_t;
typedef int __gthread_t;
typedef int __gthread_time_t;

/* 单线程后端：并发原语为无操作/即刻成功实现（call_once 直接执行一次）。 */
#define CXX14_GTHREAD_ONCE_INIT 0
/* 普通 mutex / condition_variable 的静态初始化值（int 桩；0 = 未初始化）。 */
#define CXX14_GTHREAD_MUTEX_INIT 0
#define CXX14_GTHREAD_COND_INIT 0
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT 0
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION(mx) do {} while (0)

static inline int
CXX14_PLATFORM_THREAD_ACTIVE_P (void)
{
  return 0;
}

static inline int
__gthread_once (__gthread_once_t *__once CXX14_UNUSED,
		void (*__func) (void) CXX14_UNUSED)
{
  return 0;
}

static inline int CXX14_UNUSED
__gthread_key_create (__gthread_key_t *__key CXX14_UNUSED,
		      void (*__func) (void *) CXX14_UNUSED)
{
  return 0;
}

static int CXX14_UNUSED
__gthread_key_delete (__gthread_key_t __key CXX14_UNUSED)
{
  return 0;
}

static inline void *
__gthread_getspecific (__gthread_key_t __key CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_setspecific (__gthread_key_t __key CXX14_UNUSED,
		       const void *__v CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_init_function (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_lock (__mutex);
}

static inline int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_trylock (__mutex);
}

static inline int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_unlock (__mutex);
}

static inline int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_destroy (__mutex);
}

/* 单线程后端：线程/条件变量接口的退化实现（GCC gthr-single 未提供线程
   创建接口；本库为让上层模板无条件编译，补 -1/0 桩，语义为"无并发能力"）。 */
static inline int
__gthread_create (__gthread_t *__threadid CXX14_UNUSED,
		  void *(*__func) (void*) CXX14_UNUSED,
		  void *__args CXX14_UNUSED)
{
  return -1;
}

static inline int
__gthread_join (__gthread_t __threadid CXX14_UNUSED,
		void **__value_ptr CXX14_UNUSED)
{
  return -1;
}

static inline int
__gthread_detach (__gthread_t __threadid CXX14_UNUSED)
{
  return -1;
}

static inline int
__gthread_equal (__gthread_t __t1 CXX14_UNUSED,
		 __gthread_t __t2 CXX14_UNUSED)
{
  return 1;
}

static inline __gthread_t
__gthread_self (void)
{
  return 0;
}

static inline int
__gthread_yield (void)
{
  return 0;
}

static inline int
__gthread_cond_init_function (__gthread_cond_t *__cond CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_broadcast (__gthread_cond_t *__cond CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond CXX14_UNUSED,
		     __gthread_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond CXX14_UNUSED,
			  __gthread_mutex_t *__mutex CXX14_UNUSED,
			  const __gthread_time_t *__abs_timeout CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond CXX14_UNUSED,
			       __gthread_recursive_mutex_t *__mutex CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_cond_destroy (__gthread_cond_t* __cond CXX14_UNUSED)
{
  return 0;
}

/* 读写锁：单线程退化——所有加锁恒成功、解锁无操作（无并发能力，语义诚实：
 * 单线程里读写锁不可能阻塞，故 try_lock/timed 一律成功）。 */
#define CXX14_GTHREAD_HAS_RWLOCK_TIMED 0
typedef int __gthread_rwlock_t;

static inline int
__gthread_rwlock_init (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_destroy (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_rdlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_tryrdlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_wrlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_trywrlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

static inline int
__gthread_rwlock_unlock (__gthread_rwlock_t *__rwlock CXX14_UNUSED)
{
  return 0;
}

#undef CXX14_UNUSED
#if defined(_MSC_VER)
# pragma warning(pop)
#endif

} // namespace concurrency
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_OS_SINGLE_GTHREAD_HPP
