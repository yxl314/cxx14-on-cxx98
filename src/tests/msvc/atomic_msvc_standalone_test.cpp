// -*- C++ -*- test.
//
// cxx14 MSVC 原子后端独立测试：**只包含**新后端头
//   <cxx14/detail/atomic/msvc_atomic.hpp>
// 不依赖完整 cxx14 库（不包含 atomic.hpp），用于在 cl.exe / x64 与 x86 上
// 直接验证 MSVC intrinsics 后端的正确性。
//
// 覆盖：
//   1) 1/2/4/8 字节整型的 load/store/exchange/compare_exchange(strong)/
//      fetch_add/fetch_sub/fetch_and/fetch_or/fetch_xor；
//   2) atomic_flag 语义（test_and_set/clear）与用其实现的互斥；
//   3) is_lock_free（运行期 + 编译期）；
//   4) 指针的 load/store/exchange/CAS/fetch_add/fetch_sub（字节偏移）；
//   5) 多线程计数（4 线程）与 CAS 循环（long long / int）；
//   6) seq_cst 栅栏的 Dekker 反例测试（逐轮配对，2000 轮）；
//   7) 8 字节操作在 x86（32 位）下的原子性（cmpxchg8b 路径）。
//
// 编译（VS2022 x64 与 x86 开发者命令提示符）：
//   cl /nologo /std:c++14 /EHsc /utf-8 /O2 atomic_msvc_standalone_test.cpp
// 运行：退出码 0 = 全部通过；FAIL 行给出失败断言。
//
// 单序政策：本后端的全部操作语义固定 seq_cst（无 order 形参）。

#include <cxx14/detail/atomic/msvc_atomic.hpp>

#include <cstddef>
#include <cstdio>
#include <thread>

