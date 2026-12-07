// ===========================================================================
// atomic_sync_cas_contention_test.cpp —— sync 后端 CAS 重试竞争臂（覆盖率补测）
// ===========================================================================
/* 背景（第三轮 Wave-2/3 F8）：
 * `atomic.hpp` 的 `__sync_*` 后端（BUG-atomic-004 修复后的实现）中：
 *   store():    load -> while (!compare_exchange(...))  // 682 重试臂
 *   exchange(): load -> while (!compare_exchange(...))  // 692 重试臂
 * 单线程下 CAS 首次即成功，重试体永不执行 → 2 个分支臂恒 0（atomic branch
 * 121/123 = 98.37%）。本 TU 用双线程 barrier 同时进入 RMW 循环，
 * 使 CAS 竞争失败并重试，从而覆盖 682/692；同时用恒定操作次数保证确定性：
 *   * 2 线程 × kIters 次 store/exchange/fetch_add；
 *   * 正确性断言：两线程均按 0..kIters-1 顺序写同一原子对象 → 最终值必为
 *     kIters-1（丢更新/漏重试会留下更早值）；fetch_add 总量必为 2*kIters。
 * 平台门控：MSVC 无 __sync_* 内建（atomic_backend.hpp 文档化 #error），整个
 * TU 编译为空；CMake 侧 cxx14_add_gtest_test 对含 CXX14_FORCE_SYNC_BACKEND
 * 的 TU 在 MSVC 上跳过注册（task-143 口径），GCC/Clang 正常执行。
 * barrier 用 mutex+cond 自行实现（Darwin/macOS 未提供 pthread_barrier_t，
 * R1 阻断修复；语义等价、多阶段可复用），POSIX 平台（Linux/macOS/elf 系）
 * 均可编译运行。该 TU 由 GLOB 自动注册，无需改 CMakeLists。 */
#if (defined(__GNUC__) || defined(__clang__)) \
    && defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) \
    && !defined(CXX14_FORCE_LOCK_BACKEND) \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
#define CXX14_FORCE_SYNC_BACKEND 1

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>
#include <pthread.h>

namespace
{

enum { kIters = 20000 };

struct shared_state
{
	cxx14::atomic<int> store;
	cxx14::atomic<int> exchange;
	cxx14::atomic<int> fetch;

	shared_state() : store(0), exchange(0), fetch(0) { }
};

shared_state g_state;

/* POSIX 可移植 barrier（R1）：Darwin 未实现 pthread_barrier_t，用 mutex+cond
 * 实现等价"两线程会合"语义；generation 计数支持同一 barrier 在多个阶段复用
 * （每次两方都到达后计数归零、generation 递增并广播）。 */
struct posix_barrier
{
	pthread_mutex_t __mutex;
	pthread_cond_t __cond;
	int __waiters;
	unsigned long __generation;

	posix_barrier() : __waiters(0), __generation(0)
	{
		pthread_mutex_init(&__mutex, 0);
		pthread_cond_init(&__cond, 0);
	}
	~posix_barrier()
	{
		pthread_mutex_destroy(&__mutex);
		pthread_cond_destroy(&__cond);
	}
	void wait()
	{
		pthread_mutex_lock(&__mutex);
		const unsigned long __gen = __generation;
		if (++__waiters == 2)
		{
			__waiters = 0;
			++__generation;
			pthread_cond_broadcast(&__cond);
		}
		else
		{
			while (__gen == __generation)
				pthread_cond_wait(&__cond, &__mutex);
		}
		pthread_mutex_unlock(&__mutex);
	}
};

posix_barrier g_barrier;

void *store_worker(void *)
{
	g_barrier.wait();
	for (int __i = 0; __i < kIters; ++__i)
		g_state.store.store(__i);
	return 0;
}

int g_exchange_ret[kIters * 2]; /* 两个线程的 exchange 返回值（线程 0 前 kIters，线程 1 后 kIters） */

void *exchange_worker(void *__arg)
{
	/* Win64 是 LLP64（long=32 位），reinterpret_cast<long>(void*) 会丢精度
	 * （win11 MSVC/gcc/clang 64 位组实测编译错误）；用与指针同宽的
	 * cxx14::intptr_t（<cxx14/atomic/atomic.hpp> 公开的定宽整型）承载线程参数。 */
	const int __base = static_cast<int>(reinterpret_cast<cxx14::intptr_t>(__arg)) * kIters;
	g_barrier.wait();
	for (int __i = 0; __i < kIters; ++__i)
		g_exchange_ret[__base + __i] = g_state.exchange.exchange(__i);
	return 0;
}

void *fetch_worker(void *)
{
	g_barrier.wait();
	for (int __i = 0; __i < kIters; ++__i)
		(void)g_state.fetch.fetch_add(1);
	return 0;
}

/// 两线程经 barrier 同时进入同一 RMW 阶段（CAS 竞争必然产生失败重试）。
void run_phase(void *(*__fn)(void *), int __arg0 = 0, int __arg1 = 0)
{
	pthread_t __t1, __t2;
	/* 见 exchange_worker：long 在 Win64 只有 32 位，必须用指针宽度的 intptr_t。 */
	ASSERT_EQ(0, pthread_create(&__t1, 0, __fn, reinterpret_cast<void *>(static_cast<cxx14::intptr_t>(__arg0))));
	ASSERT_EQ(0, pthread_create(&__t2, 0, __fn, reinterpret_cast<void *>(static_cast<cxx14::intptr_t>(__arg1))));
	pthread_join(__t1, 0);
	pthread_join(__t2, 0);
}

} // namespace

