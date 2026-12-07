// p7_alias.cpp —— 全部 35 个 atomic_* 类型别名/自由函数/头文件自足性编译与运行检查
#include <cxx14/atomic/atomic.hpp>
#include <cstdio>
#include <cstddef>

static int g_fail = 0;
#define CHECK(cond)                                                           \
	do {                                                                  \
		if (!(cond)) {                                                 \
			++g_fail;                                              \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
		}                                                             \
	} while (0)

template <typename A>
static void basic()
{
	typedef typename A::value_type V;
	A a;
	V v = V();
	a.store(v);
	CHECK(a.load() == v);
	CHECK(a.exchange(v) == v);
	CHECK(a.is_lock_free() == a.is_lock_free());
	CHECK(cxx14::atomic_is_lock_free(&a) == a.is_lock_free());
}

int main()
{
	basic<cxx14::atomic_bool>();
	basic<cxx14::atomic_char>();
	basic<cxx14::atomic_schar>();
	basic<cxx14::atomic_uchar>();
	basic<cxx14::atomic_short>();
	basic<cxx14::atomic_ushort>();
	basic<cxx14::atomic_int>();
	basic<cxx14::atomic_uint>();
	basic<cxx14::atomic_long>();
	basic<cxx14::atomic_ulong>();
	basic<cxx14::atomic_llong>();
	basic<cxx14::atomic_ullong>();
	basic<cxx14::atomic_wchar_t>();
	basic<cxx14::atomic_int_least8_t>();
	basic<cxx14::atomic_uint_least8_t>();
	basic<cxx14::atomic_int_least16_t>();
	basic<cxx14::atomic_uint_least16_t>();
	basic<cxx14::atomic_int_least32_t>();
	basic<cxx14::atomic_uint_least32_t>();
	basic<cxx14::atomic_int_least64_t>();
	basic<cxx14::atomic_uint_least64_t>();
	basic<cxx14::atomic_int_fast8_t>();
	basic<cxx14::atomic_uint_fast8_t>();
	basic<cxx14::atomic_int_fast16_t>();
	basic<cxx14::atomic_uint_fast16_t>();
	basic<cxx14::atomic_int_fast32_t>();
	basic<cxx14::atomic_uint_fast32_t>();
	basic<cxx14::atomic_int_fast64_t>();
	basic<cxx14::atomic_uint_fast64_t>();
	basic<cxx14::atomic_intptr_t>();
	basic<cxx14::atomic_uintptr_t>();
	basic<cxx14::atomic_size_t>();
	basic<cxx14::atomic_intmax_t>();
	basic<cxx14::atomic_uintmax_t>();
	basic<cxx14::atomic_ptrdiff_t>();
	basic<cxx14::atomic<int *> >();
	basic<cxx14::atomic<void *> >();
	// 自由函数（整型 + 指针）
	{
		cxx14::atomic_int a(1);
		CHECK(cxx14::atomic_fetch_add(&a, 2) == 1);
		CHECK(cxx14::atomic_fetch_sub(&a, 1) == 3);
		CHECK(cxx14::atomic_fetch_and(&a, 1) == 2);
		CHECK(cxx14::atomic_fetch_or(&a, 4) == 0);
		CHECK(cxx14::atomic_fetch_xor(&a, 1) == 4);
		CHECK(cxx14::atomic_load(&a) == 5);
		cxx14::atomic_store(&a, 7);
		CHECK(cxx14::atomic_exchange(&a, 9) == 7);
		int e = 9;
		CHECK(cxx14::atomic_compare_exchange_weak(&a, &e, 11));
		CHECK(e == 9);
		e = 11;
		CHECK(cxx14::atomic_compare_exchange_strong(&a, &e, 13));
		{
			cxx14::atomic_flag f;
			f.clear();
			CHECK(cxx14::atomic_flag_test_and_set(&f) == false);
			cxx14::atomic_flag_clear(&f);
		}
	}
	// ATOMIC_*_LOCK_FREE 宏全部存在
	{
		int v = ATOMIC_BOOL_LOCK_FREE + ATOMIC_CHAR_LOCK_FREE +
		        ATOMIC_CHAR16_T_LOCK_FREE + ATOMIC_CHAR32_T_LOCK_FREE +
		        ATOMIC_WCHAR_T_LOCK_FREE + ATOMIC_SHORT_LOCK_FREE +
		        ATOMIC_INT_LOCK_FREE + ATOMIC_LONG_LOCK_FREE +
		        ATOMIC_LLONG_LOCK_FREE + ATOMIC_POINTER_LOCK_FREE;
		CHECK(v >= 0);
	}
	std::printf("== p7_alias: fail=%d backend=%d ==\n", g_fail,
	            (int)CXX14_ATOMIC_BACKEND);
	return g_fail == 0 ? 0 : 1;
}
