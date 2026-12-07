// =============================================================================
// hunt_extra.cpp —— cxx14::chrono 补充差分（转换构造/浮点 rep/取模/窄 rep 比较）
//
// 编译：g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror -Iinclude hunt_extra.cpp
// 退出码 = 失败数。
//
// 覆盖 hunt_diff.cpp 未覆盖的语义面：
//   1) duration 显式转换构造（含窄化：double→int、int→short、long long→int）；
//   2) duration_cast 的浮点 rep（float/double）与「浮点→整型」截断方向；
//   3) time_point 转换构造（不同 duration 之间的隐式/显式转换）；
//   4) duration 的 % 与 %=（整数 rep，含负值）；
//   5) duration/duration 与 duration % duration 的公共类型值；
//   6) 混合窄 rep（short/unsigned char/bool）的比较与算术值；
//   7) duration_cast 的「同周期不同 rep」路径（num==1,den==1）与「乘/除」路径。
// =============================================================================
#include <chrono>
#include <ratio>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include <cxx14/chrono/chrono.hpp>

namespace
{

unsigned long long g_seed = 0x243f6a8885a308d3ULL;
unsigned long long rnd64()
{
  g_seed = g_seed * 6364136223846793005ULL + 1442695040888963407ULL;
  return g_seed ^ (g_seed >> 31);
}
long long rnd_range(long long lo, long long hi)
{
  unsigned long long span = (unsigned long long)(hi - lo) + 1ULL;
  return lo + (long long)(rnd64() % span);
}

int g_fail = 0;
long long g_cmp = 0;

void eq(const char *what, long long got, long long expect)
{
  ++g_cmp;
  if (got != expect)
  {
    if (g_fail < 100)
      std::printf("FAIL %s got=%ld expect=%ld\n", what, (long)got, (long)expect);
    ++g_fail;
  }
}

void eqf(const char *what, double got, double expect)
{
  ++g_cmp;
  if (!(got == expect))
  {
    if (g_fail < 100)
      std::printf("FAIL %s got=%.17g expect=%.17g\n", what, got, expect);
    ++g_fail;
  }
}

/* ---------------- 1. duration 转换构造（标准可构造集合） ----------------
 * [time.duration.cons]：模板转换构造只对
 *   treat_as_floating_point<rep> 为真（目标浮点），或
 *   (ratio_divide<Period2, period>::den == 1 && !treat_as_floating_point<Rep2>)
 * 参与；其余（含 int→int 跨周期、double→int）必须走 duration_cast。
 * 这里只对**标准可构造**的实例做差分。 */
void check_convert_ctor()
{
  typedef cxx14::chrono::duration<int, cxx14::ratio<1, 1000> > C14_ms;
  typedef std::chrono::duration<int, std::ratio<1, 1000> > Std_ms;
  typedef cxx14::chrono::duration<int, cxx14::ratio<1, 1> > C14_s;
  typedef std::chrono::duration<int, std::ratio<1, 1> > Std_s;
  typedef cxx14::chrono::duration<double, cxx14::ratio<1, 1> > C14_ds;
  typedef std::chrono::duration<double, std::ratio<1, 1> > Std_ds;
  typedef cxx14::chrono::duration<double, cxx14::ratio<1, 1000> > C14_dms;
  typedef std::chrono::duration<double, std::ratio<1, 1000> > Std_dms;
  typedef cxx14::chrono::duration<short, cxx14::ratio<1, 1> > C14_shs;
  typedef std::chrono::duration<short, std::ratio<1, 1> > Std_shs;
  typedef cxx14::chrono::duration<long long, cxx14::ratio<1, 1> > C14_lls;
  typedef std::chrono::duration<long long, std::ratio<1, 1> > Std_lls;

  for (int i = 0; i < 5000; ++i)
  {
    long long v = rnd_range(-1000000, 1000000);
    /* 同周期不同整型 rep：int -> short / long long -> int */
    eq("ctor int s -> short s", (long long)C14_shs(C14_s((int)v)).count(),
       (long long)Std_shs(Std_s((int)v)).count());
    eq("ctor long long s -> int s",
       (long long)C14_s(C14_lls(v)).count(),
       (long long)Std_s(Std_lls(v)).count());
    /* 整型 -> 浮点 rep（treat_as_floating_point<rep> 为真 → 可构造） */
    eqf("ctor int s -> double s", (double)C14_ds(C14_s((int)v)).count(),
        (double)Std_ds(Std_s((int)v)).count());
    eqf("ctor int ms -> double ms",
        (double)C14_dms(C14_ms((int)v)).count(),
        (double)Std_dms(Std_ms((int)v)).count());
  }
}

/* ---------------- 2. 浮点 rep 的 duration_cast ---------------- */
void check_float_cast()
{
  typedef cxx14::chrono::duration<double, cxx14::ratio<1, 1> > C14_ds;
  typedef std::chrono::duration<double, std::ratio<1, 1> > Std_ds;
  typedef cxx14::chrono::duration<double, cxx14::ratio<1, 1000> > C14_dms;
  typedef std::chrono::duration<double, std::ratio<1, 1000> > Std_dms;
  typedef cxx14::chrono::duration<int, cxx14::ratio<1, 1> > C14_is;
  typedef std::chrono::duration<int, std::ratio<1, 1> > Std_is;
  typedef cxx14::chrono::duration<float, cxx14::ratio<1, 1000> > C14_fms;
  typedef std::chrono::duration<float, std::ratio<1, 1000> > Std_fms;

  for (int i = 0; i < 20000; ++i)
  {
    /* 小数值（|x|<=1e3），double 精确 → int 截断方向必须一致 */
    double x = (double)rnd_range(-1000000, 1000000) / 1000.0;
    eq("double s -> double ms",
       (long long)(C14_dms(C14_ds(x)).count() * 1.0),
       (long long)(Std_dms(Std_ds(x)).count() * 1.0));
    long long iv = rnd_range(-1000, 1000);
    eq("double ms -> int s (2)",
       (long long)cxx14::chrono::duration_cast<C14_is>(C14_dms(x)).count(),
       (long long)std::chrono::duration_cast<Std_is>(Std_dms(x)).count());
    /* float ms -> double s（float 精度：两侧同公式，值必须逐位一致） */
    float f = (float)((double)iv / 1000.0);
    eqf("float ms -> double s",
        (double)cxx14::chrono::duration_cast<C14_ds>(C14_fms(f)).count(),
        (double)std::chrono::duration_cast<Std_ds>(Std_fms(f)).count());
    /* 整型 -> 浮点 rep 的 cast */
    eqf("int s -> double ms",
        (double)cxx14::chrono::duration_cast<C14_dms>(C14_is((int)iv)).count(),
        (double)std::chrono::duration_cast<Std_dms>(Std_is((int)iv)).count());
  }
}

/* ---------------- 3. time_point 转换构造 ---------------- */
struct C14TestClock
{
  typedef cxx14::chrono::milliseconds duration;
  enum
  {
    is_steady = false
  };
};
struct StdTestClock
{
  typedef std::chrono::milliseconds duration;
  enum
  {
    is_steady = false
  };
};

void check_time_point_convert()
{
  typedef cxx14::chrono::time_point<C14TestClock, cxx14::chrono::milliseconds> C14_TPms;
  typedef cxx14::chrono::time_point<C14TestClock, cxx14::chrono::seconds> C14_TPs;
  typedef std::chrono::time_point<StdTestClock, std::chrono::milliseconds> Std_TPms;
  typedef std::chrono::time_point<StdTestClock, std::chrono::seconds> Std_TPs;
  for (int i = 0; i < 5000; ++i)
  {
    long long v = rnd_range(-1000000000LL, 1000000000LL);
    /* 秒 -> 毫秒（隐式转换：duration 可隐式转换） */
    C14_TPms c = C14_TPms(C14_TPs(cxx14::chrono::seconds(v)));
    Std_TPms s = Std_TPms(Std_TPs(std::chrono::seconds(v)));
    eq("time_point converting ctor",
       c.time_since_epoch().count(), s.time_since_epoch().count());
    /* 毫秒 -> 秒：duration 不可隐式转换（ratio_divide<1/1000,1>::den=1000），
     * time_point 转换构造不参与；标准路径是 time_point_cast（hunt_diff 覆盖）。 */
  }
}

/* ---------------- 4/5. duration % 与 / ---------------- */
template<typename R>
void check_mod_div()
{
  typedef cxx14::chrono::duration<R> C14;
  typedef std::chrono::duration<R> Std;
  for (int i = 0; i < 3000; ++i)
  {
    R a = (R)rnd_range(-1000, 1000);
    R b = (R)rnd_range(-1000, 1000);
    if (b == (R)0)
      continue;
    eq("duration % rep", (long long)(C14(a) % b).count(),
       (long long)(Std(a) % b).count());
    eq("duration / rep", (long long)(C14(a) / b).count(),
       (long long)(Std(a) / b).count());
    eq("duration % duration", (long long)(C14(a) % C14(b)).count(),
       (long long)(Std(a) % Std(b)).count());
    eq("duration / duration", (long long)(C14(a) / C14(b)),
       (long long)(Std(a) / Std(b)));
    C14 c = C14(a);
    Std s = Std(a);
    c %= b;
    s %= b;
    eq("duration %= rep", (long long)c.count(), (long long)s.count());
    c = C14(a);
    s = Std(a);
    c %= C14(b);
    s %= Std(b);
    eq("duration %= duration", (long long)c.count(), (long long)s.count());
    /* 跨 rep 的 % / /（short+int 公共类型 int） */
    eq("duration<int> % duration<short>",
       (long long)(cxx14::chrono::duration<int>((int)a)
                   % cxx14::chrono::duration<short>((short)b)).count(),
       (long long)(std::chrono::duration<int>((int)a)
                   % std::chrono::duration<short>((short)b)).count());
  }
}

/* ---------------- 7. 同周期不同 rep 的 cast ---------------- */
void check_same_period_rep()
{
  typedef cxx14::chrono::duration<long long> C14_ll;
  typedef std::chrono::duration<long long> Std_ll;
  typedef cxx14::chrono::duration<int> C14_i;
  typedef std::chrono::duration<int> Std_i;
  typedef cxx14::chrono::duration<short> C14_sh;
  typedef std::chrono::duration<short> Std_sh;
  for (int i = 0; i < 5000; ++i)
  {
    long long v = rnd_range(-1000000, 1000000);
    eq("cast ll->int same period",
       (long long)cxx14::chrono::duration_cast<C14_i>(C14_ll(v)).count(),
       (long long)std::chrono::duration_cast<Std_i>(Std_ll(v)).count());
    eq("cast int->short same period",
       (long long)cxx14::chrono::duration_cast<C14_sh>(C14_i((int)v)).count(),
       (long long)std::chrono::duration_cast<Std_sh>(Std_i((int)v)).count());
    eq("cast ll->short same period",
       (long long)cxx14::chrono::duration_cast<C14_sh>(C14_ll(v)).count(),
       (long long)std::chrono::duration_cast<Std_sh>(Std_ll(v)).count());
  }
}

/* ---------------- 6. 混合窄 rep 比较/算术 ---------------- */
void check_narrow_reps()
{
  for (int i = 0; i < 5000; ++i)
  {
    short a = (short)rnd_range(-300, 300);
    unsigned char b = (unsigned char)rnd_range(0, 255);
    cxx14::chrono::duration<short> ca(a);
    cxx14::chrono::duration<unsigned char> cb(b);
    std::chrono::duration<short> sa(a);
    std::chrono::duration<unsigned char> sb(b);
    eq("short+uchar value", (long long)(ca + cb).count(),
       (long long)(sa + sb).count());
    eq("short<uchar", ca < cb, sa < sb);
    eq("short==uchar", ca == cb, sa == sb);
    /* bool rep：true+true 的公共类型是 bool → 1+1 回绕成 0？标准：bool+bool 的
     * common_type<bool,bool> = bool，值 true+true = 2 转 bool = true。 */
    cxx14::chrono::duration<bool> cb1(true), cb2(true);
    std::chrono::duration<bool> sb1(true), sb2(true);
    eq("bool+bool value", (long long)(cb1 + cb2).count(),
       (long long)(sb1 + sb2).count());
    eq("bool+bool type size", (long long)sizeof(cb1 + cb2),
       (long long)sizeof(sb1 + sb2));
  }
}

} // namespace

int main()
{
  std::printf("hunt_extra (%s %s)\n", __DATE__, __TIME__);
  check_convert_ctor();
  check_float_cast();
  check_time_point_convert();
  check_mod_div<int>();
  check_mod_div<long long>();
  check_same_period_rep();
  check_narrow_reps();
  std::printf("comparisons=%ld failures=%d\n", (long)g_cmp, g_fail);
  return g_fail == 0 ? 0 : 1;
}
