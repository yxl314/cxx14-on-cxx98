// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：单一 seq_cst 强序模型 + 多线程安全性（数据竞争自由）。
//
// 契约来源：docs/test-contract/atomic.md §1 的 A/B 行。本文件覆盖
//   A23 全部原子操作等价 memory_order_seq_cst：同线程顺序一致、跨线程
//       发布-消费可见性、RMW 单序；
//   A24 同一 atomic 对象并发 RMW/load/store 无数据竞争（无锁丢失更新）。
// 并发一律用公开 cxx14::thread/mutex/condition_variable 的确定性握手：
//   * start_gate 让所有工作线程在同一时刻起跑（不把线程创建开销算进竞争窗口）；
//   * 发布-消费用原子状态忙等 + 最终 join 的确定性收口；
//   * 任何断言都不依赖时序/时长，禁止 sleep 定时（全文件无时间量）。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp>、<cxx14/concurrency/concurrency.hpp>。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/concurrency/concurrency.hpp>

#include "unit/atomic/support_atomic_thread_handshake.hpp"

namespace
{

enum { thread_count = 4 };

// ---- A23：同线程顺序一致 -------------------------------------------------
// 同线程内先 store 后 load / 先 RMW 后 load 必须看到自己的写（seq_cst 全序的
// 程序序投影）。这是单线程可判定断言，不依赖任何调度。
// （测试体直接写在用例里。）

// ---- A24：并发 fetch_add 无丢失更新 --------------------------------------
struct fetch_add_context
{
  cxx14::atomic<int> counter;
  atomic_test_support::start_gate gate;
  int iterations;

  explicit fetch_add_context(int count) : counter(0), gate(), iterations(count) { }
};

void fetch_add_worker(fetch_add_context *context)
{
  context->gate.wait();
  for (int i = 0; i < context->iterations; ++i)
    context->counter.fetch_add(1);
}

// ---- A24：CAS 重试循环无丢失更新 ----------------------------------------
struct cas_context
{
  cxx14::atomic<int> counter;
  atomic_test_support::start_gate gate;
  int iterations;

  explicit cas_context(int count) : counter(0), gate(), iterations(count) { }
};

void cas_worker(cas_context *context)
{
  context->gate.wait();
  for (int i = 0; i < context->iterations; ++i)
    {
      int expected = context->counter.load();
      // weak 允许伪失败；失败时 expected 已被回写当前值，直接重试。
      while (!context->counter.compare_exchange_weak(expected, expected + 1))
        { }
    }
}

// ---- A23：发布-消费可见性 ------------------------------------------------
struct publication_context
{
  int payload[4];
  cxx14::atomic<bool> ready;
  atomic_test_support::start_gate gate;
  int observed_payload;
  bool observed_ready;

  publication_context()
    : ready(false), gate(), observed_payload(-1), observed_ready(false)
  {
    payload[0] = 0;
    payload[1] = 0;
    payload[2] = 0;
    payload[3] = 0;
  }
};

void publication_producer(publication_context *context)
{
  context->gate.wait();
  context->payload[0] = 1;
  context->payload[1] = 2;
  context->payload[2] = 3;
  context->payload[3] = 4;
  context->ready.store(true); // seq_cst 发布
}

void publication_consumer(publication_context *context)
{
  context->gate.wait();
  while (!context->ready.load()) // seq_cst 消费（原子状态忙等，不是 sleep）
    { }
  context->observed_ready = true;
  context->observed_payload = context->payload[0] + context->payload[1]
                              + context->payload[2] + context->payload[3];
}

// ---- A24：atomic_flag 自旋互斥协议 --------------------------------------
struct flag_lock_context
{
  cxx14::atomic_flag flag;
  int counter;
  atomic_test_support::start_gate gate;
  int iterations;

  explicit flag_lock_context(int count)
    : flag(), counter(0), gate(), iterations(count)
  {
    flag.clear();
  }
};

void flag_lock_worker(flag_lock_context *context)
{
  context->gate.wait();
  for (int i = 0; i < context->iterations; ++i)
    {
      while (context->flag.test_and_set()) // 自旋直到取得锁
        { }
      context->counter += 1;
      context->flag.clear();
    }
}

} // namespace

// CONTRACT: atomic:A23 —— 同线程顺序一致：程序序中的写必须对后续读可见。
TEST(AtomicConcurrency, SingleThreadSequentialConsistency)
{
  cxx14::atomic<int> integer(0);
  integer.store(1);
  EXPECT_EQ(1, integer.load());
  integer.store(2);
  EXPECT_EQ(2, integer.load());
  EXPECT_EQ(2, integer.fetch_add(3));
  EXPECT_EQ(5, integer.load());
  EXPECT_EQ(5, integer.exchange(7));
  EXPECT_EQ(7, integer.load());

  cxx14::atomic<bool> boolean(false);
  boolean.store(true);
  EXPECT_TRUE(boolean.load());
  EXPECT_TRUE(boolean.exchange(false));
  EXPECT_FALSE(boolean.load());
}

