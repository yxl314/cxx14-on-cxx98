// ===========================================================================
// tests/unit/atomic/atomic_raw_sync_fallback_test.cpp
//
// 契约簇：无 __atomic_* 能力时的**原始 __sync_* 回退路径**（平台后端分支）。
// 补强 hunt2 变异真空洞：atomic sync 后端锁 `TEST_AND_SET(...) == 0`、
// `#else` 锁无锁判据等平台分支在默认构建（有 __atomic_*）下不参与编译，
// 以「构建方显式覆盖能力宏」的标准方式强制编译并验证（后端头注释：
// CXX14_HAS_* 允许构建方覆盖）。
//
// 编译配置：CXX14_HAS_ATOMIC_BUILTINS=0 / CXX14_HAS_SYNC_BUILTINS=1 /
// CXX14_FORCE_SYNC_BACKEND=1 ⇒ spinlock::lock/try_lock、atomic_flag 的
// __sync_* 分支、lock_free_check 的 #else 分支全部参与编译。
// ===========================================================================
/* task-143（六机验收 win11 阻塞）：本 TU 是 POSIX/__sync_* 专属的后端一致性用例。
 * MSVC（cl.exe）没有 __sync_* 内建，atomic_backend.hpp 在 CXX14_FORCE_SYNC_BACKEND
 * 下是文档化的 #error（“目标编译器没有 __sync_* 内建”）——因此该 TU 必须平台门控：
 *   * GCC/Clang：照常编译并真实执行（强制 sync 后端回归）；
 *   * MSVC：整个 TU 编译为空（CMake 侧同时不注册该测试，见 cxx14_add_gtest_test
 *     的 POSIX 专属门控）；MSVC 的 _Interlocked* 后端等价覆盖见
 *     atomic_backend_default_test.cpp 的 MsvcInterlockedBackendContract。
 * 这样 tools/msvc/run_one.bat 单 TU 编译也不再被 #error 打断。 */
#if (defined(__GNUC__) || defined(__clang__)) \
    && defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) \
    && !defined(CXX14_FORCE_LOCK_BACKEND) \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
#define CXX14_HAS_ATOMIC_BUILTINS 0
#define CXX14_HAS_SYNC_BUILTINS 1
#define CXX14_FORCE_SYNC_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>

#include <climits>

TEST(AtomicRawSyncFallback, SpinlockTryLockLockContract)
{
  cxx14::spinlock __s;
  // __sync_lock_test_and_set 返回旧值：0 ⇒ 成功；1 ⇒ 已被占用。
  EXPECT_TRUE(__s.try_lock());
  EXPECT_FALSE(__s.try_lock());
  __s.unlock();
  EXPECT_TRUE(__s.try_lock());
  EXPECT_FALSE(__s.try_lock());
  __s.unlock();

  // lock()/unlock() 的忙等分支：已持有→释放→再持有
  __s.lock();
  __s.unlock();
  __s.lock();
  __s.unlock();

  {
    cxx14::CXX14_ATOMIC_LOCK_GUARD<cxx14::spinlock> __g(__s);
    EXPECT_FALSE(__s.try_lock());
  }
  EXPECT_TRUE(__s.try_lock());
  __s.unlock();
}

TEST(AtomicRawSyncFallback, AtomicFlagSyncBranch)
{
  cxx14::atomic_flag __f;
  __f.clear();
  EXPECT_FALSE(__f.test_and_set());
  EXPECT_TRUE(__f.test_and_set());
  __f.clear();
  EXPECT_FALSE(__f.test_and_set());
  __f.clear();

  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&__f));
  EXPECT_TRUE(cxx14::atomic_flag_test_and_set(&__f));
  cxx14::atomic_flag_clear(&__f);
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&__f));
  cxx14::atomic_flag_clear(&__f);
}

