// ===========================================================================
// algorithm_fix_regression_test.cpp —— algorithm 模块缺陷修复回归（task-24）
//
// 覆盖 reports/algorithm.md 的 9 条缺陷（BUG-ALGO-001..009）：
//   001 sort 复杂度：introsort 用 __unguarded_partition_pivot（中位数 pivot
//       固定在首元素）后再 __final_insertion_sort，综合 O(n log n)；
//   002 stable_sort 复杂度：__stable_sort_adaptive 半区可入缓冲时走
//       __merge_sort_with_buffer（自底向上归并）而非插入排序；
//   003 find_end 谓词重载：forward / bidirectional 两版均可编译且语义正确；
//   004 stable_partition 单元素返回值：先 __find_if_not 跳前导 true；
//   005 非 DefaultConstructible 元素：stable_sort / stable_partition /
//       inplace_merge 用 _Temporary_buffer 原始存储（只要求可拷贝可赋值）；
//   006 异构 lower_bound/upper_bound/equal_range/binary_search 默认比较器：
//       逐操作数各自类型比较（*it < val / val < *it），不统一到 value_type；
//   007 异构 merge/set_*/includes 默认比较器：*it1 < *it2；
//   008 nth_element 复杂度：__introselect 只收缩含 nth 的一侧，平均 O(n)；
//   009 move-only 类型：判定为已文档化的 C++98 拷贝语义边界（不修、不测，
//       结论见 reports/fix_algorithm.md；C++98 libstdc++ 算法同样要求可拷贝）。
//
// 复杂度断言用“比较器计次”，阈值取宽松上界（新实现远低于阈值；旧实现
// 2~3 个数量级超界），避免不同编译器/优化级别造成假失败。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/algorithm/algorithm.hpp>

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>

// ---------------------------------------------------------------------------
// 计数比较器 / 伪随机数（C++98，无 <random>）
// ---------------------------------------------------------------------------
struct CntCmp
{
  static unsigned long comps;
  bool operator()(int a, int b) const
  { ++comps; return a < b; }
};
unsigned long CntCmp::comps = 0;

static unsigned long g_rng = 12345UL;
static int next_rand(int mod)
{
  g_rng = g_rng * 1103515245UL + 12345UL;
  return (int)((g_rng >> 16) % (unsigned long)mod);
}

static bool is_even(int x) { return x % 2 == 0; }

// 非 DefaultConstructible：只提供拷贝构造/拷贝赋值/operator<
struct ND
{
  int v;
  explicit ND(int x) : v(x) {}
  ND(const ND &o) : v(o.v) {}
  ND &operator=(const ND &o) { v = o.v; return *this; }
  bool operator<(const ND &o) const { return v < o.v; }
};

static bool nd_even(const ND &x) { return x.v % 2 == 0; }

struct EqMod
{
  bool operator()(int a, int b) const { return a % 10 == b % 10; }
};

// 稳定性检查用元素：只按 key 比较，seq 记录原始顺序
struct Rec
{
  int key;
  int seq;
};
struct RecLess
{
  bool operator()(const Rec &a, const Rec &b) const { return a.key < b.key; }
};

// ---------------------------------------------------------------------------
// BUG-ALGO-001 sort 复杂度
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, sort_introsort_complexity)
{
  // n 取 4000：新实现 ~15*n 次比较；旧 O(n²) 实现（reports/algorithm.md
  // BUG-001 实测）在此规模约 300*n+，阈值 150*n 可稳定区分。
  const int n = 4000;
  static int a[4000];

  // 随机数据
  for (int i = 0; i < n; ++i) a[i] = next_rand(1000000);
  CntCmp::comps = 0;
  cxx14::sort(a, a + n, CntCmp());
  for (int i = 1; i < n; ++i)
    EXPECT_TRUE(!(a[i] < a[i - 1])) << "sort 结果未有序";
  // O(n log n) 期望 ~ 4.5*log2(n) ≈ 30n 以内；旧 O(n²) 实现 ≈ 300n+
  EXPECT_LT(CntCmp::comps, (unsigned long)n * 150UL);
  EXPECT_GT(CntCmp::comps, (unsigned long)n * 5UL);

  // 对抗图案 organ-pipe（旧实现最坏场景，p26 实测 comps/n=6262）
  for (int i = 0; i < n; ++i) a[i] = (i < n / 2 ? i : n - i);
  CntCmp::comps = 0;
  cxx14::sort(a, a + n, CntCmp());
  for (int i = 1; i < n; ++i)
    EXPECT_TRUE(!(a[i] < a[i - 1])) << "organ-pipe sort 结果未有序";
  EXPECT_LT(CntCmp::comps, (unsigned long)n * 200UL);
}

