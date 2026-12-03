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