/* 后端生效哨兵：FORCE_SYNC 下 int 原子由 __sync_* 实现（<= 指针宽度恒无锁，
 * 与 atomic_backend_sync_test 的 A17 断言一致）。 */
TEST(AtomicSyncCasContention, ForcedBackendActive)
{
	EXPECT_TRUE(g_state.store.is_lock_free());
}

/* 682 重试臂：store 的 CAS 循环在竞争下必须重试；丢更新会留下更早值。 */
TEST(AtomicSyncCasContention, StoreCasRetryKeepsLastWrite)
{
	run_phase(store_worker);
	EXPECT_EQ(kIters - 1, g_state.store.load());
}

/* 692 重试臂：exchange 的 CAS 循环在竞争下必须重试。
 * 判据（丢更新检测）：正确实现下每次 exchange 返回"它覆盖掉的前驱值"，
 * 因此两线程返回值多重集 == {初始 0} ∪ {所有写入值} - {全局最后写入值}
 * （最后写入值 ∈ {kIters-1 的两份之一}）。若重试被删/丢写，会返回未写入的
 * 陈旧值 → 多重集出现重复/缺失 → 断言失败。 */
static bool exchange_multiset_ok()
{
	static int __sorted[kIters * 2];
	for (int __i = 0; __i < kIters * 2; ++__i)
		__sorted[__i] = g_exchange_ret[__i];
	for (int __i = 1; __i < kIters * 2; ++__i) /* 插入排序（k=40000，O(n^2) 太慢）→ 用计数数组 */
		;
	/* 值域 0..kIters-1，计数即可 */
	static int __cnt[kIters];
	for (int __i = 0; __i < kIters; ++__i)
		__cnt[__i] = 0;
	for (int __i = 0; __i < kIters * 2; ++__i)
	{
		if (__sorted[__i] < 0 || __sorted[__i] >= kIters)
			return false;
		++__cnt[__sorted[__i]];
	}
	/* 两个线程各写 0..kIters-1 一遍，再加初始值 0：
	 *   0 出现 3 次（两次作为前驱 + 初始值）、1..kIters-2 各 2 次、
	 *   kIters-1 出现 1 次（另一份是全局最后写入值，没有"被覆盖"）。
	 * 丢更新/漏重试会产生陈旧重复或缺失 → 计数不符。 */
	if (__cnt[0] != 3)
		return false;
	for (int __i = 1; __i < kIters - 1; ++__i)
		if (__cnt[__i] != 2)
			return false;
	return __cnt[kIters - 1] == 1;
}

TEST(AtomicSyncCasContention, ExchangeCasRetryKeepsLastWrite)
{
	run_phase(exchange_worker, 0, 1);
	EXPECT_EQ(kIters - 1, g_state.exchange.load());
	EXPECT_TRUE(exchange_multiset_ok());
}

/* 同一后端 fetch_add 的 CAS 循环：竞争下不得丢更新（计数守恒）。 */
TEST(AtomicSyncCasContention, FetchAddCasRetryNoLostUpdate)
{
	run_phase(fetch_worker);
	EXPECT_EQ(2 * kIters, g_state.fetch.load());
}
#endif
