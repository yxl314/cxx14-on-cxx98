// P5 狩猎探针：32 位对齐 / 64 位原子性 / notify_all_at_thread_exit / cv 超时时钟分支。
#include "check.h"
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cstddef>

namespace
{

typedef cxx14::chrono::nanoseconds::rep int64_rep;

struct Inc64
{
  typedef void result_type;
  cxx14::atomic<int64_rep> *v;
  int n;
  void operator()() const
  {
    for (int i = 0; i < n; ++i)
      (*v)++;
  }
};

struct AtExitThread
{
  typedef void result_type;
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  int *ready;
  int sleep_ms;
  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    *ready = 1;
    cxx14::notify_all_at_thread_exit(*cv, cxx14::move(lk));
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(sleep_ms));
  }
};

struct TryIt
{
  typedef void result_type;
  cxx14::mutex *m;
  bool *got;
  void operator()() const
  {
    *got = m->try_lock();
    if (*got) m->unlock();
  }
};

struct ReadyPred
{
  int *ready;
  bool operator()() const { return *ready != 0; }
};

} // namespace

int main()
{
#if defined(__SIZEOF_POINTER__)
  std::printf("arch: pointer=%d bytes, long=%d bytes\n",
              (int)__SIZEOF_POINTER__, (int)sizeof(long));
#endif
  CHECK(sizeof(void *) == (sizeof(long) == 4 ? 4u : 8u));

  // --- A. 同步原语的布局/对齐：offsetof 必须满足原生类型对齐 ---
  {
    struct Layout
    {
      char pad;
      cxx14::mutex m;
      cxx14::condition_variable cv;
      cxx14::recursive_mutex rm;
      cxx14::timed_mutex tm;
      cxx14::shared_timed_mutex sm;
      char tail;
    };
    std::printf("A: offsetof mutex=%d cv=%d rmutex=%d tmutex=%d smutex=%d sizeof=%d\n",
                (int)offsetof(Layout, m), (int)offsetof(Layout, cv),
                (int)offsetof(Layout, rm), (int)offsetof(Layout, tm),
                (int)offsetof(Layout, sm), (int)sizeof(Layout));
    CHECK(offsetof(Layout, m) >= 4);
    CHECK(offsetof(Layout, cv) >= 4);
    CHECK(offsetof(Layout, sm) >= 4);
  }

  // --- B. 64 位原子计数：4 线程 × 25 万 = 1e6（-m32 下验证 8 字节原子性）---
  {
    cxx14::atomic<int64_rep> v(0);
    Inc64 inc = { &v, 250000 };
    cxx14::thread t1(inc), t2(inc), t3(inc), t4(inc);
    t1.join(); t2.join(); t3.join(); t4.join();
    int64_rep got = v.load();
    CHECK(got == 1000000);
    std::printf("B: atomic<int64> 1e6 计数 = %ld, is_lock_free=%d\n",
                (long)got, (int)v.is_lock_free());
  }

  // --- C. notify_all_at_thread_exit：通知必须发生在“线程退出”时，而非调用时 ---
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    int ready = 0;
    AtExitThread body = { &m, &cv, &ready, 100 };
    cxx14::chrono::steady_clock::time_point t0 =
        cxx14::chrono::steady_clock::now();
    cxx14::thread t(body);
    {
      cxx14::unique_lock<cxx14::mutex> lk(m);
      ReadyPred pred = { &ready };
      cv.wait(lk, pred); // 只应在退出阶段被唤醒
    }
    long ms = (long)cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                  cxx14::chrono::steady_clock::now() - t0).count();
    t.join();
    // B 类语义：线程退出阶段通知（至少不早于 sleep 100ms 的大部分）
    CHECKMSG(ms >= 80, "notify_all_at_thread_exit 过早通知（应在退出阶段）");
    std::printf("C: notify_all_at_thread_exit 唤醒于 %ld ms（预期 >=80）OK\n", ms);
  }

  // --- D. notify_all_at_thread_exit 持有用户锁直到退出：期间他人 try_lock 必须失败 ---
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    int ready = 0;
    int done_try = 0;
    AtExitThread body = { &m, &cv, &ready, 150 };
    cxx14::thread t(body);
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(40));
    bool got = m.try_lock();
    if (got) m.unlock();
    CHECK(!got); // 锁由退出线程持有，通知前不得释放
    {
      cxx14::unique_lock<cxx14::mutex> lk(m);
      ReadyPred pred = { &ready };
      cv.wait(lk, pred);
    }
    t.join();
    CHECK(done_try == 0);
    std::printf("D: 退出线程持锁至退出阶段 try_lock=%d OK\n", (int)got);
  }

  // --- E. condition_variable 超时精度（无通知者）---
  {
    long total = 0;
    for (int i = 0; i < 5; ++i)
      {
        cxx14::mutex m;
        cxx14::condition_variable cv;
        cxx14::unique_lock<cxx14::mutex> lk(m);
        cxx14::chrono::steady_clock::time_point t0 =
            cxx14::chrono::steady_clock::now();
        cxx14::cv_status st = cv.wait_for(lk, cxx14::chrono::milliseconds(40));
        long ms = (long)cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                      cxx14::chrono::steady_clock::now() - t0).count();
        total += ms;
        CHECK(st == cxx14::cv_status::timeout);
      }
    CHECKMSG(total >= 190, "wait_for 提前超时");
    std::printf("E: 5×wait_for(40ms) 实测 %ld ms（预期 >=190）OK\n", total);
  }

  // --- F. 过去/零/负超时：立即返回 ---
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    cxx14::chrono::steady_clock::time_point t0 =
        cxx14::chrono::steady_clock::now();
    CHECK(cv.wait_until(lk, t0) == cxx14::cv_status::timeout);
    CHECK(cv.wait_for(lk, cxx14::chrono::milliseconds(0)) ==
          cxx14::cv_status::timeout);
    CHECK(cv.wait_for(lk, cxx14::chrono::milliseconds(-5)) ==
          cxx14::cv_status::timeout);
    long ms = (long)cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                  cxx14::chrono::steady_clock::now() - t0).count();
    CHECKMSG(ms < 100, "零/负超时未立即返回");
    std::printf("F: 过去/零/负超时立即返回 %ld ms OK\n", ms);
  }

  // --- G. system_clock / steady_clock wait_until 一致性 ---
  {
    cxx14::mutex m;
    cxx14::condition_variable cv;
    cxx14::unique_lock<cxx14::mutex> lk(m);
    cxx14::chrono::system_clock::time_point ts =
        cxx14::chrono::system_clock::now() + cxx14::chrono::milliseconds(30);
    CHECK(cv.wait_until(lk, ts) == cxx14::cv_status::timeout);
    cxx14::chrono::steady_clock::time_point tm =
        cxx14::chrono::steady_clock::now() + cxx14::chrono::milliseconds(30);
    CHECK(cv.wait_until(lk, tm) == cxx14::cv_status::timeout);
    std::printf("G: system_clock/steady_clock wait_until OK\n");
  }

  return hunt_summary("p5_platform");
}
