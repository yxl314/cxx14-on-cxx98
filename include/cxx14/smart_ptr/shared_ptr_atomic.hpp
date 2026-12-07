// 改造自 GCC 6.4 libstdc++ bits/shared_ptr_atomic.h —— 纯 C++98 移植版。
// 逐行保留 GCC 原文，只替换 C++98 缺失的语法/设施；等价物见
// <cxx14/detail/platform/support/ext_shim.hpp>，shared_ptr 本体见 shared_ptr.hpp。
// 宏兼容层由本头作为拥有者负责（见 CXX14_EXT_SHIM_OWNS_ATOMIC）。
//
// ---------------------------------------------------------------------------
// API 契约复核（docs/cxx14差分-04-并发套件.md §1.7；T2 单序政策）
//
//   提供（且只提供）以下非 explicit 自由函数，shared_ptr<T> 与
//   __shared_ptr<T,Lp> 两种形态各一套：
//     atomic_is_lock_free(const shared_ptr<T>*)
//     atomic_load(const shared_ptr<T>*)
//     atomic_store(shared_ptr<T>*, shared_ptr<T>)
//     atomic_exchange(shared_ptr<T>*, shared_ptr<T>)
//     atomic_compare_exchange_weak/strong(shared_ptr<T>*, shared_ptr<T>*, shared_ptr<T>)
//
//   不提供（C/D 类，负向用例固化）：
//     * `*_explicit` 全家族（形参类型 memory_order 不存在）；
//     * 任何 `memory_order` 形参 / `memory_order` 类型引用；
//     * `volatile shared_ptr<T>*` 重载（C++20 废弃形态）。
//
//   语义：单一 seq_cst——实现用 _Sp_locker 在对象地址上取锁池自旋锁
//   （双对象按锁地址定序，避免死锁），临界区内 swap 复制。
//
//   atomic_is_lock_free 的口径与 GCC 一致：本实现以锁串行化、恒非 lock-free，
//   返回值只反映 GCC `__gthread_active_p()` 的同一语义——未链接 pthread 时
//   `THREAD_ACTIVE_P()==0` → true；一旦链接 pthread（典型程序/测试矩阵），
//   `__gthread_active_p()` 恒真 → **恒 false**。契约 A1 的「恒 false」即指此
//   运行形态（本机 idle/busy 实测均 false，cxx14 与 std 一致）；旧注释
//   「无活动线程时 true」容易被误读为运行期动态判定，已按实测口径修正。
//   原子计数本身在 <cxx14/atomic/atomic.hpp> 的单一 seq_cst 后端上实现。
// ---------------------------------------------------------------------------

// shared_ptr atomic access -*- C++ -*-

// Copyright (C) 2014-2016 Free Software Foundation, Inc.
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

/** @file bits/shared_ptr_atomic.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{memory}
 */

#ifndef CXX14_SHARED_PTR_ATOMIC_H
#define CXX14_SHARED_PTR_ATOMIC_H 1
#ifndef CXX14_EXT_SHIM_ACTIVE
#include <cxx14/smart_ptr/detail/ext_shim_include.hpp>
# define CXX14_EXT_SHIM_OWNS_ATOMIC 1
#endif
#include "shared_ptr.hpp"

namespace cxx14
{
CXX14_BEGIN_NAMESPACE_VERSION

  /**
   * @addtogroup pointer_abstractions
   * @{
   */

  struct _Sp_locker
  {
    _Sp_locker(const _Sp_locker&);
    _Sp_locker& operator=(const _Sp_locker&);

#ifdef CXX14_GTHREADS
    explicit
    _Sp_locker(const void*) ;
    _Sp_locker(const void*, const void*) ;
    ~_Sp_locker();

