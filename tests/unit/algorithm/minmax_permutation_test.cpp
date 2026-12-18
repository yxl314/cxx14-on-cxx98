// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：极值 / 字典序比较 / 排列生成（docs/test-contract/
// algorithm.md 第 79–87 行）。
//
// 契约驱动：返回引用语义（min/max 返回 const T&、minmax 返回
// pair<const T&, const T&>，1.1.1 由按值 pair 修复为与 C++14 一致的引用对）、
// 首个极值位置、空区间边界、minmax_element 的 3n/2 比较上界、排列回绕。
#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_greater;
using algorithm_test_support::counting_less;
using algorithm_test_support::operation_counters;

struct greater_compare
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

int offset(cxx14::vector<int>::const_iterator begin,
           cxx14::vector<int>::const_iterator it)
{
  return static_cast<int>(it - begin);
}

cxx14::vector<int> permutation_vector(int first, int second, int third)
{
  cxx14::vector<int> out;
  out.push_back(first);
  out.push_back(second);
  out.push_back(third);
  return out;
}

} // namespace

// CONTRACT: algorithm:79
TEST(AlgorithmMinMaxPermutation, MinTwoValueReferenceSemantics)
{
  const int small = 1;
  const int large = 2;

  const int& minimum = (cxx14::min)(small, large);
  EXPECT_EQ(1, minimum);
  EXPECT_EQ(&small, &minimum);                 // 返回较小者本身的引用

  // 相等时返回第一个实参（与 std::min 的值语义一致）。
  const int first = 5;
  const int second = 5;
  EXPECT_EQ(&first, &(cxx14::min)(first, second));

  // 谓词版（greater 语义下 "较小" = 数值较大）。
  EXPECT_EQ(2, (cxx14::min)(small, large, counting_greater()));
  EXPECT_EQ(1, (cxx14::min)(small, large, counting_less()));
}

// CONTRACT: algorithm:80
TEST(AlgorithmMinMaxPermutation, MaxTwoValueReferenceSemantics)
{
  const int small = 1;
  const int large = 2;

  const int& maximum = (cxx14::max)(small, large);
  EXPECT_EQ(2, maximum);
  EXPECT_EQ(&large, &maximum);

  const int first = 5;
  const int second = 5;
  EXPECT_EQ(&first, &(cxx14::max)(first, second));

  EXPECT_EQ(1, (cxx14::max)(small, large, counting_greater()));
  EXPECT_EQ(2, (cxx14::max)(small, large, counting_less()));
}

// CONTRACT: algorithm:81
TEST(AlgorithmMinMaxPermutation, MinElementFirstOccurrence)
{
  int values[] = { 4, 2, 3, 2, 1 };
  cxx14::vector<int> sequence(values, values + 5);

  EXPECT_EQ(4, offset(sequence.begin(),
      cxx14::min_element(sequence.begin(), sequence.end())));

  int duplicate_values[] = { 2, 1, 1, 3 };
  cxx14::vector<int> duplicate(duplicate_values, duplicate_values + 4);
  EXPECT_EQ(1, offset(duplicate.begin(),
      cxx14::min_element(duplicate.begin(), duplicate.end())));  // 首个极小
  EXPECT_TRUE(cxx14::min_element(sequence.begin(), sequence.begin())
              == sequence.begin());                              // 空区间

  // 谓词版：greater 语义下最小 = 数值最大。
  EXPECT_EQ(0, offset(sequence.begin(),
      cxx14::min_element(sequence.begin(), sequence.end(),
                         counting_greater())));
  EXPECT_TRUE(cxx14::min_element(sequence.begin(), sequence.begin(),
                                 counting_greater())
              == sequence.begin());
}

// CONTRACT: algorithm:82
TEST(AlgorithmMinMaxPermutation, MaxElementFirstOccurrence)
{
  int values[] = { 4, 2, 5, 5, 1 };
  cxx14::vector<int> sequence(values, values + 5);

  EXPECT_EQ(2, offset(sequence.begin(),
      cxx14::max_element(sequence.begin(), sequence.end())));   // 首个极大
  EXPECT_TRUE(cxx14::max_element(sequence.begin(), sequence.begin())
              == sequence.begin());

  // greater 语义下"最大" = 数值最小：1 在索引 4。
  EXPECT_EQ(4, offset(sequence.begin(),
      cxx14::max_element(sequence.begin(), sequence.end(),
                         counting_greater())));
  EXPECT_TRUE(cxx14::max_element(sequence.begin(), sequence.begin(),
                                 counting_greater())
              == sequence.begin());
}

