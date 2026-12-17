// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 1）：线程池 + 任务队列（日常使用的典型并发场景）。
//
// 场景：用公开的 concurrency（thread / mutex / condition_variable / promise /
// future / lock_guard / unique_lock）+ container（queue 适配器 / deque / vector）
// + functional（function / bind）+ atomic（完成计数）搭一个固定大小线程池：
// 提交 N 个任务、用 future 等待全部完成、异常任务经 future 传播、优雅停止
// （排空队列并 join，不丢任务）。
//
// 确定性：线程收敛只靠 join 与 mutex+condition_variable 握手，无 sleep、无
// 「猜时序」断言；任务完成通过 promise 由「最后一个完成的 worker」置值，
// main 线程用 future 等待，不依赖调度顺序。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

// 完成计数任务：每个任务把原子计数 +1；把计数带到 total 的那个任务满足
// promise（「最后一个完成者」置值，main 线程用 future 等待全部完成）。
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

// 任务队列驱动的固定大小线程池：
//   * 任务队列 = queue<function<void()>>（FIFO）；
//   * worker 以 mutex + condition_variable 的谓词等待取任务；
//   * shutdown() = 置停止标志 + notify_all + 排空后 join（不丢已入队任务）。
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
        workers_.push_back(cxx14::move(worker)); // thread 以 tag 移动入容器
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
            return; // 已请求停止且队列排空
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

// 由 bind 生成的完成信号：实参全部绑定，function<void()> 可直接承接。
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

// 任务体内部捕获异常并交给 promise（不得让异常逃出线程可调用体）。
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

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 即可组合全部模块
// CONTRACT: concurrency:1 —— thread 可调用体构造 + join
// CONTRACT: concurrency:5 —— mutex 保护共享队列
// CONTRACT: concurrency:6 —— lock_guard 构造加锁/析构解锁
// CONTRACT: concurrency:7 —— unique_lock 与 condition_variable 配合
// CONTRACT: concurrency:11 —— condition_variable 谓词版 wait/notify
// CONTRACT: concurrency:15 —— future::wait 等待结果就绪
// CONTRACT: concurrency:17 —— promise::get_future/set_value
// CONTRACT: container-associative:27 —— queue 适配器 FIFO push/front/pop
// CONTRACT: functional:28 —— bind 生成可调用任务体
// CONTRACT: functional:33 —— function<void()> 类型擦除存放任务
// CONTRACT: functional:44 —— function::operator() 调用保存的目标
// CONTRACT: atomic:A5 —— fetch_add 返回自增前的旧值（完成计数）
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
    pool.submit(signal); // function<void()> 承接同一任务体 64 次

  all_done.wait(); // 「最后一个完成者」置值：此时全部计数已发生
  EXPECT_EQ(task_count, completed.load());

  // bind 生成的完成信号也进入同一队列，经 function 承接后调用。
  cxx14::atomic<int> bound_count(0);
  cxx14::promise<void> bound_finished;
  cxx14::future<void> bound_done = bound_finished.get_future();
  pool.submit(cxx14::bind(&signal_completion, &bound_count, 1, &bound_finished));
  bound_done.wait();
  EXPECT_EQ(1, bound_count.load());

  pool.shutdown();
  EXPECT_TRUE(pool.joined());
}

// CONTRACT: cxx14:1 —— 伞头组合 promise/future/thread
// CONTRACT: concurrency:1 —— thread join 明确生命周期
// CONTRACT: concurrency:17 —— promise::set_exception 携带跨线程异常
// CONTRACT: concurrency:15 —— future::get 重抛原异常类型
// CONTRACT: concurrency:11 —— condition_variable 谓词等待（worker 取任务握手）
// CONTRACT: error:11 —— current_exception 捕获未知异常
// CONTRACT: error:12 —— rethrow_exception 路径（future::get 内部重抛）
// CONTRACT: atomic:A3 —— store/load 跨线程可见性（计数）
TEST(DailyThreadPool, TaskExceptionPropagatesThroughFutureAndPoolSurvives)
{
  thread_pool pool(1); // 单 worker：FIFO 执行顺序确定，无调度竞态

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
  EXPECT_FALSE(result.valid()); // get 之后共享状态被消费

  // 失败任务不毒化线程池：后续任务照常执行，且用 future 握手确证已执行。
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

// CONTRACT: cxx14:1 —— 伞头组合 container/functional/concurrency
// CONTRACT: concurrency:1 —— 优雅停止：join 每个 worker
// CONTRACT: concurrency:5 —— mutex 保护结果容器
// CONTRACT: concurrency:6 —— lock_guard 保证结果写入临界区
// CONTRACT: concurrency:11 —— notify_all 唤醒全部 worker 退出
// CONTRACT: container-sequences:61 —— deque push_back 追加结果
// CONTRACT: algorithm:55 —— sort 校验结果集合
// CONTRACT: container-associative:27 —— 任务队列 FIFO 不丢任务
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
  } // 析构再次调用 shutdown 必须是幂等的

  ASSERT_EQ(static_cast<std::size_t>(task_count), results.size());
  cxx14::sort(results.begin(), results.end());
  for (int i = 0; i < task_count; ++i)
    EXPECT_EQ(i, results[static_cast<std::size_t>(i)]);
}
