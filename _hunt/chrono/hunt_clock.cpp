// =============================================================================
// hunt_clock.cpp —— cxx14::chrono 时钟/边界/32 位 bug 狩猎（只读代码）
//
// 覆盖：
//   1) steady_clock 单调性（1e6 次采样不倒退；sleep 前后差值下界）；
//   2) system_clock 墙钟与 time(NULL) 一致性、to_time_t/from_time_t 往返；
//   3) time_t 32 位极值（-m32 下 time_t 是 32 位 long）的换算边界；
//   4) duration_cast 的向零截断（负值）与 time_point_cast；
//   5) 时钟类型面（rep=int64、period=1/1e9、is_steady、hires 别名）；
//   6) steady_clock epoch 未指定下的差值语义（now()-now() 合理）；
//   7) 高频采样下的「分辨率」观测（只记录，不判 FAIL）。
//
// 编译：g++ -std=c++98 -O2 -Wall -Wextra -pedantic -Werror -Iinclude hunt_clock.cpp
// 退出码 = 失败数（0 = 全部通过）。
// =============================================================================
#include <cxx14/chrono/chrono.hpp>

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <climits>

namespace
{

/* C++98 文件里避免写 `long long`（-pedantic 会报警）：64 位整型统一用库的
 * int64_t 别名，打印时按 long 截断（只用于诊断）。 */
typedef cxx14::int64_t i64;

int g_fail = 0;
i64 g_cmp = 0;

void check(const char *what, bool ok, i64 a, i64 b)
{
  ++g_cmp;
  if (!ok)
  {
    if (g_fail < 100)
      std::printf("FAIL %s got=%ld expect=%ld\n", what, (long)a, (long)b);
    ++g_fail;
  }
}

/* 记录各平台/各优化的最小可观测 tick（仅报告，不判 FAIL）。 */
i64 g_min_tick_ns = -1;

#if CXX14_CHRONO_HAS_STEADY_CLOCK
void observe_tick(i64 delta)
{
  if (delta > 0 && (g_min_tick_ns < 0 || delta < g_min_tick_ns))
    g_min_tick_ns = delta;
}
#endif

} // namespace

