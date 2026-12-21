// 改造自 GCC 6.4 libstdc++ bits/shared_ptr_atomic.h —— 纯 C++98 移植版。
// 保留 GCC 原文结构，只替换 C++98 缺失的语法/设施；shared_ptr 本体见
// shared_ptr.hpp。
//
// API 契约（docs/cxx14差分-04-并发套件.md §1.7；T2 单序政策）
//
//   只提供非 explicit 自由函数 atomic_is_lock_free / atomic_load / atomic_store /
//   atomic_exchange / atomic_compare_exchange_weak/strong，shared_ptr<T> 与
//   __shared_ptr<T,Lp> 各一套；不提供 `*_explicit` 全家族、任何 memory_order
//   形参/类型引用、volatile shared_ptr<T>* 重载（C/D 类，负向用例固化）。
//
//   语义：单一 seq_cst——用 _Sp_locker 在对象地址上取锁池自旋锁，临界区内 swap 复制。
//
//   atomic_is_lock_free 口径与 GCC 一致：本实现以锁串行化、恒非 lock-free，返回值
//   只反映 GCC `__gthread_active_p()` 语义——未链接 pthread 时
//   `THREAD_ACTIVE_P()==0` → true；链接 pthread（典型程序/测试矩阵）后
//   `__gthread_active_p()` 恒真 → **恒 false**（契约 A1 即指此运行形态）。
//   原子计数本身在 <cxx14/atomic/atomic.hpp> 的单一 seq_cst 后端上实现。

// shared_ptr atomic access -*- C++ -*-

// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2014-2016 Free Software Foundation, Inc.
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

/** @file bits/shared_ptr_atomic.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{memory}
 */

#ifndef CXX14_SHARED_PTR_ATOMIC_H
#define CXX14_SHARED_PTR_ATOMIC_H 1

#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include "shared_ptr.hpp"

namespace cxx14
{

/* 对象地址锁池：_Sp_locker 按地址散列到 64 把自旋锁之一；用类模板静态成员
 * 保证头文件内单一定义（同一 TU 一份，动态初始化在 main 之前）。GCC 把等价
 * 实现放在库的 .cc，本移植是 header-only，故收在本头。 */
namespace _Sp_lock_pool_impl
{
enum { _S_count = 64 };

inline unsigned char
_Sp_key(const void* __p)
{
  std::size_t __i = reinterpret_cast<std::size_t>(__p) >> 4;
  return static_cast<unsigned char>(__i & (_S_count - 1));
}

inline spinlock&
_Sp_lock(unsigned char __key)
{
  static spinlock _S_locks[_S_count];
  return _S_locks[__key];
}
} // namespace _Sp_lock_pool_impl

  /**
   * @addtogroup pointer_abstractions
   * @{
   */

  struct _Sp_locker
  {
    explicit
    _Sp_locker(const void*) CXX14_DETAIL_NOEXCEPT ;
    _Sp_locker(const void*, const void*) CXX14_DETAIL_NOEXCEPT ;
    ~_Sp_locker();

  private:
    // GCC 6.4：`_Sp_locker(const _Sp_locker&) = delete;
    //            _Sp_locker& operator=(const _Sp_locker&) = delete;`
    // C++98 以「private 声明 + 不定义」等价封印（1.1.3 修复：此前误留在 public
    // 段，拷贝在语法层可调用、失败推迟到链接期，违反 =delete 的编译期拒绝）。
    _Sp_locker(const _Sp_locker&);
    _Sp_locker& operator=(const _Sp_locker&);

    unsigned char _M_key1;
    unsigned char _M_key2;
};

// GCC 把 _Sp_locker 的实现放在库的 .cc 里（bits/concurrence.h 的 __mutex 池）；
// 本移植是头文件实现：按对象地址取 cxx14 自旋锁池中的一把，双对象时按锁地址
// 定序加锁（避免死锁），析构时逆序解锁。
inline
_Sp_locker::_Sp_locker(const void* __p) CXX14_DETAIL_NOEXCEPT
{
  _M_key1 = _Sp_lock_pool_impl::_Sp_key(__p);
  _M_key2 = _M_key1;
  _Sp_lock_pool_impl::_Sp_lock(_M_key1).lock();
}

inline
_Sp_locker::_Sp_locker(const void* __p, const void* __q) CXX14_DETAIL_NOEXCEPT
{
  _M_key1 = _Sp_lock_pool_impl::_Sp_key(__p);
  _M_key2 = _Sp_lock_pool_impl::_Sp_key(__q);
  if (_M_key1 == _M_key2)
    {
      _Sp_lock_pool_impl::_Sp_lock(_M_key1).lock();
    }
  else
    {
      if (&_Sp_lock_pool_impl::_Sp_lock(_M_key1)
	  < &_Sp_lock_pool_impl::_Sp_lock(_M_key2))
	{
	  _Sp_lock_pool_impl::_Sp_lock(_M_key1).lock();
	  _Sp_lock_pool_impl::_Sp_lock(_M_key2).lock();
	}
      else
	{
	  unsigned char __tmp = _M_key1;
	  _M_key1 = _M_key2;
	  _M_key2 = __tmp;
	  _Sp_lock_pool_impl::_Sp_lock(_M_key1).lock();
	  _Sp_lock_pool_impl::_Sp_lock(_M_key2).lock();
	}
    }
}

inline
_Sp_locker::~_Sp_locker()
{
  if (_M_key1 != _M_key2)
    {
      _Sp_lock_pool_impl::_Sp_lock(_M_key2).unlock();
      _Sp_lock_pool_impl::_Sp_lock(_M_key1).unlock();
    }
  else
    _Sp_lock_pool_impl::_Sp_lock(_M_key1).unlock();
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
      return false;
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

} // namespace

// GCC 原文的相邻 `>>` 在 C++98 必须写成 `> >`；正文用 `> >` 与 typedef 改写
// （原文见 third_party/gcc-6.4 参考树）。


#endif // CXX14_SHARED_PTR_ATOMIC_H