  private:
    unsigned char _M_key1;
    unsigned char _M_key2;
#else
    explicit _Sp_locker(const void*, const void* = nullptr) { }
#endif
};

// GCC 把 _Sp_locker 的实现放在库的 .cc 里（bits/concurrence.h 的 __mutex 池）；
// 本移植是头文件实现：按对象地址取 cxx14 自旋锁池中的一把，双对象时按锁地址
// 定序加锁（避免死锁），析构时逆序解锁。
inline
_Sp_locker::_Sp_locker(const void* __p)
{
  _M_key1 = _Sp_impl::_Sp_lock_pool_t::_S_key(__p);
  _M_key2 = _M_key1;
  _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key1).lock();
}

inline
_Sp_locker::_Sp_locker(const void* __p, const void* __q)
{
  _M_key1 = _Sp_impl::_Sp_lock_pool_t::_S_key(__p);
  _M_key2 = _Sp_impl::_Sp_lock_pool_t::_S_key(__q);
  if (_M_key1 == _M_key2)
    {
      _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key1).lock();
    }
  else
    {
      if (&_Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key1)
	  < &_Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key2))
	{
	  _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key1).lock();
	  _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key2).lock();
	}
      else
	{
	  unsigned char __tmp = _M_key1;
	  _M_key1 = _M_key2;
	  _M_key2 = __tmp;
	  _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key1).lock();
	  _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key2).lock();
	}
    }
}

