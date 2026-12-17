// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/container/hunt_r1_c1_02_test.cpp
//
// HUNT-R1-C1-02（高）：`list::splice(pos, *this, first, last)` 在 pos == last
// 时静默丢节点 + 内存泄漏。
//
// 缺陷：C++14 std 对区间形式 splice 的前置条件只有「position 不在
// [first, last)」，因此 `pos == last` 是合法形态（把 [first,last) 搬到 last
// 之前 = no-op）。GCC 6.4 基线的 `_List_node_base::_M_transfer` 没有
// `this != last` 守卫：pos == last 时被搬区间被从主链接成自环、主链跳过该
// 区间 → 元素静默消失、节点泄漏，且 list 迭代器/引用悬空。libstdc++ 15 的
// `_M_transfer` 已有 `if (this != __last)` 守卫。
//
// 修复：`_M_transfer` 对齐 std 实现，`this == __last` 时不改链（no-op）；
// 调用方 splice 的 size 记账对自身 splice 是 inc+dec，净变化为 0。
//
// 回归判据（各形态在修复前均改变 size/内容）：
//   * 整表自 splice 到 end（pos == end == last）后 size/内容不变；
//   * 前缀 splice 到 pos == last 后 size/内容不变；
//   * splice 是纯节点转移：操作期间分配/释放计数零增量（O(1) 不分配承诺）；
//   * 其它 splice 重载（整表自 splice、单元素 no-op）与跨容器区间 splice
//     仍保持既有语义。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>
#include <new>

namespace
{

// 统计分配器：allocate/deallocate 计数。splice 是节点转移，标准保证
// O(1) 不分配/不拷贝；"操作前后未发生任何分配或释放" 是公开可观察量，
// 同时也是「节点未被摘链丢弃」的直接证据（丢节点时其内存不会释放）。
struct AllocCounters
{
  static long live_blocks;
  static long allocations;
  static long deallocations;

  static void reset()
  {
    live_blocks = 0;
    allocations = 0;
    deallocations = 0;
  }
};

long AllocCounters::live_blocks = 0;
long AllocCounters::allocations = 0;
long AllocCounters::deallocations = 0;

template <typename T>
class CountingAllocator
{
 public:
  typedef T value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;

  template <typename U>
  struct rebind
  {
    typedef CountingAllocator<U> other;
  };

  CountingAllocator() throw() {}
  CountingAllocator(const CountingAllocator&) throw() {}
  template <typename U>
  CountingAllocator(const CountingAllocator<U>&) throw() {}

  pointer allocate(size_type n, const void* = 0)
  {
    pointer p = static_cast<pointer>(::operator new(n * sizeof(T)));
    ++AllocCounters::allocations;
    ++AllocCounters::live_blocks;
    return p;
  }

  void deallocate(pointer p, size_type)
  {
    --AllocCounters::live_blocks;
    ++AllocCounters::deallocations;
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }

  void construct(pointer p, const T& value)
  {
    ::new (static_cast<void*>(p)) T(value);
  }

  void destroy(pointer p) { p->~T(); }
};

template <typename T, typename U>
bool operator==(const CountingAllocator<T>&, const CountingAllocator<U>&)
{
  return true;
}

template <typename T, typename U>
bool operator!=(const CountingAllocator<T>&, const CountingAllocator<U>&)
{
  return false;
}

typedef cxx14::list<int, CountingAllocator<int> > CountingList;

// 用 1..n 填充。
void fill_sequence(CountingList& values, int n)
{
  for (int i = 1; i <= n; ++i)
    values.push_back(i);
}

// 把 list 元素读入固定数组，返回实际个数；越界返回 capacity+1 作为失败哨兵。
std::size_t copy_elements(const CountingList& values, int* out,
                          std::size_t capacity)
{
  std::size_t n = 0;
  for (CountingList::const_iterator it = values.begin(); it != values.end();
       ++it)
  {
    if (n >= capacity)
      return capacity + 1;
    out[n++] = *it;
  }
  return n;
}

void expect_ascending(const CountingList& values, int from, int to)
{
  int out[16];
  std::size_t n = copy_elements(values, out, 16);
  ASSERT_EQ(static_cast<std::size_t>(to - from + 1), n);
  EXPECT_EQ(static_cast<std::size_t>(to - from + 1), values.size());
  for (int i = from; i <= to; ++i)
    EXPECT_EQ(i, out[i - from]);
}

}  // namespace

