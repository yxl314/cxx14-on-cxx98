// ===========================================================================
// sequence_list_sort_exception_test.cpp —— list::sort 异常注入回归
//
// 缺陷 A-R5-EXC-001（Round-5，P2）：list::sort(comp) 在比较器抛异常时，已
// splice 到内部 __carry/__tmp 临时表、尚未合并回 *this 的既有元素会随临时表
// 析构被销毁 —— 元素丢失，基本异常保证被破坏（std::list C++14 同场景不丢）。
// 本测试用「第 N 次比较抛异常」的比较器 + 静态存活计数器的元素类型，对
// N = 1..kArms 全扫描，断言：
//   * 异常真实传播（确实覆盖异常路径）；
//   * 抛异常后 size 不变（== 原始 n），全局存活实例数 == 链表元素数（不丢、不泄漏）；
//   * 链表内容是原多重集的排列（每个值恰出现一次）；
//   * 之后 clear() 存活计数归零；链表仍可继续正常使用（再排序得到升序）。
// 同一实现套路的无比较器 sort()（元素 operator< 抛异常）单列一条用例固化，
// 与上游 libstdc++（GCC 15）把 sort()/sort(comp) 一并修复的口径一致。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

namespace
{

const int kN = 40;          // 元素个数
const long kArms = 300;     // 抛异常点扫描上界（远大于 40 元素的比较次数）

struct SortProbeThrow { };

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
      throw SortProbeThrow();
    return v < __o.v;
  }

  static void reset_lt() { lt_calls = 0; lt_throw_at = -1; }
  static void arm_lt(long __n) { lt_calls = 0; lt_throw_at = __n; }
};

long Probe::live = 0;
long Probe::lt_calls = 0;
long Probe::lt_throw_at = -1;

// 第 N 次比较抛异常的比较器。
struct ThrowingCmp
{
  static long calls;
  static long throw_at;

  bool operator()(const Probe& __a, const Probe& __b) const
  {
    if (throw_at >= 0 && ++calls == throw_at)
      throw SortProbeThrow();
    return __a.v < __b.v;
  }

  static void reset() { calls = 0; throw_at = -1; }
  static void arm(long __n) { calls = 0; throw_at = __n; }
};

long ThrowingCmp::calls = 0;
long ThrowingCmp::throw_at = -1;

// 一旦被调用就抛异常（用于空/单元素表：sort 必须完全不比较）。
struct ExplodingCmp
{
  static int calls;

  bool operator()(const Probe&, const Probe&) const
  {
    ++calls;
    throw SortProbeThrow();
  }
};

int ExplodingCmp::calls = 0;

typedef cxx14::list<Probe> ProbeList;

// 0..kN-1 的确定性排列（17 与 40 互素）。
void fill_list(ProbeList& __l)
{
  for (int __i = 0; __i < kN; ++__i)
    __l.push_back(Probe((__i * 17 + 3) % kN));
}

// 链表内容必须是 0..kN-1 的排列（不丢、不重）。
bool is_permutation(const ProbeList& __l)
{
  int __seen[kN];
  for (int __i = 0; __i < kN; ++__i)
    __seen[__i] = 0;
  int __n = 0;
  for (ProbeList::const_iterator __it = __l.begin(); __it != __l.end(); ++__it)
  {
    if (__it->v < 0 || __it->v >= kN)
      return false;
    if (++__seen[__it->v] > 1)
      return false;
    ++__n;
  }
  return __n == kN;
}

bool is_sorted_ascending(const ProbeList& __l)
{
  int __last = -1;
  for (ProbeList::const_iterator __it = __l.begin(); __it != __l.end(); ++__it)
  {
    if (!(__last < __it->v))
      return false;
    __last = __it->v;
  }
  return true;
}

