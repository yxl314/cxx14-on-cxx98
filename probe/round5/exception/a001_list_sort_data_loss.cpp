// ===========================================================================
// probe/round5/exception/a001_list_sort_data_loss.cpp
// A-R5-EXC-001 最小复现：list::sort 在比较器（或元素 operator<）抛异常后
// 「销毁尚未合并的既有元素」——数据丢失、基本异常保证被破坏。
//
// 复现要素：
//   * Probe 类型带静态存活计数器 Probe::live；
//   * ProbeCmp 在「第 N 次比较」抛 probe_throw；Probe::operator< 同理供无比较器
//     版本 sort() 注入；
//   * 40 个元素的排列（0..39 的确定性排列），排序抛异常后统计 size/live/缺失值；
//   * 对 N = 1..ARM_MAX 全扫描，确认「丢元素」不是单点而是系统性问题；
//   * 同一份源码加 -DA001_USE_STD 即切换为 std::list + C++14 对照侧
//     （GCC 15 libstdc++ 已含上游 catch-后-回接修复，应当不丢元素）。
//
// 构建机（ubuntu, g++ 15.2）编译/运行：
//   g++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//       probe/round5/exception/a001_list_sort_data_loss.cpp -o /tmp/a001_cxx14
//   /tmp/a001_cxx14
//   g++ -std=c++14 -Wall -Wextra -pedantic -DA001_USE_STD
//       probe/round5/exception/a001_list_sort_data_loss.cpp -o /tmp/a001_std
//   /tmp/a001_std
//
// 期望（修复前 / 修复后）：
//   修复前 cxx14：throw_scan 出现 loss_arms > 0（canonical arm=20 时 size < 40）
//   修复后 cxx14：throw_scan loss_arms = 0、badperm_arms = 0、leak_arms = 0
//   std 对照     ：throw_scan loss_arms = 0（size 恒为 40）
// ===========================================================================
#include <cstdio>

#ifdef A001_USE_STD
# include <list>
# define A001_LIST std::list
# define A001_MODE "std::list / C++14"
#else
# include <cxx14/container/container.hpp>
# define A001_LIST cxx14::list
# define A001_MODE "cxx14::list / C++98"
#endif

namespace
{

struct probe_throw { };

const int kN = 40;          // 元素个数
const long kArmMax = 300;   // 抛异常点的扫描上界（远大于 40 元素的比较次数）
const long kCanonicalArm = 20;

struct Probe
{
  static long live;          // 存活实例数
  static long lt_calls;      // operator< 调用次数
  static long lt_throw_at;   // 第几次 operator< 调用抛异常（-1 = 不抛）

  int v;

  Probe() : v(0) { ++live; }
  explicit Probe(int __x) : v(__x) { ++live; }
  Probe(const Probe& __o) : v(__o.v) { ++live; }
  Probe& operator=(const Probe& __o) { v = __o.v; return *this; }
  ~Probe() { --live; }

  bool operator<(const Probe& __o) const
  {
    if (lt_throw_at >= 0 && ++lt_calls == lt_throw_at)
      throw probe_throw();
    return v < __o.v;
  }

  static void reset_lt() { lt_calls = 0; lt_throw_at = -1; }
  static void arm_lt(long __n) { lt_calls = 0; lt_throw_at = __n; }
};

long Probe::live = 0;
long Probe::lt_calls = 0;
long Probe::lt_throw_at = -1;

struct ProbeCmp
{
  static long calls;
  static long throw_at;

  bool operator()(const Probe& __a, const Probe& __b) const
  {
    if (throw_at >= 0 && ++calls == throw_at)
      throw probe_throw();
    return __a.v < __b.v;
  }

