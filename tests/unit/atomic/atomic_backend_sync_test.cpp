// __sync_* 强制后端一致性（POSIX 专属）。
// #define CXX14_FORCE_SYNC_BACKEND 必须在 include 之前（平台后端选择）。
/* MSVC（cl.exe）没有 __sync_* 内建，atomic_backend.hpp 在 CXX14_FORCE_SYNC_BACKEND
 * 下是文档化的 #error；因此本 TU 在 MSVC 上编译为空（CMake 侧同样不注册该测试）。
 * MSVC 的 _Interlocked* 后端等价覆盖见 atomic_backend_default_test.cpp。 */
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
