// cxx14::atomic_is_lock_free 的显式回归锁定（B 类补测）。shared_ptr 原子自由
// 函数用 _Sp_locker 在对象地址上取锁池自旋锁串行化临界区（单一 seq_cst），
// 故对 shared_ptr 的原子访问不是 lock-free：两个重载都必须返回 false（与 GCC
// 同口径）。黑盒：只 include 模块聚合头 <cxx14/smart_ptr/smart_ptr.hpp>。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

TEST(SmartPtrAtomicLockFree, SharedPtrOverloadReportsNotLockFree)
{
  cxx14::shared_ptr<int> sp(new int(1));
  /* 自旋锁串行化 → 非 lock-free */
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&sp));

  /* 常量语义：与对象内容/拷贝次数无关 */
  cxx14::shared_ptr<int> copy(sp);
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&copy));
  EXPECT_EQ(cxx14::atomic_is_lock_free(&sp),
            cxx14::atomic_is_lock_free(&copy));
}

TEST(SmartPtrAtomicLockFree, SharedPtrVoidOverloadReportsNotLockFree)
{
  cxx14::shared_ptr<void> sp(new int(2));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&sp));
}

TEST(SmartPtrAtomicLockFree, RawSharedPtrOverloadReportsNotLockFree)
{
  /* __shared_ptr 重载：atomic / mutex 两种锁策略实例化都必须 false（锁池串行化
   * 与 _Lp 无关，与 GCC 一致）。 */
  cxx14::__shared_ptr<int, cxx14::_S_atomic> ap(new int(3));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&ap));

  cxx14::__shared_ptr<int, cxx14::_S_mutex> mp(new int(4));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&mp));
}