  static void reset() { calls = 0; throw_at = -1; }
  static void arm(long __n) { calls = 0; throw_at = __n; }
};

long ProbeCmp::calls = 0;
long ProbeCmp::throw_at = -1;

typedef A001_LIST<Probe> ProbeList;

// 0..kN-1 的确定性排列（17 与 40 互素）。
void fill_list(ProbeList& __l)
{
  for (int __i = 0; __i < kN; ++__i)
    __l.push_back(Probe((__i * 17 + 3) % kN));
}

struct State
{
  int size;     // 链表中元素个数
  long live;    // 全局存活 Probe 实例数 = size + 泄漏数
  int missing;  // [0,kN) 中缺失的值个数
  int dup;      // 重复出现 / 越界的值个数
  int sorted;   // 1 = 严格升序
};

State inspect(ProbeList& __l)
{
  State __s;
  __s.size = 0;
  __s.missing = 0;
  __s.dup = 0;
  __s.sorted = 1;

  int __seen[kN];
  for (int __i = 0; __i < kN; ++__i)
    __seen[__i] = 0;

  int __last = -1;
  for (ProbeList::const_iterator __it = __l.begin(); __it != __l.end(); ++__it)
  {
    ++__s.size;
    if (__it->v < 0 || __it->v >= kN)
      ++__s.dup;
    else if (++__seen[__it->v] > 1)
      ++__s.dup;
    if (!(__last < __it->v))
      __s.sorted = 0;
    __last = __it->v;
  }
  for (int __i = 0; __i < kN; ++__i)
    if (__seen[__i] == 0)
      ++__s.missing;

  __s.live = Probe::live;
  return __s;
}

struct ScanResult
{
  int caught;
  int loss_arms;
  int max_lost;
  long max_lost_arm;
  int badperm_arms;
  int leak_arms;
};

// 比较器抛异常路径：arm 从 1 扫到 kArmMax。
ScanResult scan_comp_throw()
{
  ScanResult __r;
  __r.caught = 0;
  __r.loss_arms = 0;
  __r.max_lost = 0;
  __r.max_lost_arm = 0;
  __r.badperm_arms = 0;
  __r.leak_arms = 0;

  for (long __arm = 1; __arm <= kArmMax; ++__arm)
  {
    ProbeCmp::arm(__arm);
    ProbeList __l;
    fill_list(__l);
    int __caught = 0;
    try
      {
        __l.sort(ProbeCmp());
      }
    catch (const probe_throw&)
      {
        __caught = 1;
      }
    if (__caught)
    {
      ++__r.caught;
      State __s = inspect(__l);
      if (__s.size != kN)
      {
        ++__r.loss_arms;
        if (kN - __s.size > __r.max_lost)
        {
          __r.max_lost = kN - __s.size;
          __r.max_lost_arm = __arm;
        }
      }
      if (__s.missing != 0 || __s.dup != 0)
        ++__r.badperm_arms;
    }
    __l.clear();
    if (Probe::live != 0)
      ++__r.leak_arms;
  }
  ProbeCmp::reset();
  return __r;
}

// 无比较器 sort() 路径（元素 operator< 抛异常）：arm 从 1 扫到 kArmMax。
ScanResult scan_lt_throw()
{
  ScanResult __r;
  __r.caught = 0;
  __r.loss_arms = 0;
  __r.max_lost = 0;
  __r.max_lost_arm = 0;
  __r.badperm_arms = 0;
  __r.leak_arms = 0;

  for (long __arm = 1; __arm <= kArmMax; ++__arm)
  {
    Probe::arm_lt(__arm);
    ProbeList __l;
    fill_list(__l);
    int __caught = 0;
    try
      {
        __l.sort();
      }
    catch (const probe_throw&)
      {
        __caught = 1;
      }
    if (__caught)
    {
      ++__r.caught;
      State __s = inspect(__l);
      if (__s.size != kN)
      {
        ++__r.loss_arms;
        if (kN - __s.size > __r.max_lost)
        {
          __r.max_lost = kN - __s.size;
          __r.max_lost_arm = __arm;
        }
      }
      if (__s.missing != 0 || __s.dup != 0)
        ++__r.badperm_arms;
    }
    __l.clear();
    if (Probe::live != 0)
      ++__r.leak_arms;
  }
  Probe::reset_lt();
  return __r;
}

void report_scan(const char* __name, const ScanResult& __r)
{
  std::printf("%s: caught=%d loss_arms=%d max_lost=%d max_lost_arm=%ld "
              "badperm_arms=%d leak_arms=%d\n",
              __name, __r.caught, __r.loss_arms, __r.max_lost,
              __r.max_lost_arm, __r.badperm_arms, __r.leak_arms);
}

void report_canonical_comp()
{
  ProbeCmp::arm(kCanonicalArm);
  ProbeList __l;
  fill_list(__l);
  int __caught = 0;
  try
    {
      __l.sort(ProbeCmp());
    }
  catch (const probe_throw&)
    {
      __caught = 1;
    }
  State __s = inspect(__l);
  std::printf("canonical arm=%ld: caught=%d size=%d live=%ld missing=%d dup=%d "
              "sorted=%d\n",
              kCanonicalArm, __caught, __s.size, __s.live,
              __s.missing, __s.dup, __s.sorted);
  __l.clear();
  std::printf("canonical arm=%ld: after_clear_live=%ld\n", kCanonicalArm,
              Probe::live);
  ProbeCmp::reset();
}

void report_normal_path()
{
  ProbeCmp::reset();
  ProbeList __l;
  fill_list(__l);
  __l.sort(ProbeCmp());
  State __s = inspect(__l);
  std::printf("normal_path: size=%d live=%ld missing=%d dup=%d sorted=%d\n",
              __s.size, __s.live, __s.missing, __s.dup, __s.sorted);
  __l.clear();
  std::printf("normal_path: after_clear_live=%ld\n", Probe::live);
}

} // namespace

int main()
{
  std::printf("mode=%s n=%d arm_max=%ld\n", A001_MODE, kN, kArmMax);
  report_normal_path();
  report_canonical_comp();
  report_scan("throw_scan[sort(comp)]", scan_comp_throw());
  report_scan("lt_scan[sort()]", scan_lt_throw());
  return 0;
}
