// -*- C++ -*- test.
//
// cxx14 <atomic> MSVC 集成冒烟测试（**待集成**状态下的可编译/可运行证据）：
// 直接包含 `cxx14/atomic/atomic.hpp`（真实库头，非独立后端头），验证在
// MSVC /std:c++14 /EHsc 下：
//   * 头文件可编译、链接、运行（本项目其余 core 模块不参与，见文件头说明）；
//   * atomic<T>/atomic<T*> 的成员操作、自由函数、atomic_flag、spinlock、
//     detail::refcount_ops 都落到 MSVC _Interlocked* 后端且基本语义正确。
//
// 本 TU 不包含 <cxx14/thread> 等尚未适配 MSVC 的模块，因此它**不是**完整
// atomic_test.cpp（后者用 pthread/完整库）；完整测试的集成由集成方完成。

#include <cxx14/atomic/atomic.hpp>

#include <cstdio>
#include <thread>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CHECK(cond)                                                            \
	do                                                                     \
	{                                                                      \
		++g_checks;                                                    \
		if (!(cond))                                                   \
		{                                                              \
			std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			++g_failures;                                          \
		}                                                              \
	}                                                                      \
	while (0)

// ---------------------------------------------------------------------------
// 多线程段：真并发下的 atomic<T> 成员 / atomic_flag / spinlock / seq_cst 语义
// ---------------------------------------------------------------------------
cxx14::atomic<int> g_mt4(0);
cxx14::atomic<long long> g_mt8(0);
cxx14::atomic_flag g_mt_flag;
cxx14::spinlock g_mt_spin;
long long g_mt_plain = 0;
long long g_mt_spin_count = 0;
cxx14::atomic<int> g_mt_x(0);
cxx14::atomic<int> g_mt_y(0);
int g_mt_r1 = -1;
int g_mt_r2 = -1;

const int kMtThreads = 4;
const int kMtIters = 100000;

void mt_add4()
{
	for (int i = 0; i < kMtIters; ++i)
		g_mt4.fetch_add(1);
}

void mt_add8()
{
	for (int i = 0; i < kMtIters; ++i)
		g_mt8.fetch_add(1);
}

void mt_flag_guard()
{
	for (int i = 0; i < kMtIters / 4; ++i)
	{
		while (g_mt_flag.test_and_set())
		{
		}
		++g_mt_plain;
		g_mt_flag.clear();
	}
}

void mt_spin_guard()
{
	for (int i = 0; i < kMtIters / 4; ++i)
	{
		g_mt_spin.lock();
		++g_mt_spin_count;
		g_mt_spin.unlock();
	}
}

void mt_dekker_a()
{
	g_mt_x.store(1);
	g_mt_r1 = g_mt_y.load();
}

void mt_dekker_b()
{
	g_mt_y.store(1);
	g_mt_r2 = g_mt_x.load();
}

void
test_integrated_multithread()
{
	std::thread t1(mt_add4), t2(mt_add4), t3(mt_add4), t4(mt_add4);
	t1.join(); t2.join(); t3.join(); t4.join();
	CHECK(g_mt4.load() == kMtThreads * kMtIters);
	std::printf("  integrated atomic<int> 4 threads: %d\n", g_mt4.load());

	std::thread t5(mt_add8), t6(mt_add8), t7(mt_add8), t8(mt_add8);
	t5.join(); t6.join(); t7.join(); t8.join();
	CHECK(g_mt8.load() == static_cast<long long>(kMtThreads) * kMtIters);
	std::printf("  integrated atomic<long long> 4 threads: %lld\n", g_mt8.load());

	std::thread f1(mt_flag_guard), f2(mt_flag_guard);
	std::thread f3(mt_flag_guard), f4(mt_flag_guard);
	f1.join(); f2.join(); f3.join(); f4.join();
	CHECK(g_mt_plain == static_cast<long long>(kMtThreads) * (kMtIters / 4));
	std::printf("  integrated atomic_flag mutex: %lld\n", g_mt_plain);

	std::thread s1(mt_spin_guard), s2(mt_spin_guard);
	std::thread s3(mt_spin_guard), s4(mt_spin_guard);
	s1.join(); s2.join(); s3.join(); s4.join();
	CHECK(g_mt_spin_count == static_cast<long long>(kMtThreads) * (kMtIters / 4));
	std::printf("  integrated spinlock mutex: %lld\n", g_mt_spin_count);

	// seq_cst：两侧不能都读到对方的 0（逐轮配对 1000 轮）
	const int rounds = 1000;
	int both_zero = 0;
	for (int i = 0; i < rounds; ++i)
	{
		g_mt_x.store(0);
		g_mt_y.store(0);
		g_mt_r1 = -1;
		g_mt_r2 = -1;
		std::thread a(mt_dekker_a);
		std::thread b(mt_dekker_b);
		a.join();
		b.join();
		CHECK(g_mt_r1 != -1);
		CHECK(g_mt_r2 != -1);
		if (g_mt_r1 == 0 && g_mt_r2 == 0)
			++both_zero;
	}
	CHECK(both_zero == 0);
	std::printf("  integrated seq_cst Dekker: rounds=%d both_zero=%d\n", rounds, both_zero);
}

} // namespace

