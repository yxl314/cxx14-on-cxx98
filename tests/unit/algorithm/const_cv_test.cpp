// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：1.1.1 属性轮 —— const / volatile / mutable 矩阵。
//
// 覆盖（docs/验证/1.1.1/algorithm.md）：
//   * const 容器对象 -> const_iterator；只读算法全族对 const_iterator 的可用性
//     （vector 随机访问 / list 双向 / forward_list 单向 / deque / vector<bool> 代理）；
//   * 宿主 std 容器 const_iterator 互操作；
//   * const 限定的迭代器对象（顶层 const，按值传递后仍可写）；
//   * const 比较器/谓词/生成器对象（仅 const operator()）传入变异算法；
//   * mutable 状态可调用对象经 for_each 返回值的可观察性；
//   * const 对象上 min/max 的 const T& 返回身份、minmax 的引用对（1.1.1 P0）；
//   * volatile 只读源的只读算法可用性（C++14 std 同样接受）；
//   * 只读算法从 const_iterator 源写入可变输出区间（copy/transform/numeric）。
#include <gtest/gtest.h>

#include <cstddef>
#include <deque>
#include <vector>

#include <cxx14/cstddef.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>

namespace
{

struct const_less
{
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

struct const_greater
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

struct const_is_even
{
  bool operator()(int value) const { return (value % 2) == 0; }
};

struct const_square
{
  int operator()(int value) const { return value * value; }
};

struct const_generator
{
  mutable int state;
  const_generator() : state(0) { }
  int operator()() const { return state++; }
};

/* mutable 成员 + const operator()：for_each 返回的副本必须带调用计数。 */
struct mutable_counter
{
  mutable int calls;
  mutable_counter() : calls(0) { }
  void operator()(int) const { ++calls; }
};

/* 非可拷贝 const 值（P0 回归用；C++14 minmax 只持引用）。 */
class noncopyable_value
{
public:
  explicit noncopyable_value(int value) : _value(value) { }
  int value() const { return _value; }

private:
  noncopyable_value(const noncopyable_value&);
  noncopyable_value& operator=(const noncopyable_value&);
  int _value;
};

bool operator<(const noncopyable_value& lhs, const noncopyable_value& rhs)
{ return lhs.value() < rhs.value(); }

struct noncopyable_greater
{
  bool operator()(const noncopyable_value& lhs,
                  const noncopyable_value& rhs) const
  { return lhs.value() > rhs.value(); }
};

cxx14::vector<int> make_vector()
{
  const int values[] = { 3, 1, 4, 1, 5, 9, 2, 6 };
  return cxx14::vector<int>(values, values + 8);
}

} // namespace

TEST(AlgorithmConstCv, ConstVectorReadOnlyAlgorithms)
{
  const cxx14::vector<int> values = make_vector();
  cxx14::vector<int>::const_iterator first = values.begin();
  cxx14::vector<int>::const_iterator last = values.end();
  ASSERT_EQ(cxx14::size_t(8), values.size());

  EXPECT_EQ(first + 2, cxx14::find(first, last, 4));
  EXPECT_EQ(first + 2, cxx14::find_if(first, last, const_is_even()));
  EXPECT_EQ(2, cxx14::count(first, last, 1));
  EXPECT_EQ(3, cxx14::count_if(first, last, const_is_even()));
  EXPECT_TRUE(cxx14::any_of(first, last, const_is_even()));
  EXPECT_FALSE(cxx14::all_of(first, last, const_is_even()));
  EXPECT_FALSE(cxx14::is_sorted(first, last));
  EXPECT_EQ(first + 1, cxx14::min_element(first, last));
  EXPECT_EQ(first + 5, cxx14::max_element(first, last));
  EXPECT_EQ(9, *cxx14::max_element(first, last));
  EXPECT_EQ(31, cxx14::accumulate(first, last, 0));
  EXPECT_TRUE(cxx14::equal(first, last, values.begin()));
  EXPECT_EQ(last, cxx14::mismatch(first, last, values.begin()).first);
  EXPECT_TRUE(cxx14::is_permutation(first, last, values.begin()));
  EXPECT_EQ(first, cxx14::search(first, last, values.begin(), values.begin() + 1));
  EXPECT_EQ(first, cxx14::find_end(first, last, values.begin(), values.begin() + 1));
  EXPECT_EQ(last, cxx14::adjacent_find(first, last));
  EXPECT_EQ(first + 1, cxx14::is_sorted_until(first, last));
  EXPECT_EQ(173, cxx14::inner_product(first, last, values.begin(), 0));

  /* const 对象下标为 const_reference，与底层对象同址。 */
  const int& element = values[1];
  EXPECT_EQ(&values[1], &element);
  EXPECT_EQ(1, element);
}

TEST(AlgorithmConstCv, ConstVectorCopyToMutableOutput)
{
  const cxx14::vector<int> values = make_vector();
  int out[8] = { 0 };
  cxx14::copy(values.begin(), values.end(), out);
  EXPECT_EQ(3, out[0]);
  EXPECT_EQ(6, out[7]);

  int only_even[8] = { 0 };
  EXPECT_EQ(only_even + 3,
            cxx14::copy_if(values.begin(), values.end(), only_even,
                           const_is_even()));

  cxx14::copy_backward(values.begin(), values.end(), out + 8);
  EXPECT_EQ(3, out[0]);
  EXPECT_EQ(6, out[7]);

  int squares[8] = { 0 };
  cxx14::transform(values.begin(), values.end(), squares, const_square());
  EXPECT_EQ(9, squares[0]);
  EXPECT_EQ(36, squares[7]);

  int prefix[8] = { 0 };
  EXPECT_EQ(prefix + 8, cxx14::partial_sum(values.begin(), values.end(), prefix));
  EXPECT_EQ(3, prefix[0]);
  EXPECT_EQ(31, prefix[7]);

  int differences[8] = { 0 };
  EXPECT_EQ(differences + 8,
            cxx14::adjacent_difference(values.begin(), values.end(), differences));
  EXPECT_EQ(3, differences[0]);
  EXPECT_EQ(-2, differences[1]);

  int replaced[8] = { 0 };
  EXPECT_EQ(replaced + 8,
            cxx14::replace_copy(values.begin(), values.end(), replaced, 1, 0));
  EXPECT_EQ(0, replaced[1]);
}

TEST(AlgorithmConstCv, ConstIteratorCategories)
{
  /* 双向（list）const_iterator */
  const cxx14::vector<int> source = make_vector();
  const cxx14::list<int> listed(source.begin(), source.end());
  cxx14::list<int>::const_iterator lit = listed.begin();
  cxx14::list<int>::const_iterator lend = listed.end();
  EXPECT_EQ(2, cxx14::count(lit, lend, 1));
  EXPECT_EQ(9, *cxx14::max_element(lit, lend));
  EXPECT_EQ(1, cxx14::distance(lit, cxx14::min_element(lit, lend)));
  cxx14::list<int>::const_iterator needle_first = lit;
  cxx14::list<int>::const_iterator needle_last = lit;
  ++needle_last;
  ++needle_last;
  EXPECT_EQ(0, cxx14::distance(lit,
                               cxx14::search(lit, lend, needle_first,
                                             needle_last)));

  /* 单向（forward_list）const_iterator */
  const cxx14::forward_list<int> forwarded = cxx14::forward_list<int>(8, 4);
  EXPECT_EQ(8, cxx14::count(forwarded.begin(), forwarded.end(), 4));
  EXPECT_EQ(forwarded.begin(), cxx14::min_element(forwarded.begin(),
                                                  forwarded.end()));

  /* 随机访问（deque）const_iterator */
  const cxx14::deque<int> dequeued = cxx14::deque<int>(6, 7);
  EXPECT_EQ(6, cxx14::count(dequeued.begin(), dequeued.end(), 7));
  EXPECT_EQ(0, cxx14::distance(dequeued.begin(),
                               cxx14::lower_bound(dequeued.begin(),
                                                  dequeued.end(), 7)));
}

TEST(AlgorithmConstCv, ConstArrayAndPointerIterators)
{
  const int values[6] = { 4, 2, 9, 2, 7, 2 };
  const int* first = values;
  const int* last = values + 6;
  EXPECT_EQ(values + 2, cxx14::find(first, last, 9));
  EXPECT_EQ(3, cxx14::count(first, last, 2));
  EXPECT_EQ(values + 1, cxx14::min_element(first, last));
  EXPECT_EQ(values + 2, cxx14::max_element(first, last));
  EXPECT_FALSE(cxx14::is_sorted(first, last));
  EXPECT_EQ(26, cxx14::accumulate(first, last, 0));
  const int other[3] = { 4, 2, 9 };
  EXPECT_FALSE(cxx14::lexicographical_compare(first, first + 3,
                                              other, other + 3));
  EXPECT_TRUE(cxx14::equal(first, first + 3, other));
}

TEST(AlgorithmConstCv, ConstProxyVectorBoolIterators)
{
  cxx14::vector<bool> bits;
  for (int i = 0; i < 10; ++i) bits.push_back((i % 3) == 0);
  const cxx14::vector<bool>& cbits = bits;
  cxx14::vector<bool>::const_iterator first = cbits.begin();
  cxx14::vector<bool>::const_iterator last = cbits.end();

  EXPECT_EQ(4, cxx14::count(first, last, true));
  EXPECT_EQ(0, cxx14::distance(first, cxx14::find(first, last, true)));
  EXPECT_TRUE(cxx14::equal(first, last, bits.begin()));
  EXPECT_EQ(4, cxx14::accumulate(first, last, 0));
  EXPECT_TRUE(*cxx14::max_element(first, last));
  EXPECT_EQ(10, cxx14::distance(first,
                                cxx14::mismatch(first, last, bits.begin()).first));
  /* const 代理下标按值返回 bool（C++14 语义） */
  EXPECT_TRUE(cbits[0]);
  EXPECT_FALSE(cbits[1]);
}

TEST(AlgorithmConstCv, HostStdConstIteratorInterop)
{
  std::vector<int> host;
  host.push_back(5);
  host.push_back(1);
  host.push_back(4);
  host.push_back(1);
  const std::vector<int>& chost = host;
  EXPECT_EQ(chost.begin() + 1, cxx14::min_element(chost.begin(), chost.end()));
  EXPECT_EQ(chost.begin(), cxx14::max_element(chost.begin(), chost.end()));
  EXPECT_EQ(2, cxx14::count(chost.begin(), chost.end(), 1));
  EXPECT_EQ(11, cxx14::accumulate(chost.begin(), chost.end(), 0));
  EXPECT_FALSE(cxx14::is_sorted(chost.begin(), chost.end()));

  std::deque<int> host_list(host.begin(), host.end());
  const std::deque<int>& chost_list = host_list;
  EXPECT_EQ(2, cxx14::count(chost_list.begin(), chost_list.end(), 1));
  std::deque<int>::const_iterator host_min =
      cxx14::min_element(chost_list.begin(), chost_list.end());
  EXPECT_EQ(1, *host_min);
  EXPECT_EQ(1, cxx14::distance(chost_list.begin(), host_min));
}

TEST(AlgorithmConstCv, ConstQualifiedIteratorObjects)
{
  cxx14::vector<int> values = make_vector();
  /* 顶层 const 的迭代器对象：按值传参只复制，算法内部仍可写。 */
  const cxx14::vector<int>::iterator first = values.begin();
  cxx14::sort(first, values.end());
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));

  const cxx14::vector<int>::iterator again = values.begin();
  cxx14::reverse(again, values.end());
  EXPECT_TRUE(cxx14::is_sorted(values.rbegin(), values.rend()));
}

