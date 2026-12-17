// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_OS_NATIVE_OPS_HPP
#define CXX14_DETAIL_PLATFORM_OS_NATIVE_OPS_HPP 1

// cxx14/detail/platform/os/native_ops.hpp —— concurrency 模块原生操作私有收口
//
// 公开 concurrency 头只保留标准语义；__gthread_* 原生类型/函数与
// current_concurrency_backend 直呼在本模块私有 detail 内统一包装成 native_*
// 入口。owner = concurrency 模块。

#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/detail/platform/os/concurrency_backend.hpp>
#include <cxx14/detail/platform/os/thread_ops.hpp>

namespace cxx14
{
namespace detail
{
namespace concurrency
{

typedef ::cxx14::detail::concurrency::__gthread_mutex_t native_mutex_t;
typedef ::cxx14::detail::concurrency::__gthread_recursive_mutex_t
    native_recursive_mutex_t;
typedef ::cxx14::detail::concurrency::__gthread_cond_t native_cond_t;
typedef ::cxx14::detail::concurrency::__gthread_once_t native_once_t;
typedef ::cxx14::detail::concurrency::__gthread_rwlock_t native_rwlock_t;
typedef ::cxx14::detail::concurrency::__gthread_t native_t;
typedef ::cxx14::detail::concurrency::__gthread_key_t native_key_t;
typedef ::cxx14::detail::concurrency::__gthread_time_t native_time_t;

typedef ::cxx14::detail::platform::current_concurrency_backend native_backend;
typedef ::cxx14::detail::platform::thread_ops thread_ops;

/* ---- 互斥量 ---- */
inline int native_mutex_lock(native_mutex_t *__m)
{ return ::cxx14::detail::concurrency::__gthread_mutex_lock(__m); }
inline int native_mutex_trylock(native_mutex_t *__m)
{ return ::cxx14::detail::concurrency::__gthread_mutex_trylock(__m); }
inline int native_mutex_unlock(native_mutex_t *__m)
{ return ::cxx14::detail::concurrency::__gthread_mutex_unlock(__m); }
inline int native_recursive_mutex_lock(native_recursive_mutex_t *__m)
{ return ::cxx14::detail::concurrency::__gthread_recursive_mutex_lock(__m); }
inline int native_recursive_mutex_trylock(native_recursive_mutex_t *__m)
{ return ::cxx14::detail::concurrency::__gthread_recursive_mutex_trylock(__m); }
inline int native_recursive_mutex_unlock(native_recursive_mutex_t *__m)
{ return ::cxx14::detail::concurrency::__gthread_recursive_mutex_unlock(__m); }

/* ---- 条件变量 ---- */
inline int native_cond_init_function(native_cond_t *__c)
{ ::cxx14::detail::concurrency::__gthread_cond_init_function(__c); return 0; }
inline int native_cond_signal(native_cond_t *__c)
{ return ::cxx14::detail::concurrency::__gthread_cond_signal(__c); }
inline int native_cond_broadcast(native_cond_t *__c)
{ return ::cxx14::detail::concurrency::__gthread_cond_broadcast(__c); }
inline int native_cond_wait(native_cond_t *__c, native_mutex_t *__m)
{ return ::cxx14::detail::concurrency::__gthread_cond_wait(__c, __m); }
inline int native_cond_timedwait(native_cond_t *__c, native_mutex_t *__m,
                                 native_time_t *__ts)
{ return ::cxx14::detail::concurrency::__gthread_cond_timedwait(__c, __m, __ts); }

/* ---- once / TLS ---- */
inline int native_once(native_once_t *__once, void (*__f)(void))
{ return ::cxx14::detail::concurrency::__gthread_once(__once, __f); }
inline int native_key_create(native_key_t *__key, void (*__dtor)(void *))
{ return ::cxx14::detail::concurrency::__gthread_key_create(__key, __dtor); }
inline void *native_getspecific(native_key_t __key)
{ return ::cxx14::detail::concurrency::__gthread_getspecific(__key); }
inline int native_setspecific(native_key_t __key, const void *__p)
{ return ::cxx14::detail::concurrency::__gthread_setspecific(__key, __p); }

/* ---- 读写锁 ---- */
inline int native_rwlock_init(native_rwlock_t *__r)
{ return ::cxx14::detail::concurrency::__gthread_rwlock_init(__r); }
inline int native_rwlock_destroy(native_rwlock_t *__r)
{ return ::cxx14::detail::concurrency::__gthread_rwlock_destroy(__r); }
inline int native_rwlock_rdlock(native_rwlock_t *__r)
{ return ::cxx14::detail::concurrency::__gthread_rwlock_rdlock(__r); }
inline int native_rwlock_tryrdlock(native_rwlock_t *__r)
{ return ::cxx14::detail::concurrency::__gthread_rwlock_tryrdlock(__r); }
inline int native_rwlock_wrlock(native_rwlock_t *__r)
{ return ::cxx14::detail::concurrency::__gthread_rwlock_wrlock(__r); }
inline int native_rwlock_trywrlock(native_rwlock_t *__r)
{ return ::cxx14::detail::concurrency::__gthread_rwlock_trywrlock(__r); }
inline int native_rwlock_unlock(native_rwlock_t *__r)
{ return ::cxx14::detail::concurrency::__gthread_rwlock_unlock(__r); }

/* ---- 线程 ---- */
inline int native_create(native_t *__t, void *(*__f)(void *), void *__a)
{ return ::cxx14::detail::concurrency::__gthread_create(__t, __f, __a); }
inline int native_join(native_t __t, void **__r)
{ return ::cxx14::detail::concurrency::__gthread_join(__t, __r); }
inline int native_detach(native_t __t)
{ return ::cxx14::detail::concurrency::__gthread_detach(__t); }
inline int native_equal(native_t __a, native_t __b)
{ return ::cxx14::detail::concurrency::__gthread_equal(__a, __b); }
inline native_t native_self()
{ return ::cxx14::detail::concurrency::__gthread_self(); }
inline int native_yield()
{ return ::cxx14::detail::concurrency::__gthread_yield(); }
inline int native_active_p()
{ return ::cxx14::detail::concurrency::CXX14_PLATFORM_THREAD_ACTIVE_P(); }

} // namespace concurrency
} // namespace detail
} // namespace cxx14

#endif
