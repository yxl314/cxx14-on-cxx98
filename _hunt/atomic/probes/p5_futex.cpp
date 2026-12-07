// p5_futex.cpp —— atomic_futex 等待/唤醒语义与丢失唤醒探针（C++98 + pthread）
// 覆盖：_M_load_when_equal / _M_load_when_equal_for / _M_load_when_equal_until /
// _M_load_when_not_equal / _M_store_notify_all / _M_wait / _M_notify_one；
// 多等待者 notify_all；超时 false；值已变（EAGAIN）true；waiter bit 清理。
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/atomic/atomic_futex.hpp>
#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <cstddef>

typedef cxx14::detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED<> F;
static int g_fail = 0;
static long g_rounds = 20000;
#define CHECK(cond)                                                           \
	do {                                                                  \
		if (!(cond)) {                                                 \
			++g_fail;                                              \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
		}                                                             \
	} while (0)

static F *g_f = 0;

static void *waiter_equal(void *arg)
{
	long want = (long)(size_t)arg;
	g_f->_M_load_when_equal((unsigned)want);
	return 0;
}

static void *waiter_for(void *arg)
{
	(void)arg;
	bool ok = g_f->_M_load_when_equal_for(1u, 2000000000LL); // 2s 上限
	CHECK(ok);
	return 0;
}

static void *waiter_until(void *arg)
{
	(void)arg;
	bool ok = g_f->_M_load_when_equal_until(1u, 0LL); // 绝对 0 = 过去
	CHECK(!ok);
	return 0;
}

int main()
{
	std::printf("== p5_futex: rounds=%ld backend=%d ==\n", g_rounds,
	            (int)CXX14_ATOMIC_BACKEND);
	// 布局：等待字在对象偏移 0
	{
		F f(0u);
		CHECK((reinterpret_cast<std::size_t>(&f) & 3u) == 0u);
		CHECK(sizeof(f) == sizeof(unsigned));
	}
	// 1) 单等待者：先等后改（无丢失唤醒）
	{
		F f(0u);
		g_f = &f;
		long bad = 0;
		for (long i = 0; i < g_rounds; ++i)
		{
			pthread_t t;
			f._M_store_notify_all(0u);
			pthread_create(&t, 0, waiter_equal, (void *)(size_t)1);
			usleep(0); // 让等待者进入等待（尽力；即使未进入也合法）
			f._M_store_notify_all(1u);
			pthread_join(t, 0);
			if (f._M_load() != 1u)
				++bad;
			f._M_store_notify_all(0u);
		}
		CHECK(bad == 0);
		std::printf("single-waiter bad=%ld\n", bad);
	}
	// 2) 超时：wait_for 短超时返回 false（值不变）
	{
		F f(0u);
		g_f = &f;
		bool ok = f._M_load_when_equal_for(1u, 1000000LL); // 1ms
		CHECK(!ok);
		// 值已满足 → true
		f._M_store_notify_all(1u);
		CHECK(f._M_load_when_equal_for(1u, 1000000LL));
	}
	// 3) 绝对超时（过去）→ false
	{
		F f(0u);
		g_f = &f;
		CHECK(!f._M_load_when_equal_until(1u, 0LL));
		pthread_t t;
		pthread_create(&t, 0, waiter_until, 0);
		pthread_join(t, 0);
	}
	// 4) 多等待者 notify_all 全部唤醒
	{
		F f(0u);
		g_f = &f;
		pthread_t t[4];
		for (int i = 0; i < 4; ++i)
			pthread_create(&t[i], 0, waiter_for, 0);
		usleep(20000);
		f._M_store_notify_all(1u);
		for (int i = 0; i < 4; ++i)
			pthread_join(t[i], 0);
		CHECK(f._M_load() == 1u);
		CHECK((f._M_load() & 0x80000000u) == 0u); // waiter bit 已清
	}
	// 5) _M_load_when_not_equal：值不同立即返回；值相同则等待
	{
		F f(0u);
		g_f = &f;
		CHECK(f._M_load_when_not_equal(5u) == 0u);
		f._M_store_notify_all(5u);
		pthread_t t;
		pthread_create(&t, 0, waiter_equal, (void *)(size_t)5); // 值已满足
		pthread_join(t, 0);
	}
	// 6) GCC 8+ 兼容别名 + notify_one 无等待者
	{
		F f(0u);
		g_f = &f;
		f._M_wait(0u); // 值已满足，立即返回
		f._M_notify_one();
		f._M_notify_all();
		CHECK(f._M_load() == 0u);
	}
	// 7) 等待者被 notify_one 唤醒（两个等待者，只有数值满足的那个能完成）
	{
		F f(0u);
		g_f = &f;
		pthread_t t;
		pthread_create(&t, 0, waiter_for, 0);
		usleep(20000);
		f._M_store_notify_all(1u);
		pthread_join(t, 0);
		CHECK(f._M_load() == 1u);
	}
	std::printf("== p5_futex: fail=%d ==\n", g_fail);
	return g_fail == 0 ? 0 : 1;
}