// CONTRACT: atomic:A24 —— 多线程并发 fetch_add：RMW 单序、无丢失更新。
TEST(AtomicConcurrency, ConcurrentFetchAddIsAtomic)
{
  const int iterations = 20000;
  fetch_add_context context(iterations);

  cxx14::thread first(fetch_add_worker, &context);
  cxx14::thread second(fetch_add_worker, &context);
  cxx14::thread third(fetch_add_worker, &context);
  cxx14::thread fourth(fetch_add_worker, &context);

  context.gate.release();
  first.join();
  second.join();
  third.join();
  fourth.join();

  EXPECT_EQ(thread_count * iterations, context.counter.load());
}

// ---- A24：并发 load/store 无撕裂/无回退 -----------------------------------
// 单写者按递增序列 store，单读者反复 load：seq_cst 全序下读者看到的序列必须
// 非递减且始终是写者写过的完整值（撕裂/回退/越界都可确定性判红）。
struct publisher_context
{
  cxx14::atomic<int> value;
  cxx14::atomic<bool> finished;
  atomic_test_support::start_gate gate;
  int iterations;
  bool monotonic;
  bool in_range;

  explicit publisher_context(int count)
    : value(0), finished(false), gate(), iterations(count),
      monotonic(true), in_range(true)
  { }
};

void publisher_worker(publisher_context *context)
{
  context->gate.wait();
  for (int i = 1; i <= context->iterations; ++i)
    context->value.store(i);
  context->finished.store(true);
}

void observer_worker(publisher_context *context)
{
  context->gate.wait();
  int previous = 0;
  while (!context->finished.load())
    {
      const int observed = context->value.load();
      if (observed < previous)
        context->monotonic = false;
      if (observed < 0 || observed > context->iterations)
        context->in_range = false;
      previous = observed;
    }
}

// CONTRACT: atomic:A24 —— 多线程并发 CAS 重试：CAS 失败回写 expected 后重试，
// 计数器最终值必须等于无竞争下的理论值（证明 RMW 的读-改-写是原子的）。
TEST(AtomicConcurrency, ConcurrentCompareExchangeNoLostUpdates)
{
  const int iterations = 20000;
  cas_context context(iterations);

  cxx14::thread first(cas_worker, &context);
  cxx14::thread second(cas_worker, &context);
  cxx14::thread third(cas_worker, &context);
  cxx14::thread fourth(cas_worker, &context);

  context.gate.release();
  first.join();
  second.join();
  third.join();
  fourth.join();

  EXPECT_EQ(thread_count * iterations, context.counter.load());
}

// CONTRACT: atomic:A23 —— seq_cst 发布-消费：生产者先写普通数据再 store(true)，
// 消费者 load(true) 之后读到的普通数据必须是完整的（跨线程可见性）。
TEST(AtomicConcurrency, SeqCstPublicationVisibility)
{
  publication_context context;
  cxx14::thread producer(publication_producer, &context);
  cxx14::thread consumer(publication_consumer, &context);

  context.gate.release();
  producer.join();
  consumer.join();

  EXPECT_TRUE(context.observed_ready);
  EXPECT_EQ(10, context.observed_payload);
}

// CONTRACT: atomic:A24 —— atomic_flag 自旋互斥：临界区计数在多线程下不丢。
TEST(AtomicConcurrency, AtomicFlagSpinlockMutualExclusion)
{
  const int iterations = 10000;
  flag_lock_context context(iterations);

  cxx14::thread first(flag_lock_worker, &context);
  cxx14::thread second(flag_lock_worker, &context);
  cxx14::thread third(flag_lock_worker, &context);
  cxx14::thread fourth(flag_lock_worker, &context);

  context.gate.release();
  first.join();
  second.join();
  third.join();
  fourth.join();

  EXPECT_EQ(thread_count * iterations, context.counter);
}

// CONTRACT: atomic:A24 —— 并发 load/store：读者只观察到完整值且不退行
// （同一 atomic 对象的并发读写不构成数据竞争）。
TEST(AtomicConcurrency, ConcurrentLoadStoreObservesWholeValues)
{
  const int iterations = 50000;
  publisher_context context(iterations);
  cxx14::thread publisher(publisher_worker, &context);
  cxx14::thread observer(observer_worker, &context);

  context.gate.release();
  publisher.join();
  observer.join();

  EXPECT_TRUE(context.monotonic);
  EXPECT_TRUE(context.in_range);
  EXPECT_EQ(iterations, context.value.load());
}
