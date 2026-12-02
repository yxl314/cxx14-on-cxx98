// W1·并发底层自测：gthread pthread 垫片 + atomicity。
//
// 覆盖：
//   1. 互斥量：CXX14_GTHREAD_MUTEX_INIT / lock / trylock / unlock / destroy；
//   2. 递归互斥量：递归加锁/解锁、trylock；
//   3. 条件变量：wait / signal / broadcast / timedwait（超时返回 ETIMEDOUT）；
//   4. once：CXX14_GTHREAD_ONCE_INIT + __gthread_once 只执行一次；
//   5. TLS：__gthread_key_create/getspecific/setspecific/key_delete；
//   6. 线程：create/join/detach/equal/self/yield；
//   7. 原子字：__exchange_and_add_dispatch / __atomic_add_dispatch 多线程压力；
//   8. 多线程互斥保护计数器 + 线程 join 后状态一致。
//
// 说明：本文件直测 detail/concurrency/（check_layout 的底层结构测试白名单，
// 与 container_{tree,hashtable}_test 同口径）；消费者不应包含该 detail 头。

// ---- gtest 迁移 -----------------------------------------------------------
// 已从 src/tests/concurrency_gthread_test.cpp 迁移到 src/tests/unit/concurrency/ 并 GoogleTest 化：
// 原 test_*() 用例 -> TEST(ConcurrencyGthread, <case>)，校验统一为 EXPECT_* 断言；构建/运行
// 走 CMake 目标 cxx14_test_unit_concurrency_concurrency_gthread_test。

#include <gtest/gtest.h>
#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/detail/concurrency/atomicity.hpp>

#include <cerrno>
#include <cstring>
#include <ctime>
#include <sys/time.h>

namespace
{

void
make_abstime(cxx14::detail::concurrency::__gthread_time_t *__ts, long __ms)
{
	struct timeval __tv;
	gettimeofday(&__tv, 0);
	__ts->tv_sec = __tv.tv_sec;
	__ts->tv_nsec = (long)__tv.tv_usec * 1000L;
	__ts->tv_nsec += __ms * 1000000L;
	while (__ts->tv_nsec >= 1000000000L)
	{
		__ts->tv_nsec -= 1000000000L;
		++__ts->tv_sec;
	}
}

// ---- 线程回调 ------------------------------------------------------------
struct thread_arg
{
	int value;
	int seen;
};

void *
thread_set_value(void *__p)
{
	thread_arg *__a = static_cast<thread_arg *>(__p);
	__a->seen = __a->value;
	return __p;
}

// detach 完成通知：用 pthread mutex/cond 同步，不用 volatile 标志 + yield 自旋
// （volatile 不构成同步、自旋次数也不代表时间）。无 pthread 的单线程退化构建
// 里 create 同步执行，直接走普通标志即可。
#if defined(CXX14_GTHREAD_PTHREAD)
static pthread_mutex_t g_det_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_det_cv = PTHREAD_COND_INITIALIZER;
static int g_detached_done = 0;

void *
thread_detached(void *)
{
	::pthread_mutex_lock(&g_det_mu);
	g_detached_done = 1;
	::pthread_cond_signal(&g_det_cv);
	::pthread_mutex_unlock(&g_det_mu);
	return 0;
}
#else
static int g_detached_done = 0;

void *
thread_detached(void *)
{
	g_detached_done = 1;
	return 0;
}
#endif

void *
thread_atomic_add(void *__p)
{
	_Atomic_word *__word = static_cast<_Atomic_word *>(__p);
	for (int __i = 0; __i < 10000; ++__i)
		__exchange_and_add_dispatch(__word, 1);
	return 0;
}

struct mutex_counter
{
	cxx14::detail::concurrency::__gthread_mutex_t *mutex;
	int *value;
};

void *
thread_mutex_add(void *__p)
{
	mutex_counter *__c = static_cast<mutex_counter *>(__p);
	for (int __i = 0; __i < 5000; ++__i)
	{
		cxx14::detail::concurrency::__gthread_mutex_lock(__c->mutex);
		++*__c->value;
		cxx14::detail::concurrency::__gthread_mutex_unlock(__c->mutex);
	}
	return 0;
}

int g_once_count = 0;

void
once_increment()
{
	++g_once_count;
}

TEST(ConcurrencyGthread, mutex)
{
	cxx14::detail::concurrency::__gthread_mutex_t __m = CXX14_GTHREAD_MUTEX_INIT;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_lock(&__m) == 0)) << "mutex lock";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_trylock(&__m) == EBUSY)) << "mutex trylock EBUSY";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_unlock(&__m) == 0)) << "mutex unlock";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_destroy(&__m) == 0)) << "mutex destroy";

	// 动态初始化函数（CXX14_GTHREAD_MUTEX_INIT_FUNCTION 语义）。
	cxx14::detail::concurrency::__gthread_mutex_t __m2;
	cxx14::detail::concurrency::__gthread_mutex_init_function(&__m2);
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_lock(&__m2) == 0)) << "mutex init_function lock";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_unlock(&__m2) == 0)) << "mutex init_function unlock";
	cxx14::detail::concurrency::__gthread_mutex_destroy(&__m2);

	// 定时锁：未竞争时立即成功（POSIX normal mutex 重复加锁是 UB，
	// 超时路径由条件变量 timedwait 覆盖）。
	cxx14::detail::concurrency::__gthread_mutex_t __m3 = CXX14_GTHREAD_MUTEX_INIT;
	cxx14::detail::concurrency::__gthread_time_t __future;
	make_abstime(&__future, 1000);
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_timedlock(&__m3, &__future) == 0)) << "mutex timedlock success";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_unlock(&__m3) == 0)) << "timedlock unlock";
	cxx14::detail::concurrency::__gthread_mutex_destroy(&__m3);
}

