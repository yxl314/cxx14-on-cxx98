/* ===========================================================================
 * atomic 三后端一致性矩阵（共享断言表；oracle/ 路径白名单资产）
 *
 * 由三个 TU 各自 include 后展开同一组断言：
 *   - atomic_backend_sync_test.cpp : #define CXX14_FORCE_SYNC_BACKEND
 *   - atomic_backend_lock_test.cpp : #define CXX14_FORCE_LOCK_BACKEND
 *   - 默认后端       : atomic_backend_default_test.cpp（不强制宏）
 * 三个 TU 期望值逐字相同 ⇒ 同一操作在三种后端语义一致（历史 BUG-atomic-005
 * 回归：FORCE_LOCK 不接管 atomic<T*>/atomic_flag；FORCE_SYNC load/store 非原子）。
 * 文件本身是纯 C++98 + gtest 语法。
 * =========================================================================== */
#ifndef CXX14_TESTS_ATOMIC_BACKEND_MATRIX_HPP
#define CXX14_TESTS_ATOMIC_BACKEND_MATRIX_HPP 1

/* 快照 cxx14 后端能力宏：libc++ 的 <atomic> 若在 gtest/后续宿主头里才被包含，
 * 会重定义 ATOMIC_* 宿主宏（include 顺序差异，非本库语义）；矩阵断言用“包含
 * cxx14 atomic 后立即看到的值”，三后端 TU 各自在 include 本头前已包含 cxx14
 * atomic。 */
namespace atomic_backend_matrix
{
namespace lf_snapshot
{
enum
{
	bool_ = ATOMIC_BOOL_LOCK_FREE,
	char_ = ATOMIC_CHAR_LOCK_FREE,
	wchar_ = ATOMIC_WCHAR_T_LOCK_FREE,
	short_ = ATOMIC_SHORT_LOCK_FREE,
	int_ = ATOMIC_INT_LOCK_FREE,
	long_ = ATOMIC_LONG_LOCK_FREE,
	llong_ = ATOMIC_LLONG_LOCK_FREE,
	pointer_ = ATOMIC_POINTER_LOCK_FREE
};
} // namespace lf_snapshot
} // namespace atomic_backend_matrix

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <climits>
#include <cstddef>

namespace atomic_backend_matrix
{

typedef cxx14::atomic_llong::value_type ll_type;
typedef cxx14::atomic_ullong::value_type ull_type;

inline ll_type ll_max()
{
	return static_cast<ll_type>(~(static_cast<ull_type>(0)) >> 1);
}

inline ll_type ll_min()
{
	return static_cast<ll_type>(static_cast<ll_type>(~ll_max()));
}

/* 整型基础操作矩阵（与后端无关的同一组期望值）。 */
template <typename T>
void basic_ops(T init, T v1, T v2)
{
	cxx14::atomic<T> a(init);
	EXPECT_EQ(init, a.load());
	a.store(v1);
	EXPECT_EQ(v1, a.load());
	EXPECT_EQ(v1, a.exchange(v2));
	EXPECT_EQ(v2, a.load());

	T expected = v2;
	EXPECT_TRUE(a.compare_exchange_strong(expected, v1));
	EXPECT_EQ(v2, expected);
	EXPECT_EQ(v1, a.load());
	EXPECT_EQ(static_cast<int>(v1), static_cast<int>(static_cast<T>(a)));
}

/* 有符号回绕（prefix/postfix 均保留返回值 → 历史 BUG-atomic-001 回归）。 */
inline void wrap_ops()
{
	cxx14::atomic<int> a(INT_MAX);
	const int r1 = ++a;
	EXPECT_EQ(INT_MIN, r1);

	cxx14::atomic<int> b(INT_MIN);
	const int r2 = --b;
	EXPECT_EQ(INT_MAX, r2);

	a.store(INT_MAX);
	const int r3 = a++;
	EXPECT_EQ(INT_MAX, r3);
	EXPECT_EQ(INT_MIN, a.load());

	b.store(INT_MIN);
	const int r4 = b--;
	EXPECT_EQ(INT_MIN, r4);
	EXPECT_EQ(INT_MAX, b.load());

	a.store(INT_MAX - 2);
	const int r5 = (a += 10);
	EXPECT_EQ(INT_MIN + 7, r5);

	b.store(INT_MIN + 2);
	const int r6 = (b -= 10);
	EXPECT_EQ(INT_MAX - 7, r6);

	const ll_type maxv = ll_max();
	const ll_type minv = ll_min();
	cxx14::atomic<cxx14::atomic_llong::value_type> c(maxv);
	const ll_type r7 = ++c;
	EXPECT_TRUE(r7 == minv);
	c.store(minv);
	const ll_type r8 = --c;
	EXPECT_TRUE(r8 == maxv);
}

inline void pointer_ops()
{
	int arr[6];
	cxx14::atomic<int *> p(&arr[0]);

	EXPECT_TRUE(p.fetch_add(1) == &arr[0]);
	EXPECT_TRUE(p.load() == &arr[1]);
	EXPECT_TRUE(p.fetch_sub(1) == &arr[1]);
	EXPECT_TRUE(p.load() == &arr[0]);

	int *old = p++;
	EXPECT_TRUE(old == &arr[0]);
	int *now = ++p;
	EXPECT_TRUE(now == &arr[2]);
	EXPECT_TRUE((p -= 2) == &arr[0]);
	EXPECT_TRUE(p.load() == &arr[0]);

	int *expected = &arr[0];
	EXPECT_TRUE(p.compare_exchange_strong(expected, &arr[3]));
	EXPECT_TRUE(p.load() == &arr[3]);
	EXPECT_TRUE(cxx14::atomic_load(&p) == &arr[3]);
	EXPECT_TRUE(cxx14::atomic_fetch_sub(&p, 3) == &arr[3]);
	EXPECT_TRUE(cxx14::atomic_load(&p) == &arr[0]);
}

inline void flag_ops()
{
	cxx14::atomic_flag f;
	f.clear();
	EXPECT_FALSE(f.test_and_set());
	EXPECT_TRUE(f.test_and_set());
	f.clear();
	EXPECT_FALSE(f.test_and_set());
	cxx14::atomic_flag_clear(&f);
	EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&f));
	cxx14::atomic_flag_clear(&f);
}