TEST(AlgorithmConstCv, ConstComparatorObjects)
{
  const const_less less_object = const_less();
  const const_greater greater_object = const_greater();
  int values[6] = { 4, 1, 6, 3, 2, 5 };

  cxx14::sort(values, values + 6, less_object);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6, less_object));
  cxx14::sort(values, values + 6, greater_object);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6, greater_object));

  cxx14::stable_sort(values, values + 6, less_object);
  EXPECT_EQ(1, values[0]);
  cxx14::inplace_merge(values, values + 3, values + 6, less_object);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 6, less_object));

  EXPECT_EQ(1, (cxx14::min)(3, 1, less_object));
  EXPECT_EQ(3, (cxx14::max)(3, 1, less_object));
  EXPECT_EQ(1, (cxx14::minmax)(3, 1, less_object).first);
  EXPECT_EQ(values + 1, cxx14::lower_bound(values, values + 6, 2, less_object));
  EXPECT_TRUE(cxx14::binary_search(values, values + 6, 2, less_object));

  const int left[3] = { 1, 2, 3 };
  const int right[3] = { 1, 3, 4 };
  EXPECT_TRUE(cxx14::includes(left, left + 3, right, right + 2, less_object));
  EXPECT_TRUE(cxx14::lexicographical_compare(left, left + 3,
                                             right, right + 3, less_object));
}

