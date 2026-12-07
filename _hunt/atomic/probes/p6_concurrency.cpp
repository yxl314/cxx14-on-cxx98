// p6_concurrency.cpp —— 并发正确性/丢更新/无锁结构探针（C++98 + pthread）
// 覆盖：atomic_flag 自旋锁互斥、atomic<int> 16 线程丢更新、Treiber 栈
// （CAS 无锁 push/pop 完整性）、exchange 序列、shared_ptr 跨线程引用计数、
// refcount_ops/add_ref_lock 并发。
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <pthread.h>
#include <cstdio>
#include <cstdlib>

static int g_fail = 0;
#define CHECK(cond)                                                           \
	do {                                                                  \
		if (!(cond)) {                                                 \
			++g_fail;                                              \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
		}                                                             \
	} while (0)

// ---- 1) atomic_flag 自旋锁 ----
static cxx14::atomic_flag g_lock;
static long long g_plain = 0;
static void *flag_worker(void *arg)
{
	(void)arg;
	for (long i = 0; i < 1000000L; ++i)
	{
		while (g_lock.test_and_set())
		{
		}
		++g_plain;
		g_lock.clear();
	}
	return 0;
}

// ---- 2) atomic<int> 丢更新 ----
static cxx14::atomic<int> g_icount(0);
static void *int_worker(void *arg)
{
	(void)arg;
	for (long i = 0; i < 10000000L; ++i)
		g_icount.fetch_add(1);
	return 0;
}

// ---- 3) Treiber 栈 ----
struct node
{
	node *next;
	int value;
};
static cxx14::atomic<node *> g_head(0);
static cxx14::atomic<long> g_pushed(0);
static cxx14::atomic<long> g_popped(0);
static node *g_nodes = 0;

static void *push_worker(void *arg)
{
	long base = (long)(size_t)arg;
	for (long i = 0; i < 200000L; ++i)
	{
		node *n = &g_nodes[base * 200000L + i];
		n->value = (int)(base * 200000L + i);
		node *old = g_head.load();
		do
		{
			n->next = old;
		} while (!g_head.compare_exchange_weak(old, n));
		g_pushed.fetch_add(1);
	}
	return 0;
}

static void *pop_worker(void *arg)
{
	(void)arg;
	for (;;)
	{
		node *old = g_head.load();
		if (old == 0)
		{
			if (g_pushed.load() >= 8L * 200000L)
				break;
			continue;
		}
		node *next = old->next;
		if (g_head.compare_exchange_weak(old, next))
			g_popped.fetch_add(1);
	}
	return 0;
}

// ---- 4) 引用计数 ----
static cxx14::detail::refcount_ops<int> g_rc_ops;
static int g_rc = 0;
static cxx14::atomic<long> g_rc_ok(0);
static void *rc_worker(void *arg)
{
	(void)arg;
	for (long i = 0; i < 1000000L; ++i)
	{
		g_rc_ops.increment(&g_rc);
		if (g_rc_ops.add_ref_lock(&g_rc))
			g_rc_ok.fetch_add(1);
		(void)g_rc_ops.decrement_and_test(&g_rc);
		(void)g_rc_ops.decrement_and_test(&g_rc); // 净零：每轮 +1 +1 -1 -1
	}
	return 0;
}

// ---- 5) shared_ptr 跨线程复制/销毁（atomic 引用计数路径）----
static void *sp_worker(void *arg)
{
	cxx14::shared_ptr<int> *base = (cxx14::shared_ptr<int> *)arg;
	for (long i = 0; i < 500000L; ++i)
	{
		cxx14::shared_ptr<int> copy(*base);
		CHECK(copy.use_count() >= 1);
		cxx14::shared_ptr<int> copy2(copy);
		(void)copy2;
	}
	return 0;
}

int main()
{
	std::printf("== p6_concurrency: backend=%d ==\n", (int)CXX14_ATOMIC_BACKEND);
	g_lock.clear();
	// 1) flag 互斥
	{
		pthread_t t[8];
		for (long i = 0; i < 8; ++i)
			pthread_create(&t[i], 0, flag_worker, 0);
		for (int i = 0; i < 8; ++i)
			pthread_join(t[i], 0);
		CHECK(g_plain == 8000000LL);
		std::printf("flag-mutex counter=%lld (expect 8000000)\n", g_plain);
	}
	// 2) int 丢更新
	{
		pthread_t t[16];
		for (long i = 0; i < 16; ++i)
			pthread_create(&t[i], 0, int_worker, 0);
		for (int i = 0; i < 16; ++i)
			pthread_join(t[i], 0);
		CHECK(g_icount.load() == 160000000);
		std::printf("int-counter=%d (expect 160000000)\n", g_icount.load());
	}
	// 3) Treiber 栈
	{
		const long P = 8, N = 200000;
		g_nodes = (node *)std::calloc((size_t)(P * N), sizeof(node));
		g_head.store(0);
		g_pushed.store(0);
		g_popped.store(0);
		pthread_t t[8];
		for (long i = 0; i < P; ++i)
			pthread_create(&t[i], 0, push_worker, (void *)(size_t)i);
		pthread_t pop[8];
		for (int i = 0; i < 8; ++i)
			pthread_create(&pop[i], 0, pop_worker, 0);
		for (int i = 0; i < 8; ++i)
			pthread_join(t[i], 0);
		for (int i = 0; i < 8; ++i)
			pthread_join(pop[i], 0);
		std::printf("treiber pushed=%ld popped=%ld left=%ld\n",
		            (long)g_pushed.load(), (long)g_popped.load(),
		            (long)(g_pushed.load() - g_popped.load()));
		CHECK(g_pushed.load() == P * N);
		CHECK(g_popped.load() == P * N);
		std::free(g_nodes);
	}
	// 4) 引用计数（8 线程各 1e6 次 +1/-1 + add_ref_lock）
	{
		g_rc = 1000;
		pthread_t t[8];
		for (long i = 0; i < 8; ++i)
			pthread_create(&t[i], 0, rc_worker, 0);
		for (int i = 0; i < 8; ++i)
			pthread_join(t[i], 0);
		CHECK(g_rc == 1000);
		std::printf("refcount final=%d ok=%ld\n", g_rc, (long)g_rc_ok.load());
	}
	// 5) shared_ptr 跨线程引用计数
	{
		cxx14::shared_ptr<int> sp(new int(7));
		pthread_t t[8];
		for (long i = 0; i < 8; ++i)
			pthread_create(&t[i], 0, sp_worker, &sp);
		for (int i = 0; i < 8; ++i)
			pthread_join(t[i], 0);
		CHECK(sp.use_count() == 1);
		CHECK(*sp == 7);
	}
	std::printf("== p6_concurrency: fail=%d ==\n", g_fail);
	return g_fail == 0 ? 0 : 1;
}
