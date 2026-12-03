// 回归测试：BUG-atomic-001（有符号整型原子 ++/--/+=/-= 的 signed overflow UB）。
//
// 修复前：
//   * 默认 builtin / FORCE_SYNC 后端：operator++/--/+=/-= 在 atomic.hpp
//     "fetch_* + 1/-1" 的 C++ 层有符号加法处触发 UB（UBSan 报 signed integer
//     overflow），与后端无关；
//   * FORCE_LOCK 后端：锁池 fetch_add/fetch_sub 内部 old + value 亦 UB。
// 修复后：三后端均经 add_fetch/sub_fetch 原语（__atomic_add_fetch /
// __sync_*_and_fetch / 无符号回绕），结果与 C++14 [atomics] 的二补回绕一致、
// 无 UB。本文件同时直接验证锁后端与 sync 后端的原语（不依赖强制后端构建）。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>
#include <climits>

#if defined(_MSC_VER)
typedef __int64 ll;
#else
__extension__ typedef long long ll;
#endif

namespace
{

// 1) 默认（builtin）后端：INT_MAX/MIN 边界的前置/后置/复合赋值回绕
TEST(BugAtomicOverflowWrap, boundary_wrap_default_backend)
{
  {
    cxx14::atomic<int> a(INT_MAX);
    EXPECT_TRUE(++a == INT_MIN);
    EXPECT_TRUE(a.load() == INT_MIN);
    EXPECT_TRUE(--a == INT_MAX);
  }
  {
    cxx14::atomic<int> a(INT_MAX - 2);
    EXPECT_TRUE((a += 10) == INT_MIN + 7);
    EXPECT_TRUE((a -= 10) == INT_MAX - 2);
  }
  {
    cxx14::atomic<int> a(INT_MAX);
    EXPECT_TRUE(a++ == INT_MAX);
    EXPECT_TRUE(a.load() == INT_MIN);
  }
  {
    cxx14::atomic<int> a(INT_MIN);
    EXPECT_TRUE(a-- == INT_MIN);
    EXPECT_TRUE(a.load() == INT_MAX);
    EXPECT_TRUE(a.fetch_add(1) == INT_MAX);
    EXPECT_TRUE(a.load() == INT_MIN);
    EXPECT_TRUE(a.fetch_sub(1) == INT_MIN);
    EXPECT_TRUE(a.load() == INT_MAX);
  }
  {
    cxx14::atomic<long> a(LONG_MAX);
    EXPECT_TRUE(++a == LONG_MIN);
    cxx14::atomic<ll> b((ll)LONG_MAX);
    /* N9（六机预验证 win11 实测）：Windows 是 LLP64，long 为 32 位而
       long long 为 64 位，`(ll)LONG_MAX + 1` 等于 2^31 而不是 `(ll)LONG_MIN`
       （后者是 -2^31），原断言在 LLP64 上必失败。按数据模型分派：
       LP64（long == long long 宽度）→ 回绕到 (ll)LONG_MIN；
       LLP64（long 32 位）→ +1 得到 2^31（无溢出）。 */
#if defined(_WIN32)
    EXPECT_TRUE(++b == ((ll)LONG_MAX + 1));
#else
    EXPECT_TRUE(++b == (ll)LONG_MIN);
#endif
  }
}

// 2) 锁池后端原语：直接实例化 atomic_ops<lock>（普通构建下不选中，但仍需正确）
TEST(BugAtomicOverflowWrap, lock_backend_primitives)
{
  typedef cxx14::detail::atomic_ops<
      cxx14::detail::atomic_backend_lock, int> LockOps;
  {
    int v = INT_MAX;
    EXPECT_TRUE(LockOps::add_fetch(&v, 1) == INT_MIN);
    EXPECT_TRUE(v == INT_MIN);
    EXPECT_TRUE(LockOps::sub_fetch(&v, 1) == INT_MAX);
    EXPECT_TRUE(LockOps::fetch_add(&v, 1) == INT_MAX);
    EXPECT_TRUE(v == INT_MIN);
    EXPECT_TRUE(LockOps::fetch_sub(&v, 1) == INT_MIN);
    EXPECT_TRUE(v == INT_MAX);
  }
  {
    // 窄整型回绕（锁后端无符号回绕辅助函数）
    typedef cxx14::detail::atomic_ops<
        cxx14::detail::atomic_backend_lock, signed char> LockOps8;
    signed char v = static_cast<signed char>(127);
    EXPECT_TRUE(LockOps8::add_fetch(&v, static_cast<signed char>(1))
                == static_cast<signed char>(-128));
  }
}

// 3) __sync_* 后端原语（无内建编译器 / FORCE_SYNC 后端同一实现）
#if CXX14_ATOMIC_USE_SYNC
TEST(BugAtomicOverflowWrap, sync_backend_primitives)
{
  typedef cxx14::detail::atomic_ops<
      cxx14::detail::atomic_backend_sync, int> SyncOps;
  int v = INT_MAX;
  EXPECT_TRUE(SyncOps::add_fetch(&v, 1) == INT_MIN);
  EXPECT_TRUE(SyncOps::sub_fetch(&v, 1) == INT_MAX);
  EXPECT_TRUE(SyncOps::fetch_add(&v, 1) == INT_MAX);
  EXPECT_TRUE(v == INT_MIN);
  EXPECT_TRUE(SyncOps::load(&v) == INT_MIN);
  SyncOps::store(&v, 7);
  EXPECT_TRUE(SyncOps::load(&v) == 7);
}
#endif

} // namespace
