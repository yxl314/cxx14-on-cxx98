// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

struct signal_task
{
  void operator()() const
  {
    if (done->fetch_add(1) + 1 == total)
      finished->set_value();
  }

  cxx14::atomic<int> *done;
  int total;
  cxx14::promise<void> *finished;
};

class thread_pool
{
public:
  explicit thread_pool(std::size_t worker_count) : stopping_(false), joined_(false)
  {
    if (worker_count == 0)
      worker_count = 1;
    for (std::size_t i = 0; i < worker_count; ++i)
      {
        worker_body body(this);
        cxx14::thread worker(body);
        workers_.push_back(cxx14::move(worker));
      }
  }

  ~thread_pool() { shutdown(); }

  void submit(const cxx14::function<void()> &task)
  {
    {
      cxx14::lock_guard<cxx14::mutex> guard(mutex_);
      tasks_.push(task);
    }
    condition_.notify_one();
  }

  void shutdown()
  {
    if (joined_)
      return;
    {
      cxx14::lock_guard<cxx14::mutex> guard(mutex_);
      stopping_ = true;
    }
    condition_.notify_all();
    for (std::size_t i = 0; i < workers_.size(); ++i)
      workers_[i].join();
    joined_ = true;
  }

  bool joined() const { return joined_; }

private:
  struct worker_body
  {
    explicit worker_body(thread_pool *pool) : pool(pool) { }
    void operator()() const { pool->run(); }
    thread_pool *pool;
  };

  void run()
  {
    for (;;)
      {
        cxx14::function<void()> task;
        {
          cxx14::unique_lock<cxx14::mutex> lock(mutex_);
          while (!stopping_ && tasks_.empty())
            condition_.wait(lock);
          if (tasks_.empty())
            return;
          task = tasks_.front();
          tasks_.pop();
        }
        task();
      }
  }

  thread_pool(const thread_pool &);
  thread_pool &operator=(const thread_pool &);

  cxx14::mutex mutex_;
  cxx14::condition_variable condition_;
  cxx14::queue<cxx14::function<void()> > tasks_;
  cxx14::vector<cxx14::thread> workers_;
  bool stopping_;
  bool joined_;
};

void increment(cxx14::atomic<int> *counter) { ++(*counter); }

void signal_completion(cxx14::atomic<int> *done, int total,
                       cxx14::promise<void> *finished)
{
  if (done->fetch_add(1) + 1 == total)
    finished->set_value();
}

void record_int(cxx14::deque<int> *results, cxx14::mutex *results_mutex, int value)
{
  cxx14::lock_guard<cxx14::mutex> guard(*results_mutex);
  results->push_back(value);
}

void fail_into_promise(cxx14::promise<int> *promise)
{
  try
    {
      throw std::runtime_error("task failure");
    }
  catch (...)
    {
      promise->set_exception(cxx14::current_exception());
    }
}

}

TEST(DailyThreadPool, SubmitsAllTasksAndWaitsThroughFuture)
{
  thread_pool pool(4);
  const int task_count = 64;

  cxx14::atomic<int> completed(0);
  cxx14::promise<void> finished;
  cxx14::future<void> all_done = finished.get_future();

  signal_task signal;
  signal.done = &completed;
  signal.total = task_count;
  signal.finished = &finished;

  for (int i = 0; i < task_count; ++i)
    pool.submit(signal);

  all_done.wait();
  EXPECT_EQ(task_count, completed.load());

  cxx14::atomic<int> bound_count(0);
  cxx14::promise<void> bound_finished;
  cxx14::future<void> bound_done = bound_finished.get_future();
  pool.submit(cxx14::bind(&signal_completion, &bound_count, 1, &bound_finished));
  bound_done.wait();
  EXPECT_EQ(1, bound_count.load());

  pool.shutdown();
  EXPECT_TRUE(pool.joined());
}

TEST(DailyThreadPool, TaskExceptionPropagatesThroughFutureAndPoolSurvives)
{
  thread_pool pool(1);

  cxx14::promise<int> failed;
  cxx14::future<int> result = failed.get_future();
  pool.submit(cxx14::bind(&fail_into_promise, &failed));

  bool caught = false;
  try
    {
      result.get();
    }
  catch (const std::runtime_error &error)
    {
      caught = true;
      EXPECT_STREQ("task failure", error.what());
    }
  EXPECT_TRUE(caught);
  EXPECT_FALSE(result.valid());

  cxx14::atomic<int> ran(0);
  cxx14::atomic<int> signalled(0);
  cxx14::promise<void> finished;
  cxx14::future<void> done = finished.get_future();
  pool.submit(cxx14::bind(&increment, &ran));
  pool.submit(cxx14::bind(&signal_completion, &signalled, 1, &finished));
  done.wait();
  EXPECT_EQ(1, ran.load());
  EXPECT_EQ(1, signalled.load());

  pool.shutdown();
}

TEST(DailyThreadPool, GracefulShutdownDrainsEveryQueuedTask)
{
  const int task_count = 32;
  cxx14::deque<int> results;
  cxx14::mutex results_mutex;

  {
    thread_pool pool(3);
    for (int i = 0; i < task_count; ++i)
      pool.submit(cxx14::bind(&record_int, &results, &results_mutex, i));
    pool.shutdown();
    EXPECT_TRUE(pool.joined());
  }

  ASSERT_EQ(static_cast<std::size_t>(task_count), results.size());
  cxx14::sort(results.begin(), results.end());
  for (int i = 0; i < task_count; ++i)
    EXPECT_EQ(i, results[static_cast<std::size_t>(i)]);
}