// REGRESSION: HUNT-R1-C1-02
TEST(ContainerRegression, HuntR1C102ListSpliceWholeRangeAtEndIsNoOp)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 3);

    long live_before = AllocCounters::live_blocks;
    long alloc_before = AllocCounters::allocations;
    long dealloc_before = AllocCounters::deallocations;

    // 修复前：size 变 0、内容全丢、3 个节点泄漏。
    values.splice(values.end(), values, values.begin(), values.end());

    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    expect_ascending(values, 1, 3);
    EXPECT_EQ(live_before, AllocCounters::live_blocks);
    EXPECT_EQ(alloc_before, AllocCounters::allocations);
    EXPECT_EQ(dealloc_before, AllocCounters::deallocations);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

// REGRESSION: HUNT-R1-C1-02
TEST(ContainerRegression, HuntR1C102ListSplicePrefixAtPositionEqualToLastIsNoOp)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 5);  // 1 2 3 4 5

    CountingList::iterator first = values.begin();
    CountingList::iterator last = first;
    ++last;
    ++last;  // last 指向 3，[first,last) = {1,2}

    long live_before = AllocCounters::live_blocks;

    // 修复前：size 变 3、内容变 {3,4,5}、{1,2} 两个节点泄漏。
    values.splice(last, values, first, last);

    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    expect_ascending(values, 1, 5);
    EXPECT_EQ(live_before, AllocCounters::live_blocks);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

// REGRESSION: HUNT-R1-C1-02
TEST(ContainerRegression, HuntR1C102ListSpliceSuffixAtEndIsNoOp)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 5);  // 1 2 3 4 5

    CountingList::iterator first = values.begin();
    ++first;
    ++first;  // first 指向 3：[first, last) = {3,4,5}，pos = end == last

    values.splice(values.end(), values, first, values.end());

    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    expect_ascending(values, 1, 5);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

// 其它 splice 重载的同类边界：整表自 splice 与单元素 no-op 形态仍合法。
// REGRESSION: HUNT-R1-C1-02
TEST(ContainerRegression, HuntR1C102OtherListSpliceBoundariesStillWork)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 4);  // 1 2 3 4

    values.splice(values.end(), values);  // 整表自 splice：no-op
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());

    CountingList::iterator i = values.begin();
    ++i;  // 指向 2
    values.splice(i, values, i);  // pos == i：no-op
    CountingList::iterator j = i;
    ++j;
    values.splice(j, values, i);  // pos == ++i：no-op
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    expect_ascending(values, 1, 4);

    // 合法的自 splice 重排仍生效（pos 不在 [first,last) 内）：把 {1} 移到 3 之前
    // → 2 1 3 4。
    CountingList::iterator one = values.begin();
    CountingList::iterator three = values.begin();
    ++three;
    ++three;
    CountingList::iterator two = one;
    ++two;
    values.splice(three, values, one, two);
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    int out[8];
    std::size_t n = copy_elements(values, out, 8);
    ASSERT_EQ(static_cast<std::size_t>(4), n);
    EXPECT_EQ(2, out[0]);
    EXPECT_EQ(1, out[1]);
    EXPECT_EQ(3, out[2]);
    EXPECT_EQ(4, out[3]);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

// 跨容器区间 splice 不受影响：节点转移、无分配、源/目标 size 与内容正确。
// REGRESSION: HUNT-R1-C1-02
TEST(ContainerRegression, HuntR1C102CrossContainerRangeSpliceStillWorks)
{
  AllocCounters::reset();
  {
    CountingList a;
    fill_sequence(a, 4);  // 1 2 3 4
    CountingList b;       // 空

    long live_before = AllocCounters::live_blocks;

    CountingList::iterator first = a.begin();
    ++first;  // 指向 2
    b.splice(b.begin(), a, first, a.end());  // b = {2,3,4}, a = {1}

    EXPECT_EQ(static_cast<std::size_t>(1), a.size());
    EXPECT_EQ(static_cast<std::size_t>(3), b.size());
    EXPECT_EQ(live_before, AllocCounters::live_blocks);

    int out[8];
    std::size_t na = copy_elements(a, out, 8);
    ASSERT_EQ(static_cast<std::size_t>(1), na);
    EXPECT_EQ(1, out[0]);
    std::size_t nb = copy_elements(b, out, 8);
    ASSERT_EQ(static_cast<std::size_t>(3), nb);
    EXPECT_EQ(2, out[0]);
    EXPECT_EQ(3, out[1]);
    EXPECT_EQ(4, out[2]);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}
