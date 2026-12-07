// ===========================================================================
// atomic_basic_ops_test.cpp —— 基础操作契约（[atomics.types.operations]）
//
// load / store / exchange / compare_exchange_weak / compare_exchange_strong 的
// 返回值、expected 回写、成功/失败语义；成员与自由函数（atomic_load/store/
// exchange/compare_exchange_*/is_lock_free）双入口一致；覆盖 bool/全部整型/
// 指针/用户类指针。全部为 seq_cst（本库单一强序政策，T1）。
// 黑盒：只 include <cxx14/atomic/atomic.hpp>。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <cstddef>

namespace
{

/* 通用整型（含 bool）基础操作模板：同一断言矩阵套到所有底座类型上。 */
template <typename T>
void check_basic_ops(T init, T v1, T v2)
{
	cxx14::atomic<T> a(init);
	EXPECT_EQ(init, a.load());

	a.store(v1);
	EXPECT_EQ(v1, a.load());

	EXPECT_EQ(v1, a.exchange(v2));
	EXPECT_EQ(v2, a.load());

	const T old = (a = v1);
	EXPECT_EQ(v1, old);
	EXPECT_EQ(v1, static_cast<T>(a));
}

/* CAS 成功：expected 不变、值更新、返回 true（[atomics.types.operations]）。 */
template <typename T>
void check_cas_success(T init, T desired)
{
	cxx14::atomic<T> a(init);
	T expected = init;

	EXPECT_TRUE(a.compare_exchange_strong(expected, desired));
	EXPECT_EQ(init, expected);
	EXPECT_EQ(desired, a.load());

	/* 自由函数入口 */
	T expected2 = desired;
	const T next = init;
	EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&a, &expected2, next));
	EXPECT_EQ(desired, expected2);
	EXPECT_EQ(next, a.load());
}

/* CAS 失败：expected 被回写为当前值、值不变、返回 false。 */
template <typename T>
void check_cas_failure(T init, T wrong, T desired)
{
	cxx14::atomic<T> a(init);
	T expected = wrong;

	EXPECT_FALSE(a.compare_exchange_strong(expected, desired));
	EXPECT_EQ(init, expected);
	EXPECT_EQ(init, a.load());

	T expected2 = wrong;
	EXPECT_FALSE(cxx14::atomic_compare_exchange_weak(&a, &expected2, desired));
	EXPECT_EQ(init, expected2);
	EXPECT_EQ(init, a.load());
}

template <typename T>
void check_free_functions(T init, T v1, T v2)
{
	cxx14::atomic<T> a(init);

	cxx14::atomic_store(&a, v1);
	EXPECT_EQ(v1, cxx14::atomic_load(&a));

	EXPECT_EQ(v1, cxx14::atomic_exchange(&a, v2));
	EXPECT_EQ(v2, cxx14::atomic_load(&a));

	T expected = v2;
	EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&a, &expected, v1));
	EXPECT_EQ(v2, expected);
	EXPECT_EQ(v1, cxx14::atomic_load(&a));

	EXPECT_EQ((a.is_lock_free() ? 1 : 0),
	          (cxx14::atomic_is_lock_free(&a) ? 1 : 0));
}

} // namespace

TEST(AtomicBasicOps, IntegralTypesRoundtrip)
{
	check_basic_ops<char>('a', 'b', 'c');
	check_basic_ops<signed char>(static_cast<signed char>(-1),
	                             static_cast<signed char>(2),
	                             static_cast<signed char>(-3));
	check_basic_ops<unsigned char>(static_cast<unsigned char>(1),
	                               static_cast<unsigned char>(200),
	                               static_cast<unsigned char>(9));
	check_basic_ops<short>(static_cast<short>(-5), static_cast<short>(6),
	                       static_cast<short>(-7));
	check_basic_ops<unsigned short>(static_cast<unsigned short>(1),
	                                static_cast<unsigned short>(65535),
	                                static_cast<unsigned short>(7));
	check_basic_ops<int>(-100, 200, -300);
	check_basic_ops<unsigned int>(1u, 4000000000u, 3u);
	check_basic_ops<long>(-100L, 200L, -300L);
	check_basic_ops<unsigned long>(1UL, 4000000000UL, 3UL);
	check_basic_ops<cxx14::atomic_llong::value_type>(0, 1, 2);
	check_basic_ops<cxx14::atomic_ullong::value_type>(0u, 1u, 2u);
	check_basic_ops<wchar_t>(L'x', L'y', L'z');
	check_basic_ops<bool>(false, true, false);
}

