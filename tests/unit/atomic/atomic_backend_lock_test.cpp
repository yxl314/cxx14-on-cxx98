// 自旋锁池强制后端一致性（CXX14_FORCE_LOCK_BACKEND 必须在 include 之前，
// 用于平台后端选择）。
#define CXX14_FORCE_LOCK_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include "atomic_backend_matrix.hpp"

ATOMIC_BACKEND_MATRIX(AtomicLockBackend)

/* 后端强制生效哨兵：FORCE_LOCK 下全部锁池实现 ⇒ 宏全 0、is_lock_free false。 */
TEST(AtomicLockBackend, ForcedBackendActive)
{
	cxx14::atomic<int> a(0);
	EXPECT_FALSE(a.is_lock_free());
	EXPECT_FALSE(cxx14::atomic_is_lock_free(&a));
	EXPECT_EQ(0, (int)atomic_backend_matrix::lf_snapshot::int_);
}