/* 后端相关的 is_lock_free/宏一致性（[atomics.lockfree] + 本库 B 边界）。 */
inline void lock_free_semantics()
{
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_LOCK)
	/* 锁后端：全部原子由自旋锁池实现 ⇒ 宏全 0、is_lock_free 全 false。 */
	EXPECT_EQ(0, (int)lf_snapshot::bool_);
	EXPECT_EQ(0, (int)lf_snapshot::char_);
	EXPECT_EQ(0, (int)lf_snapshot::wchar_);
	EXPECT_EQ(0, (int)lf_snapshot::short_);
	EXPECT_EQ(0, (int)lf_snapshot::int_);
	EXPECT_EQ(0, (int)lf_snapshot::long_);
	EXPECT_EQ(0, (int)lf_snapshot::llong_);
	EXPECT_EQ(0, (int)lf_snapshot::pointer_);

	cxx14::atomic<int> a(0);
	cxx14::atomic_llong ll(0);
	cxx14::atomic<int *> p(0);
	EXPECT_FALSE(a.is_lock_free());
	EXPECT_FALSE(ll.is_lock_free());
	EXPECT_FALSE(p.is_lock_free());
	EXPECT_FALSE(cxx14::atomic_is_lock_free(&a));
#elif (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC)
	/* __sync 后端：不宽于指针的整型/指针恒无锁（本库把宽于指针的降级锁池，
	 * 属文档化 B 边界——只断言语义，不强行要求宽类型的宏方向）。 */
	cxx14::atomic<char> c(0);
	cxx14::atomic<int> a(0);
	cxx14::atomic<long> l(0);
	cxx14::atomic<int *> p(0);
	EXPECT_TRUE(c.is_lock_free());
	EXPECT_TRUE(a.is_lock_free());
	EXPECT_TRUE(l.is_lock_free());
	EXPECT_TRUE(p.is_lock_free());
	EXPECT_TRUE(cxx14::atomic_is_lock_free(&a));
	if (sizeof(void *) >= 8)
	{
		cxx14::atomic_llong ll(0);
		EXPECT_TRUE(ll.is_lock_free());
	}
#else
	/* 默认后端：宏与 is_lock_free 同源（宏 2 ⇒ true，宏 0 ⇒ false）。 */
	cxx14::atomic<int> a(0);
	if (lf_snapshot::int_ == 2)
		{
			EXPECT_TRUE(a.is_lock_free());
		}
	else if (lf_snapshot::int_ == 0)
		{
			EXPECT_FALSE(a.is_lock_free());
		}
	cxx14::atomic_llong ll(0);
	if (lf_snapshot::llong_ == 2)
		{
			EXPECT_TRUE(ll.is_lock_free());
		}
	else if (lf_snapshot::llong_ == 0)
		{
			EXPECT_FALSE(ll.is_lock_free());
		}