TEST(AtomicBasicOps, CompareExchangeIntegral)
{
	check_cas_success<int>(5, 9);
	check_cas_failure<int>(5, 4, 9);
	check_cas_success<unsigned long>(7UL, 8UL);
	check_cas_failure<unsigned long>(7UL, 0UL, 8UL);
	check_cas_success<char>('a', 'z');
	check_cas_failure<char>('a', 'b', 'z');
	check_cas_success<cxx14::atomic_llong::value_type>(1, 2);
	check_cas_failure<cxx14::atomic_llong::value_type>(1, 0, 2);
}

TEST(AtomicBasicOps, BoolSpecialization)
{
	cxx14::atomic<bool> a(false);
	EXPECT_FALSE(a.load());
	/* B3：is_lock_free() 随后端；宏=2 ⇒ true、宏=0 ⇒ false、宏=1 不写死。
	 * （FORCE_LOCK / 无 486 RMW 的 i386 降级锁池时宏=0、运行期 false。） */
	EXPECT_EQ(a.is_lock_free(), cxx14::atomic_is_lock_free(&a));
#if ATOMIC_BOOL_LOCK_FREE == 2
	EXPECT_TRUE(cxx14::atomic_is_lock_free(&a));
#elif ATOMIC_BOOL_LOCK_FREE == 0
	EXPECT_FALSE(cxx14::atomic_is_lock_free(&a));
#endif

	a.store(true);
	EXPECT_TRUE(a.load());
	EXPECT_TRUE(a.exchange(false));
	EXPECT_FALSE(a.load());

	bool expected = false;
	EXPECT_TRUE(a.compare_exchange_weak(expected, true));
	EXPECT_FALSE(expected);
	EXPECT_TRUE(a.load());

	bool expected2 = false;
	EXPECT_FALSE(a.compare_exchange_strong(expected2, false));
	EXPECT_TRUE(expected2);
	EXPECT_TRUE(a.load());
}

TEST(AtomicBasicOps, PointerAtomicLoadStoreExchange)
{
	int x = 1;
	int y = 2;
	cxx14::atomic<int *> p(&x);

	EXPECT_TRUE(p.load() == &x);
	p.store(&y);
	EXPECT_TRUE(p.load() == &y);
	EXPECT_TRUE(p.exchange(&x) == &y);
	EXPECT_TRUE(p.load() == &x);
	EXPECT_TRUE(cxx14::atomic_load(&p) == &x);
	cxx14::atomic_store(&p, &y);
	EXPECT_TRUE(cxx14::atomic_load(&p) == &y);
}

TEST(AtomicBasicOps, PointerAtomicCompareExchange)
{
	int a = 1;
	int b = 2;
	int c = 3;
	cxx14::atomic<int *> p(&a);

	int *expected = &a;
	EXPECT_TRUE(p.compare_exchange_strong(expected, &b));
	EXPECT_TRUE(expected == &a);
	EXPECT_TRUE(p.load() == &b);

	expected = &a; /* 失败：expected 回写当前值 */
	EXPECT_FALSE(p.compare_exchange_weak(expected, &c));
	EXPECT_TRUE(expected == &b);
	EXPECT_TRUE(p.load() == &b);

	expected = &b;
	EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&p, &expected, &c));
	EXPECT_TRUE(expected == &b);
	EXPECT_TRUE(p.load() == &c);
}

TEST(AtomicBasicOps, FreeFunctionsOnIntegral)
{
	check_free_functions<int>(0, 11, 22);
	check_free_functions<unsigned int>(0u, 11u, 22u);
	check_free_functions<long>(0L, 11L, 22L);
	check_free_functions<cxx14::atomic_llong::value_type>(0, 11, 22);
}

TEST(AtomicBasicOps, SelfExchangeAndSelfCas)
{
	cxx14::atomic<int> a(7);
	EXPECT_EQ(7, a.exchange(7));
	EXPECT_EQ(7, a.load());

	int expected = 7;
	EXPECT_TRUE(a.compare_exchange_strong(expected, 7));
	EXPECT_EQ(7, a.load());

	cxx14::atomic<int *> p(0);
	EXPECT_TRUE(p.load() == 0);
	EXPECT_TRUE(p.load() == 0);
	int *expected_p = 0;
	EXPECT_TRUE(p.compare_exchange_strong(expected_p, 0));
	EXPECT_TRUE(p.load() == 0);
}
