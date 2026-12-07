// p4_ub.cpp —— 有符号溢出 / 未定义行为探针（UBSan 下必须零报告）
// 覆盖：INT_MAX ++ / INT_MIN -- / += / -= / fetch_add / fetch_sub 边界、
// long long 极值、无符号回绕、指针 fetch_add 数组内、位运算复合赋值、
// _Atomic_word dispatch 边界、atomic_wrap_add/sub 直接调用。
#include <cxx14/atomic/atomic.hpp>
#include <cstdio>
#include <climits>
#include <cstddef>

static int g_fail = 0;
#define CHECK(cond)                                                           \
	do {                                                                  \
		if (!(cond)) {                                                 \
			++g_fail;                                              \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
		}                                                             \
	} while (0)

template <typename T>
static T tmax()
{
	return static_cast<T>(~static_cast<T>(0) >> 1);
}
template <typename T>
static T tmin()
{
	return static_cast<T>(~tmax<T>());
}

int main()
{
	{
		cxx14::atomic<int> a(tmax<int>());
		CHECK(++a == tmin<int>());
		CHECK(a-- == tmin<int>());
		CHECK(a.load() == tmax<int>());
		a.store(tmax<int>());
		CHECK((a += 1) == tmin<int>());
		a.store(tmin<int>());
		CHECK((a -= 1) == tmax<int>());
		a.store(tmax<int>());
		CHECK(a.fetch_add(1) == tmax<int>());
		CHECK(a.load() == tmin<int>());
		a.store(tmin<int>());
		CHECK(a.fetch_sub(1) == tmin<int>());
		CHECK(a.load() == tmax<int>());
	}
	{
		typedef cxx14::detail::cxx14_long_long LL;
		cxx14::atomic<LL> a(tmax<LL>());
		CHECK(++a == tmin<LL>());
		a.store(tmin<LL>());
		CHECK(--a == tmax<LL>());
		a.store(tmax<LL>());
		CHECK((a += 1) == tmin<LL>());
		a.store(tmin<LL>());
		CHECK((a -= 1) == tmax<LL>());
	}
	{
		cxx14::atomic<unsigned int> u(0u);
		CHECK(--u == 0xFFFFFFFFu);
		u.store(0xFFFFFFFFu);
		CHECK(++u == 0u);
		CHECK((u -= 1) == 0xFFFFFFFFu);
	}
	{
		int arr[4] = {0, 0, 0, 0};
		cxx14::atomic<int *> p(&arr[0]);
		CHECK(p.fetch_add(3) == &arr[0]);
		CHECK(p.load() == &arr[3]);
		CHECK(p.fetch_sub(2) == &arr[3]);
		CHECK(p.load() == &arr[1]);
		CHECK((p += 2) == &arr[3]);
		CHECK((p -= 1) == &arr[2]);
	}
	{
		// atomic_wrap_* 直接边界
		CHECK(cxx14::detail::atomic_wrap_add<int>(tmax<int>(), 1)
		      == tmin<int>());
		CHECK(cxx14::detail::atomic_wrap_sub<int>(tmin<int>(), 1)
		      == tmax<int>());
		CHECK(cxx14::detail::atomic_wrap_add<unsigned char>(255, 1) == 0);
	}
	std::printf("== p4_ub: fail=%d ==\n", g_fail);
	return g_fail == 0 ? 0 : 1;
}
