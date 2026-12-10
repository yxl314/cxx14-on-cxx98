// tests/regression/concurrency/hunt_r2_d_02_test.cpp
//
// 回归：HUNT-R2-D-02 —— future/shared_future 的 wait_for / wait_until 传入极值
// 相对时长或极远绝对时刻时，内部「相对时长 → 绝对 CLOCK_REALTIME 纳秒」换算
// int64 溢出并回绕成负的绝对时刻，等待后端对无效时刻立即返回（EINVAL）却被
// 当成「值可能已变」，循环再无进展空转：有 setter 时烧满一个核，无 setter 时
// 永不返回（std 语义是正常阻塞，到期/就绪后返回）。
// 修复后相对量饱和并钳到后端安全上限，setter 设置后返回 ready；窗口内无
// setter 时线程阻塞在真实等待原语上（不占 CPU）。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。
// 判定不依赖精确耗时：状态断言为主；唯一的计时判据是「观察窗口内进程 CPU
// 时间 < 宽松上限（100ms / 200ms 窗口）」——缺陷实现的忙等必然接近占满窗口
// （~200ms），修复后趋近 0，阈值留 2 倍以上余量。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <ctime>

namespace
{

// 未来设置方：短暂让出，随后 set_value。
struct FutureSetter
{
  cxx14::promise<int> *p;

  void operator()() const
  {
    cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(100));
    p->set_value(42);
  }
};

// 在窗口内进入 wait_for 并报告返回值；进入标志在调用前设置。
struct FutureWaiter
{
  cxx14::future<int> *f;
  cxx14::mutex *gate;
  bool *entered;
  cxx14::future_status *status;

  void operator()() const
  {
    {
      cxx14::lock_guard<cxx14::mutex> guard(*gate);
      *entered = true;
    }
    *status = f->wait_for((cxx14::chrono::nanoseconds::max)());
  }
};

void wait_until_waiter_entered(cxx14::mutex &__gate, bool &__entered)
{
  cxx14::unique_lock<cxx14::mutex> lock(__gate);
  while (!__entered)
    {
      lock.unlock();
      cxx14::this_thread::yield();
      lock.lock();
    }
}

// 极值相对时长（换算到后端绝对时刻时越界）+ setter：设置后必须返回 ready。
struct HugeWaitForCase
{
  int kind;

  void operator()() const
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    FutureSetter setter = { &p };
    cxx14::thread t(setter);
    cxx14::future_status status = cxx14::future_status::timeout;
    if (kind == 0)
      status = f.wait_for((cxx14::chrono::nanoseconds::max)());
    else if (kind == 1)
      status = f.wait_for(cxx14::chrono::hours(3000000));
    else
      {
        const cxx14::chrono::nanoseconds huge(
            (cxx14::chrono::nanoseconds::max)().count() - 1000000000);
        status = f.wait_for(huge);
      }
    t.join();
    EXPECT_EQ(cxx14::future_status::ready, status);
  }
};

// 极远绝对时刻 + setter：设置后必须返回 ready。
struct HugeWaitUntilCase
{
  void operator()() const
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    FutureSetter setter = { &p };
    cxx14::thread t(setter);
    const cxx14::future_status status
        = f.wait_until(cxx14::chrono::steady_clock::time_point::max());
    t.join();
    EXPECT_EQ(cxx14::future_status::ready, status);
  }
};

} // namespace

// REGRESSION: HUNT-R2-D-02
// future::wait_for(极值相对时长) 在 setter 设置后返回 ready（修复前靠自旋等待，
// 有 setter 时状态正确但烧 CPU，无 setter 时永不返回）。
TEST(ConcurrencyRegression, HuntR2D02WaitForHugeDurationsReturnsReady)
{
  HugeWaitForCase case0 = { 0 };
  HugeWaitForCase case1 = { 1 };
  HugeWaitForCase case2 = { 2 };
  ASSERT_NO_FATAL_FAILURE(case0());
  ASSERT_NO_FATAL_FAILURE(case1());
  ASSERT_NO_FATAL_FAILURE(case2());
}

// REGRESSION: HUNT-R2-D-02
// future::wait_until(steady_clock::time_point::max()) 在 setter 设置后返回 ready。
TEST(ConcurrencyRegression, HuntR2D02WaitUntilSteadyMaxReturnsReady)
{
  HugeWaitUntilCase body;
  ASSERT_NO_FATAL_FAILURE(body());
}