// 允许相等（含重复值输入的排序检查）。
bool is_sorted_non_decreasing(const ProbeList& __l)
{
  bool __first = true;
  int __last = 0;
  for (ProbeList::const_iterator __it = __l.begin(); __it != __l.end(); ++__it)
  {
    if (!__first && __it->v < __last)
      return false;
    __last = __it->v;
    __first = false;
  }
  return true;
}

} // namespace

// ---------------------------------------------------------------------------
// 主线：比较器抛异常 —— 任意异常点都不许丢元素、不许泄漏。
// ---------------------------------------------------------------------------
TEST(ListSortExceptionTest, ComparatorThrowKeepsAllElementsNoLeak)
{
  long __caught_count = 0;
  for (long __arm = 1; __arm <= kArms; ++__arm)
  {
    SCOPED_TRACE(__arm);
    ThrowingCmp::arm(__arm);
    {
      ProbeList __l;
      fill_list(__l);
      ASSERT_EQ(static_cast<long>(kN), Probe::live);

      bool __caught = false;
      try
        {
          __l.sort(ThrowingCmp());
        }
      catch (const SortProbeThrow&)
        {
          __caught = true;
        }
      if (__caught)
        ++__caught_count;

      // 基本异常保证：元素一个不少、无泄漏、内容是原排列。
      EXPECT_EQ(static_cast<long>(kN), static_cast<long>(__l.size()));
      EXPECT_EQ(static_cast<long>(kN), Probe::live);
      EXPECT_TRUE(is_permutation(__l));

      __l.clear();
      EXPECT_EQ(0L, Probe::live);
    }
    ThrowingCmp::reset();
  }
  // 注入点确实落在比较路径上（否则本用例没覆盖到异常分支 = 假绿）。
  EXPECT_GT(__caught_count, 0L);
  EXPECT_EQ(0L, Probe::live);
}

// ---------------------------------------------------------------------------
// 异常传播 + 异常后链表仍可用（回接后是合法链表，可继续排序/插入/清空）。
// ---------------------------------------------------------------------------
TEST(ListSortExceptionTest, ComparatorThrowPropagatesAndListReusable)
{
  ThrowingCmp::arm(20);
  ProbeList __l;
  fill_list(__l);

  EXPECT_THROW(__l.sort(ThrowingCmp()), SortProbeThrow);
  ASSERT_EQ(static_cast<long>(kN), static_cast<long>(__l.size()));
  ASSERT_EQ(static_cast<long>(kN), Probe::live);
  ASSERT_TRUE(is_permutation(__l));

  // 异常后链表仍可正常使用：不再抛的排序应把它排成升序。
  ThrowingCmp::reset();
  __l.sort(ThrowingCmp());
  EXPECT_TRUE(is_permutation(__l));
  EXPECT_TRUE(is_sorted_ascending(__l));

  __l.push_back(Probe(kN - 1));
  EXPECT_EQ(static_cast<long>(kN + 1), static_cast<long>(__l.size()));

  __l.clear();
  EXPECT_EQ(0L, Probe::live);
}

// ---------------------------------------------------------------------------
// 同实现套路的无比较器 sort()：元素 operator< 抛异常同样不许丢元素。
// （GCC 15 libstdc++ 的 sort()/sort(comp) 由同一修复一并覆盖。）
// ---------------------------------------------------------------------------
TEST(ListSortExceptionTest, LessThrowKeepsAllElementsNoLeak)
{
  long __caught_count = 0;
  for (long __arm = 1; __arm <= kArms; ++__arm)
  {
    SCOPED_TRACE(__arm);
    Probe::arm_lt(__arm);
    {
      ProbeList __l;
      fill_list(__l);
      ASSERT_EQ(static_cast<long>(kN), Probe::live);

      bool __caught = false;
      try
        {
          __l.sort();
        }
      catch (const SortProbeThrow&)
        {
          __caught = true;
        }
      if (__caught)
        ++__caught_count;

      EXPECT_EQ(static_cast<long>(kN), static_cast<long>(__l.size()));
      EXPECT_EQ(static_cast<long>(kN), Probe::live);
      EXPECT_TRUE(is_permutation(__l));

      __l.clear();
      EXPECT_EQ(0L, Probe::live);
    }
    Probe::reset_lt();
  }
  EXPECT_GT(__caught_count, 0L);
  EXPECT_EQ(0L, Probe::live);
}

