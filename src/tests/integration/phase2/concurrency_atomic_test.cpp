/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 6：atomic + concurrency
 *
 * 真实场景：并行任务汇总——多线程原子计数器、生产者/消费者队列、promise/
 * future 汇总结果、call_once 单次初始化、async 异步求值。调用链跨 5 个模块：
 *   concurrency（thread/mutex/condition_variable/unique_lock/future/promise/
 *   async/call_once） + atomic（atomic<int>/atomic<bool>） + container（deque 队列）
 *   + chrono（wait_for 超时） + functional（线程任务函子）
 * 确定性：全部用 mutex/condvar/atomic 同步 + join 收敛，无 sleep 同步。
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

struct AtomicIncrement
{
	cxx14::atomic<int> *counter;
	int iterations;

	AtomicIncrement(cxx14::atomic<int> *c, int n) : counter(c), iterations(n) {}
	void operator()() const
	{
		for (int i = 0; i < iterations; ++i)
		{
			++(*counter);
		}
	}
};

struct StopSpinner
{
	cxx14::atomic<bool> *stop;
	cxx14::atomic<int> *seen;

	StopSpinner(cxx14::atomic<bool> *s, cxx14::atomic<int> *v) : stop(s), seen(v) {}
	void operator()() const
	{
		int spins = 0;
		while (!stop->load())
		{
			++spins;
		}
		seen->store(spins);
	}
};

struct Producer
{
	cxx14::mutex *m;
	cxx14::condition_variable *cv;
	cxx14::deque<int> *queue;
	bool *finished;
	int count;

	Producer(cxx14::mutex *mm, cxx14::condition_variable *c, cxx14::deque<int> *q,
			 bool *fin, int n)
		: m(mm), cv(c), queue(q), finished(fin), count(n) {}

	void operator()() const
	{
		for (int i = 1; i <= count; ++i)
		{
			cxx14::lock_guard<cxx14::mutex> lock(*m);
			queue->push_back(i);
			cv->notify_one();
		}
		cxx14::lock_guard<cxx14::mutex> lock(*m);
		*finished = true;
		cv->notify_all();
	}
};

struct Consumer
{
	cxx14::mutex *m;
	cxx14::condition_variable *cv;
	cxx14::deque<int> *queue;
	bool *finished;
	long *sum;
	int *items;

	Consumer(cxx14::mutex *mm, cxx14::condition_variable *c, cxx14::deque<int> *q,
			 bool *fin, long *s, int *n)
		: m(mm), cv(c), queue(q), finished(fin), sum(s), items(n) {}

	void operator()() const
	{
		for (;;)
		{
			cxx14::unique_lock<cxx14::mutex> lock(*m);
			while (queue->empty() && !*finished)
			{
				cv->wait(lock);
			}
			if (queue->empty())
			{
				return;
			}
			int v = queue->front();
			queue->pop_front();
			++(*items);
			*sum += v;
		}
	}
};

struct SetValueJob
{
	cxx14::promise<int> *prom;
	int value;

	SetValueJob(cxx14::promise<int> *p, int v) : prom(p), value(v) {}
	void operator()() const { prom->set_value(value); }
};

int add_one(int x) { return x + 1; }

struct OnceInit
{
	cxx14::once_flag *flag;
	cxx14::atomic<int> *runs;

	OnceInit(cxx14::once_flag *f, cxx14::atomic<int> *r) : flag(f), runs(r) {}
	void operator()() const
	{
		cxx14::call_once(*flag, Increment(runs));
	}

	struct Increment
	{
		cxx14::atomic<int> *runs;
		explicit Increment(cxx14::atomic<int> *r) : runs(r) {}
		void operator()() const { ++(*runs); }
	};
};

} // namespace

TEST(IntegrationConcurrencyAtomic, AtomicCounterAcrossThreads)
{
	cxx14::atomic<int> counter(0);
	const int threads = 4;
	const int iterations = 5000;
	AtomicIncrement job(&counter, iterations);

	cxx14::vector<cxx14::thread> workers;
	for (int i = 0; i < threads; ++i)
	{
		cxx14::thread worker(job);
		workers.push_back(cxx14::move(worker)); /* thread 以 tag 移动入容器 */
	}
	for (int i = 0; i < threads; ++i)
	{
		workers[i].join();
	}
	EXPECT_EQ(threads * iterations, counter.load());

	/* fetch_add / compare_exchange 复合原子操作。 */
	cxx14::atomic<int> v(10);
	EXPECT_EQ(10, v.fetch_add(5));
	EXPECT_EQ(15, v.load());
	int expected = 15;
	EXPECT_TRUE(v.compare_exchange_strong(expected, 99));
	EXPECT_EQ(99, v.load());
	EXPECT_EQ(99, v.exchange(7));
	EXPECT_EQ(7, v.load());
}

TEST(IntegrationConcurrencyAtomic, AtomicStopFlagEndsSpinner)
{
	cxx14::atomic<bool> stop(false);
	cxx14::atomic<int> seen(0);
	StopSpinner job(&stop, &seen);
	cxx14::thread spinner(job);
	/* 用原子标志发布停止信号（不 sleep）：先让 spinner 跑起来，再置位并 join。 */
	stop.store(true);
	spinner.join();
	EXPECT_TRUE(stop.load());
	EXPECT_TRUE(seen.load() >= 0);
}

TEST(IntegrationConcurrencyAtomic, ProducerConsumerWithConditionVariable)
{
	cxx14::mutex m;
	cxx14::condition_variable cv;
	cxx14::deque<int> queue;
	bool finished = false;
	long sum = 0;
	int items = 0;

	Producer producer(&m, &cv, &queue, &finished, 50);
	Consumer consumer(&m, &cv, &queue, &finished, &sum, &items);
	cxx14::thread pt(producer);
	cxx14::thread ct(consumer);
	pt.join();
	ct.join();

	EXPECT_EQ(50, items);
	EXPECT_EQ(1275, sum); /* 1+..+50 */
	EXPECT_TRUE(queue.empty());
}

TEST(IntegrationConcurrencyAtomic, PromiseFutureAndAsyncAggregation)
{
	/* promise/future 跨线程传值。 */
	cxx14::promise<int> prom;
	cxx14::future<int> fut = prom.get_future();
	SetValueJob job(&prom, 21);
	cxx14::thread setter(job);
	setter.join();
	EXPECT_EQ(21, fut.get());

	/* async 异步求值 + future 汇总。 */
	cxx14::future<int> f1 = cxx14::async(add_one, 1);
	cxx14::future<int> f2 = cxx14::async(add_one, 41);
	EXPECT_EQ(2, f1.get());
	EXPECT_EQ(42, f2.get());

	/* wait_for 超时路径（无通知者）：确定性返回 timeout，不依赖 sleep。 */
	cxx14::promise<int> never;
	cxx14::future<int> nf = never.get_future();
	EXPECT_EQ(cxx14::future_status::timeout,
			  nf.wait_for(cxx14::chrono::milliseconds(1)));

	/* call_once 初始化只执行一次。 */
	cxx14::once_flag flag;
	cxx14::atomic<int> runs(0);
	OnceInit init(&flag, &runs);
	cxx14::thread t1(init);
	cxx14::thread t2(init);
	t1.join();
	t2.join();
	EXPECT_EQ(1, runs.load());
}