// ---------------------------------------------------------------------------
// BUG-ALGO-002 stable_sort 复杂度 + 稳定性
// ---------------------------------------------------------------------------
struct RecCntCmp
{
  static unsigned long comps;
  bool operator()(const Rec &x, const Rec &y) const
  { ++comps; return x.key < y.key; }
};
unsigned long RecCntCmp::comps = 0;

TEST(AlgorithmFix, stable_sort_complexity_stable)
{
  // 新实现 ~14*n；旧 O(n²) 实现（BUG-002 实测 c≈0.126*n²）约 500*n
  const int n = 4000;
  static Rec a[4000];

  for (int i = 0; i < n; ++i)
    {
      a[i].key = next_rand(500);
      a[i].seq = i;
    }
  RecCntCmp::comps = 0;
  cxx14::stable_sort(a, a + n, RecCntCmp());

  // 结果有序
  for (int i = 1; i < n; ++i)
    EXPECT_TRUE(a[i - 1].key <= a[i].key) << "stable_sort 结果未有序";
  // 稳定性：相等 key 的原始 seq 必须递增
  int unstable = 0;
  for (int i = 1; i < n; ++i)
    {
      if (a[i - 1].key == a[i].key && !(a[i - 1].seq < a[i].seq))
        ++unstable;
    }
  EXPECT_EQ(unstable, 0) << "stable_sort 破坏稳定性";

  // O(n log²n) 期望 ~ n*log2(n)^2 ≈ 200n 以内；旧 O(n²) 实现 ≈ 500n
  EXPECT_LT(RecCntCmp::comps, (unsigned long)n * 400UL);
  EXPECT_GT(RecCntCmp::comps, (unsigned long)n * 3UL);
}

// ---------------------------------------------------------------------------
// BUG-ALGO-003 find_end 谓词重载
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, find_end_predicate)
{
  int a[8] = {1, 2, 3, 11, 12, 13, 4, 5};
  int pat[2] = {2, 3};

  // random access（bidirectional 重载）：最后一次 mod-10 匹配在 [4] = {12,13}
  int *r = cxx14::find_end(a, a + 8, pat, pat + 2, EqMod());
  EXPECT_EQ(r - a, 4);

  // 无谓词版对照
  EXPECT_EQ(cxx14::find_end(a, a + 8, pat, pat + 2) - a, 1);

  // 空模式 → last
  int empty[1] = {0};
  EXPECT_EQ(cxx14::find_end(a, a + 8, empty, empty, EqMod()), a + 8);
  EXPECT_EQ(cxx14::find_end(a, a + 8, empty, empty), a + 8);

  // 仅 forward 迭代器：走 forward 谓词重载（forward_list 无 push_back）
  cxx14::forward_list<int> fl;
  for (int i = 7; i >= 0; --i) fl.push_front(a[i]);
  int fpat[2] = {12, 13};
  cxx14::forward_list<int>::iterator hit
    = cxx14::find_end(fl.begin(), fl.end(), fpat, fpat + 2, EqMod());
  int dist = 0;
  for (cxx14::forward_list<int>::iterator it = fl.begin(); it != hit; ++it)
    ++dist;
  EXPECT_EQ(dist, 4);
}

// ---------------------------------------------------------------------------
// BUG-ALGO-004 stable_partition 单元素/边界返回值
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, stable_partition_return_value)
{
  int one_t[1] = {2};
  EXPECT_EQ(cxx14::stable_partition(one_t, one_t + 1, is_even), one_t + 1)
    << "单元素 pred=true 应返回 end";

  int one_f[1] = {3};
  EXPECT_EQ(cxx14::stable_partition(one_f, one_f + 1, is_even), one_f);

  int all[2] = {2, 4};
  EXPECT_EQ(cxx14::stable_partition(all, all + 2, is_even), all + 2);

  int mix[6] = {2, 4, 1, 6, 3, 8};
  int *m = cxx14::stable_partition(mix, mix + 6, is_even);
  EXPECT_EQ(m - mix, 4);
  EXPECT_EQ(mix[0], 2);
  EXPECT_EQ(mix[1], 4);
  EXPECT_EQ(mix[2], 6);
  EXPECT_EQ(mix[3], 8);
  EXPECT_EQ(mix[4], 1);
  EXPECT_EQ(mix[5], 3);

  int none[3] = {1, 3, 5};
  EXPECT_EQ(cxx14::stable_partition(none, none + 3, is_even), none);

  int e[1] = {0};
  EXPECT_EQ(cxx14::stable_partition(e, e, is_even), e);
}

