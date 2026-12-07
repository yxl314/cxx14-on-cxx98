// P4 狩猎探针：mutex/recursive/timed/shared_mutex/call_once/lock 族语义与竞争。
#include "check.h"
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/chrono/chrono.hpp>

namespace
{

struct Incr
{
  typedef void result_type;
  cxx14::mutex *m;
  long *v;
  int n;
  void operator()() const
  {
    for (int i = 0; i < n; ++i)
      {
        cxx14::lock_guard<cxx14::mutex> g(*m);
        ++*v;
      }
  }
};

struct HoldLock
{
  typedef void result_type;
  cxx14::timed_mutex *m;
  int ms;
  int *done;
  void operator()() const
  {
    m->lock();
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(ms));
    m->unlock();
    ++*done;
  }
};

struct OnceBody
{
  typedef void result_type;
  long *calls;
  long *executed;
  int *fail_first;
  void operator()() const
  {
    ++*calls;
    if (*fail_first)
      {
        *fail_first = 0;
        throw 42;
      }
    ++*executed;
  }
};

struct LockPair
{
  typedef void result_type;
  cxx14::mutex *a;
  cxx14::mutex *b;
  long *pairs;
  int n;
  void operator()() const
  {
    for (int i = 0; i < n; ++i)
      {
        cxx14::unique_lock<cxx14::mutex> la(*a, cxx14::defer_lock);
        cxx14::unique_lock<cxx14::mutex> lb(*b, cxx14::defer_lock);
        cxx14::lock(la, lb);
        ++*pairs;
      }
  }
};

struct ReverseLockPair
{
  typedef void result_type;
  cxx14::mutex *a;
  cxx14::mutex *b;
  long *pairs;
  int n;
  void operator()() const
  {
    for (int i = 0; i < n; ++i)
      {
        cxx14::unique_lock<cxx14::mutex> la(*b, cxx14::defer_lock);
        cxx14::unique_lock<cxx14::mutex> lb(*a, cxx14::defer_lock);
        cxx14::lock(la, lb);
        ++*pairs;
      }
  }
};

struct RwReader
{
  typedef void result_type;
  cxx14::shared_timed_mutex *m;
  long *reads;
  int n;
  void operator()() const
  {
    long local = 0;
    for (int i = 0; i < n; ++i)
      {
        cxx14::shared_lock<cxx14::shared_timed_mutex> lk(*m);
        ++local;
      }
    *reads += local; /* 单写者：main join 后汇总 */
  }
};

struct RwWriteHolder
{
  typedef void result_type;
  cxx14::shared_timed_mutex *m;
  int ms;
  int *done;
  cxx14::mutex *gate;
  cxx14::condition_variable *cv;
  bool *locked;
  void operator()() const
  {
    m->lock();
    {
      cxx14::lock_guard<cxx14::mutex> g(*gate);
      *locked = true;
    }
    cv->notify_all();
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(ms));
    m->unlock();
    ++*done;
  }
};

struct LockedPred
{
  bool *locked;
  bool operator()() const { return *locked; }
};

struct RwWriter
{
  typedef void result_type;
  cxx14::shared_timed_mutex *m;
  long *writes;
  int n;
  void operator()() const
  {
    for (int i = 0; i < n; ++i)
      {
        cxx14::unique_lock<cxx14::shared_timed_mutex> lk(*m);
        ++*writes;
      }
  }
};

struct TryLock
{
  typedef void result_type;
  cxx14::mutex *m;
  bool *got;
  void operator()() const { *got = m->try_lock(); if (*got) m->unlock(); }
};

struct TryPast
{
  typedef void result_type;
  cxx14::timed_mutex *m;
  bool *got;
  void operator()() const
  {
    *got = m->try_lock_until(cxx14::chrono::steady_clock::now());
    if (*got) m->unlock();
  }
};

struct Rec
{
  typedef void result_type;
  cxx14::recursive_mutex *m;
  int *depth;
  int max;
  void operator()() const { recurse(); }
  void recurse() const
  {
    m->lock();
    ++*depth;
    if (*depth < max) recurse();
    CHECK(m->try_lock());
    m->unlock();
    m->unlock();
  }
};