// ---------------------------------------------------------------------------
// 边界：0/1 元素时 sort 不做任何比较（抛异常的比较器也不该被调用）。
// ---------------------------------------------------------------------------
TEST(ListSortExceptionTest, EmptyAndSingleElementNeverCompare)
{
  ExplodingCmp::calls = 0;
  {
    ProbeList __empty;
    bool __threw = false;
    try
      {
        __empty.sort(ExplodingCmp());
      }
    catch (...)
      {
        __threw = true;
      }
    EXPECT_FALSE(__threw);
    EXPECT_TRUE(__empty.empty());
  }
  EXPECT_EQ(0, ExplodingCmp::calls);

  {
    ProbeList __one;
    __one.push_back(Probe(7));
    bool __threw = false;
    try
      {
        __one.sort(ExplodingCmp());
      }
    catch (...)
      {
        __threw = true;
      }
    EXPECT_FALSE(__threw);
    EXPECT_EQ(1L, static_cast<long>(__one.size()));
    EXPECT_EQ(7, __one.front().v);
  }
  EXPECT_EQ(0, ExplodingCmp::calls);
  EXPECT_EQ(0L, Probe::live);
}

// ---------------------------------------------------------------------------
// 含重复值：回接必须保持完整多重集（不丢不重），不能只在无重复输入上成立。
// ---------------------------------------------------------------------------
TEST(ListSortExceptionTest, ComparatorThrowPreservesDuplicates)
{
  for (long __arm = 1; __arm <= 120; ++__arm)
  {
    SCOPED_TRACE(__arm);
    ThrowingCmp::arm(__arm);
    {
      ProbeList __l;
      for (int __i = 0; __i < kN; ++__i)
        __l.push_back(Probe(__i % 7));   // 0..6 重复出现
      bool __threw = false;
      try
        {
          __l.sort(ThrowingCmp());
        }
      catch (const SortProbeThrow&)
        {
          __threw = true;
        }
      ASSERT_EQ(static_cast<long>(kN), static_cast<long>(__l.size()));
      ASSERT_EQ(static_cast<long>(kN), Probe::live);
      for (int __v = 0; __v < 7; ++__v)
      {
        int __count = 0;
        for (ProbeList::const_iterator __it = __l.begin(); __it != __l.end(); ++__it)
          if (__it->v == __v)
            ++__count;
        EXPECT_EQ((kN + 6 - __v) / 7, __count);
      }
      if (!__threw)
        {
          EXPECT_TRUE(is_sorted_non_decreasing(__l));
        }

      __l.clear();
      EXPECT_EQ(0L, Probe::live);
    }
    ThrowingCmp::reset();
  }
  EXPECT_EQ(0L, Probe::live);
}

// ---------------------------------------------------------------------------
// 正常路径不回归：comparator / operator< / 空表 均按 C++14 语义升序。
// ---------------------------------------------------------------------------
TEST(ListSortExceptionTest, NormalPathSortsAscending)
{
  ThrowingCmp::reset();
  ProbeList __l;
  fill_list(__l);
  __l.sort(ThrowingCmp());
  EXPECT_TRUE(is_permutation(__l));
  EXPECT_TRUE(is_sorted_ascending(__l));
  __l.clear();
  EXPECT_EQ(0L, Probe::live);

  Probe::reset_lt();
  ProbeList __l2;
  fill_list(__l2);
  __l2.sort();
  EXPECT_TRUE(is_permutation(__l2));
  EXPECT_TRUE(is_sorted_ascending(__l2));
  __l2.clear();
  EXPECT_EQ(0L, Probe::live);
}
