#ifndef _CXX14_SHARED_PTR_ATOMIC_HPP
#define _CXX14_SHARED_PTR_ATOMIC_HPP 1

// ===========================================================================
// cxx14/shared_ptr_atomic.hpp —— shared_ptr 的原子访问自由函数（纯 C++98 版）
//
// 改造自 GCC 6.4 libstdc++ 的 bits/shared_ptr_atomic.h（334 行 C++14 源码）。
// 保留 GCC 的设计：atomic_load/store/exchange/compare_exchange_{strong,weak}
// 以及 _explicit 变体，内部统一用 _Sp_locker（按对象地址取锁，双对象时按锁
// 地址定序，避免死锁）串行化。
//
// C++11 -> C++98 替换：
//   * memory_order 用 cxx14::memory_order（atomic.hpp）；本实现是“锁 + 全序”
//     语义，故任何记忆序实参都按 seq_cst 处理（GCC 原版同样忽略记忆序，
//     只把参数当占位，注释见各函数）；
//   * GCC 的 _Sp_locker 用 __gnu_cxx::__mutex（17 把全局互斥量 + key）；
//     本移植改用 atomic.hpp 的 detail::atomic_lock_pool（64 把自旋锁的池），
//     按地址散列，双指针时按“锁在池中的地址”排序加锁；
//   * `_Sp_locker __lock{__p}` 的列表初始化改成小括号；
//   * std::move(*__p) 等“移动赋值”改成等价 swap（C++98 tag/rvalue 不适用于
//     这种“把 shared_ptr 清空并交出计数”的场景，swap 语义完全一致）。
//
// 语义说明：
//   * atomic_* 自由函数不是“对 shared_ptr 对象本身的原子类型”，而是“以
//     指针为对象标识、对 *__p 做互斥读写”；与 GCC 一样，调用方必须保证
//     没有任何非原子访问与这些函数并发。
//   * atomic_is_lock_free 恒返回 false：本实现用自旋锁串行化，不是无锁实现。
// ===========================================================================

#include "shared_ptr.hpp"

namespace cxx14
{

/**
 * @addtogroup pointer_abstractions
 * @{
 */

// 按对象地址选择锁池里的一把自旋锁。
inline spinlock&
__sp_select_lock(const void* __p)
{
  return detail::atomic_lock_pool::select(__p);
}

struct _Sp_locker
{
  _Sp_locker(const _Sp_locker&);
  _Sp_locker& operator=(const _Sp_locker&);

  explicit
  _Sp_locker(const void* __p)
  : _M_lock1(&__sp_select_lock(__p)), _M_lock2(0)
  {
    _M_lock1->lock();
  }

  _Sp_locker(const void* __p, const void* __q)
  : _M_lock1(0), _M_lock2(0)
  {
    // 两个对象可能散列到同一把锁：只加一次；否则按锁地址定序，避免
    // “A 锁 p 再锁 q / B 锁 q 再锁 p”的死锁。
    spinlock* __a = &__sp_select_lock(__p);
    spinlock* __b = &__sp_select_lock(__q);
    if (__a == __b)
      {
        _M_lock1 = __a;
        _M_lock1->lock();
      }
    else if (__a < __b)
      {
        _M_lock1 = __a;
        _M_lock2 = __b;
        _M_lock1->lock();
        _M_lock2->lock();
      }
    else
      {
        _M_lock1 = __b;
        _M_lock2 = __a;
        _M_lock1->lock();
        _M_lock2->lock();
      }
  }