inline
_Sp_locker::~_Sp_locker()
{
  if (_M_key1 != _M_key2)
    {
      _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key2).unlock();
      _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key1).unlock();
    }
  else
    _Sp_impl::_Sp_lock_pool_t::_S_lock(_M_key1).unlock();
}

  /**
   *  @brief  Report whether shared_ptr atomic operations are lock-free.
   *  @param  __p A non-null pointer to a shared_ptr object.
   *  @return True if atomic access to @c *__p is lock-free, false otherwise.
   *  @{
  */
  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    atomic_is_lock_free(const __shared_ptr<_Tp, _Lp>* __p)
    {
      (void)__p; // 本实现用自旋锁串行化，恒非 lock-free（与 GCC 语义一致）
#ifdef CXX14_GTHREADS
      return CXX14_PLATFORM_THREAD_ACTIVE_P() == 0;
#else
      return true;
#endif
    }

  template<typename _Tp>
    inline bool
    atomic_is_lock_free(const shared_ptr<_Tp>* __p)
    { return atomic_is_lock_free<_Tp, __default_lock_policy>(__p); }

  // @}

  /**
   *  @brief  Atomic load for shared_ptr objects.
   *  @param  __p A non-null pointer to a shared_ptr object.
   *  @return @c *__p
   *
   *  C++14 原接口的显式内存序版本（`*_explicit`，形参类型 memory_order）不在
   *  本库提供：atomic 层只保留单一 seq_cst 语义，不定义 memory_order 类型。
   *  依据见 docs/cxx14差分-04-并发套件.md §6、docs/cxx14模拟-04-并发套件.md §3。
   */
  template<typename _Tp>
    inline shared_ptr<_Tp>
    atomic_load(const shared_ptr<_Tp>* __p)
    {
      _Sp_locker __lock(__p);
      return *__p;
    }

  template<typename _Tp, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    atomic_load(const __shared_ptr<_Tp, _Lp>* __p)
    {
      _Sp_locker __lock(__p);
      return *__p;
    }
  // @}

  /**
   *  @brief  Atomic store for shared_ptr objects.
   *  @param  __p A non-null pointer to a shared_ptr object.
   *  @param  __r The value to store.
   *  @{
  */
  template<typename _Tp>
    inline void
    atomic_store(shared_ptr<_Tp>* __p, shared_ptr<_Tp> __r)
    {
      _Sp_locker __lock(__p);
      __p->swap(__r); // use swap so that **__p not destroyed while lock held
    }

  template<typename _Tp, _Lock_policy _Lp>
    inline void
    atomic_store(__shared_ptr<_Tp, _Lp>* __p, __shared_ptr<_Tp, _Lp> __r)
    {
      _Sp_locker __lock(__p);
      __p->swap(__r);
    }
  // @}

  /**
   *  @brief  Atomic exchange for shared_ptr objects.
   *  @param  __p A non-null pointer to a shared_ptr object.
   *  @param  __r New value to store in @c *__p.
   *  @return The original value of @c *__p
   *  @{
  */
  template<typename _Tp>
    inline shared_ptr<_Tp>
    atomic_exchange(shared_ptr<_Tp>* __p, shared_ptr<_Tp> __r)
    {
      _Sp_locker __lock(__p);
      __p->swap(__r);
      return __r;
    }

  template<typename _Tp, _Lock_policy _Lp>
    inline __shared_ptr<_Tp, _Lp>
    atomic_exchange(__shared_ptr<_Tp, _Lp>* __p, __shared_ptr<_Tp, _Lp> __r)
    {
      _Sp_locker __lock(__p);
      __p->swap(__r);
      return __r;
    }
  // @}

  /**
   *  @brief  Atomic compare-and-swap for shared_ptr objects.
   *  @param  __p A non-null pointer to a shared_ptr object.
   *  @param  __v A non-null pointer to a shared_ptr object.
   *  @param  __w A non-null pointer to a shared_ptr object.
   *  @return True if @c *__p was equivalent to @c *__v, false otherwise.
   *  @{
  */
  template<typename _Tp>
    bool
    atomic_compare_exchange_strong(shared_ptr<_Tp>* __p,
                                   shared_ptr<_Tp>* __v,
                                   shared_ptr<_Tp> __w)
    {
      shared_ptr<_Tp> __x; // goes out of scope after __lock
      _Sp_locker __lock(__p, __v);
      owner_less<shared_ptr<_Tp> > __less;
      if (*__p == *__v && !__less(*__p, *__v) && !__less(*__v, *__p))
        {
          __x.swap(*__p);
          __p->swap(__w);
          return true;
        }
      __x.swap(*__v);
      *__v = *__p;
      return false;
    }

  template<typename _Tp>
    inline bool
    atomic_compare_exchange_weak(shared_ptr<_Tp>* __p, shared_ptr<_Tp>* __v,
                                 shared_ptr<_Tp> __w)
    {
      return atomic_compare_exchange_strong(__p, __v, __w);
    }

  template<typename _Tp, _Lock_policy _Lp>
    bool
    atomic_compare_exchange_strong(__shared_ptr<_Tp, _Lp>* __p,
                                   __shared_ptr<_Tp, _Lp>* __v,
                                   __shared_ptr<_Tp, _Lp> __w)
    {
      __shared_ptr<_Tp, _Lp> __x; // goes out of scope after __lock
      _Sp_locker __lock(__p, __v);
      owner_less<__shared_ptr<_Tp, _Lp> > __less;
      if (*__p == *__v && !__less(*__p, *__v) && !__less(*__v, *__p))
        {
          __x.swap(*__p);
          __p->swap(__w);
          return true;
        }
      __x.swap(*__v);
      *__v = *__p;
      return false;
    }

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    atomic_compare_exchange_weak(__shared_ptr<_Tp, _Lp>* __p,
                                 __shared_ptr<_Tp, _Lp>* __v,
                                 __shared_ptr<_Tp, _Lp> __w)
    {
      return atomic_compare_exchange_strong(__p, __v, __w);
    }
  // @}

  // @} group pointer_abstractions

CXX14_END_NAMESPACE_VERSION
} // namespace

// ---------------------------------------------------------------------------
// C++98 无法原样编译的 GCC 原文行（逐字归档，不参与编译）：
// 模板实参表末尾的相邻 `>>` 在 C++98 必须写成 `> >`（C++11 才允许）。
// 正文用 `> >` 写法；以下保留原文供审计/溯源对照。
// ---------------------------------------------------------------------------
#if 0
owner_less<__shared_ptr<_Tp, _Lp>> __less;
owner_less<shared_ptr<_Tp>> __less;
#endif

#ifdef CXX14_EXT_SHIM_OWNS_ATOMIC
# undef CXX14_EXT_SHIM_OWNS_ATOMIC
#include <cxx14/smart_ptr/detail/ext_shim_end_include.hpp>
#endif

#endif // CXX14_SHARED_PTR_ATOMIC_H