TEST(ConcurrencyGthread, recursive_mutex)
{
#if defined(CXX14_GTHREAD_RECURSIVE_MUTEX_INIT)
	cxx14::detail::concurrency::__gthread_recursive_mutex_t __rm = CXX14_GTHREAD_RECURSIVE_MUTEX_INIT;
#else
	// Win32 后端的递归 mutex 基于 CRITICAL_SECTION，没有静态初始化器；
	// 用 INIT_FUNCTION 等价初始化（测试语义不变）。
	cxx14::detail::concurrency::__gthread_recursive_mutex_t __rm;
	cxx14::detail::concurrency::__gthread_recursive_mutex_init_function(&__rm);
#endif
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_recursive_mutex_lock(&__rm) == 0)) << "recursive lock 1";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_recursive_mutex_lock(&__rm) == 0)) << "recursive lock 2";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_recursive_mutex_trylock(&__rm) == 0)) << "recursive trylock";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_recursive_mutex_unlock(&__rm) == 0)) << "recursive unlock 1";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_recursive_mutex_unlock(&__rm) == 0)) << "recursive unlock 2";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_recursive_mutex_unlock(&__rm) == 0)) << "recursive unlock 3";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_recursive_mutex_destroy(&__rm) == 0)) << "recursive destroy";
}

TEST(ConcurrencyGthread, condition_variable)
{
	cxx14::detail::concurrency::__gthread_mutex_t __m = CXX14_GTHREAD_MUTEX_INIT;
	cxx14::detail::concurrency::__gthread_cond_t __c = CXX14_GTHREAD_COND_INIT;
	cxx14::detail::concurrency::__gthread_time_t __deadline;

	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_lock(&__m) == 0)) << "cond lock";
	make_abstime(&__deadline, 50);
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_cond_timedwait(&__c, &__m, &__deadline) == ETIMEDOUT)) << "cond timedwait ETIMEDOUT";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_mutex_unlock(&__m) == 0)) << "cond unlock";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_cond_signal(&__c) == 0)) << "cond signal";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_cond_broadcast(&__c) == 0)) << "cond broadcast";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_cond_destroy(&__c) == 0)) << "cond destroy";
	cxx14::detail::concurrency::__gthread_mutex_destroy(&__m);
}

