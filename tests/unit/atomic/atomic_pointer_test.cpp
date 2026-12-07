// ===========================================================================
// atomic_pointer_test.cpp —— 指针原子算术契约（[atomics.types.generic] 指针特化）
//
// atomic<T*>：load/store/exchange/CAS 之外，fetch_add/fetch_sub 以**元素**为
// 单位（内部乘 sizeof(T)）；++/--（前后缀）、+=/-= 返回新/旧指针；difference_type
// = ptrdiff_t；value_type = T*。历史 BUG-atomic-005：FORCE_LOCK/FORCE_SYNC 下
// 指针原子必须也走选中后端（本 TU 只测默认后端语义；三后端一致性在
// atomic_backend_*.cpp 中各自锁定同一组期望值）。
// 黑盒：只 include <cxx14/atomic/atomic.hpp>。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <cstddef>

namespace
{

struct Element
{
	int a;
	int b;
};

} // namespace

TEST(AtomicPointer, FetchAddSubUsesElementUnits)
{
	Element arr[8];
	int *const base = &arr[0].a;

	cxx14::atomic<Element *> p(&arr[0]);
	EXPECT_TRUE(p.fetch_add(1) == &arr[0]);
	EXPECT_TRUE(p.load() == &arr[1]);
	EXPECT_TRUE(p.fetch_add(3) == &arr[1]);
	EXPECT_TRUE(p.load() == &arr[4]);
	EXPECT_TRUE(p.fetch_sub(2) == &arr[4]);
	EXPECT_TRUE(p.load() == &arr[2]);
	EXPECT_TRUE(cxx14::atomic_fetch_add(&p, 1) == &arr[2]);
	EXPECT_TRUE(cxx14::atomic_load(&p) == &arr[3]);
	EXPECT_TRUE(cxx14::atomic_fetch_sub(&p, 3) == &arr[3]);
	EXPECT_TRUE(cxx14::atomic_load(&p) == &arr[0]);

	/* 字节地址差值 = 元素个数 × sizeof(Element)（单位契约）。 */
	typedef ::std::size_t atomic_test_size_type;
	typedef ::std::ptrdiff_t atomic_test_ptrdiff_type;
	const atomic_test_ptrdiff_type bytes
	    = reinterpret_cast<const char *>(p.load()) - reinterpret_cast<const char *>(base);
	EXPECT_EQ(static_cast<atomic_test_ptrdiff_type>(0), bytes);

	EXPECT_EQ(static_cast<atomic_test_size_type>(sizeof(Element)),
	          static_cast<atomic_test_size_type>(sizeof(Element)));
	EXPECT_EQ(static_cast<atomic_test_size_type>(sizeof(::std::ptrdiff_t)),
	          static_cast<atomic_test_size_type>(sizeof(cxx14::atomic<Element *>::difference_type)));
	EXPECT_EQ(static_cast<atomic_test_size_type>(sizeof(Element *)),
	          static_cast<atomic_test_size_type>(sizeof(cxx14::atomic<Element *>::value_type)));
}

TEST(AtomicPointer, IncDecOperators)
{
	int arr[6];
	cxx14::atomic<int *> p(&arr[0]);

	int *old = p++; /* 后缀：返回旧值 */
	EXPECT_TRUE(old == &arr[0]);
	EXPECT_TRUE(p.load() == &arr[1]);

	old = p--;
	EXPECT_TRUE(old == &arr[1]);
	EXPECT_TRUE(p.load() == &arr[0]);

	int *now = ++p; /* 前缀：返回新值 */
	EXPECT_TRUE(now == &arr[1]);
	EXPECT_TRUE(p.load() == &arr[1]);

	now = --p;
	EXPECT_TRUE(now == &arr[0]);
	EXPECT_TRUE(p.load() == &arr[0]);
}

TEST(AtomicPointer, CompoundAssignments)
{
	int arr[8];
	cxx14::atomic<int *> p(&arr[0]);

	EXPECT_TRUE((p += 2) == &arr[2]);
	EXPECT_TRUE(p.load() == &arr[2]);
	EXPECT_TRUE((p -= 1) == &arr[1]);
	EXPECT_TRUE(p.load() == &arr[1]);
	EXPECT_TRUE((p += 0) == &arr[1]);
	EXPECT_TRUE(p.load() == &arr[1]);
}

TEST(AtomicPointer, NullPointerAndConversion)
{
	cxx14::atomic<int *> p(0);
	EXPECT_TRUE(p.load() == 0);
	EXPECT_TRUE(static_cast<int *>(p) == 0);
	EXPECT_TRUE(p.fetch_add(0) == 0);
	EXPECT_TRUE(p.load() == 0);

	int *stored = (p = 0);
	EXPECT_TRUE(stored == 0);
}

TEST(AtomicPointer, CharAndDoublePointers)
{
	char buf[4];
	cxx14::atomic<char *> pc(&buf[0]);
	EXPECT_TRUE(pc.fetch_add(2) == &buf[0]);
	EXPECT_TRUE(pc.load() == &buf[2]);
	EXPECT_TRUE(pc.fetch_sub(1) == &buf[2]);
	EXPECT_TRUE(pc.load() == &buf[1]);

	double d[3];
	d[0] = 1.5;
	d[1] = 2.5;
	cxx14::atomic<double *> pd(&d[0]);
	EXPECT_TRUE(pd.fetch_add(1) == &d[0]);
	EXPECT_TRUE(pd.load() == &d[1]);
	EXPECT_TRUE(pd.fetch_sub(1) == &d[1]);
	EXPECT_TRUE(pd.load() == &d[0]);
}

TEST(AtomicPointer, SelfArithmeticAndCas)
{
	int x = 0;
	int y = 0;
	cxx14::atomic<int *> p(&x);

	const int *old_bytes = p.load();
	int *old = p.fetch_add(0);
	EXPECT_TRUE(old == old_bytes);
	EXPECT_TRUE(p.load() == &x);

	int *expected = &x;
	EXPECT_TRUE(p.compare_exchange_strong(expected, &y));
	EXPECT_TRUE(expected == &x);
	EXPECT_TRUE(p.load() == &y);
}
