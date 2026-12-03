// ===========================================================================
// atomic_backend_sync_test.cpp —— __sync_* 强制后端一致性（历史 BUG-atomic-005）
// #define CXX14_FORCE_SYNC_BACKEND 必须在 include 之前（平台后端选择）。
// ===========================================================================
#define CXX14_FORCE_SYNC_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include "atomic_backend_matrix.hpp"

ATOMIC_BACKEND_MATRIX(AtomicSyncBackend)

/* 后端强制生效哨兵：FORCE_SYNC 下不宽于指针的整型恒无锁（B3）。 */
TEST(AtomicSyncBackend, ForcedBackendActive)
{
	cxx14::atomic<int> a(0);
	EXPECT_TRUE(a.is_lock_free());
	EXPECT_TRUE(cxx14::atomic_is_lock_free(&a));
}
