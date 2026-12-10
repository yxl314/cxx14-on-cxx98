// spinlock::lock 自旋等待尾部覆盖（sync 后端强制 TU）：`#else`（__sync_*）分支的
// while 体只在「锁已被另一线程持有」时执行，单线程只走条件一次、循环体 0 次，故需
// 真实争用。本 TU 用 pthread 互斥量 + 条件变量做无数据竞争的确定性握手（holder 持锁
// → main 置标志后调用 lock 必然自旋 → holder 忙等一段窗口再 unlock）。
// 本 TU 是 POSIX/__sync_* 专属用例：MSVC 无 __sync_* 内建，整 TU 编译为空并跳过注册。
#if (defined(__GNUC__) || defined(__clang__)) \
    && defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) \
    && !defined(CXX14_FORCE_LOCK_BACKEND) \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
/* 编译配置：构建方显式覆盖能力宏，让 spinlock::lock/try_lock 的 `#else`（__sync_*）
 * 分支参与编译——仅定义 CXX14_FORCE_SYNC_BACKEND 只切后端分派，CXX14_ATOMIC_USE_BUILTINS
 * 仍按编译器能力为 1，spinlock 会走 builtins 分支。 */
#define CXX14_HAS_ATOMIC_BUILTINS 0
#define CXX14_HAS_SYNC_BUILTINS 1
#define CXX14_FORCE_SYNC_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>

#include <pthread.h>
#include <sys/time.h>

namespace
{

struct SpinHandshake
{
	pthread_mutex_t mu;
	pthread_cond_t cv_held;
	int held;         /* holder 已持 spinlock 并完成发布 */
	int main_locking; /* main 已决定调用 lock()（只经 mu 读写，无数据竞争） */
	cxx14::spinlock* lock;
};

void* holder_main(void* arg)
{
	SpinHandshake* h = static_cast<SpinHandshake*>(arg);
	h->lock->lock();

	pthread_mutex_lock(&h->mu);
	h->held = 1;
	pthread_cond_signal(&h->cv_held);
	pthread_mutex_unlock(&h->mu);

	/* 等 main 宣布「马上 lock」；随后忙等一个宽窗口再释放，保证 main 的
	 * while 条件至少观察一次「已占用」→ 循环体/CPU_RELAX 必然执行。 */
	for (;;)
	{
		int seen;
		pthread_mutex_lock(&h->mu);
		seen = h->main_locking;
		pthread_mutex_unlock(&h->mu);
		if (seen)
			break;
	}
	/* 墙钟时间窗（200ms）而非固定指令数：TSan/ASan 重度插桩会把 2e6 次循环放大到
	 * 分钟级；时间窗在任何插桩倍率下都保证 main 的 while 条件至少观察一次「已占用」，
	 * 同时有界（gettimeofday 无 -lrt 依赖，centos6/clang3.4 可用）。 */
	{
		struct timeval __start, __now;
		volatile long window = 0;
		::gettimeofday(&__start, 0);
		do
		{
			for (long i = 0; i < 1000L; ++i)
				window += i;
			::gettimeofday(&__now, 0);
		} while ((__now.tv_sec - __start.tv_sec) * 1000L
			 + (__now.tv_usec - __start.tv_usec) / 1000L < 200L);
		(void)window;
	}

	h->lock->unlock();
	return 0;
}

struct CounterCtx
{
	cxx14::spinlock* lock;
	long* counter;
	long iterations;
};

void* counter_main(void* arg)
{
	CounterCtx* c = static_cast<CounterCtx*>(arg);
	for (long i = 0; i < c->iterations; ++i)
	{
		c->lock->lock();
		*c->counter += 1;
		c->lock->unlock();
	}
	return 0;
}

} // namespace

/* 争用下 spinlock::lock 的自旋等待尾部（while 体 + CPU_RELAX）必须执行。 */
TEST(AtomicSpinlockContention, SpinWaitTailExecutesUnderContention)
{
	SpinHandshake h;
	h.held = 0;
	h.main_locking = 0;
	cxx14::spinlock lock;
	h.lock = &lock;
	ASSERT_EQ(pthread_mutex_init(&h.mu, 0), 0);
	ASSERT_EQ(pthread_cond_init(&h.cv_held, 0), 0);

	pthread_t th;
	ASSERT_EQ(pthread_create(&th, 0, &holder_main, &h), 0);

	pthread_mutex_lock(&h.mu);
	while (!h.held)
		pthread_cond_wait(&h.cv_held, &h.mu);
	h.main_locking = 1; /* 先发布，再调用 lock()：holder 仍在忙等窗口内持锁 */
	pthread_mutex_unlock(&h.mu);

	lock.lock();   /* 必然先自旋（holder 持锁 + 宽窗口） */
	lock.unlock();

	ASSERT_EQ(pthread_join(th, 0), 0);
	pthread_cond_destroy(&h.cv_held);
	pthread_mutex_destroy(&h.mu);
}

/* 4 线程 × 互斥计数：自旋尾部多次执行 + 互斥正确性断言（无数据竞争）。 */
TEST(AtomicSpinlockContention, ContendedCounterMutualExclusion)
{
	const long kThreads = 4;
	const long kIterations = 20000;
	cxx14::spinlock lock;
	long counter = 0;
	CounterCtx ctx;
	ctx.lock = &lock;
	ctx.counter = &counter;
	ctx.iterations = kIterations;

	pthread_t threads[4];
	for (long i = 0; i < kThreads; ++i)
		ASSERT_EQ(pthread_create(&threads[i], 0, &counter_main, &ctx), 0);
	for (long i = 0; i < kThreads; ++i)
		ASSERT_EQ(pthread_join(threads[i], 0), 0);

	EXPECT_EQ(counter, kThreads * kIterations);
}

#endif /* __GNUC__ || __clang__ */
