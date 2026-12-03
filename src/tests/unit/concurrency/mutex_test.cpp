// W2·mutex 族自测：mutex/recursive_mutex/timed_mutex/recursive_timed_mutex +
// lock_guard/unique_lock + once_flag/call_once + lock()/try_lock()。
//
// 覆盖：
//   1. 4 种 mutex 的 lock/try_lock/unlock/native_handle 语义；
//   2. recursive_mutex/recursive_timed_mutex 递归加锁；
//   3. timed_mutex/recursive_timed_mutex 的 try_lock_for/try_lock_until 超时；
//   4. lock_guard（默认/adopt）；
//   5. unique_lock 全构造（默认/defer/try/adopt/超时）、owns_lock/lock/
//      unlock/try_lock/release/swap/operator bool/mutex；
//   6. once_flag + call_once 0~8 元；异常后重试（C++14 语义）；
//   7. lock() 2/3/4 锁无死锁（多线程压力）；try_lock() 失败回滚；
//   8. 多线程竞争计数（mutex/recursive_mutex）；多线程 lock() 顺序压力；
//   9. 错误路径：unique_lock 未持锁 unlock/lock 抛 system_error。
//
// 说明：测试只包含公开聚合头 <cxx14/concurrency/concurrency.hpp>；el6
// g++4.4.7 是 C++98 编译器，无 std::mutex，故不做与 std::mutex 的差分，
// 改为可观察语义（计数/超时/异常）断言。

// ---- gtest 迁移 -----------------------------------------------------------
// 已从 src/tests/mutex_test.cpp 迁移到 src/tests/unit/concurrency/ 并 GoogleTest 化：
// 原 test_*() 用例 -> TEST(Mutex, <case>)，校验统一为 EXPECT_* 断言；构建/运行
// 走 CMake 目标 cxx14_test_unit_concurrency_mutex_test。

#include <gtest/gtest.h>
#include <cxx14/concurrency/concurrency.hpp>

#include <cerrno>
#include <cstring>
#include <pthread.h>

