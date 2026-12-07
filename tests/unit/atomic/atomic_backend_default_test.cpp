// ===========================================================================
// atomic_backend_default_test.cpp —— 默认（__atomic_*）后端一致性
// 与 sync/lock 两个强制后端 TU 展开同一张断言矩阵 ⇒ 三后端语义一致。
// ===========================================================================
#include <cxx14/atomic/atomic.hpp>

#include "atomic_backend_matrix.hpp"

ATOMIC_BACKEND_MATRIX(AtomicDefaultBackend)

/* 后端强制生效哨兵（可执行 TU 自身断言；主矩阵由共享宏展开）：
 * 默认后端的 is_lock_free 与宏同源（A9），不假设具体取值。 */
TEST(AtomicDefaultBackend, BackendContractSentinel)
{
	cxx14::atomic<int> a(0);
	EXPECT_EQ((a.is_lock_free() ? 1 : 0),
	          (cxx14::atomic_is_lock_free(&a) ? 1 : 0));
	EXPECT_EQ(0, a.load());
}
/* task-143：MSVC 的原子后端是 _Interlocked*（既无 __atomic_* 也无 __sync_*）。
 * force-sync 三个 TU 在 MSVC 上不注册（见 cxx14_add_gtest_test 的 POSIX 专属
 * 门控），这里对 MSVC 的 _Interlocked* 后端做**等价覆盖**（不强制 sync）：
 * 与矩阵同源的 lock-free 契约 + load/store/CAS 语义；同时锁定“默认后端在
 * MSVC 上就是 _Interlocked* 后端”这一事实（atomic_backend.hpp 选择规则）。
 * 非 MSVC 上不编译（默认后端由 __atomic_* 覆盖，矩阵已断言）。 */
#if defined(_MSC_VER)
TEST(AtomicDefaultBackend, MsvcInterlockedBackendContract)
{
  /* 选择规则说明：MSVC 既无 __atomic_ 内建也无 __sync_ 内建，默认后端必须是
   * _Interlocked*。注意不能用 __ATOMIC_* 宏判后端——MSVC 19.5x 的 <atomic> 也
   * 定义 __ATOMIC_SEQ_CST 等 C11 常量宏（不代表内建可用）；后端选择由
   * atomic_backend.hpp 按编译器身份完成。下面的语义断言即 _Interlocked* 覆盖。 */

  cxx14::atomic<int> __i(0);
  EXPECT_TRUE(__i.is_lock_free());
  EXPECT_TRUE(cxx14::atomic_is_lock_free(&__i));
  EXPECT_EQ(0, __i.load());
  __i.store(7);
  EXPECT_EQ(7, __i.load());

  int __expected = 7;
  EXPECT_TRUE(__i.compare_exchange_strong(__expected, 9));
  EXPECT_EQ(9, __i.load());
  EXPECT_EQ(7, __expected); /* CAS 成功时 expected 保持原值 */

  __expected = 5;
  EXPECT_FALSE(__i.compare_exchange_strong(__expected, 11));
  EXPECT_EQ(9, __i.load());
  EXPECT_EQ(9, __expected); /* CAS 失败时 expected 写入当前值 */

  EXPECT_EQ(10, __i.fetch_add(1) + 1);
  EXPECT_EQ(10, __i.load());
}

#endif /* _MSC_VER */

/* task-17（P1-2 修复回归）：无 486+ RMW 的目标（`-march=i386` 等）上，
 * `__sync_*` 不能内联、只能生成 libatomic 调用；本库 header-only 不链接
 * libatomic，故 SYNC 后端必须降级锁池（不产生 libatomic 引用 = 本 TU 能
 * 链接成功本身即回归断言）。仅在该目标且未显式 force 其它后端时编译。 */
#if (defined(__GNUC__) || defined(__clang__)) \
    && !defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) \
    && !defined(CXX14_FORCE_LOCK_BACKEND) \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
TEST(AtomicDefaultBackend, No486SyncDowngradeSemantics)
{
	/* 无 486+ RMW（-march=i386 等）：__sync_* 无法内联，任何"选 SYNC"的
	 * 路径（默认后端=SYNC 的老编译器，或 -DCXX14_FORCE_SYNC_BACKEND）都必须
	 * 降级锁池（B7）——本 TU 能链接成功本身即"不产生 libatomic 引用"的证据。
	 * 默认 __atomic_* 后端（GCC>=4.7）也会把无 RMW 宽度降级锁池，故
	 * is_lock_free() 恒 false；宏取编译器权威值（i386 可能=1，见 B3）。 */
	EXPECT_EQ(0, CXX14_ATOMIC_SYNC_ACTIVE);
	cxx14::atomic<int> __i(0);
	EXPECT_FALSE(__i.is_lock_free());
	EXPECT_EQ(0, __i.fetch_add(5));
	EXPECT_EQ(5, __i.load());
	EXPECT_EQ(5, __i.exchange(7));
	cxx14::atomic<void *> __p(0);
	void *__expected_ptr = 0;
	EXPECT_TRUE(__p.compare_exchange_strong(__expected_ptr, (void *)&__i));
	EXPECT_FALSE(__p.is_lock_free());
}

#endif /* 无 486+ RMW 目标：SYNC 降级锁池 */
