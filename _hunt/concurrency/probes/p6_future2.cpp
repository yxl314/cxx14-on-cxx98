// P6 狩猎探针：future 超时边界 / promise 生命周期 / deferred shared_future / reset。
#include "check.h"
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <stdexcept>

namespace
{

struct Setter
{
  typedef void result_type;
  cxx14::promise<int> *p;
  int v;
  int ms;
  void operator()() const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(ms));
    p->set_value(v);
  }
};

struct Breaker
{
  typedef void result_type;
  cxx14::promise<int> *p;
  void operator()() const
  {
    cxx14::promise<int> local(cxx14::move(*p));
    (void)local; // 析构 → broken_promise
  }
};

struct DeferredCounter
{
  typedef int result_type;
  int *calls;
  int operator()() const { return ++*calls; }
};

struct GetShared
{
  typedef void result_type;
  cxx14::shared_future<int> *sf;
  int *vals;
  int idx;
  void operator()() const { vals[idx] = (*sf).get(); }
};

struct TaskRunner
{
  typedef void result_type;
  cxx14::packaged_task<int()> *task;
  void operator()() const { (*task)(); }
};

struct One
{
  typedef int result_type;
  int operator()() const { return 1; }
};

} // namespace

int main()
{
  // --- A. wait_for(负/零/过去) 立即返回 timeout ---
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    cxx14::chrono::steady_clock::time_point t0 =
        cxx14::chrono::steady_clock::now();
    CHECK(f.wait_for(cxx14::chrono::milliseconds(-100)) ==
          cxx14::future_status::timeout);
    CHECK(f.wait_for(cxx14::chrono::milliseconds(0)) ==
          cxx14::future_status::timeout);
    CHECK(f.wait_until(cxx14::chrono::steady_clock::now() -
                       cxx14::chrono::milliseconds(100)) ==
          cxx14::future_status::timeout);
    long ms = (long)cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                  cxx14::chrono::steady_clock::now() - t0).count();
    CHECKMSG(ms < 200, "future 负/零/过去超时未立即返回");
    p.set_value(3);
    CHECK(f.wait_for(cxx14::chrono::milliseconds(-1)) ==
          cxx14::future_status::ready);
    CHECK(f.get() == 3);
    std::printf("A: future 负/零/过去超时立即返回 %ld ms OK\n", ms);
  }

  // --- B. wait_for(长) + 线程置值：ready 早于超时 ---
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    Setter s = { &p, 11, 20 };
    cxx14::thread t(s);
    cxx14::future_status st = f.wait_for(cxx14::chrono::seconds(5));
    CHECK(st == cxx14::future_status::ready);
    CHECK(f.get() == 11);
    t.join();
    std::printf("B: wait_for(5s) 20ms 就绪 OK\n");
  }

  // --- C. promise 析构在另一线程 → 等待中的 get 抛 broken_promise ---
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    Breaker b = { &p };
    cxx14::thread t(b);
    bool broke = false;
    try
      { f.get(); }
    catch (const cxx14::future_error &e)
      { broke = (e.code() == cxx14::make_error_code(cxx14::future_errc::broken_promise)); }
    t.join();
    CHECK(broke);
    std::printf("C: 跨线程 promise 析构 → broken_promise OK\n");
  }

  // --- D. tag 移动后的 promise：源析构不得 break，目标可 set_value ---
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    {
      cxx14::promise<int> q(cxx14::move(p));
      q.set_value(21);
    } // q 析构（已满足，不 break）
    CHECK(f.get() == 21);
    std::printf("D: moved-from promise 析构不误 break OK\n");
  }

  // --- E. future 先销毁、promise 后 set_value：不崩溃 ---
  {
    bool ok = false;
    {
      cxx14::promise<int> p;
      {
        cxx14::future<int> f = p.get_future();
        (void)f;
      } // f 销毁
      p.set_value(31);
      ok = true;
    } // p 析构（已满足）
    CHECK(ok);
    std::printf("E: future 先销毁后 promise.set_value OK\n");
  }

  // --- F. deferred shared_future：多线程并发 get，函数必须恰好执行一次 ---
  {
    int calls = 0;
    DeferredCounter dc = { &calls };
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred, dc);
    cxx14::shared_future<int> sf = f.share();
    CHECK(!f.valid());
    int vals[2] = { 0, 0 };
    GetShared g0 = { &sf, vals, 0 };
    GetShared g1 = { &sf, vals, 1 };
    cxx14::thread t1(g0);
    cxx14::thread t2(g1);
    t1.join();
    t2.join();
    CHECK(calls == 1);
    CHECK(vals[0] == 1);
    CHECK(vals[1] == 1);
    std::printf("F: deferred shared_future 并发 get calls=%d vals=(%d,%d)\n", calls,
                vals[0], vals[1]);
  }

  // --- G. async(launch::async) share：future→shared_future，两线程 get 同值 ---
  {
    cxx14::future<int> f = cxx14::async(cxx14::launch::async, One());
    cxx14::shared_future<int> sf = f.share();
    CHECK(!f.valid());
    int vals[2] = { 0, 0 };
    GetShared g0 = { &sf, vals, 0 };
    GetShared g1 = { &sf, vals, 1 };
    cxx14::thread t1(g0);
    cxx14::thread t2(g1);
    t1.join();
    t2.join();
    CHECK(vals[0] == 1 && vals[1] == 1);
    std::printf("G: async share 并发 get OK\n");
  }

  // --- H. packaged_task 跨线程执行 + reset 后再取 future ---
  {
    cxx14::packaged_task<int()> task((One()));
    cxx14::future<int> f = task.get_future();
    TaskRunner runner = { &task };
    cxx14::thread t(runner);
    t.join();
    CHECK(f.get() == 1);

    task.reset();
    bool got_again = true;
    cxx14::future<int> f2;
    try
      { f2 = task.get_future(); }
    catch (const cxx14::future_error &)
      { got_again = false; }
    CHECK(got_again);
    task();
    CHECK(f2.get() == 1);
    std::printf("H: packaged_task 跨线程 + reset 后新 future OK\n");
  }

  return hunt_summary("p6_future2");
}
