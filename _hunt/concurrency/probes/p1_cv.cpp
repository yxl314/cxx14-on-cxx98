// P1 狩猎探针：condition_variable 丢失唤醒 / 通知时序 / wait_for 超时精度。
#include "check.h"
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cstdio>

namespace
{

struct Consumer
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  int *counter;
  int *consumed;
  int iterations;
  void operator()() const
  {
    int n = 0;
    while (true)
      {
        cxx14::unique_lock<cxx14::mutex> lk(*m);
        while (*counter == 0)
          cv->wait(lk);
        --*counter;
        ++n;
        if (n >= iterations)
          break;
      }
    cxx14::lock_guard<cxx14::mutex> g(*m);
    *consumed += n;
  }
};

struct Producer
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  int *counter;
  int count;
  void operator()() const
  {
    for (int i = 0; i < count; ++i)
      {
        cxx14::lock_guard<cxx14::mutex> g(*m);
        ++*counter;
        cv->notify_one();
      }
  }
};

struct Waiter
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  int *ready;
  int *woken;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    while (*ready == 0)
      cv->wait(lk);
    ++*woken;
  }
};

struct Pred
{
  bool *ready;
  bool operator()() const { return *ready; }
};

} // namespace

int main()
{
  // --- A. 生产者/消费者压力：4 线程 × 25 万 = 1e6 次，验证无丢失唤醒/无挂起 ---
  {
    const int kThreads = 4;
    const int kPerProducer = 250000;
    cxx14::mutex m;
    cxx14::condition_variable cv;
    int counter = 0;
    int consumed = 0;
    Producer p = { &m, &cv, &counter, kPerProducer };
    Consumer c = { &m, &cv, &counter, &consumed, kPerProducer };
    cxx14::thread *threads[kThreads];
    cxx14::thread *prods[kThreads];
    for (int i = 0; i < kThreads; ++i)
      threads[i] = new cxx14::thread(c);
    for (int i = 0; i < kThreads; ++i)
      prods[i] = new cxx14::thread(p);
    for (int i = 0; i < kThreads; ++i)
      { prods[i]->join(); delete prods[i]; }
    for (int i = 0; i < kThreads; ++i)
      { threads[i]->join(); delete threads[i]; }
    CHECK(consumed == kThreads * kPerProducer);
    CHECK(counter == 0);
    std::printf("A: 1e6 notify_one/wait 完成 consumed=%d\n", consumed);
  }

  // --- B. 先 notify 后 wait：通知不可被“消费”，谓词不为真必须等满超时 ---
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    bool ready = false;
    {
      cxx14::lock_guard<cxx14::mutex> g(m);
      cv.notify_one(); // 无人等待时应无操作，不积累“许可”
    }
    cxx14::unique_lock<cxx14::mutex> lk(m);
    cxx14::chrono::steady_clock::time_point t0 =
        cxx14::chrono::steady_clock::now();
    Pred pred = { &ready };
    bool r = cv.wait_for(lk, cxx14::chrono::milliseconds(50), pred);
    long ms = (long)cxx14::chrono::duration_cast<
        cxx14::chrono::milliseconds>(cxx14::chrono::steady_clock::now() - t0)
                       .count();
    CHECK(!r);
    CHECKMSG(ms >= 40, "notify-before-wait 语义被破坏或超时过短");
    std::printf("B: notify-before-wait 等待 %ld ms（预期 >=40）\n", ms);
  }

  // --- C. 多次 notify_one 唤醒数量：等待者只能被谓词保护的 notify 唤醒 ---
  {
    const int kWaiters = 4;
    cxx14::mutex m;
    cxx14::condition_variable cv;
    int ready = 0;
    int woken = 0;
    Waiter w = { &m, &cv, &ready, &woken };
    cxx14::thread *t[kWaiters];
    for (int i = 0; i < kWaiters; ++i) t[i] = new cxx14::thread(w);
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(30));
    {
      cxx14::lock_guard<cxx14::mutex> g(m);
      ready = 1;
      cv.notify_all();
    }
    for (int i = 0; i < kWaiters; ++i) { t[i]->join(); delete t[i]; }
    CHECK(woken == kWaiters);
    std::printf("C: notify_all 唤醒 %d/%d\n", woken, kWaiters);
  }

  return hunt_summary("p1_cv");
}
