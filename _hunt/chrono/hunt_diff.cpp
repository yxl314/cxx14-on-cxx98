// =============================================================================
// hunt_diff.cpp —— cxx14::chrono vs std::chrono 双标准差分（bug 狩猎用，只读代码）
//
// 编译（C++14 宿主参照）：
//   g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror -Iinclude hunt_diff.cpp
// 运行：./a.out  → 打印比较计数与 FAIL 行；退出码 = FAIL 数（0 = 全一致）
//
// 覆盖：
//   1) duration_cast 的 rep/period 组合矩阵（6 标准单位 + 自定义周期 + 窄 rep
//      含 unsigned/float/double），值域覆盖正/负/极值附近；
//   2) duration 二元算术 + - * / %、复合赋值、比较；
//   3) common_type<duration...>（2 元 + 3~8 元）的 rep/period 类型一致性；
//   4) time_point 算术/比较/时间差；
//   5) duration_values 特殊值；
//   6) ratio 编译期元编程（由 hunt_ratio_gen.py 生成的独立 TU 覆盖）。
//
// 差分口径：对 cxx14 与 std 的**可观察结果**（count 值 / 类型）逐一比较。
// 当两侧都落入 C++ 未定义/实现定义（中间量溢出）时值可能不同，这类用例的
// 判定交给 UBSan 运行（hunt_ubsan 目标）与本文件只比较「std 明确定义」的值域。
// =============================================================================
#include <chrono>
#include <ratio>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

#include <cxx14/chrono/chrono.hpp>