  ~_Sp_locker()
  {
    if (_M_lock2 != 0)
      _M_lock2->unlock();
    if (_M_lock1 != 0)
      _M_lock1->unlock();
  }

private:
  spinlock* _M_lock1;
  spinlock* _M_lock2;
};

/**
 *  @brief  Report whether shared_ptr atomic operations are lock-free.
 *  @param  __p A non-null pointer to a shared_ptr object.
 *  @return True if atomic access to @c *__p is lock-free, false otherwise.
 *  @{
 */
// GCC: return __gthread_active_p() == 0; 本实现用自旋锁串行化，恒为 false。
template<typename _Tp, _Lock_policy _Lp>
inline bool
atomic_is_lock_free(const __shared_ptr<_Tp, _Lp>*)
{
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
 *
 *  The memory order shall not be @c memory_order_release or
 *  @c memory_order_acq_rel.
 *  @{
 */
template<typename _Tp>
inline shared_ptr<_Tp>
atomic_load_explicit(const shared_ptr<_Tp>* __p, memory_order)
{
  _Sp_locker __lock(__p);
  return *__p;
}

template<typename _Tp>
inline shared_ptr<_Tp>
atomic_load(const shared_ptr<_Tp>* __p)
{ return atomic_load_explicit(__p, memory_order_seq_cst); }

template<typename _Tp, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
atomic_load_explicit(const __shared_ptr<_Tp, _Lp>* __p, memory_order)
{
  _Sp_locker __lock(__p);
  return *__p;
}

template<typename _Tp, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
atomic_load(const __shared_ptr<_Tp, _Lp>* __p)
{ return atomic_load_explicit(__p, memory_order_seq_cst); }
// @}

/**
 *  @brief  Atomic store for shared_ptr objects.
 *  @param  __p A non-null pointer to a shared_ptr object.
 *  @param  __r The value to store.
 *
 *  The memory order shall not be @c memory_order_acquire or
 *  @c memory_order_acq_rel.
 *  @{
 */
template<typename _Tp>
inline void
atomic_store_explicit(shared_ptr<_Tp>* __p, shared_ptr<_Tp> __r, memory_order)
{
  _Sp_locker __lock(__p);
  __p->swap(__r); // use swap so that **__p not destroyed while lock held
}

template<typename _Tp>
inline void
atomic_store(shared_ptr<_Tp>* __p, shared_ptr<_Tp> __r)
{ atomic_store_explicit(__p, __r, memory_order_seq_cst); }

template<typename _Tp, _Lock_policy _Lp>
inline void
atomic_store_explicit(__shared_ptr<_Tp, _Lp>* __p,
                      __shared_ptr<_Tp, _Lp> __r, memory_order)
{
  _Sp_locker __lock(__p);
  __p->swap(__r); // use swap so that **__p not destroyed while lock held
}

template<typename _Tp, _Lock_policy _Lp>
inline void
atomic_store(__shared_ptr<_Tp, _Lp>* __p, __shared_ptr<_Tp, _Lp> __r)
{ atomic_store_explicit(__p, __r, memory_order_seq_cst); }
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
atomic_exchange_explicit(shared_ptr<_Tp>* __p, shared_ptr<_Tp> __r,
                         memory_order)
{
  _Sp_locker __lock(__p);
  __p->swap(__r);
  return __r;
}

template<typename _Tp>
inline shared_ptr<_Tp>
atomic_exchange(shared_ptr<_Tp>* __p, shared_ptr<_Tp> __r)
{ return atomic_exchange_explicit(__p, __r, memory_order_seq_cst); }

template<typename _Tp, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
atomic_exchange_explicit(__shared_ptr<_Tp, _Lp>* __p,
                         __shared_ptr<_Tp, _Lp> __r, memory_order)
{
  _Sp_locker __lock(__p);
  __p->swap(__r);
  return __r;
}

template<typename _Tp, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
atomic_exchange(__shared_ptr<_Tp, _Lp>* __p, __shared_ptr<_Tp, _Lp> __r)
{ return atomic_exchange_explicit(__p, __r, memory_order_seq_cst); }
// @}

/**
 *  @brief  Atomic compare-and-swap for shared_ptr objects.
 *  @param  __p A non-null pointer to a shared_ptr object.
 *  @param  __v A non-null pointer to a shared_ptr object.
 *  @param  __w A non-null pointer to a shared_ptr object.
 *  @return True if @c *__p was equivalent to @c *__v, false otherwise.
 *
 *  The memory order for failure shall not be @c memory_order_release or
 *  @c memory_order_acq_rel, or stronger than the memory order for success.
 *  @{
 */
template<typename _Tp>
bool
atomic_compare_exchange_strong_explicit(shared_ptr<_Tp>* __p,
                                        shared_ptr<_Tp>* __v,
                                        shared_ptr<_Tp> __w,
                                        memory_order, memory_order)
{
  shared_ptr<_Tp> __x; // goes out of scope after __lock
  _Sp_locker __lock(__p, __v);
  owner_less<shared_ptr<_Tp> > __less;
  if (*__p == *__v && !__less(*__p, *__v) && !__less(*__v, *__p))
    {
      // GCC: __x = std::move(*__p); *__p = std::move(__w);
      __x.swap(*__p);
      __p->swap(__w);
      return true;
    }
  // GCC 的失败路径是“__x = std::move(*__v); *__v = *__p;”：
  // 先把旧 expected 移进 __x（锁释放后再析构），再把当前值**拷贝**回 *__v。
  // 注意这里不能写成 swap：失败时 *__p 必须保持不变。
  __x = *__v;
  *__v = *__p;
  return false;
}

template<typename _Tp>
inline bool
atomic_compare_exchange_strong(shared_ptr<_Tp>* __p, shared_ptr<_Tp>* __v,
                               shared_ptr<_Tp> __w)
{
  return atomic_compare_exchange_strong_explicit(__p, __v, __w,
      memory_order_seq_cst, memory_order_seq_cst);
}

template<typename _Tp>
inline bool
atomic_compare_exchange_weak_explicit(shared_ptr<_Tp>* __p,
                                      shared_ptr<_Tp>* __v,
                                      shared_ptr<_Tp> __w,
                                      memory_order __success,
                                      memory_order __failure)
{
  return atomic_compare_exchange_strong_explicit(__p, __v, __w,
      __success, __failure);
}

template<typename _Tp>
inline bool
atomic_compare_exchange_weak(shared_ptr<_Tp>* __p, shared_ptr<_Tp>* __v,
                             shared_ptr<_Tp> __w)
{
  return atomic_compare_exchange_weak_explicit(__p, __v, __w,
      memory_order_seq_cst, memory_order_seq_cst);
}

template<typename _Tp, _Lock_policy _Lp>
bool
atomic_compare_exchange_strong_explicit(__shared_ptr<_Tp, _Lp>* __p,
                                        __shared_ptr<_Tp, _Lp>* __v,
                                        __shared_ptr<_Tp, _Lp> __w,
                                        memory_order, memory_order)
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
  // GCC 的失败路径是“__x = std::move(*__v); *__v = *__p;”：
  // 先把旧 expected 移进 __x（锁释放后再析构），再把当前值**拷贝**回 *__v。
  // 注意这里不能写成 swap：失败时 *__p 必须保持不变。
  __x = *__v;
  *__v = *__p;
  return false;
}

template<typename _Tp, _Lock_policy _Lp>
inline bool
atomic_compare_exchange_strong(__shared_ptr<_Tp, _Lp>* __p,
                               __shared_ptr<_Tp, _Lp>* __v,
                               __shared_ptr<_Tp, _Lp> __w)
{
  return atomic_compare_exchange_strong_explicit(__p, __v, __w,
      memory_order_seq_cst, memory_order_seq_cst);
}

template<typename _Tp, _Lock_policy _Lp>
inline bool
atomic_compare_exchange_weak_explicit(__shared_ptr<_Tp, _Lp>* __p,
                                      __shared_ptr<_Tp, _Lp>* __v,
                                      __shared_ptr<_Tp, _Lp> __w,
                                      memory_order __success,
                                      memory_order __failure)
{
  return atomic_compare_exchange_strong_explicit(__p, __v, __w,
      __success, __failure);
}

template<typename _Tp, _Lock_policy _Lp>
inline bool
atomic_compare_exchange_weak(__shared_ptr<_Tp, _Lp>* __p,
                             __shared_ptr<_Tp, _Lp>* __v,
                             __shared_ptr<_Tp, _Lp> __w)
{
  return atomic_compare_exchange_weak_explicit(__p, __v, __w,
      memory_order_seq_cst, memory_order_seq_cst);
}
// @}

// @} group pointer_abstractions

} // namespace cxx14

#endif // _CXX14_SHARED_PTR_ATOMIC_HPP
