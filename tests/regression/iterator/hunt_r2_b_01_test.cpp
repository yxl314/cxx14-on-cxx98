// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/iterator/hunt_r2_b_01_test.cpp
//
// HUNT-R2-B-01（P3，编译级互操作一致性）：`iterator_category` 派生自
// `std::*_iterator_tag` 的宿主迭代器被 12 个算法入口拒绝。
//
// 缺陷形态（修复前）：本库 `iterator_detail::__host_iterator_tag` 只用**精确
// 全特化**归一 5 个宿主 tag，派生自 ::std::*_iterator_tag 的用户 tag
// （C++20 contiguous_iterator_tag 同族写法）原样保留；而 algorithm 的 tag 分派
// 重载集只接受 cxx14::*_iterator_tag，于是 stable_sort / reverse / rotate /
// any_of / none_of / find_end / remove_if / stable_partition / is_partitioned /
// next_permutation / prev_permutation / inplace_merge 共 12 个入口编译失败；
// 同一迭代器的 cxx14::distance/advance 却可用（宿主 tag 作形参，经
// derived-to-base 接受派生 tag）——同一归一层的两套口径不一致。
//
// 修复：__host_iterator_tag 对（类类型）tag 按 cxx14::is_base_of 从最派生类别
// 逐级归一（random_access > bidirectional > forward > input > output），exact
// std tag 的既有归一保留；非 std/cxx14 tag 仍原样保留（不削弱既有行为）。
//
// 回归判据：派生自 std tag 的随机访问迭代器必须让 12 个入口编译通过且结果与
// 标准语义一致；exact std tag 与派生自 cxx14 tag 的形态不得回退。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/iterator/iterator.hpp>

namespace hunt_r2_b_01
{

// 派生宿主 tag（合法宿主写法）：单继承 std::random_access_iterator_tag。
struct derived_host_tag : public ::std::random_access_iterator_tag
{
};

// 派生本库 tag：修复后仍必须原样保留（不得被宿主归一吞掉/误判）。
struct derived_cxx_tag : public ::cxx14::random_access_iterator_tag
{
};

// 随机访问迭代器（完整 RandomAccessIterator 表达式），类别 tag 由模板参数给出。
template <typename _Tag>
struct array_iterator
{
  typedef _Tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef int *pointer;
  typedef int &reference;

  int *p;

  array_iterator() : p(0) {}

  explicit array_iterator(int *q) : p(q) {}

  reference operator*() const { return *p; }

  pointer operator->() const { return p; }

  reference operator[](difference_type n) const { return p[n]; }

  array_iterator &operator++()
  {
    ++p;
    return *this;
  }

  array_iterator operator++(int)
  {
    array_iterator t(*this);
    ++p;
    return t;
  }

  array_iterator &operator--()
  {
    --p;
    return *this;
  }

  array_iterator operator--(int)
  {
    array_iterator t(*this);
    --p;
    return t;
  }

  array_iterator &operator+=(difference_type n)
  {
    p += n;
    return *this;
  }

  array_iterator &operator-=(difference_type n)
  {
    p -= n;
    return *this;
  }

  friend array_iterator operator+(array_iterator a, difference_type n)
  {
    return array_iterator(a.p + n);
  }

  friend array_iterator operator+(difference_type n, array_iterator a)
  {
    return array_iterator(a.p + n);
  }

  friend array_iterator operator-(array_iterator a, difference_type n)
  {
    return array_iterator(a.p - n);
  }

  friend difference_type operator-(array_iterator a, array_iterator b)
  {
    return a.p - b.p;
  }

  friend bool operator==(array_iterator a, array_iterator b)
  {
    return a.p == b.p;
  }

  friend bool operator!=(array_iterator a, array_iterator b)
  {
    return a.p != b.p;
  }

  friend bool operator<(array_iterator a, array_iterator b)
  {
    return a.p < b.p;
  }

  friend bool operator>(array_iterator a, array_iterator b)
  {
    return a.p > b.p;
  }