// CONTRACT: algorithm:83
TEST(AlgorithmMinMaxPermutation, MinMaxElementAllSizesAndComplexity)
{
  for (int n = 0; n <= 10; ++n)
    {
      cxx14::vector<int> sequence;
      for (int i = 0; i < n; ++i) sequence.push_back((i * 7 + 3) % (n + 1));
      const int expected_min = n == 0 ? 0 : *cxx14::min_element(
          sequence.begin(), sequence.end());
      const int expected_max = n == 0 ? 0 : *cxx14::max_element(
          sequence.begin(), sequence.end());

      operation_counters counters;
      counting_less less(&counters);
      cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
          result = cxx14::minmax_element(sequence.begin(), sequence.end(),
                                         less);
      if (n == 0)
        {
          EXPECT_TRUE(result.first == sequence.end());
          EXPECT_TRUE(result.second == sequence.end());          // 空 = {last,last}
          EXPECT_EQ(0, counters.comparisons);
        }
      else
        {
          EXPECT_EQ(expected_min, *result.first);
          EXPECT_EQ(expected_max, *result.second);
          // 复杂度契约：比较次数 ≤ ceil(3(n-1)/2)。
          EXPECT_LE(counters.comparisons, (3 * (n - 1) + 1) / 2);
        }
    }

  // 谓词版 + 首个极值位置。
  int values[] = { 2, 1, 2, 3, 1 };
  cxx14::vector<int> sequence(values, values + 5);
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      result = cxx14::minmax_element(sequence.begin(), sequence.end(),
                                     counting_less());
  EXPECT_EQ(1, offset(sequence.begin(), result.first));
  EXPECT_EQ(3, offset(sequence.begin(), result.second));
  EXPECT_EQ(1, *result.first);
  EXPECT_EQ(3, *result.second);
}

// CONTRACT: algorithm:84
TEST(AlgorithmMinMaxPermutation, MinMaxReturnsValuePair)
{
  // 1.1.1 起返回 pair<const T&, const T&>（C++14 语义）；本用例锁定旧调用点
  // 的按值 pair 转换仍可用（pair<const T&,const T&> -> pair<T,T> 拷贝构造）。
  const int small = 1;
  const int large = 2;
  cxx14::pair<int, int> result = (cxx14::minmax)(small, large);
  EXPECT_EQ(1, result.first);
  EXPECT_EQ(2, result.second);

  const int first = 5;
  const int second = 5;
  cxx14::pair<int, int> tie = (cxx14::minmax)(first, second);
  EXPECT_EQ(5, tie.first);
  EXPECT_EQ(5, tie.second);

  // 谓词版：greater 语义下 (min,max) = (数值大, 数值小)。
  cxx14::pair<int, int> reversed = (cxx14::minmax)(small, large,
                                                   counting_greater());
  EXPECT_EQ(2, reversed.first);
  EXPECT_EQ(1, reversed.second);
}

// CONTRACT: algorithm:84
TEST(AlgorithmMinMaxPermutation, MinMaxReturnsReferencePair)
{
  // 1.1.1 P0 回归：C++14 std::minmax 返回 pair<const T&, const T&>。
  // 旧实现按值返回 pair<T,T>：(a) 丢失实参身份与 const 属性；
  // (b) 额外要求 T 可拷贝，const 非可拷贝对象不可用。
  const int small = 1;
  const int large = 2;
  cxx14::pair<const int&, const int&> result =
      (cxx14::minmax)(small, large);
  EXPECT_EQ(1, result.first);
  EXPECT_EQ(2, result.second);
  EXPECT_EQ(&small, &result.first);   // 引用身份：指向实参本身
  EXPECT_EQ(&large, &result.second);

  // 并列时返回 (a, b)（[alg.min.max]），身份同样保留。
  const int first = 5;
  const int second = 5;
  cxx14::pair<const int&, const int&> tie =
      (cxx14::minmax)(first, second);
  EXPECT_EQ(&first, &tie.first);
  EXPECT_EQ(&second, &tie.second);

  // 比较器版同样返回引用对；greater 语义下 comp(b,a) 为真 → (b, a)。
  cxx14::pair<const int&, const int&> reversed =
      (cxx14::minmax)(small, large, counting_greater());
  EXPECT_EQ(&large, &reversed.first);
  EXPECT_EQ(&small, &reversed.second);
}