TEST(ConcurrencyGthread, once)
{
	cxx14::detail::concurrency::__gthread_once_t __once = CXX14_GTHREAD_ONCE_INIT;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_once(&__once, once_increment) == 0)) << "once 1";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_once(&__once, once_increment) == 0)) << "once 2";
	EXPECT_TRUE((g_once_count == 1)) << "once executes exactly once";
}

TEST(ConcurrencyGthread, tls)
{
	cxx14::detail::concurrency::__gthread_key_t __key;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_key_create(&__key, 0) == 0)) << "key create";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_getspecific(__key) == 0)) << "initial TLS null";
	int __value = 42;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_setspecific(__key, &__value) == 0)) << "set TLS";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_getspecific(__key) == &__value)) << "get TLS";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_key_delete(__key) == 0)) << "key delete";
}

TEST(ConcurrencyGthread, threads)
{
	thread_arg __arg;
	__arg.value = 7;
	__arg.seen = 0;
	cxx14::detail::concurrency::__gthread_t __t;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_create(&__t, thread_set_value, &__arg) == 0)) << "thread create";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_equal(cxx14::detail::concurrency::__gthread_self(), cxx14::detail::concurrency::__gthread_self()) != 0)) << "thread self equal";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_equal(__t, cxx14::detail::concurrency::__gthread_self()) == 0)) << "thread not self";
	void *__ret = 0;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_join(__t, &__ret) == 0)) << "thread join";
	EXPECT_TRUE((__ret == &__arg)) << "thread return value";
	EXPECT_TRUE((__arg.seen == 7)) << "thread body ran";

#if defined(CXX14_GTHREAD_PTHREAD)
	::pthread_mutex_lock(&g_det_mu);
	g_detached_done = 0;
	::pthread_mutex_unlock(&g_det_mu);
#else
	g_detached_done = 0;
#endif
	cxx14::detail::concurrency::__gthread_t __d;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_create(&__d, thread_detached, 0) == 0)) << "detached create";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_detach(__d) == 0)) << "thread detach";
#if defined(CXX14_GTHREAD_PTHREAD)
	::pthread_mutex_lock(&g_det_mu);
	while (!g_detached_done)
		::pthread_cond_wait(&g_det_cv, &g_det_mu);
	::pthread_mutex_unlock(&g_det_mu);
#else
	while (!g_detached_done)
		cxx14::detail::concurrency::__gthread_yield();
#endif
	EXPECT_TRUE((g_detached_done == 1)) << "detached thread ran";

	// 4 线程 join + 原子字压力。
	_Atomic_word __word = 0;
	cxx14::detail::concurrency::__gthread_t __threads[4];
	for (int __i = 0; __i < 4; ++__i)
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_create(&__threads[__i], thread_atomic_add, &__word) == 0)) << "atomic stress create";
	for (int __i = 0; __i < 4; ++__i)
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_join(__threads[__i], 0) == 0)) << "atomic stress join";
	EXPECT_TRUE((__word == 40000)) << "atomic exchange_and_add dispatch total";

	cxx14::detail::concurrency::__gthread_mutex_t __m = CXX14_GTHREAD_MUTEX_INIT;
	int __counter = 0;
	mutex_counter __mc;
	__mc.mutex = &__m;
	__mc.value = &__counter;
	for (int __i = 0; __i < 4; ++__i)
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_create(&__threads[__i], thread_mutex_add, &__mc) == 0)) << "mutex stress create";
	for (int __i = 0; __i < 4; ++__i)
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_join(__threads[__i], 0) == 0)) << "mutex stress join";
	EXPECT_TRUE((__counter == 20000)) << "mutex protected counter";
	cxx14::detail::concurrency::__gthread_mutex_destroy(&__m);
}

} // namespace

