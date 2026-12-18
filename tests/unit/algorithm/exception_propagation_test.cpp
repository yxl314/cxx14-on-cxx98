// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · 异常传播契约单元测试（1.1.5 异常规范审计）
//
// 口径：C++14 的 <algorithm>/<numeric> 公开函数全部可抛（无 noexcept），GCC 6.4
// 参考实现与 cxx14 算法头均未声明异常规范；因此用户回调（比较器/谓词/函数对象/
// 生成器/随机引擎/数值二元运算/元素赋值与 tag 移动）抛出的异常必须原样跨公开
// 入口传播，不得被吞掉、也不得在库内 throw() 边界触发 terminate。本用例对
// 排序/堆/二分/归并集合/最小最大/排列/修改序列/数值六个家族逐项验证该契约，
// 并覆盖两条易漏路径：
//   * __proxy_sort（cxx14::vector<bool> 代理引用迭代器）；
//   * move_if_noexcept 判定 nothrow_move=1 的 tag 移动路径（ThrowTag）。
// 详细审计结论见 docs/验证/1.1.5/algorithm.md。

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

namespace
{

struct boom
{
};

struct ThrowLess
{
  bool operator()(int a, int b) const
  {
    (void)a;
    (void)b;
    throw boom();
  }
};

struct ThrowPred
{
  bool operator()(int a) const
  {
    (void)a;
    throw boom();
  }
};

struct ThrowBinPred
{
  bool operator()(int a, int b) const
  {
    (void)a;
    (void)b;
    throw boom();
  }
};

struct ThrowUnary
{
  int operator()(int a) const
  {
    (void)a;
    throw boom();
  }
};

struct ThrowBinOp
{
  int operator()(int a, int b) const
  {
    (void)a;
    (void)b;
    throw boom();
  }
};

struct ThrowVoid
{
  void operator()(int a) const
  {
    (void)a;
    throw boom();
  }
};

struct ThrowGen
{
  int operator()() const { throw boom(); }
};

struct ThrowEngine
{
  unsigned long operator()(unsigned long n) const
  {
    (void)n;
    throw boom();
  }
};

// 无 tag 移动入口、拷贝赋值抛：move_if_noexcept 的 nothrow_move=0 回退分支，
// 也用于 remove/unique/reverse/rotate/swap_ranges/iter_swap 等“赋值/交换”路径。
struct ThrowAssign
{
  int v;
  ThrowAssign() : v(0) {}
  explicit ThrowAssign(int x) : v(x) {}
  ThrowAssign(const ThrowAssign& o) : v(o.v) {}
  ThrowAssign& operator=(const ThrowAssign&) { throw boom(); }
  bool operator==(const ThrowAssign& o) const { return v == o.v; }
};

struct ThrowAssignLess
{
  bool operator()(const ThrowAssign& a, const ThrowAssign& b) const
  {
    return a.v < b.v;
  }
};

// 有 tag 移动入口、tag 移动构造/赋值抛：move_if_noexcept 的 nothrow_move=1
// 乐观分支（tag 移动路径）必须传播异常而非 terminate。
struct ThrowTag
{
  int v;
  ThrowTag() : v(0) {}
  explicit ThrowTag(int x) : v(x) {}
  ThrowTag(const ThrowTag& o) : v(o.v) {}
  ThrowTag(const cxx14::tag<ThrowTag>&) { throw boom(); }
  ThrowTag& operator=(const ThrowTag& o)
  {
    v = o.v;
    return *this;
  }
  ThrowTag& operator=(const cxx14::tag<ThrowTag>&) { throw boom(); }
};

struct ThrowTagLess
{
  bool operator()(const ThrowTag& a, const ThrowTag& b) const
  {
    return a.v < b.v;
  }
};

class AlgorithmExceptionPropagation : public ::testing::Test
{
protected:
  int a[8];
  int b[8];
  int out[8];
  ThrowAssign ta[4];
  ThrowAssign tb[4];
  ThrowAssign to[4];
  ThrowAssign tu[4];
  ThrowTag tt[20];
  cxx14::vector<bool> vb;