TEST(AtomicRawSyncFallback, BackendIsSyncAndConsistent)
{
  // FORCE_SYNC + 无 __atomic_*：不宽于指针的整型恒无锁；宏值按能力宏分档（A 类测试假设，
  // 非库缺陷）：
  //   * 编译器提供 __GCC_ATOMIC_*_LOCK_FREE（GCC >= 4.7 / Clang）→ 平台头照抄权威值，
  //     本机 x86-64 为 2（恒无锁），保持强断言；
  //   * 老 GCC（4.4/4.6）无这组宏 → atomic_backend.hpp 按 __sync_* 可用性给保守值
  //     CXX14_ATOMIC_FALLBACK_LOCK_FREE（本 TU 强制 CXX14_HAS_SYNC_BUILTINS=1 ⇒ 1），
  //     设计上"运行期以 is_lock_free() 为准"，不得硬断言 2。
  cxx14::atomic<int> __i(0);
  EXPECT_TRUE(__i.is_lock_free());
  EXPECT_TRUE(cxx14::atomic_is_lock_free(&__i));
#if defined(__GCC_ATOMIC_INT_LOCK_FREE) && defined(__GCC_ATOMIC_POINTER_LOCK_FREE)
  EXPECT_EQ(2, ATOMIC_INT_LOCK_FREE);
  EXPECT_EQ(2, ATOMIC_POINTER_LOCK_FREE);
#else
  EXPECT_GE(ATOMIC_INT_LOCK_FREE, 1);
  EXPECT_GE(ATOMIC_POINTER_LOCK_FREE, 1);
  EXPECT_EQ(CXX14_ATOMIC_FALLBACK_LOCK_FREE, ATOMIC_INT_LOCK_FREE);
  EXPECT_EQ(CXX14_ATOMIC_FALLBACK_LOCK_FREE, ATOMIC_POINTER_LOCK_FREE);
#endif

  cxx14::atomic<int *> __p(0);
  EXPECT_TRUE(__p.is_lock_free());
}

TEST(AtomicRawSyncFallback, BasicOpsViaRawSync)
{
  cxx14::atomic<int> __a(5);
  EXPECT_EQ(5, __a.load());
  __a.store(7);
  EXPECT_EQ(7, __a.load());
  EXPECT_EQ(7, __a.exchange(9));
  EXPECT_EQ(9, __a.load());

  int __e = 9;
  EXPECT_TRUE(__a.compare_exchange_strong(__e, 11));
  EXPECT_EQ(11, __a.load());
  __e = 9;
  EXPECT_FALSE(__a.compare_exchange_weak(__e, 13));
  EXPECT_EQ(11, __e); // 失败回写当前值

  cxx14::atomic<int> __w(INT_MAX);
  int __r = ++__w; // 保留返回值：回绕必须无 UB
  EXPECT_EQ(INT_MIN, __r);
  EXPECT_EQ(INT_MIN, __w.load());
  __w.store(INT_MIN);
  __r = __w--;
  EXPECT_EQ(INT_MIN, __r);
  EXPECT_EQ(INT_MAX, __w.load());
}

TEST(AtomicRawSyncFallback, PointerOpsViaRawSync)
{
  int __arr[8];
  cxx14::atomic<int *> __p(&__arr[0]);
  EXPECT_TRUE(__p.fetch_add(2) == &__arr[0]);
  EXPECT_TRUE(__p.load() == &__arr[2]);
  EXPECT_TRUE(__p.fetch_sub(1) == &__arr[2]);
  EXPECT_TRUE(__p.load() == &__arr[1]);
  ++__p;
  EXPECT_TRUE(__p.load() == &__arr[2]);
  __p += 3;
  EXPECT_TRUE(__p.load() == &__arr[5]);
  __p -= 4;
  EXPECT_TRUE(__p.load() == &__arr[1]);

  int *__expected = &__arr[3]; // 与当前值不同 ⇒ 失败并回写当前值
  EXPECT_FALSE(__p.compare_exchange_strong(__expected, &__arr[2]));
  EXPECT_TRUE(__expected == &__arr[1]);
  int *__expected2 = &__arr[1]; // 与当前值相同 ⇒ 成功
  EXPECT_TRUE(__p.compare_exchange_strong(__expected2, &__arr[2]));
  EXPECT_TRUE(__p.load() == &__arr[2]);
}

TEST(AtomicRawSyncFallback, RawShimDirectContract)
{
  // 平台回退原语 `CXX14_ATOMIC_RAW_TEST_AND_SET/CLEAR` 的 sync 分支直测：
  // 返回值必须是**旧值**（0 ⇒ 未置位；1 ⇒ 已置位），CLEAR 后回到 0。
  unsigned char __f = 0;
  EXPECT_FALSE(cxx14::CXX14_ATOMIC_RAW_TEST_AND_SET(&__f, 0));
  EXPECT_EQ(1, static_cast<int>(__f));
  EXPECT_TRUE(cxx14::CXX14_ATOMIC_RAW_TEST_AND_SET(&__f, 0));
  EXPECT_EQ(1, static_cast<int>(__f));
  cxx14::CXX14_ATOMIC_RAW_CLEAR(&__f, 0);
  EXPECT_EQ(0, static_cast<int>(__f));
  EXPECT_FALSE(cxx14::CXX14_ATOMIC_RAW_TEST_AND_SET(&__f, 0));
}

#endif /* __GNUC__ || __clang__ */