namespace
{

// ---- 多线程竞争计数 ------------------------------------------------------
struct counter_arg
{
	cxx14::mutex *mutex;
	int *value;
	int loops;
};

void *
thread_mutex_count(void *__p)
{
	counter_arg *__a = static_cast<counter_arg *>(__p);
	for (int __i = 0; __i < __a->loops; ++__i)
	{
		cxx14::lock_guard<cxx14::mutex> __lk(*__a->mutex);
		++*__a->value;
	}
	return 0;
}

struct recursive_arg
{
	cxx14::recursive_mutex *mutex;
	int *value;
	int loops;
};

void *
thread_recursive_count(void *__p)
{
	recursive_arg *__a = static_cast<recursive_arg *>(__p);
	for (int __i = 0; __i < __a->loops; ++__i)
	{
		__a->mutex->lock();
		__a->mutex->lock();
		++*__a->value;
		__a->mutex->unlock();
		__a->mutex->unlock();
	}
	return 0;
}

// ---- lock() 两锁压力（线程 A 锁 1→2，线程 B 锁 2→1） --------------------
struct lock_pair_arg
{
	cxx14::mutex *m1;
	cxx14::mutex *m2;
	int *value;
	int loops;
	bool reverse;
};

void *
thread_lock_pair(void *__p)
{
	lock_pair_arg *__a = static_cast<lock_pair_arg *>(__p);
	for (int __i = 0; __i < __a->loops; ++__i)
	{
		if (__a->reverse)
			cxx14::lock(*__a->m2, *__a->m1);
		else
			cxx14::lock(*__a->m1, *__a->m2);
		++*__a->value;
		__a->m1->unlock();
		__a->m2->unlock();
	}
	return 0;
}

int g_once_count = 0;

struct sum_fn
{
	int *total;
	explicit sum_fn(int *__t) : total(__t) { }
	void operator()(int __a) const { *total += __a; }
	void operator()(int __a, int __b) const { *total += __a + __b; }
	void operator()(int __a, int __b, int __c) const
	{ *total += __a + __b + __c; }
	void operator()(int __a, int __b, int __c, int __d) const
	{ *total += __a + __b + __c + __d; }
	void operator()(int __a, int __b, int __c, int __d, int __e) const
	{ *total += __a + __b + __c + __d + __e; }
	void operator()(int __a, int __b, int __c, int __d, int __e,
					int __f) const
	{ *total += __a + __b + __c + __d + __e + __f; }
	void operator()(int __a, int __b, int __c, int __d, int __e, int __f,
					int __g) const
	{ *total += __a + __b + __c + __d + __e + __f + __g; }
	void operator()(int __a, int __b, int __c, int __d, int __e, int __f,
					int __g, int __h) const
	{ *total += __a + __b + __c + __d + __e + __f + __g + __h; }
};

void
once_increment()
{
	++g_once_count;
}

struct once_thrower
{
	int *calls;
	explicit once_thrower(int *__c) : calls(__c) { }
	void operator()()
	{
		++*calls;
		if (*calls == 1)
			throw 42;
	}
};

TEST(Mutex, mutex_basic)
{
	cxx14::mutex __m;
	EXPECT_TRUE((__m.try_lock())) << "mutex try_lock";
	EXPECT_TRUE((!__m.try_lock())) << "mutex try_lock false when locked";
	__m.unlock();
	__m.lock();
	__m.unlock();
	EXPECT_TRUE((__m.native_handle() != 0)) << "mutex native_handle";
}

TEST(Mutex, recursive_mutex)
{
	cxx14::recursive_mutex __m;
	__m.lock();
	__m.lock();
	EXPECT_TRUE((__m.try_lock())) << "recursive try_lock recursive";
	__m.unlock();
	__m.unlock();
	__m.unlock();
	EXPECT_TRUE((true)) << "recursive unlock all";
}

// 持锁线程的同步全部由 pthread mutex/cond 完成：
//   locked  = 子线程已真正持锁；
//   release = 主线程完成竞争断言后，允许子线程解锁。
// 不使用任何 sleep/时间窗口：持锁时长由主线程的显式信号决定。
struct timed_hold_ctx
{
	cxx14::timed_mutex *m;
	pthread_mutex_t mu;
	pthread_cond_t cv;
	int locked;
	int release;
};

void *
thread_hold_timed_mutex(void *__p)
{
	timed_hold_ctx *__ctx = static_cast<timed_hold_ctx *>(__p);
	__ctx->m->lock();
	pthread_mutex_lock(&__ctx->mu);
	__ctx->locked = 1;
	pthread_cond_signal(&__ctx->cv);
	while (!__ctx->release)
		pthread_cond_wait(&__ctx->cv, &__ctx->mu);
	pthread_mutex_unlock(&__ctx->mu);
	__ctx->m->unlock();
	return 0;
}

TEST(Mutex, timed_mutex)
{
	cxx14::timed_mutex __m;
	EXPECT_TRUE((__m.try_lock_for(cxx14::chrono::milliseconds(10)))) << "timed try_lock_for unlocked";
	__m.unlock();
	EXPECT_TRUE((__m.try_lock_until(cxx14::chrono::steady_clock::now()
							 + cxx14::chrono::milliseconds(10)))) << "timed try_lock_until unlocked";
	__m.unlock();
	EXPECT_TRUE((__m.native_handle() != 0)) << "timed native_handle";

	cxx14::recursive_timed_mutex __rm;
	EXPECT_TRUE((__rm.try_lock_for(cxx14::chrono::milliseconds(10)))) << "recursive_timed try_lock_for";
	EXPECT_TRUE((__rm.try_lock_for(cxx14::chrono::milliseconds(10)))) << "recursive_timed recursive try_lock_for";
	__rm.unlock();
	__rm.unlock();

	// 竞争超时：子线程持锁直到本线程显式放行（不靠 sleep 窗口）。
	timed_hold_ctx __ctx;
	__ctx.m = &__m;
	__ctx.locked = 0;
	__ctx.release = 0;
	pthread_mutex_init(&__ctx.mu, 0);
	pthread_cond_init(&__ctx.cv, 0);
	pthread_t __th;
	pthread_create(&__th, 0, thread_hold_timed_mutex, &__ctx);
	pthread_mutex_lock(&__ctx.mu);
	while (!__ctx.locked)
		pthread_cond_wait(&__ctx.cv, &__ctx.mu);
	pthread_mutex_unlock(&__ctx.mu);
	EXPECT_TRUE((!__m.try_lock_for(cxx14::chrono::milliseconds(1)))) << "timed try_lock_for timeout";
	// P1：try_lock_for 用 steady 语义计时——请求 40ms 应至少等过 ~30ms。
	{
		cxx14::chrono::steady_clock::time_point __st0
		    = cxx14::chrono::steady_clock::now();
		EXPECT_TRUE((!__m.try_lock_for(cxx14::chrono::milliseconds(40))))
		    << "P1 try_lock_for steady 40ms timeout";
		cxx14::chrono::milliseconds __waited
		    = cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
			cxx14::chrono::steady_clock::now() - __st0);
		EXPECT_TRUE(__waited >= cxx14::chrono::milliseconds(30))
		    << "P1 try_lock_for steady waited >= 30ms";
	}
	// 放行子线程、等其解锁后再验证“释放后可获取”
	pthread_mutex_lock(&__ctx.mu);
	__ctx.release = 1;
	pthread_cond_signal(&__ctx.cv);
	pthread_mutex_unlock(&__ctx.mu);
	pthread_join(__th, 0);
	pthread_cond_destroy(&__ctx.cv);
	pthread_mutex_destroy(&__ctx.mu);
	EXPECT_TRUE((__m.try_lock_for(cxx14::chrono::milliseconds(10)))) << "timed try_lock_for after release";
	__m.unlock();

