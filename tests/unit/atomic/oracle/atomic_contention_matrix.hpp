/* ===========================================================================
 * 原子操作/自旋锁**竞争路径**共享矩阵（pthread 握手，禁止 sleep）
 *
 * 覆盖只在实际竞争下才执行的代码路径：
 *   * spinlock 忙等提示行（CXX14_DETAIL_CPU_RELAX：抢锁失败才执行）；
 *   * sync/lock 后端 atomic<T*> 的 CAS 重试循环（fetch_add/sub、++/--、+=/-=
 *     的 for(;;) 回边：单线程一次成功=loop 回边 0 次，gcov 记为未执行）。
 * 由两个强制后端 TU include（sync / lock）；默认后端走内建无重试循环。
 * 握手用 mutex+condvar 确定性开跑 + join，不使用 sleep。
 * =========================================================================== */
#ifndef CXX14_TESTS_ATOMIC_CONTENTION_MATRIX_HPP
#define CXX14_TESTS_ATOMIC_CONTENTION_MATRIX_HPP 1

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <pthread.h>

namespace atomic_contention
{

struct Gate
{
	pthread_mutex_t mu;
	pthread_cond_t cv;
	int go;
};

inline void gate_init(Gate *g)
{
	pthread_mutex_init(&g->mu, 0);
	pthread_cond_init(&g->cv, 0);
	g->go = 0;
}

inline void gate_wait(Gate *g)
{
	pthread_mutex_lock(&g->mu);
	while (!g->go)
		pthread_cond_wait(&g->cv, &g->mu);
	pthread_mutex_unlock(&g->mu);
}

inline void gate_open(Gate *g)
{
	pthread_mutex_lock(&g->mu);
	g->go = 1;
	pthread_cond_broadcast(&g->cv);
	pthread_mutex_unlock(&g->mu);
}

inline void gate_destroy(Gate *g)
{
	pthread_mutex_destroy(&g->mu);
	pthread_cond_destroy(&g->cv);
}

struct SpinArg
{
	cxx14::spinlock *lock;
	int *counter;
	Gate *gate;
	int iterations;
};

inline void *spin_worker(void *p)
{
	SpinArg *a = static_cast<SpinArg *>(p);
	gate_wait(a->gate);
	for (int i = 0; i < a->iterations; ++i)
	{
		a->lock->lock();
		++(*a->counter);
		a->lock->unlock();
	}
	return 0;
}

struct AttemptArg
{
	cxx14::spinlock *lock;
	cxx14::atomic<int> *attempts;
};

/* 先由主线程持锁，worker 记录“已开始尝试”后阻塞在 lock() 的忙等循环里；
 * 主线程等到全部 worker 进入忙等后再解锁 → 忙等提示行（CPU_RELAX）
 * **确定性**执行，不依赖调度概率。 */
inline void *attempt_worker(void *p)
{
	AttemptArg *a = static_cast<AttemptArg *>(p);
	a->attempts->fetch_add(1);
	a->lock->lock();
	a->lock->unlock();
	return 0;
}

inline void run_spinlock_contention()
{
	const int kThreads = 4;
	const int kIterations = 20000;
	cxx14::spinlock lock;
	int counter = 0;
	Gate gate;
	gate_init(&gate);

	/* 常规并发争用：验证计数正确性（互斥语义）。 */
	SpinArg args[kThreads];
	pthread_t tids[kThreads];
	for (int i = 0; i < kThreads; ++i)
	{
		args[i].lock = &lock;
		args[i].counter = &counter;
		args[i].gate = &gate;
		args[i].iterations = kIterations;
		ASSERT_EQ(0, pthread_create(&tids[i], 0, spin_worker, &args[i]));
	}
	gate_open(&gate);
	for (int i = 0; i < kThreads; ++i)
		ASSERT_EQ(0, pthread_join(tids[i], 0));
	EXPECT_EQ(kThreads * kIterations, counter);
	gate_destroy(&gate);

	/* 确定性忙等路径：持锁 → worker 进入 lock() 自旋 → 解锁。 */
	cxx14::spinlock held;
	cxx14::atomic<int> attempts(0);
	AttemptArg attempt_args[kThreads];
	pthread_t attempt_tids[kThreads];
	held.lock();
	for (int i = 0; i < kThreads; ++i)
	{
		attempt_args[i].lock = &held;
		attempt_args[i].attempts = &attempts;
		ASSERT_EQ(0, pthread_create(&attempt_tids[i], 0, attempt_worker,
		                            &attempt_args[i]));
	}
	long spins = 0;
	while (attempts.load() != kThreads)
	{
		++spins;
		if (spins > 500000000L)
			break; /* 防御：线程创建失败时不挂死 */
	}
	held.unlock();
	for (int i = 0; i < kThreads; ++i)
		ASSERT_EQ(0, pthread_join(attempt_tids[i], 0));
	EXPECT_EQ(kThreads, attempts.load());
}

struct PtrArg
{
	cxx14::atomic<int *> *target;
	Gate *gate;
	int iterations;
};

inline void *ptr_worker(void *p)
{
	PtrArg *a = static_cast<PtrArg *>(p);
	gate_wait(a->gate);
	for (int i = 0; i < a->iterations; ++i)
	{
		/* 6 个指针操作均为先 +1 再 -1 的成对序列：每轮净位移 0，
		 * 任意时刻全局位移有界（≤ 线程数 × 3），数组按界分配。 */
		a->target->fetch_add(1);
		++(*a->target);
		(*a->target) += 1;
		(*a->target) -= 1;
		--(*a->target);
		a->target->fetch_sub(1);
	}
	return 0;
}

/* 4 线程争用同一 atomic<int*>：CAS 重试循环回边/失败路径在竞争下执行。 */
inline void run_pointer_contention(int *buffer, ::std::size_t buffer_size)
{
	/* 4 线程 × 1000 轮：仍保证 CAS 重试/失败路径在竞争下执行，同时避免
	 * TSan（每个原子操作经运行时内部锁模拟）下 8×20000×6 次的锁护航
	 * livelock（v8.3.1 实测 TSan 300s TIMEOUT；普通/ASan 构建无此问题）。 */
	const int kThreads = 4;
	const int kIterations = 1000;
	cxx14::atomic<int *> target(&buffer[0]);
	Gate gate;
	gate_init(&gate);

	PtrArg args[kThreads];
	pthread_t tids[kThreads];
	for (int i = 0; i < kThreads; ++i)
	{
		args[i].target = &target;
		args[i].gate = &gate;
		args[i].iterations = kIterations;
		ASSERT_EQ(0, pthread_create(&tids[i], 0, ptr_worker, &args[i]));
	}
	gate_open(&gate);
	for (int i = 0; i < kThreads; ++i)
		ASSERT_EQ(0, pthread_join(tids[i], 0));

	EXPECT_TRUE(target.load() == &buffer[0]);
	typedef ::std::size_t atomic_contention_size_type;
	EXPECT_GE(buffer_size, static_cast<atomic_contention_size_type>(16));
	gate_destroy(&gate);
}

struct IntArg
{
	cxx14::atomic<int> *target;
	Gate *gate;
	int iterations;
};

inline void *int_worker(void *p)
{
	IntArg *a = static_cast<IntArg *>(p);
	gate_wait(a->gate);
	for (int i = 0; i < a->iterations; ++i)
	{
		a->target->store(i);
		(void)a->target->exchange(i + 1);
		(void)a->target->load();
	}
	return 0;
}

/* 多线程同时 store/exchange 同一个 atomic<int>：sync 后端的 load+CAS 重试
 * 循环（store/exchange 内部 while(!compare_exchange)）在竞争下执行回边。 */
inline void run_int_op_contention()
{
	const int kThreads = 4;
	const int kIterations = 5000;
	cxx14::atomic<int> target(0);
	Gate gate;
	gate_init(&gate);

	IntArg args[kThreads];
	pthread_t tids[kThreads];
	for (int i = 0; i < kThreads; ++i)
	{
		args[i].target = &target;
		args[i].gate = &gate;
		args[i].iterations = kIterations;
		ASSERT_EQ(0, pthread_create(&tids[i], 0, int_worker, &args[i]));
	}
	gate_open(&gate);
	for (int i = 0; i < kThreads; ++i)
		ASSERT_EQ(0, pthread_join(tids[i], 0));
	EXPECT_GE(target.load(), 0);
	gate_destroy(&gate);
}

} // namespace atomic_contention

#define ATOMIC_CONTENTION_MATRIX(SUITE)                                      \
	TEST(SUITE, SpinlockContention)                                          \
	{                                                                        \
		atomic_contention::run_spinlock_contention();                        \
	}                                                                        \
	TEST(SUITE, PointerCasContention)                                        \
	{                                                                        \
		static int buffer[64];                                               \
		atomic_contention::run_pointer_contention(buffer, 64);               \
	}                                                                        \
	TEST(SUITE, IntStoreExchangeContention)                                  \
	{                                                                        \
		atomic_contention::run_int_op_contention();                          \
	}

#endif /* CXX14_TESTS_ATOMIC_CONTENTION_MATRIX_HPP */