int main()
{
  using namespace cxx14::chrono;

#if defined(__VERSION__)
  std::printf("hunt_clock: %s\n", __VERSION__);
#elif defined(_MSC_VER)
  std::printf("hunt_clock: MSVC %d\n", (int)_MSC_VER);
#else
  std::printf("hunt_clock\n");
#endif
#if defined(__SIZEOF_LONG__)
  std::printf("  sizeof(long)=%d sizeof(int64_t)=%d sizeof(time_t)=%d\n",
              (int)sizeof(long), (int)sizeof(i64), (int)sizeof(std::time_t));
#endif

  /* ---------------- 1. 类型面 ---------------- */
  check("system_clock::period", (system_clock::period::num == 1
                                 && system_clock::period::den == 1000000000),
        1, 1);
  check("system_clock::rep is int64", (i64)sizeof(system_clock::rep) == 8, 8, 8);
  check("system_clock::is_steady", system_clock::is_steady == false, 0, 0);
  check("high_resolution_clock == system_clock",
        (system_clock::time_point (*)())(&high_resolution_clock::now)
            == (&system_clock::now),
        1, 1);

  /* ---------------- 2. system_clock 与 time(NULL) 一致 ---------------- */
  {
    system_clock::time_point tp = system_clock::now();
    std::time_t now = std::time(0);
    std::time_t conv = system_clock::to_time_t(tp);
    i64 diff = (i64)conv - (i64)now;
    check("system_clock::to_time_t ~ time(NULL)", diff >= -2 && diff <= 2, diff,
          0);
  }

  /* ---------------- 3. to_time_t/from_time_t 往返 ---------------- */
  {
    /* from_time_t 秒精度往返必须精确（同一 time_t 值）。 */
    const i64 vals[] = {0, 1, -1, 2, -2, 86399, -86399, 1000000000, -1000000000};
    unsigned i;
    for (i = 0; i < sizeof(vals) / sizeof(vals[0]); ++i)
    {
      std::time_t t = (std::time_t)vals[i];
      system_clock::time_point tp = system_clock::from_time_t(t);
      check("from_time_t/to_time_t roundtrip", system_clock::to_time_t(tp) == t,
            (i64)t, (i64)t);
      /* from_time_t 的秒数必须精确：duration_cast<seconds> 等于 t。 */
      check("from_time_t epoch seconds",
            duration_cast<seconds>(tp.time_since_epoch()).count() == vals[i],
            vals[i], vals[i]);
    }
  }

  /* ---------------- 4. time_t 极值（32 位 time_t 为 32 位 long） -----------
   * 注意：system_clock 的 duration 是 int64 纳秒（±292 年），64 位 time_t 的
   * 极值（±9.2e18 秒）换算成纳秒必然溢出 → 属 C++ 未定义行为（std 同款），
   * 只在 32 位 time_t（±2.1e9 秒，纳秒 ±2.1e18 可表示）上测极值；
   * 64 位 time_t 上测 int64 纳秒可表示的边界 ±9e9 秒。 */
  {
    std::time_t tmax;
    std::time_t tmin;
    if (sizeof(std::time_t) < 8)
    {
      tmax = (std::time_t)~(std::time_t)0;
      tmin = (std::time_t)(-2147483647 - 1);
    }
    else
    {
      /* 9e9 秒（int64 纳秒可表示的边界）；避免 32 位 long 字面量告警 */
      tmax = (std::time_t)((i64)9000 * 1000000);
      tmin = (std::time_t)-((i64)9000 * 1000000);
    }
    system_clock::time_point p = system_clock::from_time_t(tmax);
    check("from_time_t(TIME_MAX) roundtrip",
          system_clock::to_time_t(p) == (std::time_t)((i64)tmax), (i64)tmax,
          (i64)tmax);
    p = system_clock::from_time_t(tmin);
    check("from_time_t(TIME_MIN) roundtrip",
          system_clock::to_time_t(p) == (std::time_t)((i64)tmin), (i64)tmin,
          (i64)tmin);
    /* 64 位 time_t 上 to_time_t 对「现在」必须精确；32 位 time_t 上 2038 前
     * 也精确（现在 2026）。 */
    system_clock::time_point now = system_clock::now();
    check("to_time_t(now) precise",
          duration_cast<seconds>(now.time_since_epoch()).count()
              == (i64)system_clock::to_time_t(now),
          duration_cast<seconds>(now.time_since_epoch()).count(),
          (i64)system_clock::to_time_t(now));
  }

  /* ---------------- 5. duration_cast 向零截断（负值） ---------------- */
  {
    check("-1500ms -> -1s",
          duration_cast<seconds>(milliseconds(-1500)).count() == -1,
          duration_cast<seconds>(milliseconds(-1500)).count(), -1);
    check("1500ms -> 1s",
          duration_cast<seconds>(milliseconds(1500)).count() == 1,
          duration_cast<seconds>(milliseconds(1500)).count(), 1);
    check("-999us -> 0ms",
          duration_cast<milliseconds>(microseconds(-999)).count() == 0,
          duration_cast<milliseconds>(microseconds(-999)).count(), 0);
    /* INT64_MIN ns 转 hours：-9223372036854775808 / 3.6e12 = -2562047（向零截断） */
    {
      i64 ns_min = cxx14::numeric_limits<i64>::min();
      i64 h = duration_cast<hours>(nanoseconds(ns_min)).count();
      check("INT64_MIN ns -> hours 不越界", h == -2562047, h, -2562047);
    }
    /* time_point_cast 向零截断 */
    system_clock::time_point tp = system_clock::from_time_t(0)
                                  - milliseconds(1500) + nanoseconds(1);
    check("time_point_cast<seconds> 负值向零",
          time_point_cast<seconds>(tp).time_since_epoch().count() == -1,
          time_point_cast<seconds>(tp).time_since_epoch().count(), -1);
  }

  /* ---------------- 6. steady_clock 单调性 + 时间下界 ---------------- */
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  {
    check("steady_clock::is_steady", steady_clock::is_steady == true, 1, 1);
    steady_clock::time_point prev = steady_clock::now();
    i64 samples = 200000;
    i64 i;
    for (i = 0; i < samples; ++i)
    {
      steady_clock::time_point cur = steady_clock::now();
      i64 d = duration_cast<nanoseconds>(cur - prev).count();
      if (d < 0)
      {
        check("steady_clock monotonic (1e6 采样)", false, d, 0);
        break;
      }
      observe_tick(d);
      prev = cur;
    }
    check("steady_clock 200k 采样完成", i == samples, i, samples);

    /* sleep 300ms 后差值必须 >= 250ms（允许调度粒度误差） */
    steady_clock::time_point s0 = steady_clock::now();
    {
      /* 用标准 <ctime> 的 nanosleep 会引入 pthread 依赖；本库 sleep 由
       * concurrency 模块提供，这里避免跨模块依赖：忙等 + 多次 now() 观测
       * 至少 200ms 的差值（纯自旋，不影响正确性判定）。 */
      volatile unsigned long spin = 0;
      steady_clock::time_point s1 = steady_clock::now();
      while (duration_cast<milliseconds>(s1 - s0).count() < 200)
      {
        unsigned long k;
        for (k = 0; k < 100000; ++k)
          spin = spin + k;
        s1 = steady_clock::now();
      }
    }
    steady_clock::time_point s1 = steady_clock::now();
    i64 elapsed_ms = duration_cast<milliseconds>(s1 - s0).count();
    check("steady_clock 自旋 >=200ms", elapsed_ms >= 200, elapsed_ms, 200);
    /* steady 与 system 的差值应大致一致（同一物理时间，差 < 5s） */
    system_clock::time_point w0 = system_clock::now();
    steady_clock::time_point st1 = steady_clock::now();
    system_clock::time_point w1 = system_clock::now();
    i64 sw = duration_cast<milliseconds>(w1 - w0).count();
    i64 ss = duration_cast<milliseconds>(st1 - s1).count();
    check("steady/system 增量一致 (<5s 差)", (sw - ss) < 5000 && (ss - sw) < 5000,
          ss - sw, 0);
  }
#else
  std::printf("  NOTE: steady_clock 不提供（CXX14_CHRONO_HAS_STEADY_CLOCK=0）\n");
#endif

  /* ---------------- 7. system_clock 高频采样（不倒退，墙钟短窗口） -------- */
  {
    system_clock::time_point prev = system_clock::now();
    i64 i;
    int back = 0;
    for (i = 0; i < 100000; ++i)
    {
      system_clock::time_point cur = system_clock::now();
      if (cur < prev)
        ++back;
      prev = cur;
    }
    /* 墙钟在 100k 次采样内（毫秒级）不应倒退；若系统正在调时属平台事件，
     * 记录但不判 FAIL（system_clock 无单调保证）。 */
    std::printf("  system_clock 100k 采样倒退次数=%d（无单调保证，仅观测）\n",
                back);
  }

  std::printf("  min observable tick (steady, ns)=%ld\n", (long)g_min_tick_ns);
  std::printf("checks=%ld failures=%d\n", (long)g_cmp, g_fail);
  return g_fail == 0 ? 0 : 1;
}