	// 未竞争时 try_lock_for(0) 成功。
	EXPECT_TRUE((__m.try_lock_for(cxx14::chrono::milliseconds(0)))) << "timed try_lock_for(0) unlocked success";
	__m.unlock();

	// P1：try_lock_until 按传入 Clock 计算（system_clock / steady_clock 两路都
	// 支持）：未来时刻在未竞争时成功；过去时刻必须**立即返回、不误等**（具体
	// true/false 由后端 timedlock 对“已过期绝对时刻”的处理决定，标准允许 false，
	// 故只断言快速返回，并在取得时解锁）。
	EXPECT_TRUE((__m.try_lock_until(cxx14::chrono::system_clock::now()
					 + cxx14::chrono::milliseconds(10))))
	    << "P1 try_lock_until system_clock future unlocked";
	__m.unlock();
	{
		cxx14::chrono::steady_clock::time_point __p0
		    = cxx14::chrono::steady_clock::now();
		bool __got = __m.try_lock_until(cxx14::chrono::system_clock::now()
						- cxx14::chrono::milliseconds(10));
		cxx14::chrono::milliseconds __elapsed
		    = cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
			cxx14::chrono::steady_clock::now() - __p0);
		EXPECT_TRUE(__elapsed < cxx14::chrono::milliseconds(2000))
		    << "P1 try_lock_until system_clock past returns promptly";
		if (__got)
			__m.unlock();
	}
	{
		cxx14::chrono::steady_clock::time_point __p0
		    = cxx14::chrono::steady_clock::now();
		bool __got = __m.try_lock_until(cxx14::chrono::steady_clock::now()
						- cxx14::chrono::milliseconds(10));
		cxx14::chrono::milliseconds __elapsed
		    = cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
			cxx14::chrono::steady_clock::now() - __p0);
		EXPECT_TRUE(__elapsed < cxx14::chrono::milliseconds(2000))
		    << "P1 try_lock_until steady_clock past returns promptly";
		if (__got)
			__m.unlock();
	}
}

TEST(Mutex, lock_guard)
{
	cxx14::mutex __m;
	{
		cxx14::lock_guard<cxx14::mutex> __lk(__m);
		EXPECT_TRUE((!__m.try_lock())) << "lock_guard owns mutex";
	}
	EXPECT_TRUE((__m.try_lock())) << "lock_guard released";
	__m.unlock();

	__m.lock();
	{
		cxx14::lock_guard<cxx14::mutex> __lk(__m, cxx14::adopt_lock);
	}
	EXPECT_TRUE((__m.try_lock())) << "lock_guard adopt released";
	__m.unlock();
}

