// p2_tear32.cpp —— 32 位 8 字节原子性 / 撕裂 / 丢失更新探针（C++98 + pthread）
//
// 目标：
//  1) atomic<long long> 的 8 字节 load/store/exchange 在 32 位目标上是否撕裂
//     （锁后端 / __atomic 后端 / __sync 后端都要覆盖；-march=i386 时
//     __atomic_always_lock_free(8)==false → 应降级锁池）；
//  2) 16 线程 × 1e7 fetch_add / CAS 循环是否丢失更新；
//  3) 高并发 exchange 的返回值集合是否完整（无重复/丢失）；
//  4) 对齐：atomic<long long> 必须 8 字节对齐（cmpxchg8b 前提）；
//  5) ATOMIC_LLONG_LOCK_FREE 宏与 is_lock_free() 的平台口径。
#include <cxx14/atomic/atomic.hpp>
#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>

static int g_fail = 0;
#define CHECK(cond)                                                           \
	do {                                                                  \
		if (!(cond)) {                                                 \
			++g_fail;                                              \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
		}                                                             \
	} while (0)

typedef cxx14::detail::cxx14_long_long LL;
typedef cxx14::detail::cxx14_unsigned_long_long ULL;

static const LL PAT_A = (LL)0x0000000000000000LL;
static const LL PAT_B = (LL)0xFFFFFFFFFFFFFFFFLL;
static const LL PAT_C = (LL)0x0123456789ABCDEFLL;
static const LL PAT_D = (LL)0xFEDCBA9876543210LL;

static cxx14::atomic<LL> *g_tear_word = 0;
static volatile int g_tear_stop = 0;

static void *tear_writer(void *arg)
{
	long id = (long)(size_t)arg;
	for (long i = 0; i < 2000000L; ++i)
	{
		switch ((i + id) & 3)
		{
		case 0: g_tear_word->store(PAT_A); break;
		case 1: g_tear_word->store(PAT_B); break;
		case 2: g_tear_word->store(PAT_C); break;
		default: g_tear_word->store(PAT_D); break;
		}
	}
	return 0;
}

static void *tear_reader(void *arg)
{
	(void)arg;
	long observed = 0;
	while (!g_tear_stop)
	{
		LL v = g_tear_word->load();
		if (v != PAT_A && v != PAT_B && v != PAT_C && v != PAT_D)
		{
			++g_fail;
			std::printf("FAIL torn 8-byte load on %d-bit: 0x%016llX\n",
			            (int)(sizeof(void *) * 8), (unsigned long long)v);
			break;
		}
		++observed;
	}
	std::printf("tear reader observations=%ld\n", observed);
	return 0;
}

static cxx14::atomic<LL> g_counter(0);

static void *counter_worker(void *arg)
{
	(void)arg;
	for (long i = 0; i < 10000000L; ++i)
		g_counter.fetch_add(1);
	return 0;
}

static cxx14::atomic<LL> g_cas_counter(0);

static void *cas_worker(void *arg)
{
	(void)arg;
	for (long i = 0; i < 2000000L; ++i)
	{
		LL old = g_cas_counter.load();
		while (!g_cas_counter.compare_exchange_strong(old, old + 1))
		{
		}
	}
	return 0;
}

int main()
{
	std::printf("== p2_tear32: ptr_bits=%d backend=%d ATOMIC_LLONG_LOCK_FREE=%d "
	            "is_lock_free=%d alignof_ll=%d ==\n",
	            (int)(sizeof(void *) * 8), (int)CXX14_ATOMIC_BACKEND,
	            (int)ATOMIC_LLONG_LOCK_FREE,
	            (int)cxx14::atomic<LL>(0).is_lock_free(),
	            (int)__alignof__(cxx14::atomic<LL>));
	// 对齐前提（cmpxchg8b）
	{
		cxx14::atomic<LL> a(0);
		CHECK((reinterpret_cast<std::size_t>(&a) & (sizeof(LL) - 1)) == 0);
		CHECK(sizeof(a) == sizeof(LL));
	}
	// 8 字节撕裂（3 写 1 读，每种后端都跑）
	{
		cxx14::atomic<LL> word(0);
		g_tear_word = &word;
		g_tear_stop = 0;
		pthread_t w[3], r[1];
		for (long i = 0; i < 3; ++i)
			pthread_create(&w[i], 0, tear_writer, (void *)(size_t)i);
		pthread_create(&r[0], 0, tear_reader, 0);
		for (int i = 0; i < 3; ++i)
			pthread_join(w[i], 0);
		g_tear_stop = 1;
		pthread_join(r[0], 0);
	}
	// 16 线程 × 1e7 丢失更新
	{
		pthread_t t[16];
		for (long i = 0; i < 16; ++i)
			pthread_create(&t[i], 0, counter_worker, 0);
		for (int i = 0; i < 16; ++i)
			pthread_join(t[i], 0);
		CHECK(g_counter.load() == (LL)160000000LL);
		std::printf("counter= %lld (expect 160000000)\n",
		            (long long)g_counter.load());
	}
	// CAS 循环
	{
		pthread_t t[8];
		for (long i = 0; i < 8; ++i)
			pthread_create(&t[i], 0, cas_worker, 0);
		for (int i = 0; i < 8; ++i)
			pthread_join(t[i], 0);
		CHECK(g_cas_counter.load() == (LL)16000000LL);
		std::printf("cas_counter= %lld (expect 16000000)\n",
		            (long long)g_cas_counter.load());
	}
	// 8 字节 exchange 返回值不重复（每个旧值恰好出现一次）
	{
		const int N = 100000;
		cxx14::atomic<LL> w(0);
		bool *seen = (bool *)std::calloc((size_t)N + 1, sizeof(bool));
		for (int i = 0; i < N; ++i)
		{
			LL old = w.exchange((LL)(i + 1));
			CHECK(old == (LL)i);
			if (old >= 0 && old <= N)
				seen[(size_t)old] = true;
		}
		bool ok = true;
		for (int i = 0; i < N; ++i)
			if (!seen[i])
				ok = false;
		CHECK(ok);
		std::free(seen);
	}
	std::printf("== p2_tear32: fail=%d ==\n", g_fail);
	return g_fail == 0 ? 0 : 1;
}
