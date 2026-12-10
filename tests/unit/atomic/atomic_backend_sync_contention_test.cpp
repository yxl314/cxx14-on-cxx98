// sync 后端竞争路径（pthread 握手）。
// 本 TU 是 POSIX/__sync_* 专属的后端一致性用例：MSVC 没有 __sync_* 内建，
// atomic_backend.hpp 在 CXX14_FORCE_SYNC_BACKEND 下是文档化的 #error，所以该 TU
// 必须平台门控——GCC/Clang 照常编译并真实执行（强制 sync 后端回归）；MSVC 整个
// TU 编译为空（CMake 侧同时不注册该测试）。MSVC 的 _Interlocked* 后端等价覆盖见
// atomic_backend_default_test.cpp 的 MsvcInterlockedBackendContract。
#if (defined(__GNUC__) || defined(__clang__)) \
    && defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) \
    && !defined(CXX14_FORCE_LOCK_BACKEND) \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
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

#endif /* __GNUC__ || __clang__ */