// ---------------------------------------------------------------------------
// BUG-ALGO-005 非 DefaultConstructible 元素类型
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, nodefault_stable_sort)
{
  ND a[6] = {ND(3), ND(1), ND(2), ND(6), ND(5), ND(4)};
  cxx14::stable_sort(a, a + 6);
  EXPECT_EQ(a[0].v, 1);
  EXPECT_EQ(a[1].v, 2);
  EXPECT_EQ(a[2].v, 3);
  EXPECT_EQ(a[3].v, 4);
  EXPECT_EQ(a[4].v, 5);
  EXPECT_EQ(a[5].v, 6);
}

TEST(AlgorithmFix, nodefault_stable_partition)
{
  ND a[6] = {ND(2), ND(3), ND(4), ND(5), ND(6), ND(7)};
  ND *p = cxx14::stable_partition(a, a + 6, nd_even);
  EXPECT_EQ(p - a, 3);
  EXPECT_EQ(a[0].v, 2);
  EXPECT_EQ(a[1].v, 4);
  EXPECT_EQ(a[2].v, 6);
  EXPECT_EQ(a[3].v, 3);
  EXPECT_EQ(a[4].v, 5);
  EXPECT_EQ(a[5].v, 7);
}

TEST(AlgorithmFix, nodefault_inplace_merge)
{
  ND a[6] = {ND(1), ND(3), ND(5), ND(2), ND(4), ND(6)};
  cxx14::inplace_merge(a, a + 3, a + 6);
  EXPECT_EQ(a[0].v, 1);
  EXPECT_EQ(a[1].v, 2);
  EXPECT_EQ(a[2].v, 3);
  EXPECT_EQ(a[3].v, 4);
  EXPECT_EQ(a[4].v, 5);
  EXPECT_EQ(a[5].v, 6);
}

// ---------------------------------------------------------------------------
// BUG-ALGO-006 异构二分查找（默认比较器不强制同型）
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, hetero_binary_search)
{
  const double v[5] = {1.5, 2.5, 3.5, 4.5, 5.5};
  const double *p;

  p = cxx14::lower_bound(v, v + 5, 3);
  EXPECT_EQ(p - v, 2);
  p = cxx14::upper_bound(v, v + 5, 3);
  EXPECT_EQ(p - v, 2) << "upper_bound 不得把 int 键截断成 double 同型比较";
  EXPECT_FALSE(cxx14::binary_search(v, v + 5, 3));
  p = cxx14::lower_bound(v, v + 5, 3.5);
  EXPECT_EQ(p - v, 2);
  EXPECT_TRUE(cxx14::binary_search(v, v + 5, 3.5));

  cxx14::pair<const double *, const double *> er
    = cxx14::equal_range(v, v + 5, 3);
  EXPECT_EQ(er.first - v, 2);
  EXPECT_EQ(er.second - v, 2);

  // 窄 value_type 区间 + 宽查找键
  const int w[5] = {1, 2, 3, 4, 5};
  EXPECT_EQ(cxx14::lower_bound(w, w + 5, 2.5) - w, 2);
  EXPECT_EQ(cxx14::upper_bound(w, w + 5, 2.5) - w, 2);
  EXPECT_EQ(cxx14::equal_range(w, w + 5, 2.5).first - w, 2);
  EXPECT_EQ(cxx14::equal_range(w, w + 5, 2.5).second - w, 2);

  // 不可转换的异构类型：std::string 区间查 const char*（C++14 合法）
  const std::string s[5]
    = {std::string("alpha"), std::string("bravo"), std::string("charlie"),
       std::string("delta"), std::string("echo")};
  EXPECT_EQ(cxx14::lower_bound(s, s + 5, "charlie") - s, 2);
  EXPECT_EQ(cxx14::upper_bound(s, s + 5, "charlie") - s, 3);
  EXPECT_TRUE(cxx14::binary_search(s, s + 5, "delta"));
  EXPECT_FALSE(cxx14::binary_search(s, s + 5, "zulu"));
}