TEST(Mutex, unique_lock)
{
	cxx14::mutex __m;
	{
		cxx14::unique_lock<cxx14::mutex> __ul;
		EXPECT_TRUE((!__ul.owns_lock() && !__ul)) << "unique_lock default empty";
		EXPECT_TRUE((__ul.mutex() == 0)) << "unique_lock default mutex null";
	}
	{
		cxx14::unique_lock<cxx14::mutex> __ul(__m, cxx14::defer_lock);
		EXPECT_TRUE((!__ul.owns_lock() && __ul.mutex() == &__m)) << "unique_lock defer";
		__ul.lock();
		EXPECT_TRUE((__ul.owns_lock() && static_cast<bool>(__ul))) << "unique_lock lock";
		__ul.unlock();
		EXPECT_TRUE((!__ul.owns_lock())) << "unique_lock unlock";
	}
	{
		cxx14::unique_lock<cxx14::mutex> __ul(__m, cxx14::try_to_lock);
		EXPECT_TRUE((__ul.owns_lock())) << "unique_lock try_to_lock success";
	}
	{
		__m.lock();
		cxx14::unique_lock<cxx14::mutex> __ul(__m, cxx14::adopt_lock);
		EXPECT_TRUE((__ul.owns_lock())) << "unique_lock adopt";
	}
	{
		cxx14::unique_lock<cxx14::mutex> __ul(__m);
		cxx14::tag<cxx14::unique_lock<cxx14::mutex> > __tag1(__ul);
		cxx14::unique_lock<cxx14::mutex> __ul2(__tag1);
		EXPECT_TRUE((!__ul.owns_lock() && __ul2.owns_lock())) << "unique_lock tag move";
		cxx14::tag<cxx14::unique_lock<cxx14::mutex> > __tag2(__ul2);
		__ul = __tag2;
		EXPECT_TRUE((__ul.owns_lock() && !__ul2.owns_lock())) << "unique_lock tag move assign";
	}
	{
		cxx14::unique_lock<cxx14::mutex> __a(__m, cxx14::defer_lock);
		cxx14::unique_lock<cxx14::mutex> __b(__m, cxx14::defer_lock);
		__a.lock();
		__a.swap(__b);
		EXPECT_TRUE((!__a.owns_lock() && __b.owns_lock())) << "unique_lock swap";
		cxx14::mutex *__p = __b.release();
		EXPECT_TRUE((__p == &__m && !__b.owns_lock())) << "unique_lock release";
		__p->unlock();
	}

	// 错误路径：未持锁 unlock / 已持锁 lock 抛 system_error。
	try
	{
		cxx14::unique_lock<cxx14::mutex> __ul(__m, cxx14::defer_lock);
		__ul.unlock();
		EXPECT_TRUE((false)) << "unique_lock unlock unowned throws";
	}
	catch (const cxx14::system_error &__e)
	{
		EXPECT_TRUE((__e.code() == cxx14::errc::operation_not_permitted)) << "unique_lock unlock unowned errc";
	}
	try
	{
		cxx14::unique_lock<cxx14::mutex> __ul(__m);
		__ul.lock();
		EXPECT_TRUE((false)) << "unique_lock double lock throws";
	}
	catch (const cxx14::system_error &__e)
	{
		EXPECT_TRUE((__e.code() == cxx14::errc::resource_deadlock_would_occur)) << "unique_lock double lock errc";
	}

	// 超时构造（timed_mutex）
	cxx14::timed_mutex __tm;
	{
		cxx14::unique_lock<cxx14::timed_mutex> __ul(
			__tm, cxx14::chrono::milliseconds(10));
		EXPECT_TRUE((__ul.owns_lock())) << "unique_lock duration ctor";
	}
	{
		cxx14::unique_lock<cxx14::timed_mutex> __ul(
			__tm, cxx14::chrono::steady_clock::now()
					 + cxx14::chrono::milliseconds(10));
		EXPECT_TRUE((__ul.owns_lock())) << "unique_lock time_point ctor";
	}
}

