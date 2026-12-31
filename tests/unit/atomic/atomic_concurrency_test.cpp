// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/concurrency/concurrency.hpp>

#include "unit/atomic/support_atomic_thread_handshake.hpp"

namespace
{

enum { thread_count = 4 };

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
      while (!context->counter.compare_exchange_weak(expected, expected + 1))
        { }
    }
}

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
  context->ready.store(true);
}

void publication_consumer(publication_context *context)
{
  context->gate.wait();
  while (!context->ready.load())
    { }
  context->observed_ready = true;
  context->observed_payload = context->payload[0] + context->payload[1]
                              + context->payload[2] + context->payload[3];
}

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
      while (context->flag.test_and_set())
        { }
      context->counter += 1;
      context->flag.clear();
    }
}

}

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
