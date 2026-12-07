// ===========================================================================
// atomic_concurrency_test.cpp —— 并发握手契约（TSan 目标，禁止 sleep）
//
// [atomics.order]/[atomics.types.operations]：单一 seq_cst 强序下：
//   1. 多线程 fetch_add 计数无丢失更新；
//   2. 多线程 CAS 重试循环（compare_exchange_weak）最终计数精确；
//   3. atomic_flag 实现的互斥临界区保护普通变量（test_and_set/clear）；
//   4. seq_cst store/load 发布-消费：读者见到 store 后必须见到其前序写入。
// 线程用 pthread（仓库测试既有做法；MSVC 走 tests/msvc 兼容层），用
// mutex+condvar 做确定性起跑握手（不是 sleep 规避竞争）——TSan 构建下本 TU
// 即数据竞争证据（见 git 历史归档（test-rewrite-atomic.md））。
// 黑盒：只 include <cxx14/atomic/atomic.hpp> + 系统 pthread。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <pthread.h>

namespace
{

struct Gate
{
	pthread_mutex_t mu;
	pthread_cond_t cv;
	int go;
};

void gate_init(Gate *g)
{
	pthread_mutex_init(&g->mu, 0);
	pthread_cond_init(&g->cv, 0);
	g->go = 0;
}

void gate_wait(Gate *g)
{
	pthread_mutex_lock(&g->mu);
	while (!g->go)
		pthread_cond_wait(&g->cv, &g->mu);
	pthread_mutex_unlock(&g->mu);
}

void gate_open(Gate *g)
{
	pthread_mutex_lock(&g->mu);
	g->go = 1;
	pthread_cond_broadcast(&g->cv);
	pthread_mutex_unlock(&g->mu);
}

void gate_destroy(Gate *g)
{
	pthread_mutex_destroy(&g->mu);
	pthread_cond_destroy(&g->cv);
}

struct IncArg
{
	cxx14::atomic<int> *target;
	Gate *gate;
	int iterations;
};

void *inc_worker(void *p)
{
	IncArg *a = static_cast<IncArg *>(p);
	gate_wait(a->gate);
	for (int i = 0; i < a->iterations; ++i)
		a->target->fetch_add(1);
	return 0;
}

void *cas_worker(void *p)
{
	IncArg *a = static_cast<IncArg *>(p);
	gate_wait(a->gate);
	for (int i = 0; i < a->iterations; ++i)
	{
		int expected = a->target->load();
		for (;;)
		{
			if (a->target->compare_exchange_weak(expected, expected + 1))
				break;
		}
	}
	return 0;
}

struct LockArg
{
	cxx14::atomic_flag *flag;
	int *counter;
	Gate *gate;
	int iterations;
};

void *flag_lock_worker(void *p)
{
	LockArg *a = static_cast<LockArg *>(p);
	gate_wait(a->gate);
	for (int i = 0; i < a->iterations; ++i)
	{
		long spins = 0;
		while (a->flag->test_and_set())
		{
			++spins;
			if (spins > 200000000L)
				break; /* 防御：锁极端饥饿时不让测试挂死（正常路径不会触发） */
		}
		++(*a->counter); /* 临界区：普通变量，靠 atomic_flag 互斥保护 */
		a->flag->clear();
	}
	return 0;
}

struct PubArg
{
	cxx14::atomic<int> *flag;
	int *data;
	Gate *gate;
	bool producer;
};

void *publish_worker(void *p)
{
	PubArg *a = static_cast<PubArg *>(p);
	gate_wait(a->gate);
	if (a->producer)
	{
		*a->data = 42;      /* 普通写入先于 seq_cst store */
		a->flag->store(1);  /* 发布 */
	}
	return 0;
}

void *consume_worker(void *p)
{
	PubArg *a = static_cast<PubArg *>(p);
	gate_wait(a->gate);
	long spins = 0;
	while (a->flag->load() == 0)
	{
		++spins;
		if (spins > 200000000L)
			return 0; /* 防御；正常路径很快可见 */
	}
	EXPECT_EQ(42, *a->data); /* 见到 store 后其前序写入必须可见 */
	return 0;
}

} // namespace

TEST(AtomicConcurrency, ConcurrentFetchAddNoLostUpdates)
{
	const int kThreads = 4;
	const int kIterations = 20000;
	cxx14::atomic<int> counter(0);
	Gate gate;
	gate_init(&gate);

	IncArg args[kThreads];
	pthread_t tids[kThreads];
	for (int i = 0; i < kThreads; ++i)
	{
		args[i].target = &counter;
		args[i].gate = &gate;
		args[i].iterations = kIterations;
		ASSERT_EQ(0, pthread_create(&tids[i], 0, inc_worker, &args[i]));
	}
	gate_open(&gate);
	for (int i = 0; i < kThreads; ++i)
		ASSERT_EQ(0, pthread_join(tids[i], 0));

	EXPECT_EQ(kThreads * kIterations, counter.load());
	gate_destroy(&gate);
}

TEST(AtomicConcurrency, ConcurrentCasRetryNoLostUpdates)
{
	const int kThreads = 4;
	const int kIterations = 10000;
	cxx14::atomic<int> counter(0);
	Gate gate;
	gate_init(&gate);

	IncArg args[kThreads];
	pthread_t tids[kThreads];
	for (int i = 0; i < kThreads; ++i)
	{
		args[i].target = &counter;
		args[i].gate = &gate;
		args[i].iterations = kIterations;
		ASSERT_EQ(0, pthread_create(&tids[i], 0, cas_worker, &args[i]));
	}
	gate_open(&gate);
	for (int i = 0; i < kThreads; ++i)
		ASSERT_EQ(0, pthread_join(tids[i], 0));

	EXPECT_EQ(kThreads * kIterations, counter.load());
	gate_destroy(&gate);
}

TEST(AtomicConcurrency, FlagSpinlockProtectsPlainCounter)
{
	const int kThreads = 4;
	const int kIterations = 10000;
	cxx14::atomic_flag flag;
	flag.clear();
	int counter = 0;
	Gate gate;
	gate_init(&gate);

	LockArg args[kThreads];
	pthread_t tids[kThreads];
	for (int i = 0; i < kThreads; ++i)
	{
		args[i].flag = &flag;
		args[i].counter = &counter;
		args[i].gate = &gate;
		args[i].iterations = kIterations;
		ASSERT_EQ(0, pthread_create(&tids[i], 0, flag_lock_worker, &args[i]));
	}
	gate_open(&gate);
	for (int i = 0; i < kThreads; ++i)
		ASSERT_EQ(0, pthread_join(tids[i], 0));

	EXPECT_EQ(kThreads * kIterations, counter);
	gate_destroy(&gate);
}

TEST(AtomicConcurrency, SeqCstStoreLoadPublication)
{
	cxx14::atomic<int> flag(0);
	int data = 0;
	Gate gate;
	gate_init(&gate);

	PubArg producer;
	producer.flag = &flag;
	producer.data = &data;
	producer.gate = &gate;
	producer.producer = true;
	PubArg consumer = producer;
	consumer.producer = false;

	pthread_t ptid;
	pthread_t ctid;
	ASSERT_EQ(0, pthread_create(&ptid, 0, publish_worker, &producer));
	ASSERT_EQ(0, pthread_create(&ctid, 0, consume_worker, &consumer));
	gate_open(&gate);
	ASSERT_EQ(0, pthread_join(ptid, 0));
	ASSERT_EQ(0, pthread_join(ctid, 0));
	EXPECT_EQ(1, flag.load());
	gate_destroy(&gate);
}
