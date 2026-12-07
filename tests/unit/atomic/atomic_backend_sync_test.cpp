// ===========================================================================
// atomic_backend_sync_test.cpp —— __sync_* 强制后端一致性（历史 BUG-atomic-005）
// #define CXX14_FORCE_SYNC_BACKEND 必须在 include 之前（平台后端选择）。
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

#endif /* __GNUC__ || __clang__ */
