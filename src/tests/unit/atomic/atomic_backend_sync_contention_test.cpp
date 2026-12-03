// ===========================================================================
// atomic_backend_sync_contention_test.cpp —— sync 后端竞争路径（pthread 握手）
// ===========================================================================
#define CXX14_FORCE_SYNC_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include "atomic_contention_matrix.hpp"

ATOMIC_CONTENTION_MATRIX(AtomicSyncContention)

/* 后端强制生效哨兵：FORCE_SYNC 下 int 原子无锁。 */
TEST(AtomicSyncContention, ForcedBackendActive)
{
	cxx14::atomic<int> a(1);
	EXPECT_TRUE(a.is_lock_free());
}
