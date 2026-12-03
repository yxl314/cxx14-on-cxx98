// ===========================================================================
// atomic_backend_lock_test.cpp —— 自旋锁池强制后端一致性（历史 BUG-atomic-005）
// #define CXX14_FORCE_LOCK_BACKEND 必须在 include 之前（平台后端选择）。
// ===========================================================================
#define CXX14_FORCE_LOCK_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include "atomic_backend_matrix.hpp"

ATOMIC_BACKEND_MATRIX(AtomicLockBackend)

/* 后端强制生效哨兵：FORCE_LOCK 下全部锁池实现 ⇒ 宏全 0、is_lock_free false（B3）。 */
TEST(AtomicLockBackend, ForcedBackendActive)
{
	cxx14::atomic<int> a(0);
	EXPECT_FALSE(a.is_lock_free());
	EXPECT_FALSE(cxx14::atomic_is_lock_free(&a));
	EXPECT_EQ(0, (int)atomic_backend_matrix::lf_snapshot::int_);
}
