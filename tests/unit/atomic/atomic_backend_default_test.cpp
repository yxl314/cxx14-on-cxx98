// 默认（__atomic_*）后端一致性
// 与 sync/lock 两个强制后端 TU 展开同一张断言矩阵 ⇒ 三后端语义一致。
#include <cxx14/atomic/atomic.hpp>

#include "atomic_backend_matrix.hpp"

ATOMIC_BACKEND_MATRIX(AtomicDefaultBackend)

/* 后端生效哨兵（主矩阵由共享宏展开）：默认后端的 is_lock_free 与宏同源，不假设具体取值。 */
TEST(AtomicDefaultBackend, BackendContractSentinel)
{
	cxx14::atomic<int> a(0);
	EXPECT_EQ((a.is_lock_free() ? 1 : 0),
	          (cxx14::atomic_is_lock_free(&a) ? 1 : 0));
	EXPECT_EQ(0, a.load());
}
/* MSVC 的原子后端是 _Interlocked*（既无 __atomic_* 也无 __sync_*）：force-sync 的
 * 三个 TU 在 MSVC 上不注册（POSIX 专属门控），这里做等价覆盖，并锁定「默认后端
 * 在 MSVC 上就是 _Interlocked*」这一选择规则；非 MSVC 上不编译。 */
#if defined(_MSC_VER)
TEST(AtomicDefaultBackend, MsvcInterlockedBackendContract)
{
  /* 不能用 __ATOMIC_* 宏判后端——MSVC 19.5x 的 <atomic> 也定义 __ATOMIC_SEQ_CST
   * 等 C11 常量宏（不代表内建可用）；后端选择由 atomic_backend.hpp 按编译器身份完成。 */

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

/* 无 486+ RMW 的目标（`-march=i386` 等）上 `__sync_*` 不能内联、只能生成 libatomic
 * 调用；本库 header-only 不链接 libatomic，故 SYNC 后端必须降级锁池：
 * 不产生 libatomic 引用 = 本 TU 能链接成功本身即回归断言。 */
#if (defined(__GNUC__) || defined(__clang__)) \
    && !defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) \
    && !defined(CXX14_FORCE_LOCK_BACKEND) \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
TEST(AtomicDefaultBackend, No486SyncDowngradeSemantics)
{
	/* 任何"选 SYNC"的路径都必须降级锁池（B7）；默认 __atomic_* 后端（GCC>=4.7）
	 * 也会把无 RMW 宽度降级锁池，故 is_lock_free() 恒 false；宏取编译器权威值。 */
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
