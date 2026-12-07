// ===========================================================================
// atomic_arithmetic_test.cpp —— 整型原子算术契约（BUG-atomic-001 回归核心）
//
// [atomics.types.operations]/[atomics.types.generic]：整型特化的 fetch_*、
// operator++/--（前后缀）、复合赋值 += -= &= |= ^=。标准要求：
//   * ++/--/+=/-= **使用返回值时**也必须按二补回绕，不得产生有符号溢出 UB
//     （历史 BUG-atomic-001：`fetch_add(...) + 1` / 锁后端 `old + value`）；
//   * fetch_* 返回旧值；++a/--a/+= 等返回新值；a++ 等返回旧值；
//   * 有符号整型到达 INT_MAX/INT_MIN、LONG_MAX/MIN、LLONG_MAX/MIN 均回绕；
//     无符号整型自然回绕。
// 本 TU 在 UBSan 构建（-fsanitize=undefined -fno-sanitize-recover=all）下
// 作为 6 格回绕证据（三后端 × a++/++a）之一；三后端 TU 由 backend 矩阵覆盖。
// 黑盒：只 include <cxx14/atomic/atomic.hpp>。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <climits>

namespace
{

typedef cxx14::atomic_llong::value_type ll_type;
typedef cxx14::atomic_ullong::value_type ull_type;

ll_type ll_max()
{
	return static_cast<ll_type>(~(static_cast<ull_type>(0)) >> 1);
}

ll_type ll_min()
{
	return static_cast<ll_type>(static_cast<ll_type>(~ll_max()));
}

} // namespace

TEST(AtomicArithmetic, IntPrefixAndPostfixWrapWithoutUb)
{
	/* 有符号回绕：返回值必须保留（历史 UB 只在"使用返回值"路径触发）。 */
	cxx14::atomic<int> a(INT_MAX);
	const int r1 = ++a; /* INT_MAX + 1 */
	EXPECT_EQ(INT_MIN, r1);
	EXPECT_EQ(INT_MIN, a.load());

	cxx14::atomic<int> b(INT_MIN);
	const int r2 = --b; /* INT_MIN - 1 */
	EXPECT_EQ(INT_MAX, r2);
	EXPECT_EQ(INT_MAX, b.load());

	a.store(INT_MAX);
	const int r3 = a++; /* 后缀返回旧值，仍不得 UB */
	EXPECT_EQ(INT_MAX, r3);
	EXPECT_EQ(INT_MIN, a.load());

	b.store(INT_MIN);
	const int r4 = b--;
	EXPECT_EQ(INT_MIN, r4);
	EXPECT_EQ(INT_MAX, b.load());

	a.store(INT_MAX - 2);
	const int r5 = (a += 10); /* 复合赋值返回新值 */
	EXPECT_EQ(INT_MIN + 7, r5);
	EXPECT_EQ(INT_MIN + 7, a.load());

	b.store(INT_MIN + 2);
	const int r6 = (b -= 10);
	EXPECT_EQ(INT_MAX - 7, r6);
	EXPECT_EQ(INT_MAX - 7, b.load());
}

TEST(AtomicArithmetic, LongPrefixAndPostfixWrap)
{
	cxx14::atomic<long> a(LONG_MAX);
	const long r1 = ++a;
	EXPECT_EQ(LONG_MIN, r1);
	EXPECT_EQ(LONG_MIN, a.load());

	a.store(LONG_MIN);
	const long r2 = --a;
	EXPECT_EQ(LONG_MAX, r2);
	EXPECT_EQ(LONG_MAX, a.load());

	a.store(LONG_MAX);
	const long r3 = a++;
	EXPECT_EQ(LONG_MAX, r3);
	EXPECT_EQ(LONG_MIN, a.load());

	a.store(LONG_MIN);
	const long r4 = (a += 1);
	EXPECT_EQ(LONG_MIN + 1, r4);
}

TEST(AtomicArithmetic, LongLongPrefixAndPostfixWrap)
{
	const ll_type maxv = ll_max();
	const ll_type minv = ll_min();

	cxx14::atomic<cxx14::atomic_llong::value_type> a(maxv);
	const ll_type r1 = ++a;
	EXPECT_TRUE(r1 == minv);
	EXPECT_TRUE(a.load() == minv);

	a.store(minv);
	const ll_type r2 = --a;
	EXPECT_TRUE(r2 == maxv);
	EXPECT_TRUE(a.load() == maxv);

	a.store(maxv);
	const ll_type r3 = a++;
	EXPECT_TRUE(r3 == maxv);
	EXPECT_TRUE(a.load() == minv);

	a.store(minv);
	const ll_type r4 = (a -= 1); /* minv - 1 回绕为 maxv */
	EXPECT_TRUE(r4 == maxv);
}