// ---------------------------------------------------------------------------
// BUG-ALGO-007 异构 merge / set_* / includes（默认比较器）
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, hetero_merge_and_set_ops)
{
  const int a[4] = {1, 2, 3, 4};
  const double b[4] = {1.5, 2.5, 3.5, 4.5};
  double out[20];

  // merge：int 与 double 交错，共 8 个元素
  double *e = cxx14::merge(a, a + 4, b, b + 4, out);
  EXPECT_EQ(e - out, 8);
  {
    const double want[8] = {1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 4.5};
    for (int i = 0; i < 8; ++i) EXPECT_DOUBLE_EQ(out[i], want[i]);
  }

  // set_union：8 个；set_intersection：0 个
  e = cxx14::set_union(a, a + 4, b, b + 4, out);
  EXPECT_EQ(e - out, 8);
  e = cxx14::set_intersection(a, a + 4, b, b + 4, out);
  EXPECT_EQ(e - out, 0);

  // set_difference：a 的 4 个元素
  e = cxx14::set_difference(a, a + 4, b, b + 4, out);
  EXPECT_EQ(e - out, 4);
  EXPECT_DOUBLE_EQ(out[0], 1.0);
  EXPECT_DOUBLE_EQ(out[3], 4.0);

  // set_symmetric_difference：8 个
  e = cxx14::set_symmetric_difference(a, a + 4, b, b + 4, out);
  EXPECT_EQ(e - out, 8);

  // includes：int 值 2/3 不在 double 集合中（1.5 起）；1.5/2.5 也不在 int 集合
  const int small[2] = {2, 3};
  EXPECT_FALSE(cxx14::includes(b, b + 4, small, small + 2));
  const double dsmall[2] = {1.5, 2.5};
  EXPECT_FALSE(cxx14::includes(a, a + 4, dsmall, dsmall + 2));

  // 正例：同型集合语义仍正确
  const int sub[2] = {2, 3};
  EXPECT_TRUE(cxx14::includes(a, a + 4, sub, sub + 2));
}

// ---------------------------------------------------------------------------
// BUG-ALGO-008 nth_element 复杂度 + nth 语义
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, nth_element_complexity_and_semantics)
{
  const int n = 4000;
  const int nth = n / 2;
  static int a[4000];
  static int sorted[4000];

  for (int i = 0; i < n; ++i)
    {
      a[i] = next_rand(100000);
      sorted[i] = a[i];
    }

  CntCmp::comps = 0;
  cxx14::nth_element(a, a + nth, a + n, CntCmp());

  // 期望平均 O(n)（GCC 实测 ~2.5n）；旧“全排序”实现为 O(n log n)~O(n²)
  EXPECT_LT(CntCmp::comps, (unsigned long)n * 50UL);
  EXPECT_GT(CntCmp::comps, (unsigned long)n);

  // nth 位置元素与全排序一致
  cxx14::sort(sorted, sorted + n);
  EXPECT_EQ(a[nth], sorted[nth]);
  // 左半 <= *nth <= 右半
  for (int i = 0; i < nth; ++i)
    EXPECT_TRUE(!(a[nth] < a[i])) << "nth 左侧存在更大元素";
  for (int i = nth + 1; i < n; ++i)
    EXPECT_TRUE(!(a[i] < a[nth])) << "nth 右侧存在更小元素";

  // 边界：空区间 / nth==last（不得越界/崩）
  cxx14::nth_element(a, a, a);
  cxx14::nth_element(a, a + n, a + n);
  int single[1] = {7};
  cxx14::nth_element(single, single, single + 1);
  EXPECT_EQ(single[0], 7);
}

// ---------------------------------------------------------------------------
// 边界：空区间 / 单元素（排序族/稳定排序/稳定划分/归并 不得崩或越界）
// ---------------------------------------------------------------------------
TEST(AlgorithmFix, empty_and_single_ranges)
{
  int e[1] = {0};
  cxx14::sort(e, e);
  cxx14::stable_sort(e, e);
  cxx14::nth_element(e, e, e);
  cxx14::inplace_merge(e, e, e);
  EXPECT_EQ(cxx14::stable_partition(e, e, is_even), e);
  EXPECT_EQ(cxx14::find_end(e, e, e, e, EqMod()), e);

  int one[1] = {5};
  cxx14::stable_sort(one, one + 1);
  cxx14::inplace_merge(one, one + 1, one + 1);
  cxx14::nth_element(one, one, one + 1);
  EXPECT_EQ(one[0], 5);
  EXPECT_EQ(cxx14::find_end(one, one + 1, one, one, EqMod()), one + 1);
}