struct OnceCaller
{
  typedef void result_type;
  cxx14::once_flag *once;
  OnceBody *body;
  int n;
  void operator()() const
  {
    for (int i = 0; i < n; ++i)
      {
        try
          { cxx14::call_once(*once, *body); }
        catch (int)
          { }
      }
  }
};

struct ReadyPred
{
  bool *ready;
  bool operator()() const { return *ready; }
};

struct CvNotifier
{
  typedef void result_type;
  cxx14::mutex *m;
  cxx14::condition_variable_any *cv;
  bool *ready;
  void operator()() const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(10));
    { cxx14::lock_guard<cxx14::mutex> g(*m); *ready = true; }
    cv->notify_one();
  }
};

} // namespace

int main()
{
  // --- A. mutex 竞争计数 4 线程 × 25 万 ---
  {
    cxx14::mutex m;
    long v = 0;
    Incr inc = { &m, &v, 250000 };
    cxx14::thread t1(inc), t2(inc), t3(inc), t4(inc);
    t1.join(); t2.join(); t3.join(); t4.join();
    CHECK(v == 1000000);
    std::printf("A: mutex 竞争计数 1e6 实际=%ld\n", v);
  }

  // --- B. recursive_mutex 递归 1000 层 + try_lock ---
  {
    cxx14::recursive_mutex m;
    int depth = 0;
    Rec r = { &m, &depth, 1000 };
    r();
    CHECK(depth == 1000);
    std::printf("B: recursive_mutex 递归 1000 层 OK\n");
  }

  // --- C. try_lock 失败语义：他人持锁时立即 false ---
  {
    cxx14::mutex m;
    m.lock();
    bool got = true;
    TryLock tr = { &m, &got };
    cxx14::thread t(tr);
    t.join();
    m.unlock();
    CHECK(!got);
    std::printf("C: try_lock 他人持锁返回 false OK\n");
  }

  // --- D. timed_mutex try_lock_for 超时精度（被他人持锁 100ms） ---
  {
    cxx14::timed_mutex m;
    int done = 0;
    HoldLock h = { &m, 100, &done };
    cxx14::thread t(h);
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(10));
    cxx14::chrono::steady_clock::time_point t0 =
        cxx14::chrono::steady_clock::now();
    bool got = m.try_lock_for(cxx14::chrono::milliseconds(30));
    long ms = (long)cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                  cxx14::chrono::steady_clock::now() - t0).count();
    CHECK(!got);
    CHECKMSG(ms >= 25, "try_lock_for 提前返回（可能把 spurious 当作超时）");
    t.join();
    CHECK(done == 1);
    std::printf("D: try_lock_for 超时 30ms 实测 %ld ms got=%d\n", ms, (int)got);
  }

  // --- E. timed_mutex 过去时间点：try_lock_until 立即 false ---
  {
    cxx14::timed_mutex m;
    m.lock();
    bool got = true;
    TryPast tp = { &m, &got };
    cxx14::thread t(tp);
    t.join();
    m.unlock();
    CHECK(!got);
    std::printf("E: try_lock_until(now) 立即失败 OK\n");
  }

  // --- F. shared_timed_mutex：读写互斥 + 读读并发 ---
  {
    cxx14::shared_timed_mutex m;
    long reads = 0;
    long writes = 0;
    RwReader r1b = { &m, &reads, 50000 }, r2b = { &m, &reads, 50000 },
             r3b = { &m, &reads, 50000 };
    RwWriter w1b = { &m, &writes, 20000 }, w2b = { &m, &writes, 20000 };
    cxx14::thread r1(r1b), r2(r2b), r3(r3b);
    cxx14::thread w1(w1b), w2(w2b);
    r1.join(); r2.join(); r3.join(); w1.join(); w2.join();
    CHECK(reads == 150000);
    CHECK(writes == 40000);
    std::printf("F: shared_timed_mutex 读 15e4/写 4e4 OK\n");
  }

  // --- G. shared_timed_mutex 超时接口：写锁被持有，读/写 try_lock_for 超时 ---
  {
    cxx14::shared_timed_mutex m;
    cxx14::mutex gate;
    cxx14::condition_variable cv;
    bool locked = false;
    int done = 0;
    RwWriteHolder h = { &m, 120, &done, &gate, &cv, &locked };
    cxx14::thread ht(h);
    {
      cxx14::unique_lock<cxx14::mutex> lk(gate);
      LockedPred pred = { &locked };
      cv.wait(lk, pred);
    }
    cxx14::chrono::steady_clock::time_point t0 =
        cxx14::chrono::steady_clock::now();
    bool w = m.try_lock_for(cxx14::chrono::milliseconds(20));
    bool r = m.try_lock_shared_for(cxx14::chrono::milliseconds(20));
    long ms = (long)cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                  cxx14::chrono::steady_clock::now() - t0).count();
    if (w) m.unlock();
    if (r) m.unlock_shared();
    ht.join();
    CHECK(done == 1);
    CHECK(!w);
    CHECK(!r);
    CHECKMSG(ms >= 30, "shared_mutex 超时接口提前返回");
    std::printf("G: 写持锁下 try_lock_for/try_lock_shared_for 均超时（%ld ms）OK\n", ms);
  }

  // --- H. lock() 双 mutex 反向加锁：不得死锁（10 万次） ---
  {
    cxx14::mutex a, b;
    long pairs = 0;
    LockPair lp = { &a, &b, &pairs, 50000 };
    ReverseLockPair rp = { &a, &b, &pairs, 50000 };
    cxx14::thread t1(lp), t2(rp);
    t1.join(); t2.join();
    CHECK(pairs == 100000);
    std::printf("H: 双向 lock() 10 万次无死锁，pairs=%ld\n", pairs);
  }

  // --- I. call_once：并发恰好一次；抛异常可重试 ---
  {
    cxx14::once_flag once;
    long calls = 0;
    long executed = 0;
    int fail_first = 1;
    OnceBody body = { &calls, &executed, &fail_first };
    OnceCaller c = { &once, &body, 1000 };
    cxx14::thread t1(c), t2(c), t3(c), t4(c), t5(c), t6(c);
    t1.join(); t2.join(); t3.join(); t4.join(); t5.join(); t6.join();
    CHECK(executed == 1);
    CHECKMSG(calls >= 2, "call_once 抛异常后未重试");
    std::printf("I: call_once 异常重试 calls=%ld executed=%ld\n", calls, executed);
  }

  // --- J. unique_lock 语义：owns_lock/defer/release/swap ---
  {
    cxx14::mutex m;
    cxx14::unique_lock<cxx14::mutex> lk(m, cxx14::defer_lock);
    CHECK(!lk.owns_lock());
    lk.lock();
    CHECK(lk.owns_lock());
    cxx14::mutex *released = lk.release();
    CHECK(!lk.owns_lock());
    CHECK(released == &m);
    m.unlock();

    cxx14::unique_lock<cxx14::mutex> lk2(m, cxx14::try_to_lock);
    CHECK(lk2.owns_lock());
    cxx14::unique_lock<cxx14::mutex> lk3(cxx14::move(lk2));
    CHECK(!lk2.owns_lock());
    CHECK(lk3.owns_lock());
    lk3.unlock();
    CHECK(!lk3.owns_lock());
    std::printf("J: unique_lock 语义 OK\n");
  }

  // --- K. condition_variable_any 用自定义 Lockable ---
  {
    cxx14::mutex m;
    cxx14::condition_variable_any cv;
    bool ready = false;
    CvNotifier n = { &m, &cv, &ready };
    cxx14::thread t(n);
    {
      cxx14::unique_lock<cxx14::mutex> lk(m);
      ReadyPred pred = { &ready };
      cv.wait(lk, pred);
      CHECK(lk.owns_lock());
      CHECK(ready);
    }
    t.join();
    std::printf("K: condition_variable_any OK\n");
  }

  return hunt_summary("p4_sync");
}