namespace
{

// const 非可拷贝类型：C++14 minmax 只持引用，不要求 T 可拷贝。
class noncopyable_const_value
{
public:
  explicit noncopyable_const_value(int value) : _value(value) { }
  int value() const { return _value; }

private:
  noncopyable_const_value(const noncopyable_const_value&);
  noncopyable_const_value& operator=(const noncopyable_const_value&);
  int _value;
};

bool operator<(const noncopyable_const_value& lhs,
               const noncopyable_const_value& rhs)
{ return lhs.value() < rhs.value(); }

struct noncopyable_greater
{
  bool operator()(const noncopyable_const_value& lhs,
                  const noncopyable_const_value& rhs) const
  { return lhs.value() > rhs.value(); }
};

} // namespace

// CONTRACT: algorithm:84
TEST(AlgorithmMinMaxPermutation, MinMaxAcceptsConstNonCopyableValues)
{
  // 1.1.1 P0 回归：const 非可拷贝对象必须可传给 minmax（C++14 语义）。
  const noncopyable_const_value small(3);
  const noncopyable_const_value large(8);

  cxx14::pair<const noncopyable_const_value&, const noncopyable_const_value&>
      result = (cxx14::minmax)(small, large);
  EXPECT_EQ(3, result.first.value());
  EXPECT_EQ(8, result.second.value());
  EXPECT_EQ(&small, &result.first);
  EXPECT_EQ(&large, &result.second);

  cxx14::pair<const noncopyable_const_value&, const noncopyable_const_value&>
      reversed = (cxx14::minmax)(small, large, noncopyable_greater());
  EXPECT_EQ(8, reversed.first.value());
  EXPECT_EQ(3, reversed.second.value());

  // min/max 同样不得要求可拷贝，且返回实参本身的引用。
  EXPECT_EQ(&small, &(cxx14::min)(small, large));
  EXPECT_EQ(&large, &(cxx14::max)(small, large));
}

// CONTRACT: algorithm:85
TEST(AlgorithmMinMaxPermutation, LexicographicalCompare)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int prefix_values[] = { 1, 2 };
  cxx14::vector<int> prefix(prefix_values, prefix_values + 2);
  int equal_values[] = { 1, 2, 3 };
  cxx14::vector<int> equal_sequence(equal_values, equal_values + 3);
  int first_difference_values[] = { 1, 2, 9 };
  cxx14::vector<int> first_difference(first_difference_values,
                                      first_difference_values + 3);

  EXPECT_TRUE(cxx14::lexicographical_compare(lhs.begin(), lhs.end(),
                                             first_difference.begin(),
                                             first_difference.end()));
  EXPECT_FALSE(cxx14::lexicographical_compare(first_difference.begin(),
                                              first_difference.end(),
                                              lhs.begin(), lhs.end()));
  EXPECT_FALSE(cxx14::lexicographical_compare(lhs.begin(), lhs.end(),
                                              equal_sequence.begin(),
                                              equal_sequence.end()));
  EXPECT_FALSE(cxx14::lexicographical_compare(equal_sequence.begin(),
                                              equal_sequence.end(),
                                              lhs.begin(), lhs.end()));
  EXPECT_TRUE(cxx14::lexicographical_compare(prefix.begin(), prefix.end(),
                                             lhs.begin(), lhs.end()));
  EXPECT_FALSE(cxx14::lexicographical_compare(lhs.begin(), lhs.end(),
                                              prefix.begin(), prefix.end()));
  EXPECT_FALSE(cxx14::lexicographical_compare(lhs.begin(), lhs.begin(),
                                              lhs.begin(), lhs.begin()));

  // 谓词版：greater 语义下字典序反转。
  EXPECT_FALSE(cxx14::lexicographical_compare(lhs.begin(), lhs.end(),
                                              first_difference.begin(),
                                              first_difference.end(),
                                              counting_greater()));
  EXPECT_TRUE(cxx14::lexicographical_compare(first_difference.begin(),
                                             first_difference.end(),
                                             lhs.begin(), lhs.end(),
                                             counting_greater()));
}

