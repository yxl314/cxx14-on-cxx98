// ===========================================================================
// atomic_backend_lock_contention_test.cpp —— lock 后端竞争路径（pthread 握手）
// ===========================================================================
#define CXX14_FORCE_LOCK_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include "atomic_contention_matrix.hpp"

ATOMIC_CONTENTION_MATRIX(AtomicLockContention)

/* 后端强制生效哨兵：FORCE_LOCK 下 int 原子由锁池实现。 */
TEST(AtomicLockContention, ForcedBackendActive)
{
	cxx14::atomic<int> a(1);
	EXPECT_FALSE(a.is_lock_free());
}