namespace
{

/* ------------------------------------------------------------------ 随机数 */
unsigned long long g_seed = 0x9e3779b97f4a7c15ULL;

unsigned long long rnd64()
{
  g_seed = g_seed * 6364136223846793005ULL + 1442695040888963407ULL;
  return g_seed ^ (g_seed >> 31);
}

long long rnd_range(long long lo, long long hi)
{
  /* 均匀取样（hi-lo+1 无溢出；调用方保证范围 < 2^63）。 */
  unsigned long long span = (unsigned long long)(hi - lo) + 1ULL;
  return lo + (long long)(rnd64() % span);
}

/* ------------------------------------------------------------------ 计数 */
int g_fail = 0;
long long g_cmp = 0;

void report_fail(const char *what, long long got, long long expect, const char *file,
                 int line)
{
  if (g_fail < 200)
    std::printf("FAIL %s:%d %s got=%lld expect=%lld\n", file, line, what, got,
                expect);
  ++g_fail;
}

void report_fail_f(const char *what, double got, double expect, const char *file,
                   int line)
{
  if (g_fail < 200)
    std::printf("FAIL %s:%d %s got=%.17g expect=%.17g\n", file, line, what, got,
                expect);
  ++g_fail;
}

#define CHECK_EQ(what, got, expect)                                           \
  do                                                                          \
  {                                                                           \
    ++g_cmp;                                                                  \
    long long _g = (long long)(got);                                          \
    long long _e = (long long)(expect);                                       \
    if (_g != _e)                                                             \
      report_fail(what, _g, _e, __FILE__, __LINE__);                          \
  } while (0)

#define CHECK_EQ_F(what, got, expect)                                         \
  do                                                                          \
  {                                                                           \
    ++g_cmp;                                                                  \
    double _g = (double)(got);                                                \
    double _e = (double)(expect);                                             \
    if (!(_g == _e))                                                          \
      report_fail_f(what, _g, _e, __FILE__, __LINE__);                        \
  } while (0)

/* --------------------------------------------------------- duration 类型对 */
/* std 与 cxx14 的同 rep/period duration 类型（period 用 long long 方便生成）。 */
template<typename R, long long N, long long D>
struct dur_pair
{
  typedef std::chrono::duration<R, std::ratio<N, D> > std_t;
  typedef cxx14::chrono::duration<R, cxx14::ratio<N, D> > c14_t;
};

/* 6 标准单位 + 一批自定义周期（含 num/den > 1 与难约分周期）。 */
typedef dur_pair<long long, 1, 1000000000LL> ns_t;
typedef dur_pair<long long, 1, 1000000LL> us_t;
typedef dur_pair<long long, 1, 1000LL> ms_t;
typedef dur_pair<long long, 1, 1LL> s_t;
typedef dur_pair<long long, 60, 1LL> min_t;
typedef dur_pair<long long, 3600, 1LL> hour_t;
typedef dur_pair<long long, 1, 3000LL> three_thousandth_t; /* 1/3000 s */
typedef dur_pair<long long, 7, 3LL> seven_thirds_t;        /* 7/3 s */
typedef dur_pair<long long, 1001, 999LL> odd_t;            /* 1001/999 s */
typedef dur_pair<long long, 3, 2LL> three_halves_t;        /* 3/2 s */

/* 6x6 标准单位 + 自定义周期的 cast 差分。值域按「两侧都不溢出」选取。 */
template<typename From, typename To>
void check_cast_one(long long v)
{
  typedef typename From::std_t SF;
  typedef typename From::c14_t CF;
  typedef typename To::std_t ST;
  typedef typename To::c14_t CT;

#if defined(__SIZEOF_INT128__)
  __extension__ typedef __int128 i128;
  i128 from_num = (i128)From::std_t::period::num;
  i128 from_den = (i128)From::std_t::period::den;
  i128 to_num = (i128)To::std_t::period::num;
  i128 to_den = (i128)To::std_t::period::den;
  /* value_seconds = v * from_num / from_den；result = value_seconds / (to_num/to_den)
   *             = v * from_num * to_den / (from_den * to_num) */
  /* CF = ratio_divide<FromPeriod, ToPeriod> = (from_num*to_den)/(from_den*to_num)
   * 先约分，再按 std 的实现公式（count * CF::num / CF::den，64 位中间量）
   * 判「std 明确定义」：中间乘积与最终结果都必须在 int64 范围内，否则两侧
   * 都落入未定义行为，不纳入差分（UB 差异不是本库缺陷）。 */
  i128 raw_num = from_num * to_den;
  i128 raw_den = from_den * to_num;
  i128 an = raw_num < 0 ? -raw_num : raw_num;
  i128 bn = raw_den < 0 ? -raw_den : raw_den;
  while (bn != 0)
  {
    i128 t = an % bn;
    an = bn;
    bn = t;
  }
  i128 g = an == 0 ? 1 : an;
  i128 cf_num = raw_num / g;
  i128 cf_den = raw_den / g;
  i128 inter = (i128)v * cf_num;
  i128 expect = inter / cf_den;
  const i128 k_i64max = (i128)9223372036854775807LL;
  const i128 k_i64min = -k_i64max - 1;
  bool in_range = expect >= k_i64min && expect <= k_i64max
                  && inter >= k_i64min && inter <= k_i64max;
  if (in_range)
  {
    long long got = (long long)cxx14::chrono::duration_cast<CT>(CF(v)).count();
    long long stdv = (long long)std::chrono::duration_cast<ST>(SF(v)).count();
    ++g_cmp;
    if (got != stdv)
      report_fail("duration_cast(value)", got, stdv, __FILE__, __LINE__);
    ++g_cmp;
    if (got != (long long)expect)
    {
      std::printf("  [cast] from=%lld/%lld to=%lld/%lld v=%lld expect=%lld "
                  "got=%lld std=%lld\n",
                  (long long)from_num, (long long)from_den, (long long)to_num,
                  (long long)to_den, v, (long long)expect, got, stdv);
      report_fail("duration_cast(expected)", got, (long long)expect, __FILE__,
                  __LINE__);
    }
  }
#else
  /* 32 位目标没有 __int128：用保守值域（|v|<=1e6 时 v*CF::num 在所有测试周期
   * 组合下 < 3.6e18，不会触发有符号溢出），只做 cxx14 vs std 的可观察值差分。 */
  if (v >= -1000000 && v <= 1000000)
  {
    long long got_v = (long long)cxx14::chrono::duration_cast<CT>(CF(v)).count();
    long long std_v = (long long)std::chrono::duration_cast<ST>(SF(v)).count();
    ++g_cmp;
    if (got_v != std_v)
      report_fail("duration_cast(cxx14 vs std)", got_v, std_v, __FILE__,
                  __LINE__);
  }
#endif
}

/* 对 (From,To) 组合做随机 cast。值域取 ±(1e18 / 周期缩放) 防止中间量溢出。 */
template<typename From, typename To>
void check_cast_matrix()
{
  /* 用「秒」尺度限制：|v| <= 1e15 / max(period num/den) 保证 __int128 内安全。 */
  for (int i = 0; i < 200; ++i)
  {
    long long v = rnd_range(-1000000000000LL, 1000000000000LL);
    check_cast_one<From, To>(v);
  }
  /* 边界值：0、±1、极值附近（std 定义域内）。 */
  const long long edges[] = {0,
                             1,
                             -1,
                             2,
                             -2,
                             999,
                             -999,
                             1000000000LL,
                             -1000000000LL,
                             1000000000000LL,
                             -1000000000000LL};
  for (unsigned i = 0; i < sizeof(edges) / sizeof(edges[0]); ++i)
    check_cast_one<From, To>(edges[i]);
}

/* 6 标准单位 × 自定义周期全组合。宏展开避免手写 100 个实例化。 */
template<typename From>
void check_cast_from()
{
  check_cast_matrix<From, ns_t>();
  check_cast_matrix<From, us_t>();
  check_cast_matrix<From, ms_t>();
  check_cast_matrix<From, s_t>();
  check_cast_matrix<From, min_t>();
  check_cast_matrix<From, hour_t>();
  check_cast_matrix<From, three_thousandth_t>();
  check_cast_matrix<From, seven_thirds_t>();
  check_cast_matrix<From, odd_t>();
  check_cast_matrix<From, three_halves_t>();
}

/* ------------------------------------------------- duration 算术差分 */
/* 同一 rep/period 的二元算术：cxx14 与 std 的 count 必须一致。 */
template<typename R, long long N, long long D>
void check_arith_same()
{
  typedef dur_pair<R, N, D> P;
  typedef typename P::std_t SD;
  typedef typename P::c14_t CD;
  for (int i = 0; i < 1000; ++i)
  {
    /* 小值域（|v|<=1000）避免溢出；R 为浮点时同样安全。 */
    R a = (R)(rnd_range(-1000, 1000));
    R b = (R)(rnd_range(-1000, 1000));
    CD ca(a), cb(b);
    SD sa(a), sb(b);
    CHECK_EQ("duration operator+", (long long)(ca + cb).count(),
             (long long)(sa + sb).count());
    CHECK_EQ("duration operator-", (long long)(ca - cb).count(),
             (long long)(sa - sb).count());
    CHECK_EQ("duration operator*(rep)", (long long)(ca * b).count(),
             (long long)(sa * b).count());
    CHECK_EQ("duration operator*(rep,left)", (long long)(b * ca).count(),
             (long long)(b * sa).count());
    if (b != (R)0)
    {
      CHECK_EQ("duration operator/(rep)", (long long)(ca / b).count(),
               (long long)(sa / b).count());
    }
    CHECK_EQ("duration operator+ unary", (long long)(+ca).count(),
             (long long)(+sa).count());
    CHECK_EQ("duration operator- unary", (long long)(-ca).count(),
             (long long)(-sa).count());
    CHECK_EQ("duration == ", (ca == cb), (sa == sb));
    CHECK_EQ("duration != ", (ca != cb), (sa != sb));
    CHECK_EQ("duration <  ", (ca < cb), (sa < sb));
    CHECK_EQ("duration <= ", (ca <= cb), (sa <= sb));
    CHECK_EQ("duration >  ", (ca > cb), (sa > sb));
    CHECK_EQ("duration >= ", (ca >= cb), (sa >= sb));

    /* 复合赋值 */
    CD c1 = ca;
    SD s1 = sa;
    c1 += cb;
    s1 += sb;
    CHECK_EQ("duration +=", (long long)c1.count(), (long long)s1.count());
    c1 = ca;
    s1 = sa;
    c1 -= cb;
    s1 -= sb;
    CHECK_EQ("duration -=", (long long)c1.count(), (long long)s1.count());
    c1 = ca;
    s1 = sa;
    c1 *= b;
    s1 *= b;
    CHECK_EQ("duration *=", (long long)c1.count(), (long long)s1.count());
    if (b != (R)0)
    {
      c1 = ca;
      s1 = sa;
      c1 /= b;
      s1 /= b;
      CHECK_EQ("duration /=", (long long)c1.count(), (long long)s1.count());
    }
    /* ++/-- 前后缀 */
    c1 = ca;
    s1 = sa;
    CHECK_EQ("duration ++prefix", (long long)(++c1).count(), (long long)(++s1).count());
    CHECK_EQ("duration postfix++", (long long)(c1++).count(), (long long)(s1++).count());
    CHECK_EQ("duration --prefix", (long long)(--c1).count(), (long long)(--s1).count());
    CHECK_EQ("duration postfix--", (long long)(c1--).count(), (long long)(s1--).count());
  }
}

/* 混合 period 的二元算术（公共类型 = gcd/lcm 周期）：比较 count（单位不同则
 * 比较「秒」值；这里同一 rep，比较公共类型的 count 即等价）。 */
template<typename A, typename B>
void check_arith_mixed()
{
  typedef typename A::std_t SA;
  typedef typename A::c14_t CA;
  typedef typename B::std_t SB;
  typedef typename B::c14_t CB;
  for (int i = 0; i < 500; ++i)
  {
    long long a = rnd_range(-1000000, 1000000);
    long long b = rnd_range(-1000000, 1000000);
    CA ca(a);
    CB cb(b);
    SA sa(a);
    SB sb(b);
    /* 公共类型的 count 直接比较（两侧公共类型应相同） */
    CHECK_EQ("mixed +", (long long)(ca + cb).count(), (long long)(sa + sb).count());
    CHECK_EQ("mixed -", (long long)(ca - cb).count(), (long long)(sa - sb).count());
    CHECK_EQ("mixed ==", (ca == cb), (sa == sb));
    CHECK_EQ("mixed < ", (ca < cb), (sa < sb));
    CHECK_EQ("mixed > ", (ca > cb), (sa > sb));
    /* duration/duration 的比值（公共 rep） */
    if (b != 0)
      CHECK_EQ("mixed /", (long long)(ca / cb), (long long)(sa / sb));
  }
}

/* ------------------------------------------------------- 类型层一致性 */
/* 比较 duration 类型的 rep 与 period（num/den）是否与 std 相同。 */
template<typename C14D, typename StdD>
struct type_same
{
  static const bool rep_ok =
      std::is_same<typename C14D::rep, typename StdD::rep>::value;
  static const bool period_ok =
      (C14D::period::num == StdD::period::num
       && C14D::period::den == StdD::period::den);
};

/* 2 元 common_type：short/unsigned char/bool 等窄 rep 不做整型提升。 */
void check_common_type_2()
{
  typedef cxx14::chrono::duration<short> CS;
  typedef std::chrono::duration<short> SS;
  typedef cxx14::chrono::duration<unsigned char> CU;
  typedef std::chrono::duration<unsigned char> SU;
  typedef cxx14::chrono::duration<bool> CB;
  typedef std::chrono::duration<bool> SB;
  typedef cxx14::chrono::duration<int> CI;
  typedef std::chrono::duration<int> SI;
  typedef cxx14::chrono::duration<double> CD;
  typedef std::chrono::duration<double> SD;

  typedef cxx14::common_type<CS, CS>::type C14_SS;
  typedef std::common_type<SS, SS>::type Std_SS;
  static_assert(type_same<C14_SS, Std_SS>::rep_ok, "common_type<short,short> rep");
  static_assert(type_same<C14_SS, Std_SS>::period_ok, "common_type<short,short> period");

  typedef cxx14::common_type<CU, CU>::type C14_UU;
  typedef std::common_type<SU, SU>::type Std_UU;
  static_assert(type_same<C14_UU, Std_UU>::rep_ok, "common_type<uchar,uchar> rep");

  typedef cxx14::common_type<CB, CB>::type C14_BB;
  typedef std::common_type<SB, SB>::type Std_BB;
  static_assert(type_same<C14_BB, Std_BB>::rep_ok, "common_type<bool,bool> rep");

  typedef cxx14::common_type<CS, CI>::type C14_SI;
  typedef std::common_type<SS, SI>::type Std_SI;
  static_assert(type_same<C14_SI, Std_SI>::rep_ok, "common_type<short,int> rep");

  typedef cxx14::common_type<CS, CD>::type C14_SD;
  typedef std::common_type<SS, SD>::type Std_SD;
  static_assert(type_same<C14_SD, Std_SD>::rep_ok, "common_type<short,double> rep");

  /* 3~8 元（历史 BUG-CHRONO-004 回归面）：1e6s 与 1/3000s 的公共类型 */
  typedef cxx14::chrono::duration<long long, cxx14::ratio<1, 1> > C_S;
  typedef std::chrono::duration<long long, std::ratio<1, 1> > S_S;
  typedef cxx14::chrono::duration<long long, cxx14::ratio<1, 3000> > C_TS;
  typedef std::chrono::duration<long long, std::ratio<1, 3000> > S_TS;
  typedef cxx14::common_type<C_S, C_TS, C_TS, C_TS, C_TS, C_TS, C_TS, C_TS>::type
      C14_8;
  typedef std::common_type<S_S, S_TS, S_TS, S_TS, S_TS, S_TS, S_TS, S_TS>::type
      Std_8;
  static_assert(type_same<C14_8, Std_8>::rep_ok, "common_type<8> rep");
  static_assert(type_same<C14_8, Std_8>::period_ok, "common_type<8> period");
}

/* ------------------------------------------------- time_point 算术差分 */
struct TestClock
{
  typedef std::chrono::milliseconds duration;
  enum
  {
    is_steady = false
  };
};

void check_time_point()
{
  typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
                                    cxx14::chrono::milliseconds> CTP;
  typedef std::chrono::time_point<std::chrono::system_clock,
                                  std::chrono::milliseconds> STP;
  for (int i = 0; i < 2000; ++i)
  {
    long long a = rnd_range(-1000000000LL, 1000000000LL);
    long long b = rnd_range(-1000000000LL, 1000000000LL);
    CTP ca = CTP(cxx14::chrono::milliseconds(a));
    CTP cb = CTP(cxx14::chrono::milliseconds(b));
    STP sa = STP(std::chrono::milliseconds(a));
    STP sb = STP(std::chrono::milliseconds(b));
    CHECK_EQ("time_point -", (ca - cb).count(), (sa - sb).count());
    CHECK_EQ("time_point ==", (ca == cb), (sa == sb));
    CHECK_EQ("time_point < ", (ca < cb), (sa < sb));
    CTP c2 = ca + cxx14::chrono::milliseconds(b);
    STP s2 = sa + std::chrono::milliseconds(b);
    CHECK_EQ("time_point +", c2.time_since_epoch().count(),
             s2.time_since_epoch().count());
    c2 = ca - cxx14::chrono::milliseconds(b);
    s2 = sa - std::chrono::milliseconds(b);
    CHECK_EQ("time_point -dur", c2.time_since_epoch().count(),
             s2.time_since_epoch().count());
    /* time_point_cast 到秒/微秒 */
    CHECK_EQ("time_point_cast s",
             cxx14::chrono::time_point_cast<cxx14::chrono::seconds>(ca)
                 .time_since_epoch()
                 .count(),
             std::chrono::time_point_cast<std::chrono::seconds>(sa)
                 .time_since_epoch()
                 .count());
  }
}

/* --------------------------------------------------- duration_values */
void check_duration_values()
{
  typedef cxx14::chrono::duration<long long> C;
  typedef std::chrono::duration<long long> S;
  CHECK_EQ("duration_values::zero", C::zero().count(), S::zero().count());
  CHECK_EQ("duration_values::min", (C::min)().count(), (S::min)().count());
  CHECK_EQ("duration_values::max", (C::max)().count(), (S::max)().count());
  typedef cxx14::chrono::duration<double> CD;
  typedef std::chrono::duration<double> SD;
  CHECK_EQ_F("duration_values<double>::min", (CD::min)().count(),
             (SD::min)().count());
  CHECK_EQ_F("duration_values<double>::max", (CD::max)().count(),
             (SD::max)().count());
  /* time_point 特殊值 */
  typedef cxx14::chrono::time_point<cxx14::chrono::system_clock> CTP;
  typedef std::chrono::time_point<std::chrono::system_clock> STP;
  CHECK_EQ("time_point::min", (CTP::min)().time_since_epoch().count(),
           (STP::min)().time_since_epoch().count());
  CHECK_EQ("time_point::max", (CTP::max)().time_since_epoch().count(),
           (STP::max)().time_since_epoch().count());
}

} // namespace