  friend bool operator<=(array_iterator a, array_iterator b)
  {
    return a.p <= b.p;
  }

  friend bool operator>=(array_iterator a, array_iterator b)
  {
    return a.p >= b.p;
  }
};

struct is_odd
{
  bool operator()(int x) const { return (x % 2) != 0; }
};

struct is_even
{
  bool operator()(int x) const { return (x % 2) == 0; }
};

// 前 n 个元素是否与期望数组完全一致。
::testing::AssertionResult prefix_equal(const int *actual, const int *expected,
                                        ::std::size_t n)
{
  for (::std::size_t i = 0; i < n; ++i)
    if (actual[i] != expected[i])
      return ::testing::AssertionFailure()
             << "at index " << i << ": got " << actual[i] << ", want "
             << expected[i];
  return ::testing::AssertionSuccess();
}

template <typename _Tag>
void fill(int *a, int n)
{
  for (int i = 0; i < n; ++i)
    a[i] = (i * 7 + 3) % 11;
}

// ---------------------------------------------------------------------------
// 12 个入口：派生自 std::random_access_iterator_tag 的宿主 tag 必须全部可用
// 且结果正确。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-B-01
TEST(IteratorRegression, HuntR2B01DerivedHostTagAlgorithmsWork)
{
  typedef array_iterator<derived_host_tag> It;

  // stable_sort / reverse / rotate：先排序再逆序再左旋 2。
  int a[7] = {5, 2, 8, 1, 9, 3, 7};
  It first(a), last(a + 7);
  cxx14::stable_sort(first, last);
  const int sorted[7] = {1, 2, 3, 5, 7, 8, 9};
  EXPECT_TRUE(prefix_equal(a, sorted, 7));

  cxx14::reverse(first, last);
  const int reversed[7] = {9, 8, 7, 5, 3, 2, 1};
  EXPECT_TRUE(prefix_equal(a, reversed, 7));

  cxx14::rotate(first, first + 2, last);
  const int rotated[7] = {7, 5, 3, 2, 1, 9, 8};
  EXPECT_TRUE(prefix_equal(a, rotated, 7));

  // any_of / none_of（按迭代器类别走 __find_if 的 random_access 分派）。
  int b[5] = {2, 4, 6, 8, 1};
  It bfirst(b), blast(b + 5);
  EXPECT_TRUE(cxx14::any_of(bfirst, blast, is_odd()));
  EXPECT_FALSE(cxx14::none_of(bfirst, blast, is_odd()));

  // find_end：{1,2,3,1,2} 中最后一次出现 {1,2} 的位置。
  int c[5] = {1, 2, 3, 1, 2};
  int d[2] = {1, 2};
  It cfirst(c), clast(c + 5);
  It dfirst(d), dlast(d + 2);
  It hit = cxx14::find_end(cfirst, clast, dfirst, dlast);
  EXPECT_EQ(3, static_cast<int>(hit - cfirst));

  // remove_if：奇数被搬到尾部，返回新逻辑终点。
  int e[6] = {1, 2, 3, 4, 5, 6};
  It efirst(e), elast(e + 6);
  It new_end = cxx14::remove_if(efirst, elast, is_odd());
  EXPECT_EQ(3, static_cast<int>(new_end - efirst));
  const int evens[3] = {2, 4, 6};
  EXPECT_TRUE(prefix_equal(e, evens, 3));

  // stable_partition / is_partitioned。
  int f[6] = {1, 2, 3, 4, 5, 6};
  It ffirst(f), flast(f + 6);
  EXPECT_FALSE(cxx14::is_partitioned(ffirst, flast, is_odd()));
  It bound = cxx14::stable_partition(ffirst, flast, is_odd());
  EXPECT_EQ(3, static_cast<int>(bound - ffirst));
  const int partitioned[6] = {1, 3, 5, 2, 4, 6};
  EXPECT_TRUE(prefix_equal(f, partitioned, 6));
  EXPECT_TRUE(cxx14::is_partitioned(ffirst, flast, is_odd()));

  // next_permutation / prev_permutation：{1,2,3} 的下/上一个人工排列。
  int g[3] = {1, 2, 3};
  It gfirst(g), glast(g + 3);
  EXPECT_TRUE(cxx14::next_permutation(gfirst, glast));
  const int next_perm[3] = {1, 3, 2};
  EXPECT_TRUE(prefix_equal(g, next_perm, 3));
  EXPECT_TRUE(cxx14::prev_permutation(gfirst, glast));
  const int back_perm[3] = {1, 2, 3};
  EXPECT_TRUE(prefix_equal(g, back_perm, 3));

  // inplace_merge：两段有序区间合并。
  int h[6] = {1, 4, 6, 2, 3, 5};
  It hfirst(h), hmiddle(h + 3), hlast(h + 6);
  cxx14::inplace_merge(hfirst, hmiddle, hlast);
  const int merged[6] = {1, 2, 3, 4, 5, 6};
  EXPECT_TRUE(prefix_equal(h, merged, 6));

  // 修改类入口也使用派生 tag 时，返回类型/写穿透仍成立。
  int k[4] = {4, 3, 2, 1};
  It kfirst(k), klast(k + 4);
  cxx14::sort(kfirst, klast);
  EXPECT_EQ(1, k[0]);
  EXPECT_EQ(4, k[3]);
}

// ---------------------------------------------------------------------------
// exact std tag 的既有归一不得削弱。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-B-01
TEST(IteratorRegression, HuntR2B01ExactHostTagStillNormalized)
{
  typedef array_iterator< ::std::random_access_iterator_tag> It;
  int a[5] = {5, 4, 3, 2, 1};
  It first(a), last(a + 5);
  cxx14::reverse(first, last);
  cxx14::sort(first, last);
  cxx14::rotate(first, first + 1, last);
  const int expected[5] = {2, 3, 4, 5, 1};
  EXPECT_TRUE(prefix_equal(a, expected, 5));
  EXPECT_EQ(4, static_cast<int>(cxx14::distance(first, last)) - 1);
}

// ---------------------------------------------------------------------------
// 派生自 cxx14::*_iterator_tag 的用户 tag 仍原样保留（不被宿主归一吞掉）。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-B-01
TEST(IteratorRegression, HuntR2B01DerivedCxxTagStillSupported)
{
  typedef array_iterator<derived_cxx_tag> It;
  int a[4] = {4, 3, 2, 1};
  It first(a), last(a + 4);
  cxx14::reverse(first, last);
  const int reversed[4] = {1, 2, 3, 4};
  EXPECT_TRUE(prefix_equal(a, reversed, 4));
  cxx14::rotate(first, first + 1, last);
  const int rotated[4] = {2, 3, 4, 1};
  EXPECT_TRUE(prefix_equal(a, rotated, 4));
}

// ---------------------------------------------------------------------------
// distance / advance / next / prev 与算法入口同一口径（修复前即可用，防回退）。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-B-01
TEST(IteratorRegression, HuntR2B01DistanceAdvanceDerivedHostTag)
{
  typedef array_iterator<derived_host_tag> It;
  int a[6] = {0, 1, 2, 3, 4, 5};
  It first(a), last(a + 6);
  EXPECT_EQ(6, static_cast<int>(cxx14::distance(first, last)));

  It it(a);
  cxx14::advance(it, 4);
  EXPECT_EQ(4, static_cast<int>(it - first));
  EXPECT_EQ(5, *cxx14::next(it));
  EXPECT_EQ(3, *cxx14::prev(it));

  // 派生 tag 与 exact std tag 的归一结果一致：同一 distance/advance 语义下
  // 派生 tag 迭代器也走 O(1) 的随机访问分支（--/+ 表达式可用即证明分派正确）。
  It mid = first + 3;
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(first, mid)));
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(mid, last)));
}

} // namespace hunt_r2_b_01
