// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

namespace
{

struct reference_member_less
{
  int& calls;
  explicit reference_member_less(int& counter) : calls(counter) { }
  bool operator()(int lhs, int rhs) const
  {
    ++calls;
    return lhs < rhs;
  }
};

struct reference_member_pred
{
  int& calls;
  explicit reference_member_pred(int& counter) : calls(counter) { }
  bool operator()(int value) const
  {
    ++calls;
    return (value % 2) == 0;
  }
};

struct const_member_less
{
  const int tag;
  explicit const_member_less(int value) : tag(value) { }
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

struct no_assign_less
{
  int key;
  no_assign_less() : key(0) { }
  no_assign_less(const no_assign_less&) { }
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }

private:
  no_assign_less& operator=(const no_assign_less&);
};

struct no_assign_pred
{
  no_assign_pred() { }
  no_assign_pred(const no_assign_pred&) { }
  bool operator()(int value) const { return (value % 2) == 0; }

private:
  no_assign_pred& operator=(const no_assign_pred&);
};

struct no_default_less
{
  int key;
  explicit no_default_less(int value) : key(value) { }
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

struct no_default_pred
{
  int mod;
  explicit no_default_pred(int value) : mod(value) { }
  bool operator()(int value) const { return (value % mod) == 0; }
};

struct no_default_generator
{
  int state;
  explicit no_default_generator(int start) : state(start) { }
  int operator()() { return state++; }
};

struct mutable_less
{
  bool operator()(int lhs, int rhs) { return lhs < rhs; }
};

struct counting_less
{
  int calls;
  counting_less() : calls(0) { }
  bool operator()(int lhs, int rhs)
  {
    ++calls;
    return lhs < rhs;
  }
};

struct counting_pred
{
  int calls;
  counting_pred() : calls(0) { }
  bool operator()(int value)
  {
    ++calls;
    return (value % 2) == 0;
  }
};

struct counting_generator
{
  int state;
  counting_generator() : state(0) { }
  int operator()() { return state++; }
};

bool less_function(int lhs, int rhs) { return lhs < rhs; }

cxx14::vector<int> make_values()
{
  const int source[6] = { 5, 1, 4, 2, 3, 0 };
  return cxx14::vector<int>(source, source + 6);
}

}

TEST(AlgorithmSpecialMembers, ComparatorWithReferenceMember)
{
  cxx14::vector<int> values = make_values();
  int calls = 0;
  reference_member_less less(calls);
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
  EXPECT_GT(calls, 0);
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(5, values[5]);
}

TEST(AlgorithmSpecialMembers, PredicateWithReferenceMember)
{
  cxx14::vector<int> values = make_values();
  int calls = 0;
  reference_member_pred even(calls);
  EXPECT_EQ(3, cxx14::count_if(values.begin(), values.end(), even));
  EXPECT_GT(calls, 0);
  EXPECT_EQ(values.begin() + 2,
            cxx14::find_if(values.begin(), values.end(), even));
}

TEST(AlgorithmSpecialMembers, ComparatorWithConstMember)
{
  const int low = 1;
  const int high = 8;
  const cxx14::pair<const int&, const int&> result =
      (cxx14::minmax)(high, low, const_member_less(7));
  EXPECT_EQ(&low, &result.first);
  EXPECT_EQ(&high, &result.second);
}

TEST(AlgorithmSpecialMembers, ComparatorWithDeletedCopyAssignment)
{
  cxx14::vector<int> values = make_values();
  no_assign_less less;
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));

  no_assign_pred even;
  cxx14::partition(values.begin(), values.end(), even);
  EXPECT_TRUE(cxx14::is_partitioned(values.begin(), values.end(), even));
  cxx14::for_each(values.begin(), values.end(), no_assign_pred());
}

TEST(AlgorithmSpecialMembers, FunctorsWithoutDefaultConstructor)
{
  cxx14::vector<int> values = make_values();
  EXPECT_EQ(3, cxx14::count_if(values.begin(), values.end(),
                               no_default_pred(2)));
  cxx14::vector<int>::iterator minimum =
      cxx14::min_element(values.begin(), values.end(), no_default_less(0));
  EXPECT_EQ(values.begin() + 5, minimum);
  EXPECT_EQ(0, *minimum);

  cxx14::vector<int> generated(values.size(), 0);
  cxx14::generate(generated.begin(), generated.end(),
                  no_default_generator(7));
  EXPECT_EQ(7, generated[0]);
}

TEST(AlgorithmSpecialMembers, FunctorStateIsolationByValue)
{
  cxx14::vector<int> values = make_values();

  counting_less less;
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_EQ(0, less.calls);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));

  counting_pred even;
  EXPECT_EQ(3, cxx14::count_if(values.begin(), values.end(), even));
  EXPECT_EQ(0, even.calls);

  counting_pred for_each_result =
      cxx14::for_each(values.begin(), values.end(), counting_pred());
  EXPECT_EQ(6, for_each_result.calls);
}

TEST(AlgorithmSpecialMembers, GeneratorStateIsolationByValue)
{
  cxx14::vector<int> values(4, 0);
  counting_generator generator;
  cxx14::generate(values.begin(), values.end(), generator);
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(3, values[3]);
  EXPECT_EQ(0, generator.state);

  cxx14::generate_n(values.begin(), 4, counting_generator());
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(3, values[3]);
}

TEST(AlgorithmSpecialMembers, MutableCallOperatorComparator)
{
  cxx14::vector<int> values = make_values();
  mutable_less less;
  cxx14::sort(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
}

TEST(AlgorithmSpecialMembers, FunctionPointerComparator)
{
  cxx14::vector<int> values = make_values();
  cxx14::sort(values.begin(), values.end(), less_function);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
  EXPECT_EQ(values.begin() + 1,
            cxx14::lower_bound(values.begin(), values.end(), 1, less_function));
}

TEST(AlgorithmSpecialMembers, HeapAlgorithmsCopyOnlyComparator)
{
  cxx14::vector<int> values = make_values();
  no_assign_less less;
  cxx14::make_heap(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_heap(values.begin(), values.end(), less));
  cxx14::sort_heap(values.begin(), values.end(), less);
  EXPECT_TRUE(cxx14::is_sorted(values.begin(), values.end()));
}

TEST(AlgorithmSpecialMembers, MergeAndSetAlgorithmsComparatorCopies)
{
  const int left_source[3] = { 1, 3, 5 };
  const int right_source[3] = { 2, 4, 6 };
  cxx14::vector<int> left(left_source, left_source + 3);
  cxx14::vector<int> right(right_source, right_source + 3);
  cxx14::vector<int> merged(6, 0);
  no_assign_less less;
  EXPECT_EQ(merged.end(),
            cxx14::merge(left.begin(), left.end(), right.begin(), right.end(),
                         merged.begin(), less));
  EXPECT_TRUE(cxx14::is_sorted(merged.begin(), merged.end()));

  cxx14::vector<int> union_out(6, 0);
  EXPECT_EQ(union_out.begin() + 6,
            cxx14::set_union(left.begin(), left.end(), right.begin(),
                             right.end(), union_out.begin(), less));
}
