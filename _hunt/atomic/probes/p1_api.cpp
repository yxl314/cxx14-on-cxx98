// p1_api.cpp —— atomic 模块 API 语义探针（C++98；对齐 C++14 std::atomic 可观察语义）
// 覆盖：默认零初始化、load/store/exchange/CAS 成功与失败写回、fetch_* 返回值、
// operator++/--/复合赋值返回值、二补回绕边界、is_lock_free 与 ATOMIC_*_LOCK_FREE
// 一致性、sizeof/alignof、自由函数、atomic_flag、_Atomic_word dispatch、refcount_ops、
// futex 基础语义。
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/atomic/atomic_futex.hpp>
#include <cxx14/detail/platform/compiler/atomicity.hpp>
#include <cstdio>
#include <cstdlib>
#include <climits>

static int g_fail = 0;
static int g_checks = 0;
#define CHECK(cond)                                                           \
	do {                                                                  \
		++g_checks;                                                    \
		if (!(cond)) {                                                 \
			++g_fail;                                              \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
		}                                                             \
	} while (0)

template <typename T>
static void check_integral(const char *name)
{
	typedef cxx14::atomic<T> A;
	{
		A a;
		CHECK(a.load() == T(0)); // 文档化差异：默认零初始化
	}
	{
		A a(T(1));
		CHECK(a.load() == T(1));
		CHECK(a.exchange(T(2)) == T(1));
		CHECK(a.load() == T(2));
		T expected = T(2);
		CHECK(a.compare_exchange_strong(expected, T(3)));
		CHECK(expected == T(2));
		CHECK(a.load() == T(3));
		expected = T(99);
		CHECK(!a.compare_exchange_strong(expected, T(4)));
		CHECK(expected == T(3)); // 失败写回当前值
		CHECK(a.load() == T(3));
		expected = T(99);
		CHECK(!a.compare_exchange_weak(expected, T(4)));
		CHECK(expected == T(3));
		CHECK(a.fetch_add(T(1)) == T(3));
		CHECK(a.load() == T(4));
		CHECK(a.fetch_sub(T(1)) == T(4));
		CHECK(a.load() == T(3));
		T v = T(3);
		v = static_cast<T>(v & T(1));
		CHECK(a.fetch_and(T(1)) == T(3));
		CHECK(a.load() == v);
		a.store(T(3));
		CHECK(a.fetch_or(T(4)) == T(3));
		CHECK(a.load() == T(7));
		CHECK(a.fetch_xor(T(2)) == T(7));
		CHECK(a.load() == T(5));
		// operator 返回值（新值）
		a.store(T(10));
		CHECK(++a == T(11));
		CHECK(a++ == T(11));
		CHECK(a.load() == T(12));
		CHECK(--a == T(11));
		CHECK(a-- == T(11));
		CHECK(a.load() == T(10));
		CHECK((a += T(5)) == T(15));
		CHECK((a -= T(5)) == T(10));
		CHECK((a |= T(3)) == T(11));
		a.store(T(11));
		CHECK((a &= T(9)) == T(9));
		CHECK((a ^= T(3)) == T(10));
	}
	// 二补回绕：signed 类型 ++ 越过最大值 / -- 越过最小值（UBSan 下必须无 UB）
	{
		A a;
		a.store(static_cast<T>(~static_cast<T>(0) >> 1)); // max
		T r = ++a;
		CHECK(r == static_cast<T>(static_cast<unsigned long long>(
		                  static_cast<T>(~static_cast<T>(0) >> 1))
		                  + 1ULL)); // 二补回绕：max + 1 == min（无 UB）
		a.store(static_cast<T>(~static_cast<T>(0) >> 1));
		CHECK((a += T(1)) == static_cast<T>(static_cast<unsigned long long>(
		                           static_cast<T>(~static_cast<T>(0) >> 1))
		                           + 1ULL));
		a.store(T(0));
		CHECK((a -= T(1)) == static_cast<T>(~static_cast<T>(0)));
	}
	// 宽类型
	{
		A a;
		CHECK(sizeof(a) == sizeof(T));
		CHECK(cxx14::atomic_is_lock_free(&a) == a.is_lock_free());
	}
	std::printf("integral %-20s checks=%d fail=%d\n", name, g_checks, g_fail);
}

static void check_pointer()
{
	typedef cxx14::atomic<int *> A;
	int arr[16];
	for (int i = 0; i < 16; ++i)
		arr[i] = i;
	A a;
	CHECK(a.load() == static_cast<int *>(0));
	CHECK(a.is_lock_free() == (ATOMIC_POINTER_LOCK_FREE != 0));
	int *p = &arr[0];
	a.store(p);
	CHECK(a.exchange(&arr[1]) == p);
	CHECK(a.load() == &arr[1]);
	int *expected = &arr[1];
	CHECK(a.compare_exchange_strong(expected, &arr[2]));
	CHECK(expected == &arr[1]);
	CHECK(a.load() == &arr[2]);
	expected = &arr[7];
	CHECK(!a.compare_exchange_strong(expected, &arr[3]));
	CHECK(expected == &arr[2]);
	CHECK(a.fetch_add(1) == &arr[2]);
	CHECK(a.load() == &arr[3]);
	CHECK(a.fetch_sub(2) == &arr[3]);
	CHECK(a.load() == &arr[1]);
	CHECK(++a == &arr[2]);
	CHECK(a++ == &arr[2]);
	CHECK(a.load() == &arr[3]);
	CHECK(--a == &arr[2]);
	CHECK(a-- == &arr[2]);
	CHECK(a.load() == &arr[1]);
	CHECK((a += 2) == &arr[3]);
	CHECK((a -= 2) == &arr[1]);
	// 自由函数
	cxx14::atomic_store(&a, &arr[4]);
	CHECK(cxx14::atomic_load(&a) == &arr[4]);
	CHECK(cxx14::atomic_exchange(&a, &arr[5]) == &arr[4]);
	expected = &arr[5];
	CHECK(cxx14::atomic_compare_exchange_strong(&a, &expected, &arr[6]));
	CHECK(expected == &arr[5]);
	CHECK(cxx14::atomic_fetch_add(&a, 1) == &arr[6]);
	CHECK(cxx14::atomic_fetch_sub(&a, 1) == &arr[7]);
	std::printf("pointer checks=%d fail=%d\n", g_checks, g_fail);
}

