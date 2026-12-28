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

#ifndef CXX14_SHARED_PTR_ATOMIC_H
#define CXX14_SHARED_PTR_ATOMIC_H 1

#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include "shared_ptr.hpp"

namespace cxx14
{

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
}

  struct _Sp_locker
  {
    explicit
    _Sp_locker(const void*) CXX14_DETAIL_NOEXCEPT ;
    _Sp_locker(const void*, const void*) CXX14_DETAIL_NOEXCEPT ;
    ~_Sp_locker();

  private:
    _Sp_locker(const _Sp_locker&);
    _Sp_locker& operator=(const _Sp_locker&);

    unsigned char _M_key1;
    unsigned char _M_key2;
};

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

  template<typename _Tp, _Lock_policy _Lp>
    inline bool
    atomic_is_lock_free(const __shared_ptr<_Tp, _Lp>* __p)
    {
      (void)__p;
      return false;
    }

  template<typename _Tp>
    inline bool
    atomic_is_lock_free(const shared_ptr<_Tp>* __p)
    { return atomic_is_lock_free<_Tp, __default_lock_policy>(__p); }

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

  template<typename _Tp>
    inline void
    atomic_store(shared_ptr<_Tp>* __p, shared_ptr<_Tp> __r)
    {
      _Sp_locker __lock(__p);
      __p->swap(__r);
    }

  template<typename _Tp, _Lock_policy _Lp>
    inline void
    atomic_store(__shared_ptr<_Tp, _Lp>* __p, __shared_ptr<_Tp, _Lp> __r)
    {
      _Sp_locker __lock(__p);
      __p->swap(__r);
    }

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

  template<typename _Tp>
    bool
    atomic_compare_exchange_strong(shared_ptr<_Tp>* __p,
                                   shared_ptr<_Tp>* __v,
                                   shared_ptr<_Tp> __w)
    {
      shared_ptr<_Tp> __x;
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
      __shared_ptr<_Tp, _Lp> __x;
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

}

#endif
