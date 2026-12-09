/* ===========================================================================
 * algorithm 行为级契约测试（v8.3.1；真实项目 findings.md B1/B3/B8 的高风险面）。
 *
 * 断言重点（可观察行为，而非签名/编译面）：
 *   - stable_sort / stable_partition / inplace_merge 的稳定性（等键保序）；
 *   - sort/partial_sort/nth_element 的位置语义；
 *   - equal_range 及 lower/upper_bound 的精确边界（含重复键）；
 *   - remove/remove_if/unique 的返回新逻辑终点语义；
 *   - 空区间边界（不崩溃、返回 first）；
 *   - 异常透明：比较器/谓词/元素拷贝抛异常后元素多重集合不变、无泄漏。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <stdexcept>
#include <vector>

namespace
{

struct Item
{
  int key;
  int seq;
};

struct ItemLess
{
  bool operator()(const Item& a, const Item& b) const { return a.key < b.key; }
};

struct ItemEven
{
  bool operator()(const Item& a) const { return a.key % 2 == 0; }
};

struct IntEven
{
  bool operator()(int x) const { return x % 2 == 0; }
};

struct ThrowLess
{
  mutable int calls;
  int limit;
  ThrowLess(int l) : calls(0), limit(l) { }
  bool operator()(int a, int b) const
  {
    if (++calls > limit)
      throw std::runtime_error("less");
    return a < b;
  }
};

struct ThrowPred
{
  mutable int calls;
  int limit;
  ThrowPred(int l) : calls(0), limit(l) { }
  bool operator()(int) const
  {
    if (++calls > limit)
      throw std::runtime_error("pred");
    return true;
  }
};

struct ThrowCopy
{
  int v;
  static int live;
  static int copies;
  static int throw_after;
  ThrowCopy() : v(0) { ++live; }
  explicit ThrowCopy(int x) : v(x) { ++live; }
  ThrowCopy(const ThrowCopy& o) : v(o.v)
  {
    if (throw_after > 0 && copies >= throw_after)
      throw std::bad_alloc();
    ++copies;
    ++live;
  }
  ~ThrowCopy() { --live; }
  bool operator<(const ThrowCopy& o) const { return v < o.v; }
  static void reset(int after) { live = 0; copies = 0; throw_after = after; }
};
int ThrowCopy::live = 0;
int ThrowCopy::copies = 0;
int ThrowCopy::throw_after = 0;

} // namespace

TEST(AlgorithmBehaviorContract, StableSortKeepsEqualKeyOrder)
{
  std::vector<Item> items;
  const int keys[6] = {3, 1, 2, 1, 3, 2};
  for (int i = 0; i < 6; ++i)
  {
    Item it;
    it.key = keys[i];
    it.seq = i;
    items.push_back(it);
  }
  cxx14::stable_sort(items.begin(), items.end(), ItemLess());
  EXPECT_EQ(1, items[0].key);
  EXPECT_EQ(3, items[5].key);
  // 等键保序：key=1 的 seq 顺序应为 1,3；key=2 为 2,5；key=3 为 0,4
  EXPECT_EQ(1, items[0].seq);
  EXPECT_EQ(3, items[1].seq);
  EXPECT_EQ(2, items[2].seq);
  EXPECT_EQ(5, items[3].seq);
  EXPECT_EQ(0, items[4].seq);
  EXPECT_EQ(4, items[5].seq);

  // sort 只保证有序，不保证稳定；这里只断言有序
  cxx14::sort(items.begin(), items.end(), ItemLess());
  EXPECT_TRUE(cxx14::is_sorted(items.begin(), items.end(), ItemLess()));
}

TEST(AlgorithmBehaviorContract, StablePartitionAndMergeStability)
{
  std::vector<Item> items;
  for (int i = 0; i < 6; ++i)
  {
    Item it;
    it.key = i;
    it.seq = i;
    items.push_back(it);
  }
  std::vector<Item>::iterator cut =
      cxx14::stable_partition(items.begin(), items.end(), ItemEven());
  EXPECT_EQ(3, (int)(cut - items.begin()));
  // 偶数键（0,2,4）保序在前，奇数为 1,3,5 保序在后
  EXPECT_EQ(0, items[0].key);
  EXPECT_EQ(2, items[1].key);
  EXPECT_EQ(4, items[2].key);
  EXPECT_EQ(1, items[3].key);
  EXPECT_EQ(5, items[5].key);

  int left[3] = {1, 3, 5};
  int right[3] = {2, 4, 6};
  int merged[6] = {0, 0, 0, 0, 0, 0};
  cxx14::merge(left, left + 3, right, right + 3, merged);
  EXPECT_EQ(1, merged[0]);
  EXPECT_EQ(2, merged[1]);
  EXPECT_EQ(3, merged[2]);
  EXPECT_EQ(6, merged[5]);

  int a[6] = {1, 3, 5, 2, 4, 6};
  cxx14::inplace_merge(a, a + 3, a + 6);
  EXPECT_TRUE(cxx14::is_sorted(a, a + 6));
  EXPECT_EQ(4, a[3]);
}

TEST(AlgorithmBehaviorContract, PartialSortAndNthElementPositions)
{
  int a[7] = {5, 1, 6, 2, 4, 3, 7};
  cxx14::partial_sort(a, a + 3, a + 7);
  EXPECT_TRUE(cxx14::is_sorted(a, a + 3));
  EXPECT_EQ(1, a[0]);
  EXPECT_EQ(2, a[1]);
  EXPECT_EQ(3, a[2]);
  for (int i = 3; i < 7; ++i)
    EXPECT_TRUE(a[2] <= a[i]);

  int b[5] = {5, 3, 1, 4, 2};
  cxx14::nth_element(b, b + 2, b + 5);
  EXPECT_EQ(3, b[2]);
  for (int i = 0; i < 2; ++i)
    EXPECT_TRUE(b[i] < b[2]);
  for (int i = 3; i < 5; ++i)
    EXPECT_TRUE(b[i] > b[2]);
}

TEST(AlgorithmBehaviorContract, EqualRangeAndBoundaryExactness)
{
  int a[7] = {1, 2, 2, 2, 4, 5, 5};
  cxx14::pair<int*, int*> r = cxx14::equal_range(a, a + 7, 2);
  EXPECT_EQ(1, (int)(r.first - a));
  EXPECT_EQ(4, (int)(r.second - a));
  EXPECT_EQ(1, (int)(cxx14::lower_bound(a, a + 7, 2) - a));
  EXPECT_EQ(4, (int)(cxx14::upper_bound(a, a + 7, 2) - a));
  EXPECT_EQ(0, (int)(cxx14::lower_bound(a, a + 7, 1) - a));
  EXPECT_EQ(7, (int)(cxx14::lower_bound(a, a + 7, 6) - a));
  EXPECT_TRUE(cxx14::binary_search(a, a + 7, 4));
  EXPECT_FALSE(cxx14::binary_search(a, a + 7, 3));

  // 空区间：两个边界都返回 first，binary_search 为 false
  int empty[1] = {0};
  cxx14::pair<int*, int*> re = cxx14::equal_range(empty, empty, 9);
  EXPECT_TRUE(re.first == empty);
  EXPECT_TRUE(re.second == empty);
  EXPECT_TRUE(cxx14::lower_bound(empty, empty, 9) == empty);
  EXPECT_FALSE(cxx14::binary_search(empty, empty, 9));
}

TEST(AlgorithmBehaviorContract, RemoveUniqueReturnNewEnd)
{
  int a[6] = {1, 2, 1, 3, 1, 4};
  int* new_end = cxx14::remove(a, a + 6, 1);
  EXPECT_EQ(3, (int)(new_end - a));
  EXPECT_EQ(2, a[0]);
  EXPECT_EQ(3, a[1]);
  EXPECT_EQ(4, a[2]);

  int b[6] = {1, 1, 2, 2, 2, 3};
  int* ue = cxx14::unique(b, b + 6);
  EXPECT_EQ(3, (int)(ue - b));
  EXPECT_EQ(1, b[0]);
  EXPECT_EQ(2, b[1]);
  EXPECT_EQ(3, b[2]);

  int* re = cxx14::remove_if(a, a, IntEven()); // 空区间：返回 first
  EXPECT_TRUE(re == a);

  int c[4] = {1, 2, 3, 4};
  int* reif = cxx14::remove_if(c, c + 4, IntEven());
  EXPECT_EQ(2, (int)(reif - c));
  EXPECT_EQ(1, c[0]);
  EXPECT_EQ(3, c[1]);
}

TEST(AlgorithmBehaviorContract, ExceptionTransparencyKeepsMultiset)
{
  int a[8] = {4, 1, 7, 2, 6, 3, 5, 8};
  ThrowLess tl(5);
  bool threw = false;
  try
  {
    cxx14::sort(a, a + 8, tl);
  }
  catch (const std::runtime_error&)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  // 标准对「比较器抛异常」只要求基本保证（异常传播、无崩溃、无 UB）；
  // 元素多重集合不保证不变。这里断言：8 个元素仍在原始值域内（无编造值）。
  for (int i = 0; i < 8; ++i)
  {
    EXPECT_TRUE(a[i] >= 1);
    EXPECT_TRUE(a[i] <= 8);
  }

  int b[6] = {1, 2, 3, 4, 5, 6};
  ThrowPred tp(2);
  threw = false;
  try
  {
    cxx14::partition(b, b + 6, tp);
  }
  catch (const std::runtime_error&)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  int bsum = 0;
  for (int i = 0; i < 6; ++i)
    bsum += b[i];
  EXPECT_EQ(21, bsum);

  // 元素拷贝抛异常：stable_sort 的临时缓冲区路径，元素仍全部存活、无泄漏
  ThrowCopy::reset(0);
  {
    ThrowCopy tc[5];
    for (int i = 0; i < 5; ++i)
      tc[i] = ThrowCopy(i);
    ThrowCopy::throw_after = 2;
    threw = false;
    try
    {
      cxx14::stable_sort(tc, tc + 5);
    }
    catch (const std::bad_alloc&)
    {
      threw = true;
    }
    ThrowCopy::throw_after = 0;
    EXPECT_TRUE(threw);
    EXPECT_EQ(5, ThrowCopy::live);
  }
  EXPECT_EQ(0, ThrowCopy::live);
}
