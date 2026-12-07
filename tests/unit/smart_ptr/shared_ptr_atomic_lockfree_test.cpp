// ===========================================================================
// shared_ptr_atomic_lockfree_test.cpp
//
// cxx14::atomic_is_lock_free 的**显式回归锁定**（第三轮 B 类补测，task-201）。
//
// 语义依据（C++14 [util.smartptr.shared.atomic] / GCC 6.4 libstdc++ 实现）：
// 本库 shared_ptr 原子自由函数用 _Sp_locker 在对象地址上取**锁池自旋锁**串行化
// 临界区（单一 seq_cst；见 shared_ptr_atomic.hpp 文件头），因此对 shared_ptr 的
// 原子访问**不是 lock-free**：`atomic_is_lock_free(const shared_ptr<T>*)` 与
// `atomic_is_lock_free(const __shared_ptr<T,_Lp>*)` 两个重载都必须返回 false
// （与 GCC 同口径）。
//
// 该断言同时锁定实现细节：shared_ptr_atomic.hpp 的 gthread 分支返回
// `CXX14_PLATFORM_THREAD_ACTIVE_P() == 0`（非限定查找绑定 ext_shim.hpp 的
// cxx14::CXX14_PLATFORM_THREAD_ACTIVE_P()，其返回 1）。若把该函数改成返回 0
// （Wave-2 变异 r006），atomic_is_lock_free 会错误地变成 true —— 本 TU 必须变红。
//
// 黑盒：只 include 模块聚合头 <cxx14/smart_ptr/smart_ptr.hpp>。
// ===========================================================================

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