// CONTRACT: algorithm:86
TEST(AlgorithmMinMaxPermutation, NextPermutationAndWrapAround)
{
  // 空 / 单元素 / 全同 → false。
  int empty_values[] = { 0 };
  EXPECT_FALSE(cxx14::next_permutation(empty_values, empty_values));
  int single_values[] = { 1 };
  EXPECT_FALSE(cxx14::next_permutation(single_values, single_values + 1));
  EXPECT_EQ(1, single_values[0]);
  int same_values[] = { 2, 2, 2 };
  EXPECT_FALSE(cxx14::next_permutation(same_values, same_values + 3));

  // 普通下一个排列。
  cxx14::vector<int> sequence = permutation_vector(1, 2, 3);
  EXPECT_TRUE(cxx14::next_permutation(sequence.begin(), sequence.end()));
  EXPECT_EQ(1, sequence[0]);
  EXPECT_EQ(3, sequence[1]);
  EXPECT_EQ(2, sequence[2]);

  // 长降序后缀扫描：[1,3,2] → [2,1,3]。
  cxx14::vector<int> suffix = permutation_vector(1, 3, 2);
  EXPECT_TRUE(cxx14::next_permutation(suffix.begin(), suffix.end()));
  EXPECT_EQ(2, suffix[0]);
  EXPECT_EQ(1, suffix[1]);
  EXPECT_EQ(3, suffix[2]);

  // 全降序 → 回绕为升序并返回 false。
  cxx14::vector<int> descending = permutation_vector(3, 2, 1);
  EXPECT_FALSE(cxx14::next_permutation(descending.begin(), descending.end()));
  EXPECT_EQ(1, descending[0]);
  EXPECT_EQ(2, descending[1]);
  EXPECT_EQ(3, descending[2]);

  // 谓词版（Greater 定义序）：greater 序的"最小"是 3,2,1。
  cxx14::vector<int> greater_ordered = permutation_vector(3, 2, 1);
  EXPECT_TRUE(cxx14::next_permutation(greater_ordered.begin(),
                                      greater_ordered.end(),
                                      counting_greater()));
  EXPECT_EQ(3, greater_ordered[0]);
  EXPECT_EQ(1, greater_ordered[1]);
  EXPECT_EQ(2, greater_ordered[2]);
  cxx14::vector<int> greater_descending = permutation_vector(1, 2, 3);
  EXPECT_FALSE(cxx14::next_permutation(greater_descending.begin(),
                                       greater_descending.end(),
                                       counting_greater()));
  EXPECT_EQ(3, greater_descending[0]);
}

// CONTRACT: algorithm:87
TEST(AlgorithmMinMaxPermutation, PrevPermutationAndWrapAround)
{
  int empty_values[] = { 0 };
  EXPECT_FALSE(cxx14::prev_permutation(empty_values, empty_values));
  int single_values[] = { 1 };
  EXPECT_FALSE(cxx14::prev_permutation(single_values, single_values + 1));
  int same_values[] = { 2, 2, 2 };
  EXPECT_FALSE(cxx14::prev_permutation(same_values, same_values + 3));

  cxx14::vector<int> sequence = permutation_vector(2, 1, 3);
  EXPECT_TRUE(cxx14::prev_permutation(sequence.begin(), sequence.end()));
  EXPECT_EQ(1, sequence[0]);
  EXPECT_EQ(3, sequence[1]);
  EXPECT_EQ(2, sequence[2]);

  // 全升序 → 回绕为降序并返回 false。
  cxx14::vector<int> ascending = permutation_vector(1, 2, 3);
  EXPECT_FALSE(cxx14::prev_permutation(ascending.begin(), ascending.end()));
  EXPECT_EQ(3, ascending[0]);
  EXPECT_EQ(2, ascending[1]);
  EXPECT_EQ(1, ascending[2]);

  // 谓词版 Greater 序：{1,2,3} 的 prev = {1,3,2} 且返回 true（与 std 一致）。
  cxx14::vector<int> greater_sequence = permutation_vector(1, 2, 3);
  EXPECT_TRUE(cxx14::prev_permutation(greater_sequence.begin(),
                                      greater_sequence.end(),
                                      counting_greater()));
  EXPECT_EQ(1, greater_sequence[0]);
  EXPECT_EQ(3, greater_sequence[1]);
  EXPECT_EQ(2, greater_sequence[2]);
}
