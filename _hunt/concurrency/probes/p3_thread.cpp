// P3 狩猎探针：thread joinable/join/detach/move/id/sleep 语义。
#include "check.h"
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/error/error.hpp>

namespace
{

struct Noop
{
  typedef void result_type;
  int *flag;
  explicit Noop(int *f = 0) : flag(f) { }
  void operator()() const
  {
    volatile int i = 0;
    for (; i < 100000; ++i) { }
    if (flag) *flag = 1;
  }
};

struct Sleeper
{
  typedef void result_type;
  int ms;
  explicit Sleeper(int m) : ms(m) { }
  void operator()() const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(ms));
  }
};

struct SelfJoiner
{
  typedef void result_type;
  cxx14::mutex *gate;
  cxx14::condition_variable *cv;
  bool *ready;
  cxx14::thread **slot;
  bool *caught_deadlock;
  bool *done;
  void operator()() const
  {
    cxx14::thread *self = 0;
    {
      cxx14::unique_lock<cxx14::mutex> lk(*gate);
      while (!*ready) cv->wait(lk);
      self = *slot;
    } // 与主线程的构造完成建立 happens-before
    try
      { self->join(); }
    catch (const cxx14::system_error &e)
      {
        *caught_deadlock =
            (e.code() == cxx14::errc::resource_deadlock_would_occur);
      }
    {
      cxx14::lock_guard<cxx14::mutex> g(*gate);
      *done = true;
    }
    cv->notify_all();
  }
};

struct DonePred
{
  bool *done;
  bool operator()() const { return *done; }
};

struct GetId
{
  typedef void result_type;
  cxx14::thread::id *out;
  explicit GetId(cxx14::thread::id *o) : out(o) { }
  void operator()() const { *out = cxx14::this_thread::get_id(); }
};

struct IdCheck
{
  typedef void result_type;
  cxx14::thread::id *id;
  bool *same;
  IdCheck(cxx14::thread::id *i, bool *s) : id(i), same(s) { }
  void operator()() const { *same = (cxx14::this_thread::get_id() == *id); }
};

} // namespace

int main()
{
  // --- A. joinable / join / 二次 join ---
  {
    cxx14::thread t(Noop(static_cast<int *>(0)));
    CHECK(t.joinable());
    t.join();
    CHECK(!t.joinable());
    bool threw = false;
    try
      { t.join(); }
    catch (const cxx14::system_error &)
      { threw = true; }
    CHECK(threw);
    std::printf("A: join/二次 join OK\n");
  }

  // --- B. detach 后 joinable=false，二次 detach 抛 system_error ---
  {
    cxx14::thread t(Sleeper(10));
    CHECK(t.joinable());
    t.detach();
    CHECK(!t.joinable());
    bool threw = false;
    try
      { t.detach(); }
    catch (const cxx14::system_error &)
      { threw = true; }
    CHECK(threw);
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(30));
    std::printf("B: detach OK\n");
  }

  // --- C. tag 移动构造/赋值：源非 joinable，目标接管 ---
  {
    cxx14::thread a(Sleeper(5));
    cxx14::thread b(cxx14::move(a));
    CHECK(!a.joinable());
    CHECK(b.joinable());
    b.join();

    cxx14::thread c(Sleeper(5));
    cxx14::thread d;
    d = cxx14::move(c);
    CHECK(!c.joinable());
    CHECK(d.joinable());
    d.join();
    std::printf("C: move 语义 OK\n");
  }

  // --- D. 自 join：必须抛 resource_deadlock_would_occur（构造完成后才让线程取对象）---
  // TSan（GCC 15 libtsan）对 pthread_join(self) 的拦截器有内部断言限制，TSan 构建跳过。
#ifndef CXX14_HUNT_TSAN
  {
    bool caught = false;
    cxx14::mutex gate;
    cxx14::condition_variable cv;
    bool ready = false;
    bool done = false;
    cxx14::thread *slot = 0;
    SelfJoiner body = { &gate, &cv, &ready, &slot, &caught, &done };
    cxx14::thread *t = new cxx14::thread(body);
    {
      cxx14::lock_guard<cxx14::mutex> g(gate);
      slot = t;
      ready = true;
    }
    cv.notify_all();
    {
      cxx14::unique_lock<cxx14::mutex> lk(gate);
      DonePred pred = { &done };
      cv.wait(lk, pred);
    }
    t->join();
    delete t;
    CHECK(caught);
    std::printf("D: 自 join 抛 deadlock=%d\n", (int)caught);
  }
#endif

  // --- E. this_thread::get_id == 所属 thread::id ---
  {
    cxx14::thread::id inside;
    GetId gid(&inside);
    cxx14::thread t2(gid);
    cxx14::thread::id outside = t2.get_id();
    t2.join();
    CHECK(inside == outside);
    CHECK(t2.get_id() == cxx14::thread::id());
    std::printf("E: get_id inside==outside OK\n");
  }

  // --- F. sleep_for 精度 / yield / hardware_concurrency ---
  {
    long ms = 0;
    for (int i = 0; i < 10; ++i)
      {
        cxx14::chrono::steady_clock::time_point t0 =
            cxx14::chrono::steady_clock::now();
        cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(5));
        ms += (long)cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
                  cxx14::chrono::steady_clock::now() - t0)
                  .count();
      }
    CHECKMSG(ms >= 45 && ms <= 500, "sleep_for 精度异常");
    cxx14::this_thread::yield();
    CHECK(cxx14::thread::hardware_concurrency() >= 1);
    std::printf("F: 10×sleep_for(5ms) 实测 %ld ms, hw=%u\n", ms,
                (unsigned)cxx14::thread::hardware_concurrency());
  }

  // --- G. 64 个同时存活线程的 id 唯一性（join 后 id 可被 OS 复用，属标准允许）---
  {
    const int kN = 64;
    cxx14::thread::id ids[kN];
    int bad = 0;
    cxx14::thread *threads[kN];
    for (int i = 0; i < kN; ++i)
      {
        threads[i] = new cxx14::thread(Sleeper(20));
        ids[i] = threads[i]->get_id();
      }
    for (int i = 0; i < kN; ++i)
      for (int j = i + 1; j < kN; ++j)
        if (ids[i] == ids[j]) ++bad;
    for (int i = 0; i < kN; ++i)
      { threads[i]->join(); delete threads[i]; }
    CHECK(bad == 0);
    std::printf("G: %d 个同时存活线程 id 重复对数=%d\n", kN, bad);
  }

  return hunt_summary("p3_thread");
}