namespace
{

namespace atm = cxx14::detail::msvc_atomic;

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

// 模 2^N 的 -1（无符号为位全 1；有符号为 -1）。
template <typename T>
inline T
wrap_minus_one()
{
	return static_cast<T>(~static_cast<T>(0));
}

// ---------------------------------------------------------------------------
// 1. 单线程：1/2/4/8 字节整型原语
// ---------------------------------------------------------------------------
template <typename T>
void
test_integral_ops(const char* name)
{
	// 8 字节对齐：同时覆盖 x86 上 8 字节操作的对齐要求。
	alignas(8) T slot = T(0);
	typedef atm::ops<T> O;

	CHECK(sizeof(slot) == sizeof(T));
	CHECK(reinterpret_cast<std::size_t>(&slot) % 8 == 0);

	// load / store
	CHECK(O::load(&slot) == T(0));
	O::store(&slot, T(11));
	CHECK(O::load(&slot) == T(11));

	// exchange
	CHECK(O::exchange(&slot, T(22)) == T(11));
	CHECK(O::load(&slot) == T(22));

	// compare_exchange 成功
	T expected = T(22);
	CHECK(O::compare_exchange(&slot, expected, T(33)));
	CHECK(O::load(&slot) == T(33));
	CHECK(expected == T(22));

	// compare_exchange 失败：把当前值写回 expected
	expected = T(99);
	CHECK(!O::compare_exchange(&slot, expected, T(44)));
	CHECK(expected == T(33));
	CHECK(O::load(&slot) == T(33));

	// fetch_add / fetch_sub（返回旧值）
	O::store(&slot, T(100));
	CHECK(O::fetch_add(&slot, T(5)) == T(100));
	CHECK(O::load(&slot) == T(105));
	CHECK(O::fetch_sub(&slot, T(7)) == T(105));
	CHECK(O::load(&slot) == T(98));

	// 模 2^N 回绕（无符号语义；与 GCC __atomic 同口径）
	O::store(&slot, T(0));
	CHECK(O::fetch_sub(&slot, T(1)) == T(0));
	CHECK(O::load(&slot) == wrap_minus_one<T>());

	// fetch_and / fetch_or / fetch_xor（返回旧值）
	O::store(&slot, T(0x35));
	CHECK(O::fetch_and(&slot, T(0x0F)) == T(0x35));
	CHECK(O::load(&slot) == T(0x05));
	CHECK(O::fetch_or(&slot, T(0x40)) == T(0x05));
	CHECK(O::load(&slot) == T(0x45));
	CHECK(O::fetch_xor(&slot, T(0x0F)) == T(0x45));
	CHECK(O::load(&slot) == T(0x4A));

	std::printf("  integral %-22s ok\n", name);
}

// 有符号类型：负增量与回绕
void
test_signed_negative()
{
	alignas(8) int i = 0;
	atm::ops<int>::store(&i, 10);
	CHECK(atm::ops<int>::fetch_add(&i, -3) == 10);
	CHECK(i == 7);
	CHECK(atm::ops<int>::fetch_sub(&i, -5) == 7);
	CHECK(i == 12);

	alignas(8) long long ll = 1;
	CHECK(atm::ops<long long>::fetch_sub(&ll, 2) == 1);
	CHECK(ll == -1);

	alignas(8) short s = -32768; // 2 字节最小值
	CHECK(atm::ops<short>::fetch_sub(&s, 1) == -32768);
	CHECK(s == 32767); // 模 2^16 回绕

	std::printf("  signed negative/wrap ok\n");
}

// ---------------------------------------------------------------------------
// 2. atomic_flag：test_and_set / clear + 互斥
// ---------------------------------------------------------------------------
void
test_flag()
{
	alignas(8) unsigned char flag = 0;
	CHECK(atm::flag_test_and_set(&flag) == false);
	CHECK(atm::flag_test_and_set(&flag) == true);
	atm::flag_clear(&flag);
	CHECK(atm::flag_test_and_set(&flag) == false);
	atm::flag_clear(&flag);
	CHECK(flag == 0);
	std::printf("  atomic_flag basics ok\n");
}

// ---------------------------------------------------------------------------
// 3. is_lock_free
// ---------------------------------------------------------------------------
void
test_is_lock_free()
{
	CHECK(atm::is_lock_free(1));
	CHECK(atm::is_lock_free(2));
	CHECK(atm::is_lock_free(4));
	CHECK(atm::is_lock_free(8));
	CHECK(!atm::is_lock_free(3));
	CHECK(!atm::is_lock_free(16));

	CHECK(atm::is_lock_free_size<1>::value == 1);
	CHECK(atm::is_lock_free_size<2>::value == 1);
	CHECK(atm::is_lock_free_size<4>::value == 1);
	CHECK(atm::is_lock_free_size<8>::value == 1);
	CHECK(atm::is_lock_free_size<3>::value == 0);
	CHECK(atm::is_lock_free_size<16>::value == 0);
	std::printf("  is_lock_free ok\n");
}

// ---------------------------------------------------------------------------
// 4. 指针原语（fetch_add/fetch_sub 以字节偏移计）
// ---------------------------------------------------------------------------
void
test_pointer_ops()
{
	int arr[8] = {0, 1, 2, 3, 4, 5, 6, 7};
	int* slot = &arr[0]; // 指针对象本身
	CHECK(reinterpret_cast<std::size_t>(&slot) % sizeof(void*) == 0);

	CHECK(atm::ops<int*>::load(&slot) == &arr[0]);
	atm::ops<int*>::store(&slot, &arr[3]);
	CHECK(atm::ops<int*>::load(&slot) == &arr[3]);
	CHECK(atm::ops<int*>::exchange(&slot, &arr[5]) == &arr[3]);
	CHECK(atm::ops<int*>::load(&slot) == &arr[5]);

	int* expected = &arr[5];
	CHECK(atm::ops<int*>::compare_exchange(&slot, expected, &arr[7]));
	CHECK(slot == &arr[7]);
	expected = &arr[0];
	CHECK(!atm::ops<int*>::compare_exchange(&slot, expected, &arr[1]));
	CHECK(expected == &arr[7]); // 失败写回
	CHECK(slot == &arr[7]);

	// 以字节偏移做指针加减（1 个 int = sizeof(int) 字节）
	atm::ops<int*>::store(&slot, &arr[2]);
	CHECK(atm::ops<int*>::fetch_add(&slot, static_cast<std::ptrdiff_t>(2 * sizeof(int))) == &arr[2]);
	CHECK(slot == &arr[4]);
	CHECK(atm::ops<int*>::fetch_sub(&slot, static_cast<std::ptrdiff_t>(3 * sizeof(int))) == &arr[4]);
	CHECK(slot == &arr[1]);
	std::printf("  pointer ops ok\n");
}

// ---------------------------------------------------------------------------
// 5. 多线程计数 + CAS 循环
// ---------------------------------------------------------------------------
alignas(8) long long g_counter8 = 0;
alignas(8) int g_counter4 = 0;
alignas(8) long long g_max_value = 0;
alignas(8) unsigned char g_flag = 0;
alignas(8) long long g_guarded = 0;

const int kThreads = 4;
const int kIters = 100000;

void
worker_counter8()
{
	for (int i = 0; i < kIters; ++i)
		atm::ops<long long>::fetch_add(&g_counter8, 1);
}

void
worker_counter4()
{
	for (int i = 0; i < kIters; ++i)
		atm::ops<int>::fetch_add(&g_counter4, 1);
}

void
worker_cas_max(int base)
{
	for (int i = 0; i < kIters; ++i)
	{
		const long long candidate = static_cast<long long>(base) + i;
		long long old = atm::ops<long long>::load(&g_max_value);
		for (;;)
		{
			if (candidate <= old)
				break;
			if (atm::ops<long long>::compare_exchange(&g_max_value, old, candidate))
				break;
			// 失败：old 已被写回最新值，重试。
		}
	}
}

void
worker_flag_guarded()
{
	for (int i = 0; i < kIters / 4; ++i)
	{
		while (atm::flag_test_and_set(&g_flag))
			atm::cpu_relax();
		++g_guarded; // 非原子读改写，靠 flag 互斥保护
		atm::flag_clear(&g_flag);
	}
}

void
test_multithread()
{
	std::thread t1(worker_counter8), t2(worker_counter8);
	std::thread t3(worker_counter8), t4(worker_counter8);
	t1.join();
	t2.join();
	t3.join();
	t4.join();
	CHECK(g_counter8 == static_cast<long long>(kThreads) * kIters);
	std::printf("  multithread fetch_add 8B: %lld\n", g_counter8);

	std::thread t5(worker_counter4), t6(worker_counter4);
	std::thread t7(worker_counter4), t8(worker_counter4);
	t5.join();
	t6.join();
	t7.join();
	t8.join();
	CHECK(g_counter4 == kThreads * kIters);
	std::printf("  multithread fetch_add 4B: %d\n", g_counter4);

	std::thread m1(worker_cas_max, 0), m2(worker_cas_max, 3);
	std::thread m3(worker_cas_max, 7), m4(worker_cas_max, 11);
	m1.join();
	m2.join();
	m3.join();
	m4.join();
	const long long expect_max = static_cast<long long>(11) + (kIters - 1);
	CHECK(g_max_value == expect_max);
	std::printf("  multithread CAS max: %lld (expect %lld)\n", g_max_value, expect_max);

	std::thread f1(worker_flag_guarded), f2(worker_flag_guarded);
	std::thread f3(worker_flag_guarded), f4(worker_flag_guarded);
	f1.join();
	f2.join();
	f3.join();
	f4.join();
	CHECK(g_guarded == static_cast<long long>(kThreads) * (kIters / 4));
	std::printf("  flag-guarded count: %lld\n", g_guarded);
}

// ---------------------------------------------------------------------------
// 6. seq_cst 栅栏 / Dekker 反例：两个线程不能同时读到对方的 0
//
//   线程 A: x = 1;  thread_fence();  r1 = load(y);
//   线程 B: y = 1;  thread_fence();  r2 = load(x);
//   seq_cst 下 r1 == 0 && r2 == 0 不可能同时发生（逐轮配对检查）。
// ---------------------------------------------------------------------------
alignas(8) int g_dx = 0;
alignas(8) int g_dy = 0;
int g_dekker_r1 = -1;
int g_dekker_r2 = -1;

void
dekker_store_a()
{
	atm::ops<int>::store(&g_dx, 1);
	atm::thread_fence();
	g_dekker_r1 = atm::ops<int>::load(&g_dy);
}

void
dekker_store_b()
{
	atm::ops<int>::store(&g_dy, 1);
	atm::thread_fence();
	g_dekker_r2 = atm::ops<int>::load(&g_dx);
}

void
test_fences()
{
	const int rounds = 2000;
	int both_zero = 0;
	for (int i = 0; i < rounds; ++i)
	{
		g_dx = 0;
		g_dy = 0;
		g_dekker_r1 = -1;
		g_dekker_r2 = -1;
		std::thread a(dekker_store_a);
		std::thread b(dekker_store_b);
		a.join();
		b.join();
		CHECK(g_dekker_r1 != -1);
		CHECK(g_dekker_r2 != -1);
		if (g_dekker_r1 == 0 && g_dekker_r2 == 0)
			++both_zero;
	}
	CHECK(both_zero == 0);
	std::printf("  fence Dekker ok: rounds=%d both_zero=%d\n", rounds, both_zero);
}

// ---------------------------------------------------------------------------
// 7. x86 8 字节原子性（多线程 long long 计数已覆盖 cmpxchg8b 路径；
//    这里再做单线程宽值测试并检查 8 字节对齐的局部对象）
// ---------------------------------------------------------------------------
void
test_8byte_atomicity()
{
	alignas(8) long long v = 0;
	CHECK(reinterpret_cast<std::size_t>(&v) % 8 == 0);
	atm::ops<long long>::store(&v, 0x1122334455667788LL);
	CHECK(atm::ops<long long>::load(&v) == 0x1122334455667788LL);
	CHECK(atm::ops<long long>::fetch_add(&v, -0x100000000LL) == 0x1122334455667788LL);
	CHECK(atm::ops<long long>::load(&v)
	      == static_cast<long long>(0x1122334455667788ULL - 0x100000000ULL));
	std::printf("  8-byte atomicity ok\n");
}

} // namespace

int
main()
{
	std::printf("cxx14 MSVC atomic backend standalone test\n");

	test_integral_ops<unsigned char>("uint8");
	test_integral_ops<unsigned short>("uint16");
	test_integral_ops<unsigned int>("uint32");
	test_integral_ops<unsigned long long>("uint64");
	test_integral_ops<char>("char");
	test_integral_ops<short>("short");
	test_integral_ops<int>("int");
	test_integral_ops<long>("long");
	test_integral_ops<long long>("long long");
	test_integral_ops<wchar_t>("wchar_t");
	test_signed_negative();

	test_flag();
	test_is_lock_free();
	test_pointer_ops();
	test_8byte_atomicity();
	test_multithread();
	test_fences();

	std::printf("checks=%d failures=%d\n", g_checks, g_failures);
	if (g_failures == 0)
		std::printf("PASS\n");
	else
		std::printf("FAILED\n");
	return g_failures == 0 ? 0 : 1;
}