// REGRESSION: HUNT-R2-D-02
// 无 setter 的观察窗口内，wait_for(极值相对时长) 必须阻塞在真实等待原语上，
// 不能占满 CPU 忙等（缺陷实现 ≈ 100% 一个核；修复后 ≈ 0）。
TEST(ConcurrencyRegression, HuntR2D02HugeWaitForDoesNotBusySpin)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::mutex gate;
  bool entered = false;
  cxx14::future_status status = cxx14::future_status::timeout;
  FutureWaiter body = { &f, &gate, &entered, &status };
  // 忙等检测依赖「std::clock() 是 CPU 时间」：POSIX 为真；Windows（MSVC/MinGW）
  // 的 clock() 返回 wall 时间，无法区分阻塞与忙等。先做一次「无忙线程的睡眠
  // 窗口」探测：CPU 时钟在睡眠期间几乎不前进，wall 时钟会前进 ≈睡眠时长。
  // 不可测时只做语义断言（不引入平台/编译器分支）；可测时保留宽松 CPU 上限
  // （窗口 200ms 的一半 = 100ms：忙等实现占满 ~200ms，正常阻塞≈0）。
  // 探测窗口 80ms：wall 时钟在该窗口前进 ≈ CLOCKS_PER_SEC*80/1000；
  // CPU 时钟（POSIX）在纯睡眠期间几乎不前进。判据取 wall 期望值的一半，
  // 避免「CLOCKS_PER_SEC 较小（Windows=1000）时 1/4 秒阈值过宽」误判。
  const long wall_ticks_80ms =
      static_cast<long>(CLOCKS_PER_SEC) * 80L / 1000L;
  const ::std::clock_t probe_begin = ::std::clock();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(80));
  const ::std::clock_t probe_end = ::std::clock();
  const bool clock_is_cpu =
      static_cast<long>(probe_end - probe_begin) < wall_ticks_80ms / 2;

  cxx14::thread t(body);
  wait_until_waiter_entered(gate, entered);
  ::std::clock_t cpu_begin = 0;
  ::std::clock_t cpu_end = 0;
  if (clock_is_cpu)
    {
      cpu_begin = ::std::clock();
    }
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(200));
  if (clock_is_cpu)
    {
      cpu_end = ::std::clock();
    }
  p.set_value(42);
  t.join();
  EXPECT_EQ(cxx14::future_status::ready, status);
  if (clock_is_cpu)
    {
      EXPECT_LT(static_cast<long>(cpu_end - cpu_begin),
                static_cast<long>(CLOCKS_PER_SEC / 10));
    }
}

// REGRESSION: HUNT-R2-D-02
// 边界另一侧：已过去的绝对时刻（含 time_point::min()）与负相对时长仍立即
// 返回 timeout；已就绪的 future 对极值相对时长走快速路径返回 ready。
TEST(ConcurrencyRegression, HuntR2D02PastDeadlinesAndReadyFastPath)
{
  // ① 已过去/极小的绝对时刻：必须立即 timeout。setter 在 100ms 后才设置，
  //    修复前把 time_point::min() 与 now 相减溢出成「很远的未来」的实现会一直
  //    等到这次 set 后返回 ready，断言据此失败（不靠挂死判缺陷）。
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    FutureSetter setter = { &p };
    cxx14::thread t(setter);
    EXPECT_EQ(cxx14::future_status::timeout,
              f.wait_until(cxx14::chrono::steady_clock::now()
                           - cxx14::chrono::seconds(1)));
    EXPECT_EQ(cxx14::future_status::timeout,
              f.wait_until(cxx14::chrono::steady_clock::time_point::min()));
    EXPECT_EQ(cxx14::future_status::timeout,
              f.wait_for(cxx14::chrono::nanoseconds(-5)));
    t.join();
  }
  // ② 已就绪：极值相对时长不应进入等待路径，直接 ready。
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    p.set_value(7);
    EXPECT_EQ(cxx14::future_status::ready,
              f.wait_for((cxx14::chrono::nanoseconds::max)()));
    EXPECT_EQ(cxx14::future_status::ready,
              f.wait_for(cxx14::chrono::hours(3000000)));
  }
}