int
main()
{
	std::printf("cxx14 <atomic> MSVC integration smoke test\n");

	// 布局：sizeof 必须与底层类型一致（无额外锁）。
	CHECK(sizeof(cxx14::atomic<int>) == sizeof(int));
	CHECK(sizeof(cxx14::atomic<long long>) == sizeof(long long));
	CHECK(sizeof(cxx14::atomic<int*>) == sizeof(int*));
	CHECK(sizeof(cxx14::atomic_flag) == 1);
	CHECK(sizeof(cxx14::spinlock) == 1);

	// atomic<int> 成员
	cxx14::atomic<int> a(0);
	CHECK(a.load() == 0);
	a.store(3);
	CHECK(a.load() == 3);
	CHECK(a.exchange(4) == 3);
	CHECK(a.load() == 4);
	CHECK(a.fetch_add(2) == 4);
	CHECK(a.load() == 6);
	CHECK(a.fetch_sub(1) == 6);
	CHECK(a.load() == 5);
	CHECK(a.fetch_and(3) == 5);
	CHECK(a.load() == 1);
	CHECK(a.fetch_or(6) == 1);
	CHECK(a.load() == 7);
	CHECK(a.fetch_xor(2) == 7);
	CHECK(a.load() == 5);
	a = 10;
	CHECK(a.load() == 10);
	++a;
	CHECK(a.load() == 11);
	a++;
	CHECK(a.load() == 12);
	--a;
	CHECK(a.load() == 11);
	a--;
	CHECK(a.load() == 10);
	a += 5;
	CHECK(a.load() == 15);
	a -= 5;
	CHECK(a.load() == 10);
	a &= 6;
	CHECK(a.load() == 2);
	a |= 5;
	CHECK(a.load() == 7);
	a ^= 1;
	CHECK(a.load() == 6);
	CHECK(a.is_lock_free());
	CHECK(cxx14::atomic_is_lock_free(&a));

	int expected = 6;
	CHECK(a.compare_exchange_strong(expected, 7));
	CHECK(a.load() == 7);
	expected = 100;
	CHECK(!a.compare_exchange_weak(expected, 8));
	CHECK(expected == 7);
	CHECK(a.load() == 7);

	// 自由函数
	cxx14::atomic_store(&a, 21);
	CHECK(cxx14::atomic_load(&a) == 21);
	CHECK(cxx14::atomic_exchange(&a, 22) == 21);
	CHECK(cxx14::atomic_fetch_add(&a, 3) == 22);
	CHECK(a.load() == 25);

	// 8 字节（x86 走 cmpxchg8b 的 _InterlockedCompareExchange64 路径）
	cxx14::atomic<long long> ll(0);
	CHECK(ll.fetch_add(0x1122334455667788LL) == 0);
	CHECK(ll.load() == 0x1122334455667788LL);
	CHECK(ll.is_lock_free());

	// atomic<bool>
	cxx14::atomic<bool> b(false);
	CHECK(!b.load());
	b.store(true);
	CHECK(b.load());
	CHECK(b.exchange(false));
	CHECK(!b.load());

	// atomic_flag
	cxx14::atomic_flag f;
	CHECK(!f.test_and_set());
	CHECK(f.test_and_set());
	f.clear();
	CHECK(!f.test_and_set());
	f.clear();
	cxx14::atomic_flag_test_and_set(&f);
	CHECK(f.test_and_set());
	cxx14::atomic_flag_clear(&f);
	CHECK(!f.test_and_set());
	f.clear();

	// atomic<T*>
	int arr[4] = {0, 1, 2, 3};
	cxx14::atomic<int*> p(&arr[0]);
	CHECK(p.load() == &arr[0]);
	CHECK(p.fetch_add(2) == &arr[0]); // 元素偏移 2
	CHECK(p.load() == &arr[2]);
	CHECK(p.fetch_sub(1) == &arr[2]);
	CHECK(p.load() == &arr[1]);
	p = &arr[3];
	CHECK(p.load() == &arr[3]);

	// spinlock / CXX14_ATOMIC_LOCK_GUARD
	cxx14::spinlock sl;
	sl.lock();
	CHECK(!sl.try_lock());
	sl.unlock();
	CHECK(sl.try_lock());
	sl.unlock();
	{
		cxx14::CXX14_ATOMIC_LOCK_GUARD<cxx14::spinlock> guard(sl);
		CHECK(!sl.try_lock());
	}

	// detail::refcount_ops（shared_ptr 控制块底层接口）
	{
		int count = 0;
		cxx14::detail::refcount_ops<int>::increment(&count);
		CHECK(count == 1);
		CHECK(cxx14::detail::refcount_ops<int>::decrement_and_test(&count));
		CHECK(count == 0);
		CHECK(!cxx14::detail::refcount_ops<int>::decrement_and_test(&count));
		CHECK(count == -1);
		count = 0;
		int zero = 0;
		CHECK(!cxx14::detail::refcount_ops<int>::add_ref_lock(&zero));
		int one_count = 1;
		CHECK(cxx14::detail::refcount_ops<int>::add_ref_lock(&one_count));
		CHECK(one_count == 2);
	}

	// ATOMIC_*_LOCK_FREE 宏与后端一致（MSVC 后端 1/2/4/8 字节恒无锁 → 2）
	CHECK(ATOMIC_INT_LOCK_FREE == 2);
	CHECK(ATOMIC_LLONG_LOCK_FREE == 2);
	CHECK(ATOMIC_POINTER_LOCK_FREE == 2);

	// 后端分派宏检查
	CHECK(CXX14_ATOMIC_SEQ_CST_ONLY == 1);

	test_integrated_multithread();

	std::printf("checks=%d failures=%d\n", g_checks, g_failures);
	if (g_failures == 0)
		std::printf("PASS\n");
	else
		std::printf("FAILED\n");
	return g_failures == 0 ? 0 : 1;
}