TEST(AlgorithmConstCv, ConstPredicateObjects)
{
  const const_is_even is_even = const_is_even();
  const cxx14::vector<int> values = make_vector();

  EXPECT_EQ(3, cxx14::count_if(values.begin(), values.end(), is_even));
  EXPECT_TRUE(cxx14::any_of(values.begin(), values.end(), is_even));
  EXPECT_FALSE(cxx14::all_of(values.begin(), values.end(), is_even));
  EXPECT_EQ(values.begin() + 2, cxx14::find_if(values.begin(),
                                               values.end(), is_even));

  int out[8] = { 0 };
  EXPECT_EQ(out + 3, cxx14::copy_if(values.begin(), values.end(), out,
                                    is_even));
  EXPECT_EQ(out + 5, cxx14::remove_copy_if(values.begin(), values.end(), out,
                                           is_even));

  cxx14::vector<int> partitioned(values);
  cxx14::partition(partitioned.begin(), partitioned.end(), is_even);
  EXPECT_TRUE(cxx14::is_partitioned(partitioned.begin(), partitioned.end(),
                                    is_even));
  cxx14::stable_partition(partitioned.begin(), partitioned.end(), is_even);
  EXPECT_TRUE(cxx14::is_partitioned(partitioned.begin(), partitioned.end(),
                                    is_even));
  EXPECT_EQ(5, cxx14::remove_if(partitioned.begin(), partitioned.end(),
                                is_even) - partitioned.begin());
}

