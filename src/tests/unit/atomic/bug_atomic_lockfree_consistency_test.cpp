// 回归测试：BUG-atomic-002（ATOMIC_*_LOCK_FREE 宏与 is_lock_free() 必须一致）。
//
// 修复前（-m32/i686）：atomic<long long> 被 selected_backend 强制降级锁池，
// is_lock_free()==false，而 ATOMIC_LLONG_LOCK_FREE 仍取编译器权威值 2（恒无锁）
// → 宏与运行期自相矛盾，且与 std::atomic 差分（std 在 i686 为 true）。
// 修复后：编译器判定恒无锁的宽度改走 __atomic_* 内建，宏 2 ⇔ is_lock_free()
// true；判定不能恒无锁的宽度仍降级锁池，此时宏为 0/1。本测试在 -m32 与
// x86-64 两种目标下都检查该不变式（-m32 是本次缺陷的直接回归点）。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>

#if defined(_MSC_VER)
typedef __int64 ll;
#else
__extension__ typedef long long ll;
#endif

namespace
{

template <typename A, typename MacroCheck>
void expect_consistent(const A &a, int macro_value, MacroCheck)
{
  // 标准 [atomics.lockfree]：2 = 恒无锁，0 = 永不无锁，1 = 有时无锁。
  if (macro_value == 2)
    EXPECT_TRUE(a.is_lock_free());
  else if (macro_value == 0)
    EXPECT_FALSE(a.is_lock_free());
  // 1：运行期两种都可能。
}

TEST(BugAtomicLockfreeConsistency, macros_match_runtime)
{
  cxx14::atomic<bool> b(true);
  cxx14::atomic<char> c(0);
  cxx14::atomic<short> s(0);
  cxx14::atomic<int> i(0);
  cxx14::atomic<long> l(0);
  cxx14::atomic<ll> llv(0);
  cxx14::atomic<void *> p(0);

  expect_consistent(b, ATOMIC_BOOL_LOCK_FREE, 0);
  expect_consistent(c, ATOMIC_CHAR_LOCK_FREE, 0);
  expect_consistent(s, ATOMIC_SHORT_LOCK_FREE, 0);
  expect_consistent(i, ATOMIC_INT_LOCK_FREE, 0);
  expect_consistent(l, ATOMIC_LONG_LOCK_FREE, 0);
  expect_consistent(llv, ATOMIC_LLONG_LOCK_FREE, 0);
  expect_consistent(p, ATOMIC_POINTER_LOCK_FREE, 0);

  // 自由函数同一口径
  EXPECT_TRUE(cxx14::atomic_is_lock_free(&i) == i.is_lock_free());
}

TEST(BugAtomicLockfreeConsistency, llong_macro_vs_runtime)
{
  cxx14::atomic<ll> llv(0);
  const bool lf = llv.is_lock_free();
  if (ATOMIC_LLONG_LOCK_FREE == 2)
    EXPECT_TRUE(lf);
  if (ATOMIC_LLONG_LOCK_FREE == 0)
    EXPECT_FALSE(lf);
}

} // namespace