TEST(Mutex, once)
{
	g_once_count = 0;
	cxx14::once_flag __once;
	cxx14::call_once(__once, once_increment);
	cxx14::call_once(__once, once_increment);
	EXPECT_TRUE((g_once_count == 1)) << "call_once executes once";

	// 0~8 元参数：函数对象记录参数和。
	int __total = 0;
	sum_fn __sum(&__total);
	int __a = 1, __b = 2, __c = 3, __d = 4, __e = 5, __f = 6, __g = 7,
		__h = 8;
	cxx14::once_flag __o1, __o2, __o3, __o4, __o5, __o6, __o7, __o8;
	cxx14::call_once(__o1, __sum, __a);
	cxx14::call_once(__o2, __sum, __a, __b);
	cxx14::call_once(__o3, __sum, __a, __b, __c);
	cxx14::call_once(__o4, __sum, __a, __b, __c, __d);
	cxx14::call_once(__o5, __sum, __a, __b, __c, __d, __e);
	cxx14::call_once(__o6, __sum, __a, __b, __c, __d, __e, __f);
	cxx14::call_once(__o7, __sum, __a, __b, __c, __d, __e, __f, __g);
	cxx14::call_once(__o8, __sum, __a, __b, __c, __d, __e, __f, __g, __h);
	EXPECT_TRUE((__total == 1 + 3 + 6 + 10 + 15 + 21 + 28 + 36)) << "call_once 1~8 args";

	// 异常语义：第一次抛，once 未完成；第二次重试成功。
	int __calls = 0;
	cxx14::once_flag __throwing;
	try
	{
		cxx14::call_once(__throwing, once_thrower(&__calls));
		EXPECT_TRUE((false)) << "call_once rethrows";
	}
	catch (int __v)
	{
		EXPECT_TRUE((__v == 42)) << "call_once exception value";
	}
	EXPECT_TRUE((__calls == 1)) << "call_once threw once";
	cxx14::call_once(__throwing, once_thrower(&__calls));
	EXPECT_TRUE((__calls == 2)) << "call_once retries after exception";
}

TEST(Mutex, lock_functions)
{
	cxx14::mutex __m1, __m2, __m3, __m4;
	cxx14::lock(__m1, __m2);
	EXPECT_TRUE((!__m1.try_lock() && !__m2.try_lock())) << "lock 2 owns";
	__m1.unlock();
	__m2.unlock();

	cxx14::lock(__m1, __m2, __m3);
	EXPECT_TRUE((!__m1.try_lock() && !__m2.try_lock() && !__m3.try_lock())) << "lock 3 owns";
	__m1.unlock();
	__m2.unlock();
	__m3.unlock();

	cxx14::lock(__m1, __m2, __m3, __m4);
	EXPECT_TRUE((!__m1.try_lock() && !__m2.try_lock() && !__m3.try_lock()
			  && !__m4.try_lock())) << "lock 4 owns";
	__m1.unlock();
	__m2.unlock();
	__m3.unlock();
	__m4.unlock();

	// try_lock 失败回滚：先锁 m2，try_lock(m1,m2) 返回 1 且 m1 已释放。
	__m2.lock();
	EXPECT_TRUE((cxx14::try_lock(__m1, __m2) == 1)) << "try_lock returns index";
	EXPECT_TRUE((__m1.try_lock())) << "try_lock rolls back m1";
	__m1.unlock();
	__m2.unlock();
	EXPECT_TRUE((cxx14::try_lock(__m1, __m2, __m3) == -1)) << "try_lock 3 success";
	__m1.unlock();
	__m2.unlock();
	__m3.unlock();
}