  void SetUp()
  {
    const int src_a[8] = {5, 2, 7, 1, 8, 3, 6, 4};
    const int src_b[8] = {4, 6, 3, 8, 1, 7, 2, 5};
    for (int i = 0; i < 8; ++i)
      {
        a[i] = src_a[i];
        b[i] = src_b[i];
        out[i] = 0;
      }
    // ThrowAssign::operator= 必然抛异常，故 Fixture 初始化直接写成员 v，
    // 不走赋值（数组也不能在 mem-initializer 中整体初始化）。
    for (int i = 0; i < 4; ++i)
      {
        ta[i].v = i + 1;
        tb[i].v = i + 1;
        to[i].v = 0;
        tu[i].v = (i < 2) ? 1 : i;
      }
    for (int i = 0; i < 20; ++i)
      tt[i].v = 20 - i;
    for (int i = 0; i < 8; ++i)
      vb.push_back((i % 2) == 0);
  }
};

// 排序与选择：比较器抛。
TEST_F(AlgorithmExceptionPropagation, SortingFamily)
{
  EXPECT_THROW(cxx14::sort(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::stable_sort(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::partial_sort(a, a + 4, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::partial_sort_copy(a, a + 8, out, out + 4, ThrowLess()), boom);
  EXPECT_THROW(cxx14::nth_element(a, a + 3, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::is_sorted(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::is_sorted_until(a, a + 8, ThrowLess()), boom);
  // 代理引用迭代器 → __proxy_sort 路径。
  EXPECT_THROW(cxx14::sort(vb.begin(), vb.end(), ThrowLess()), boom);
}

// 堆家族：比较器抛。
TEST_F(AlgorithmExceptionPropagation, HeapFamily)
{
  EXPECT_THROW(cxx14::make_heap(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::push_heap(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::pop_heap(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::sort_heap(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::is_heap(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::is_heap_until(a, a + 8, ThrowLess()), boom);
}

// 二分、归并、集合、min/max、排列：比较器抛。
TEST_F(AlgorithmExceptionPropagation, BinarySearchMergeMinMaxPermutation)
{
  EXPECT_THROW(cxx14::lower_bound(a, a + 8, 3, ThrowLess()), boom);
  EXPECT_THROW(cxx14::upper_bound(a, a + 8, 3, ThrowLess()), boom);
  EXPECT_THROW(cxx14::equal_range(a, a + 8, 3, ThrowLess()), boom);
  EXPECT_THROW(cxx14::binary_search(a, a + 8, 3, ThrowLess()), boom);
  EXPECT_THROW(cxx14::merge(a, a + 4, b, b + 4, out, ThrowLess()), boom);
  EXPECT_THROW(cxx14::inplace_merge(a, a + 4, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::set_union(a, a + 4, b, b + 4, out, ThrowLess()), boom);
  EXPECT_THROW(cxx14::set_intersection(a, a + 4, b, b + 4, out, ThrowLess()), boom);
  EXPECT_THROW(cxx14::set_difference(a, a + 4, b, b + 4, out, ThrowLess()), boom);
  EXPECT_THROW(cxx14::set_symmetric_difference(a, a + 4, b, b + 4, out, ThrowLess()),
               boom);
  EXPECT_THROW(cxx14::includes(a, a + 4, b, b + 4, ThrowLess()), boom);
  EXPECT_THROW(cxx14::min(a[0], a[1], ThrowLess()), boom);
  EXPECT_THROW(cxx14::max(a[0], a[1], ThrowLess()), boom);
  EXPECT_THROW(cxx14::minmax(a[0], a[1], ThrowLess()), boom);
  EXPECT_THROW(cxx14::min_element(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::max_element(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::minmax_element(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::lexicographical_compare(a, a + 8, b, b + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::next_permutation(a, a + 8, ThrowLess()), boom);
  EXPECT_THROW(cxx14::prev_permutation(a, a + 8, ThrowLess()), boom);
}

// 谓词、函数对象、生成器、随机引擎抛。
TEST_F(AlgorithmExceptionPropagation, PredicatesAndFunctionObjects)
{
  EXPECT_THROW(cxx14::all_of(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::any_of(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::none_of(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::find_if(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::find_if_not(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::find_end(a, a + 8, b, b + 2, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::find_first_of(a, a + 8, b, b + 2, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::adjacent_find(a, a + 8, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::count_if(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::mismatch(a, a + 8, b, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::equal(a, a + 8, b, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::is_permutation(a, a + 8, b, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::search(a, a + 8, b, b + 2, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::search_n(a, a + 8, 2, 3, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::remove_if(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::remove_copy_if(a, a + 8, out, ThrowPred()), boom);
  EXPECT_THROW(cxx14::replace_if(a, a + 8, ThrowPred(), 3), boom);
  EXPECT_THROW(cxx14::replace_copy_if(a, a + 8, out, ThrowPred(), 3), boom);
  EXPECT_THROW(cxx14::unique(a, a + 8, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::unique_copy(a, a + 8, out, ThrowBinPred()), boom);
  EXPECT_THROW(cxx14::partition(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::stable_partition(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::partition_copy(a, a + 8, out, b, ThrowPred()), boom);
  EXPECT_THROW(cxx14::is_partitioned(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::partition_point(a, a + 8, ThrowPred()), boom);
  EXPECT_THROW(cxx14::for_each(a, a + 8, ThrowVoid()), boom);
  EXPECT_THROW(cxx14::transform(a, a + 8, out, ThrowUnary()), boom);
  EXPECT_THROW(cxx14::transform(a, a + 8, b, out, ThrowBinOp()), boom);
  EXPECT_THROW(cxx14::generate(a, a + 8, ThrowGen()), boom);
  EXPECT_THROW(cxx14::generate_n(a, 8, ThrowGen()), boom);
  ThrowEngine eng;
  EXPECT_THROW(cxx14::shuffle(a, a + 8, eng), boom);
}

// 元素赋值/交换异常（ThrowAssign：无 tag 移动入口 → move_if_noexcept 拷贝回退）。
TEST_F(AlgorithmExceptionPropagation, AssignmentAndSwapPaths)
{
  EXPECT_THROW(cxx14::copy(ta, ta + 4, to), boom);
  EXPECT_THROW(cxx14::copy_backward(ta, ta + 4, to + 4), boom);
  EXPECT_THROW(cxx14::copy_n(ta, 4, to), boom);
  EXPECT_THROW(cxx14::fill(ta, ta + 4, ThrowAssign(9)), boom);
  EXPECT_THROW(cxx14::fill_n(ta, 4, ThrowAssign(9)), boom);
  EXPECT_THROW(cxx14::remove(ta, ta + 4, ThrowAssign(2)), boom);
  // unique 需相邻重复，否则 adjacent_find 直接返回 __last 不触发赋值。
  EXPECT_THROW(cxx14::unique(tu, tu + 4), boom);
  EXPECT_THROW(cxx14::reverse(ta, ta + 4), boom);
  EXPECT_THROW(cxx14::rotate(ta, ta + 2, ta + 4), boom);
  EXPECT_THROW(cxx14::swap_ranges(ta, ta + 4, tb), boom);
  EXPECT_THROW(cxx14::iter_swap(ta, ta + 1), boom);
  EXPECT_THROW(cxx14::next_permutation(ta, ta + 3, ThrowAssignLess()), boom);
}

// tag 移动异常（ThrowTag：has_tag_ctor=1 → nothrow_move=1 → move_if_noexcept
// 走 tag 移动，异常须传播而非 terminate）。
TEST_F(AlgorithmExceptionPropagation, TagMovePaths)
{
  EXPECT_THROW(cxx14::iter_swap(tt, tt + 1), boom);
  EXPECT_THROW(cxx14::sort(tt, tt + 20, ThrowTagLess()), boom);
  EXPECT_THROW(cxx14::reverse(tt, tt + 20), boom);
}

// numeric 二元运算抛。
TEST_F(AlgorithmExceptionPropagation, NumericFamily)
{
  EXPECT_THROW(cxx14::accumulate(a, a + 8, 0, ThrowBinOp()), boom);
  EXPECT_THROW(cxx14::inner_product(a, a + 8, b, 0, ThrowBinOp(), ThrowBinOp()),
               boom);
  EXPECT_THROW(cxx14::partial_sum(a, a + 8, out, ThrowBinOp()), boom);
  EXPECT_THROW(cxx14::adjacent_difference(a, a + 8, out, ThrowBinOp()), boom);
}

}  // namespace
