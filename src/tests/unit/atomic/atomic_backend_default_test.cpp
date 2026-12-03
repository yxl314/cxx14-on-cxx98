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
