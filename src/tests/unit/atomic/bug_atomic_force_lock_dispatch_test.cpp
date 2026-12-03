// 回归测试：BUG-atomic-005（FORCE_LOCK/FORCE_SYNC 必须接管 atomic<T*> 与
// atomic_flag；原实现只接管整型，指针/flag 仍走 __atomic_* 内建 → 三后端矩阵
// 假覆盖，且 FORCE_LOCK 下 atomic<T*>::is_lock_free() 报 false 但操作无锁）。
//
// 修复后：指针 load/store/exchange/CAS 经 selected_backend 分派，fetch_* 由
// atomic_pointer_ops 按后端选择（atomic/msvc=内建、sync/lock=CAS 循环）；
// atomic_flag 由 detail::atomic_flag_{test_and_set,clear}_impl 按后端分派。
// 本文件直接验证两个非默认后端分派器的语义；强制后端构建另有断言。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>

namespace
{

TEST(BugAtomicForceLockDispatch, lock_pointer_dispatcher)
{
  static int arr[16];
  int i;
  for (i = 0; i < 16; ++i)
    arr[i] = i;

  typedef cxx14::atomic_pointer_ops<
      int *, cxx14::detail::atomic_backend_lock> LockPtrOps;
  int *p = &arr[8];
  EXPECT_TRUE(LockPtrOps::fetch_add(&p, 3, 0) == &arr[8]);
  EXPECT_TRUE(p == &arr[11]);
  EXPECT_TRUE(LockPtrOps::fetch_sub(&p, 5, 0) == &arr[11]);
  EXPECT_TRUE(p == &arr[6]);
  EXPECT_TRUE(LockPtrOps::add_fetch(&p, 2, 0) == &arr[8]);
  EXPECT_TRUE(LockPtrOps::sub_fetch(&p, 2, 0) == &arr[6]);
  EXPECT_TRUE(p == &arr[6]);
}

/* MSVC 无 __sync_* 内建：CXX14_ATOMIC_USE_SYNC=0 时库不提供 sync 后端
   atomic_ops（N2 预验证实测 cl 19.51：直接实例化 sync 分派器是 C2027
   “使用了未定义类型 atomic_ops<1,P>”）。sync 后端矩阵只在 GCC/Clang 上编译，
   MSVC 侧跳过该分派器测试；lock 分派器与 flag/强制后端一致性测试全平台保留。 */
#if CXX14_ATOMIC_USE_SYNC
TEST(BugAtomicForceLockDispatch, sync_pointer_dispatcher)
{
  static int arr[16];
  int i;
  for (i = 0; i < 16; ++i)
    arr[i] = i;

  typedef cxx14::atomic_pointer_ops<
      int *, cxx14::detail::atomic_backend_sync> SyncPtrOps;
  int *p = &arr[8];
  EXPECT_TRUE(SyncPtrOps::fetch_add(&p, 3, 0) == &arr[8]);
  EXPECT_TRUE(p == &arr[11]);
  EXPECT_TRUE(SyncPtrOps::fetch_sub(&p, 5, 0) == &arr[11]);
  EXPECT_TRUE(p == &arr[6]);
  EXPECT_TRUE(SyncPtrOps::add_fetch(&p, 2, 0) == &arr[8]);
  EXPECT_TRUE(p == &arr[8]);
}

#endif // CXX14_ATOMIC_USE_SYNC

TEST(BugAtomicForceLockDispatch, flag_api_intact)
{
  cxx14::atomic_flag f;
  f.clear();
  EXPECT_FALSE(f.test_and_set());
  EXPECT_TRUE(f.test_and_set());
  f.clear();
  EXPECT_FALSE(f.test_and_set());
  f.clear();
}

// 强制后端构建（CI 的三后端矩阵）下，指针 is_lock_free 必须与实现一致：
// FORCE_LOCK → false（锁池）；否则指针宽度内恒 true。
TEST(BugAtomicForceLockDispatch, forced_backend_consistency)
{
  cxx14::atomic<int *> p(0);
#if defined(CXX14_FORCE_LOCK_BACKEND)
  EXPECT_FALSE(p.is_lock_free());
#else
  EXPECT_TRUE(p.is_lock_free());
#endif
}

} // namespace
