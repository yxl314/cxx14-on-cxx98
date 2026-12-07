// P2 狩猎探针：broken_promise / 共享状态生命周期 / 异常传播 / async / packaged_task。
#include "check.h"
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <stdexcept>
#include <string>

namespace
{

bool code_is(const cxx14::future_error &e, cxx14::future_errc errc)
{
  return e.code() == cxx14::make_error_code(errc);
}

struct Thrower
{
  typedef void result_type;
  int *calls;
  void operator()() const
  {
    ++*calls;
    throw std::runtime_error("boom");
  }
};

struct Sleeper
{
  typedef void result_type;
  int ms;
  explicit Sleeper(int __ms) : ms(__ms) { }
  void operator()() const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(ms));
  }
};

struct Nullary
{
  typedef int result_type;
  int v;
  explicit Nullary(int __v) : v(__v) { }
  int operator()() const { return v; }
};

struct Reader
{
  cxx14::shared_future<std::string> *sf;
  int *bad;
  int n;
  void operator()() const
  {
    for (int i = 0; i < n; ++i)
      if ((*sf).get() != "hello") ++*bad;
  }
};

} // namespace

int main()
{
  std::fprintf(stderr, "[p2] 进入 A. broken_promise\n"); std::fflush(stderr);
  // --- A. broken_promise：promise 未 set 就析构，future.get 抛 broken_promise ---
  {
    int thrown = 0;
    for (int i = 0; i < 10000; ++i)
      {
        cxx14::future<int> f;
        {
          cxx14::promise<int> p;
          f = p.get_future();
        } // p 析构 → broken_promise
        try
          { f.get(); }
        catch (const cxx14::future_error &e)
          {
            if (code_is(e, cxx14::future_errc::broken_promise)) ++thrown;
          }
      }
    CHECK(thrown == 10000);
    std::printf("A: broken_promise 10000/10000\n");
  }

  std::fprintf(stderr, "[p2] 进入 B. promise\n"); std::fflush(stderr);
  // --- B. promise 正常 set 后析构：future.get 取值不受影响 ---
  {
    int bad = 0;
    for (int i = 0; i < 2000; ++i)
      {
        cxx14::future<int> f;
        {
          cxx14::promise<int> p;
          f = p.get_future();
          p.set_value(i);
        }
        if (f.get() != i) ++bad;
      }
    CHECK(bad == 0);
    std::printf("B: set_value 后析构 2000 次，异常=%d\n", bad);
  }

  std::fprintf(stderr, "[p2] 进入 C. 异常传播\n"); std::fflush(stderr);
  // --- C. 异常传播：async 内抛异常，get 重抛同类型 ---
  {
    int calls = 0;
    Thrower t = { &calls };
    bool ok = false;
    bool wrong_type = false;
    for (int i = 0; i < 200; ++i)
      {
        cxx14::future<void> f = cxx14::async(t);
        try
          { f.get(); }
        catch (const std::runtime_error &e)
          { ok = (std::string(e.what()) == "boom"); }
        catch (...)
          { wrong_type = true; }
      }
    CHECK(ok);
    CHECK(!wrong_type);
    CHECK(calls == 200);
    std::printf("C: async 异常传播 %d 次 OK\n", calls);
  }

  std::fprintf(stderr, "[p2] 进入 D. async 共享状态\n"); std::fflush(stderr);
  // --- D. async 共享状态生命周期：future 立即析构，任务体必须完成后才销毁捕获对象 ---
  {
    const int kRuns = 20;
    long elapsed_sum = 0;
    for (int i = 0; i < kRuns; ++i)
      {
        cxx14::chrono::steady_clock::time_point t0 =
            cxx14::chrono::steady_clock::now();
        {
          cxx14::future<void> f = cxx14::async(Sleeper(20));
        } // 析构是否阻塞到任务完成（std 语义：最后一个 shared state 引用释放时 join）
        elapsed_sum += (long)cxx14::chrono::duration_cast<
            cxx14::chrono::milliseconds>(cxx14::chrono::steady_clock::now() - t0)
                            .count();
      }
    CHECKMSG(elapsed_sum / kRuns >= 15,
             "async future 析构未等待任务完成（共享状态生命周期异常）");
    std::printf("D: async future 立即析构平均阻塞 %ld ms（>0 表示 join）\n",
                elapsed_sum / kRuns);
  }

  std::fprintf(stderr, "[p2] 进入 E. async deferred\n"); std::fflush(stderr);
  // --- E. async deferred：wait_for 返回 deferred，get 时才执行 ---
  {
    int calls = 0;
    Thrower t = { &calls };
    cxx14::future<void> f = cxx14::async(cxx14::launch::deferred, t);
    CHECK(cxx14::future_status::deferred ==
          f.wait_for(cxx14::chrono::milliseconds(0)));
    CHECK(calls == 0);
    f.wait();
    CHECK(calls == 1);
    CHECK(cxx14::future_status::ready ==
          f.wait_for(cxx14::chrono::milliseconds(0)));
    bool threw = false;
    try
      { f.get(); }
    catch (const std::runtime_error &)
      { threw = true; }
    CHECK(threw);
    std::printf("E: async(deferred) 延迟执行 OK calls=%d\n", calls);
  }

  std::fprintf(stderr, "[p2] 进入 F. packaged_task\n"); std::fflush(stderr);
  // --- F. packaged_task：析构未执行 → broken_promise；重复调用 → future_error ---
  {
    cxx14::future<int> f;
    {
      cxx14::packaged_task<int()> task(Nullary(7));
      f = task.get_future();
    } // task 析构（未执行）→ broken_promise
    {
      cxx14::packaged_task<int()> tmp(Nullary(8));
      cxx14::future<int> f2 = tmp.get_future();
      (void)f2;
    }
    bool broke = false;
    try
      { f.get(); }
    catch (const cxx14::future_error &e)
      { broke = code_is(e, cxx14::future_errc::broken_promise); }
    CHECK(broke);
    std::printf("F: packaged_task 未执行析构 → broken_promise=%d\n", (int)broke);
  }

  std::fprintf(stderr, "[p2] 进入 G. packaged_task 重复\n"); std::fflush(stderr);
  // --- G. packaged_task 重复调用/重复 get_future ---
  {
    cxx14::packaged_task<int()> task(Nullary(9));
    cxx14::future<int> f = task.get_future();
    task();
    bool twice = false;
    try
      { task(); }
    catch (const cxx14::future_error &e)
      { twice = code_is(e, cxx14::future_errc::promise_already_satisfied); }
    CHECK(twice);
    CHECK(f.get() == 9);

    cxx14::packaged_task<int()> task2(Nullary(1));
    task2.get_future();
    bool already = false;
    try
      { task2.get_future(); }
    catch (const cxx14::future_error &e)
      { already = code_is(e, cxx14::future_errc::future_already_retrieved); }
    CHECK(already);
    std::printf("G: packaged_task 错误路径 OK\n");
  }

  std::fprintf(stderr, "[p2] 进入 H. shared_future\n"); std::fflush(stderr);
  // --- H. shared_future 多线程并发 get + 生命周期 ---
  {
    cxx14::promise<std::string> p;
    cxx14::shared_future<std::string> sf = p.get_future().share();
    p.set_value("hello");
    int bad = 0;
    Reader r = { &sf, &bad, 100000 };
    cxx14::thread t1(r);
    cxx14::thread t2(r);
    t1.join();
    t2.join();
    CHECK(bad == 0);
    std::printf("H: shared_future 并发 get 200000 次 bad=%d\n", bad);
  }

  return hunt_summary("p2_future");
}