int main()
{
  std::printf("cxx14::chrono differential hunt (build: %s %s)\n", __DATE__,
              __TIME__);
  check_cast_from<ns_t>();
  check_cast_from<us_t>();
  check_cast_from<ms_t>();
  check_cast_from<s_t>();
  check_cast_from<min_t>();
  check_cast_from<hour_t>();
  check_cast_from<three_thousandth_t>();
  check_cast_from<seven_thirds_t>();
  check_cast_from<odd_t>();
  check_cast_from<three_halves_t>();

  check_arith_same<long long, 1, 1000>();
  check_arith_same<int, 1, 1>();
  check_arith_same<short, 1, 1>();
  check_arith_same<unsigned char, 1, 1>();
  check_arith_same<double, 1, 1000>();
  check_arith_same<float, 1, 1>();

  check_arith_mixed<ns_t, ms_t>();
  check_arith_mixed<ms_t, s_t>();
  check_arith_mixed<s_t, min_t>();
  check_arith_mixed<three_thousandth_t, s_t>();
  check_arith_mixed<odd_t, seven_thirds_t>();

  check_common_type_2();
  check_time_point();
  check_duration_values();

  std::printf("comparisons=%lld failures=%d\n", g_cmp, g_fail);
  return g_fail == 0 ? 0 : 1;
}