TEST(Mutex, threads)
{
	// mutex 竞争计数
	{
		cxx14::mutex __m;
		int __value = 0;
		counter_arg __arg;
		__arg.mutex = &__m;
		__arg.value = &__value;
		__arg.loops = 5000;
		pthread_t __th[4];
		for (int __i = 0; __i < 4; ++__i)
			pthread_create(&__th[__i], 0, thread_mutex_count, &__arg);
		for (int __i = 0; __i < 4; ++__i)
			pthread_join(__th[__i], 0);
		EXPECT_TRUE((__value == 20000)) << "mutex multithread counter";
	}

	// recursive_mutex 竞争计数
	{
		cxx14::recursive_mutex __m;
		int __value = 0;
		recursive_arg __arg;
		__arg.mutex = &__m;
		__arg.value = &__value;
		__arg.loops = 2000;
		pthread_t __th[3];
		for (int __i = 0; __i < 3; ++__i)
			pthread_create(&__th[__i], 0, thread_recursive_count, &__arg);
		for (int __i = 0; __i < 3; ++__i)
			pthread_join(__th[__i], 0);
		EXPECT_TRUE((__value == 6000)) << "recursive_mutex multithread counter";
	}

	// lock() 两锁反序压力
	{
		cxx14::mutex __m1, __m2;
		int __value = 0;
		lock_pair_arg __a1 = {&__m1, &__m2, &__value, 2000, false};
		lock_pair_arg __a2 = {&__m1, &__m2, &__value, 2000, true};
		pthread_t __th[2];
		pthread_create(&__th[0], 0, thread_lock_pair, &__a1);
		pthread_create(&__th[1], 0, thread_lock_pair, &__a2);
		pthread_join(__th[0], 0);
		pthread_join(__th[1], 0);
		EXPECT_TRUE((__value == 4000)) << "lock() reverse order stress";
	}

	// call_once 多线程只执行一次
	{
		g_once_count = 0;
		cxx14::once_flag __once;
		struct arg
		{
			cxx14::once_flag *once;
			static void *run(void *__p)
			{
				arg *__a = static_cast<arg *>(__p);
				cxx14::call_once(*__a->once, once_increment);
				return 0;
			}
		};
		arg __a;
		__a.once = &__once;
		pthread_t __th[8];
		for (int __i = 0; __i < 8; ++__i)
			pthread_create(&__th[__i], 0, arg::run, &__a);
		for (int __i = 0; __i < 8; ++__i)
			pthread_join(__th[__i], 0);
		EXPECT_TRUE((g_once_count == 1)) << "call_once multithread once";
	}
}

} // namespace

// ===========================================================================
// [BUG-CONCURRENCY-002 回归] call_once 必须接受 C++14 合法的**右值实参**
// （字面量、&obj、this、reference_wrapper 临时量等）。原实现的 0~8 元定长
// 重载以非 const 左值引用收实参，导致上述调用编译失败；修复补一组
// const 左值引用重载（非 const 左值实参仍走原重载，保持引用语义）。
// ===========================================================================
namespace
{

struct rv_adder
{
  int *_M_total;
  explicit rv_adder(int *__t) : _M_total(__t) { }
  void operator()(int __a) const { *_M_total += __a; }
  void operator()(int __a, int __b) const { *_M_total += __a + __b; }
  void operator()(int __a, int __b, int __c) const { *_M_total += __a + __b + __c; }
};

struct rv_ptr_sink
{
  void operator()(int *__p) const { *__p += 7; }
};

struct rv_ref_inc
{
  void operator()(int &__v) const { ++__v; }
};

struct rv_mutator
{
  void operator()(int &__v) const { __v = 9; }
};

} // namespace

TEST(Mutex, call_once_rvalue_args)
{
  int __total = 0;
  // 右值字面量
  {
    cxx14::once_flag __o;
    cxx14::call_once(__o, rv_adder(&__total), 42);
    EXPECT_TRUE(__total == 42);
  }
  // 左值 + 右值混合
  {
    cxx14::once_flag __o;
    int __v = 1;
    cxx14::call_once(__o, rv_adder(&__total), __v, 2);
    EXPECT_TRUE(__total == 45) << __total;
  }
  // const 左值
  {
    cxx14::once_flag __o;
    const int __c = 5;
    cxx14::call_once(__o, rv_adder(&__total), __c);
    EXPECT_TRUE(__total == 50) << __total;
  }
  // reference_wrapper 临时量（functor 形参为非 const 引用）
  {
    cxx14::once_flag __o;
    int __v = 0;
    cxx14::call_once(__o, rv_ref_inc(), cxx14::ref(__v));
    EXPECT_TRUE(__v == 1) << __v;
  }
  // this / 对象地址（右值指针）
  {
    cxx14::once_flag __o;
    int __v = 0;
    cxx14::call_once(__o, rv_ptr_sink(), &__v);
    EXPECT_TRUE(__v == 7) << __v;
  }
  // 非 const 左值实参仍走原重载：引用语义（修改对调用方可见）
  {
    cxx14::once_flag __o;
    int __v = 0;
    cxx14::call_once(__o, rv_mutator(), __v);
    EXPECT_TRUE(__v == 9) << __v;
  }
}