#endif
}

/* CAS 失败路径（expected 回写当前值、返回 false）：
 * 覆盖 sync/lock 后端 atomic_ops::compare_exchange 的失败分支。 */
inline void cas_failure_paths()
{
	cxx14::atomic<int> a(5);
	int expected = 4;
	EXPECT_FALSE(a.compare_exchange_weak(expected, 9));
	EXPECT_EQ(5, expected);
	EXPECT_EQ(5, a.load());

	expected = 0;
	EXPECT_FALSE(a.compare_exchange_strong(expected, 9));
	EXPECT_EQ(5, expected);
	EXPECT_EQ(5, a.load());

	int x = 1;
	int y = 2;
	cxx14::atomic<int *> p(&x);
	int *expected_p = &y;
	EXPECT_FALSE(p.compare_exchange_strong(expected_p, &y));
	EXPECT_TRUE(expected_p == &x);
	EXPECT_TRUE(p.load() == &x);
}

inline void cas_retry_loop()
{
	/* 单线程 CAS 重试循环：覆盖各后端 CAS 路径（尤其 lock/sync 的 CAS 循环实现）。 */
	cxx14::atomic<int> a(0);
	for (int i = 0; i < 100; ++i)
	{
		int expected = a.load();
		for (;;)
		{
			const int desired = expected + 1;
			if (a.compare_exchange_weak(expected, desired))
				break;
		}
	}
	EXPECT_EQ(100, a.load());
}

} // namespace atomic_backend_matrix

#define ATOMIC_BACKEND_MATRIX(SUITE)                                        \
	TEST(SUITE, BasicIntegralOps)                                           \
	{                                                                        \
		atomic_backend_matrix::basic_ops<int>(1, 2, 3);                      \
		atomic_backend_matrix::basic_ops<unsigned int>(1u, 2u, 3u);          \
		atomic_backend_matrix::basic_ops<long>(1L, 2L, 3L);                  \
		atomic_backend_matrix::basic_ops<char>('a', 'b', 'c');               \
		atomic_backend_matrix::basic_ops<bool>(false, true, false);          \
	}                                                                        \
	TEST(SUITE, WrapPrefixPostfixNoUb)                                       \
	{                                                                        \
		atomic_backend_matrix::wrap_ops();                                   \
	}                                                                        \
	TEST(SUITE, FetchOpsAndCompoundAssignments)                              \
	{                                                                        \
		cxx14::atomic<int> a(10);                                            \
		EXPECT_EQ(10, a.fetch_add(5));                                       \
		EXPECT_EQ(15, a.load());                                             \
		EXPECT_EQ(15, a.fetch_sub(3));                                       \
		EXPECT_EQ(12, a.load());                                             \
		EXPECT_EQ(12, a.fetch_or(3));                                        \
		EXPECT_EQ(15, a.load());                                             \
		EXPECT_EQ(15, a.fetch_and(12));                                      \
		EXPECT_EQ(12, a.load());                                             \
		EXPECT_EQ(12, a.fetch_xor(15));                                      \
		EXPECT_EQ(3, a.load());                                              \
		EXPECT_EQ(6, (a += 3));  /* 3 + 3 */                                 \
		EXPECT_EQ(2, (a -= 4));  /* 6 - 4 */                                 \
		EXPECT_EQ(2, (a &= 2));  /* 2 & 2 */                                 \
		EXPECT_EQ(2, (a |= 2));  /* 2 | 2 */                                 \
		EXPECT_EQ(3, (a ^= 1));  /* 2 ^ 1 */                                 \
	}                                                                        \
	TEST(SUITE, PointerAtomicOps)                                            \
	{                                                                        \
		atomic_backend_matrix::pointer_ops();                                \
	}                                                                        \
	TEST(SUITE, AtomicFlagOps)                                               \
	{                                                                        \
		atomic_backend_matrix::flag_ops();                                   \
	}                                                                        \
	TEST(SUITE, LockFreeSemantics)                                           \
	{                                                                        \
		atomic_backend_matrix::lock_free_semantics();                        \
	}                                                                        \
	TEST(SUITE, CasRetryLoop)                                                \
	{                                                                        \
		atomic_backend_matrix::cas_retry_loop();                             \
	}                                                                        \
	TEST(SUITE, CasFailurePaths)                                             \
	{                                                                        \
		atomic_backend_matrix::cas_failure_paths();                          \
	}

#endif /* CXX14_TESTS_ATOMIC_BACKEND_MATRIX_HPP */