static void check_bool()
{
	typedef cxx14::atomic<bool> A;
	A a;
	CHECK(a.load() == false);
	a.store(true);
	CHECK(a.load() == true);
	CHECK(a.exchange(false) == true);
	bool expected = false;
	CHECK(a.compare_exchange_strong(expected, true));
	CHECK(expected == false);
	expected = false;
	CHECK(!a.compare_exchange_strong(expected, false));
	CHECK(expected == true);
	std::printf("bool checks=%d fail=%d\n", g_checks, g_fail);
}

static void check_flag()
{
	cxx14::atomic_flag f;
	CHECK(f.test_and_set() == false); // 文档化差异：默认清零
	CHECK(f.test_and_set() == true);
	f.clear();
	CHECK(f.test_and_set() == false);
	cxx14::atomic_flag_test_and_set(&f);
	cxx14::atomic_flag_clear(&f);
	CHECK(f.test_and_set() == false);
	std::printf("flag checks=%d fail=%d\n", g_checks, g_fail);
}

static void check_dispatch_and_refcount()
{
	// _Atomic_word dispatch（libstdc++ 兼容名）
	_Atomic_word w = 5;
	CHECK(::__exchange_and_add(&w, 3) == 5);
	CHECK(w == 8);
	::__atomic_add(&w, 2);
	CHECK(w == 10);
	CHECK(::__exchange_and_add_dispatch(&w, -10) == 10);
	CHECK(w == 0);
	::__atomic_add_dispatch(&w, 1);
	CHECK(w == 1);
	// refcount_ops
	int rc = 2;
	cxx14::detail::refcount_ops<int>::increment(&rc);
	CHECK(rc == 3);
	CHECK(cxx14::detail::refcount_ops<int>::load(&rc) == 3);
	CHECK(cxx14::detail::refcount_ops<int>::load_relaxed(&rc) == 3);
	CHECK(cxx14::detail::refcount_ops<int>::add_ref_lock(&rc));
	CHECK(rc == 4);
	CHECK(!cxx14::detail::refcount_ops<int>::decrement_and_test(&rc));
	CHECK(rc == 3);
	int z = 1;
	CHECK(cxx14::detail::refcount_ops<int>::decrement_and_test(&z));
	CHECK(z == 0);
	CHECK(!cxx14::detail::refcount_ops<int>::add_ref_lock(&z));
	CHECK(z == 0);
	// atomic_contract 包装
	int cw = 0;
	cxx14::atomic_contract::atomic_ref_add(&cw, 4);
	CHECK(cw == 4);
	CHECK(cxx14::atomic_contract::atomic_ref_exchange_add(&cw, 1) == 4);
	cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	CHECK(cxx14::atomic_contract::atomic_ref_load_relaxed(&cw) == 5);
	int exp = 5;
	CHECK(cxx14::atomic_contract::atomic_ref_compare_exchange(&cw, exp, 7));
	CHECK(cw == 7);
	std::printf("dispatch/refcount checks=%d fail=%d\n", g_checks, g_fail);
}

static void check_futex_basic()
{
	typedef cxx14::detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED<> F;
	F f(0u);
	CHECK(f._M_load() == 0u);
	// 值已满足：立即返回 true
	CHECK(f._M_load_when_equal_for(0u, 10LL) == true);
	// 超时必须返回 false（值未变化）
	CHECK(f._M_load_when_equal_for(1u, 1000LL) == false);
	// 绝对时间（过去）→ false
	CHECK(f._M_load_when_equal_until(1u, 0LL) == false);
	// 更改值后：_M_store_notify_all 不挂起
	f._M_store_notify_all(5u);
	CHECK(f._M_load() == 5u);
	f._M_load_when_equal(5u);
	CHECK(f._M_load_when_not_equal(6u) == 5u);
	std::printf("futex-basic checks=%d fail=%d\n", g_checks, g_fail);
}

int main()
{
	check_integral<char>("char");
	check_integral<signed char>("schar");
	check_integral<unsigned char>("uchar");
	check_integral<short>("short");
	check_integral<unsigned short>("ushort");
	check_integral<int>("int");
	check_integral<unsigned int>("uint");
	check_integral<long>("long");
	check_integral<unsigned long>("ulong");
	check_integral<cxx14::detail::cxx14_long_long>("llong");
	check_integral<cxx14::detail::cxx14_unsigned_long_long>("ullong");
	check_integral<wchar_t>("wchar_t");
	check_pointer();
	check_bool();
	check_flag();
	check_dispatch_and_refcount();
	check_futex_basic();
	std::printf("== p1_api: checks=%d fail=%d backend=%d ==\n", g_checks, g_fail,
	            (int)CXX14_ATOMIC_BACKEND);
	return g_fail == 0 ? 0 : 1;
}