TEST(AtomicArithmetic, UnsignedWrap)
{
	cxx14::atomic<unsigned int> a(UINT_MAX);
	const unsigned r1 = ++a;
	EXPECT_EQ(0u, r1);
	EXPECT_EQ(0u, a.load());

	a.store(0u);
	const unsigned r2 = --a;
	EXPECT_EQ(UINT_MAX, r2);
	EXPECT_EQ(UINT_MAX, a.load());

	a.store(UINT_MAX);
	const unsigned r3 = a++;
	EXPECT_EQ(UINT_MAX, r3);
	EXPECT_EQ(0u, a.load());

	const ull_type ull_max = ~(static_cast<ull_type>(0));
	cxx14::atomic<cxx14::atomic_ullong::value_type> u(ull_max);
	const ull_type r4 = ++u;
	EXPECT_TRUE(r4 == 0);
	EXPECT_TRUE(u.load() == 0);

	u.store(0u);
	const ull_type r5 = --u;
	EXPECT_TRUE(r5 == ull_max);
}

TEST(AtomicArithmetic, FetchOpsReturnOldValue)
{
	cxx14::atomic<int> a(10);
	EXPECT_EQ(10, a.fetch_add(5));
	EXPECT_EQ(15, a.load());
	EXPECT_EQ(15, a.fetch_sub(3));
	EXPECT_EQ(12, a.load());

	EXPECT_EQ(12, a.fetch_or(0x3)); /* 12 | 3 = 15 */
	EXPECT_EQ(15, a.load());
	EXPECT_EQ(15, a.fetch_and(0xC)); /* 15 & 12 = 12 */
	EXPECT_EQ(12, a.load());
	EXPECT_EQ(12, a.fetch_xor(0xF)); /* 12 ^ 15 = 3 */
	EXPECT_EQ(3, a.load());

	EXPECT_EQ(3, cxx14::atomic_fetch_add(&a, 7));
	EXPECT_EQ(10, cxx14::atomic_load(&a));
	EXPECT_EQ(10, cxx14::atomic_fetch_sub(&a, 4));
	EXPECT_EQ(6, cxx14::atomic_load(&a));
	EXPECT_EQ(6, cxx14::atomic_fetch_and(&a, 0));
	EXPECT_EQ(0, cxx14::atomic_load(&a));
	EXPECT_EQ(0, cxx14::atomic_fetch_or(&a, 8));
	EXPECT_EQ(8, cxx14::atomic_load(&a));
	EXPECT_EQ(8, cxx14::atomic_fetch_xor(&a, 1));
	EXPECT_EQ(9, cxx14::atomic_load(&a));
}

TEST(AtomicArithmetic, CompoundAssignmentsReturnNewValue)
{
	cxx14::atomic<int> a(5);
	EXPECT_EQ(8, (a += 3));
	EXPECT_EQ(4, (a -= 4));
	EXPECT_EQ(4, a.load());
}

TEST(AtomicArithmetic, BitwiseCompoundAssignments)
{
	cxx14::atomic<unsigned int> a(0x0Fu);
	EXPECT_EQ(0x0Fu, (a &= 0x0Fu));
	EXPECT_EQ(0x0Fu, a.load());
	EXPECT_EQ(0x0Fu, (a |= 0x00u));
	EXPECT_EQ(0x0Fu, a.load());
	EXPECT_EQ(0x00u, (a ^= 0x0Fu));
	EXPECT_EQ(0x00u, a.load());
}

TEST(AtomicArithmetic, NarrowIntegralAndOtherTypes)
{
	cxx14::atomic<short> s(static_cast<short>(SHRT_MAX - 1));
	const short rs = s.fetch_add(static_cast<short>(1));
	EXPECT_EQ(static_cast<short>(SHRT_MAX - 1), rs);
	EXPECT_EQ(static_cast<short>(SHRT_MAX), s.load());

	cxx14::atomic<unsigned char> uc(static_cast<unsigned char>(250));
	const unsigned char ru = uc.fetch_add(static_cast<unsigned char>(5));
	EXPECT_EQ(static_cast<unsigned char>(250), ru);
	EXPECT_EQ(static_cast<unsigned char>(255), uc.load());

	cxx14::atomic<long> l(3L);
	EXPECT_EQ(3L, l.fetch_add(1L)); /* l = 4 */
	EXPECT_EQ(4L, l.fetch_sub(2L)); /* l = 2 */
	EXPECT_EQ(2L, l.fetch_or(2L));  /* l = 2 */
	EXPECT_EQ(2L, l.fetch_and(1L)); /* l = 0 */
	EXPECT_EQ(0L, l.fetch_xor(3L)); /* l = 3 */
	EXPECT_EQ(3L, l.load());
}