// ---- 读写锁（cxx14 新增原语：<shared_mutex> 的平台层） ----------------
#if defined(CXX14_GTHREAD_HAS_RWLOCK)
struct rw_arg
{
	cxx14::detail::concurrency::__gthread_rwlock_t *rw;
	int result;
};

void *
rw_timed_reader(void *__p)
{
	rw_arg *__a = static_cast<rw_arg *>(__p);
	cxx14::detail::concurrency::__gthread_time_t __ts;
	make_abstime(&__ts, 50);
#if defined(CXX14_GTHREAD_HAS_RWLOCK_TIMED) && CXX14_GTHREAD_HAS_RWLOCK_TIMED
	__a->result = cxx14::detail::concurrency::__gthread_rwlock_timedrdlock(__a->rw, &__ts);
#else
	__a->result = cxx14::detail::concurrency::__gthread_rwlock_tryrdlock(__a->rw);
#endif
	return 0;
}
#endif

TEST(ConcurrencyGthread, rwlock)
{
#if defined(CXX14_GTHREAD_HAS_RWLOCK)
	cxx14::detail::concurrency::__gthread_rwlock_t __rw;
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_init(&__rw) == 0)) << "rwlock init";

	// 读锁可重入（同一线程多把读锁，POSIX 允许）
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_rdlock(&__rw) == 0)) << "rwlock rdlock 1";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_rdlock(&__rw) == 0)) << "rwlock rdlock 2";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_unlock(&__rw) == 0)) << "rwlock unlock rd 1";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_unlock(&__rw) == 0)) << "rwlock unlock rd 2";

	// 空闲：tryrdlock/trywrlock 成功
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_tryrdlock(&__rw) == 0)) << "rwlock tryrdlock free";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_unlock(&__rw) == 0)) << "rwlock unlock tryrd";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_trywrlock(&__rw) == 0)) << "rwlock trywrlock free";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_unlock(&__rw) == 0)) << "rwlock unlock trywr";

	// 写锁排他：同一线程持写锁时 tryrdlock/trywrlock 必须失败（非 0）
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_wrlock(&__rw) == 0)) << "rwlock wrlock";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_tryrdlock(&__rw) != 0)) << "rwlock tryrdlock busy";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_trywrlock(&__rw) != 0)) << "rwlock trywrlock busy";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_unlock(&__rw) == 0)) << "rwlock unlock wr";

	// 读锁排他写者：同一线程持读锁时 trywrlock 必须失败
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_rdlock(&__rw) == 0)) << "rwlock rdlock for wr test";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_trywrlock(&__rw) != 0)) << "rwlock trywrlock vs reader";
	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_unlock(&__rw) == 0)) << "rwlock unlock rd";

	// 跨线程超时：主线程持写锁，另一线程 timedrdlock 约 50ms 后 ETIMEDOUT
#if defined(CXX14_GTHREAD_HAS_RWLOCK_TIMED) && CXX14_GTHREAD_HAS_RWLOCK_TIMED
	{
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_wrlock(&__rw) == 0)) << "rwlock wrlock timed";
		rw_arg __a;
		__a.rw = &__rw;
		__a.result = 0;
		cxx14::detail::concurrency::__gthread_t __t;
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_create(&__t, &rw_timed_reader, &__a) == 0)) << "rwlock timed reader create";
		// 直接 join 即可：读线程会在 timedrdlock 超时（~50ms）后自行退出，
		// 无需用 yield 自旋去猜它"已启动"（自旋 + volatile 标志是数据竞争）。
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_join(__t, 0) == 0)) << "rwlock timed reader join";
		EXPECT_TRUE((__a.result == ETIMEDOUT)) << "rwlock timedrdlock ETIMEDOUT";
		EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_unlock(&__rw) == 0)) << "rwlock unlock wr timed";
	}
#endif

	EXPECT_TRUE((cxx14::detail::concurrency::__gthread_rwlock_destroy(&__rw) == 0)) << "rwlock destroy";
#endif // CXX14_GTHREAD_HAS_RWLOCK
}
