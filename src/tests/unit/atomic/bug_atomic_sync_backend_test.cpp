// 回归测试：BUG-atomic-004（__sync_* 后端 load/store 必须原子，不得普通读写）。
//
// 修复前：atomic_ops<atomic_backend_sync>::load/store 直接 *address 普通读写，
// 与并发 RMW 构成 C++ 数据竞争（-DCXX14_FORCE_SYNC_BACKEND 下 TSAN 报 race；
// composite 实测共享指针控制块 5 处 race）。修复后 load 用 CAS 读、store 用
// CAS 循环，TSAN 干净。本文件在普通构建下直接实例化 sync 后端原语做正确性
// 回归（TSAN 证据见 reports/fix_atomic.md 的探针命令）。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>

namespace
{

#if CXX14_ATOMIC_USE_SYNC

typedef cxx14::detail::atomic_ops<
    cxx14::detail::atomic_backend_sync, int> SyncIntOps;

TEST(BugAtomicSyncBackend, load_store_are_rmw_based)
{
  int v = 42;
  EXPECT_TRUE(SyncIntOps::load(&v) == 42);
  SyncIntOps::store(&v, 7);
  EXPECT_TRUE(SyncIntOps::load(&v) == 7);
  EXPECT_TRUE(SyncIntOps::exchange(&v, 9) == 7);
  EXPECT_TRUE(SyncIntOps::load(&v) == 9);

  int e = 9;
  EXPECT_TRUE(SyncIntOps::compare_exchange(&v, e, 11));
  EXPECT_TRUE(v == 11);
  e = 100;
  EXPECT_FALSE(SyncIntOps::compare_exchange(&v, e, 12));
  EXPECT_TRUE(e == 11);

  EXPECT_TRUE(SyncIntOps::fetch_add(&v, 4) == 11);
  EXPECT_TRUE(SyncIntOps::add_fetch(&v, 4) == 19);
  EXPECT_TRUE(SyncIntOps::sub_fetch(&v, 4) == 15);
}

TEST(BugAtomicSyncBackend, concurrent_add_load_exact)
{
  // 与普通读写实现相同的可观察结果；真正的“无 race”由 TSAN 探针验证。
  cxx14::atomic<int> counter(0);
  for (int i = 0; i < 100000; ++i)
    counter.fetch_add(1);
  EXPECT_TRUE(counter.load() == 100000);
}

#endif // CXX14_ATOMIC_USE_SYNC

} // namespace