TEST(AlgorithmConstCv, MutableStateThroughConstCallable)
{
  const cxx14::vector<int> values = make_vector();
  const mutable_counter seed;
  mutable_counter result = cxx14::for_each(values.begin(), values.end(), seed);
  EXPECT_EQ(8, result.calls);      /* C++14 for_each 返回携带状态的副本 */

  const const_generator generator;
  int generated[4] = { 0 };
  cxx14::generate(generated, generated + 4, generator);
  EXPECT_EQ(0, generated[0]);
  EXPECT_EQ(3, generated[3]);
}

TEST(AlgorithmConstCv, ConstObjectMinMaxReferenceSemantics)
{
  const int small = 1;
  const int large = 9;
  const int& minimum = (cxx14::min)(small, large);
  const int& maximum = (cxx14::max)(small, large);
  EXPECT_EQ(&small, &minimum);
  EXPECT_EQ(&large, &maximum);

  /* 1.1.1 P0：minmax 返回 pair<const T&, const T&>（C++14 语义），身份保留。 */
  cxx14::pair<const int&, const int&> result = (cxx14::minmax)(small, large);
  EXPECT_EQ(&small, &result.first);
  EXPECT_EQ(&large, &result.second);

  const noncopyable_value noncopyable_small(3);
  const noncopyable_value noncopyable_large(8);
  cxx14::pair<const noncopyable_value&, const noncopyable_value&>
      noncopyable_result = (cxx14::minmax)(noncopyable_small,
                                           noncopyable_large);
  EXPECT_EQ(&noncopyable_small, &noncopyable_result.first);
  EXPECT_EQ(&noncopyable_large, &noncopyable_result.second);
  EXPECT_EQ(&noncopyable_small, &(cxx14::min)(noncopyable_small,
                                              noncopyable_large));
  EXPECT_EQ(&noncopyable_large, &(cxx14::max)(noncopyable_small,
                                              noncopyable_large));

  /* 比较器版引用身份。 */
  cxx14::pair<const int&, const int&> reversed =
      (cxx14::minmax)(small, large, const_greater());
  EXPECT_EQ(&large, &reversed.first);
  EXPECT_EQ(&small, &reversed.second);
}

TEST(AlgorithmConstCv, VolatileReadOnlySources)
{
  /* volatile 只读源：C++14 <algorithm> 的只读算法同样接受（无 const 限制）。 */
  volatile int values[5] = { 4, 2, 9, 2, 7 };
  volatile int* first = values;
  volatile int* last = values + 5;

  /* gtest 1.8.1 的指针打印器不能实例化 volatile 指针，故用 bool 比较。 */
  volatile int* found = cxx14::find(first, last, 9);
  EXPECT_TRUE(found == values + 2);
  EXPECT_EQ(2, cxx14::count(first, last, 2));
  volatile int* minimum = cxx14::min_element(first, last);
  EXPECT_TRUE(minimum == values + 1);
  volatile int* maximum = cxx14::max_element(first, last);
  EXPECT_TRUE(maximum == values + 2);
  EXPECT_EQ(24, cxx14::accumulate(first, last, 0));
  EXPECT_FALSE(cxx14::is_sorted(first, last));
}
