// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <vector>

#include <cxx14/cstddef.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

namespace
{

struct less_const
{
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

struct less_mutable
{
  bool operator()(int lhs, int rhs) { return lhs < rhs; }
};

struct even_mutable
{
  bool operator()(int value) { return (value % 2) == 0; }
};

struct const_even
{
  bool operator()(int value) const { return (value % 2) == 0; }
};

struct counting_functor
{
  int calls;
  counting_functor() : calls(0) { }
  void operator()(int) { ++calls; }
};

struct counting_generator
{
  int state;
  counting_generator() : state(0) { }
  int operator()() { return state++; }
};

struct counter_engine
{
  unsigned long calls;
  unsigned long state;
  counter_engine() : calls(0), state(1) { }
  unsigned long operator()(unsigned long n)
  {
    ++calls;
    state = (state * 1103515245UL + 12345UL) & 0xffffffffUL;
    return n ? state % n : 0;
  }
};

struct const_callable_engine
{
  mutable unsigned long state;
  const_callable_engine() : state(1) { }
  unsigned long operator()(unsigned long n) const
  {
    state = (state * 1103515245UL + 12345UL) & 0xffffffffUL;
    return n ? state % n : 0;
  }
};

struct add_op
{
  int operator()(int lhs, int rhs) const { return lhs + rhs; }
};

struct add_one
{
  int operator()(int lhs, int rhs) { return lhs + rhs + 1; }
};

bool less_function(int lhs, int rhs) { return lhs < rhs; }
bool even_function(int value) { return (value % 2) == 0; }

}

TEST(AlgorithmRefBinding, ValueArgumentValueCategories)
{
  int values[6] = { 3, 1, 4, 1, 5, 9 };
  int needle = 4;
  const int const_needle = 5;

  EXPECT_EQ(values + 2, cxx14::find(values, values + 6, needle));
  EXPECT_EQ(values + 4, cxx14::find(values, values + 6, const_needle));
  EXPECT_EQ(values + 5, cxx14::find(values, values + 6, 9));
  EXPECT_EQ(2, cxx14::count(values, values + 6, 1));
  EXPECT_EQ(1, cxx14::count(values, values + 6, needle));

  int copied[6] = { 0 };
  EXPECT_EQ(copied + 4, cxx14::remove_copy(values, values + 6, copied, 1));

  int replaced[6] = { 0 };
  cxx14::replace_copy(values, values + 6, replaced, 1, 7);
  EXPECT_EQ(7, replaced[1]);

  int filled[6] = { 0 };
  cxx14::fill(filled, filled + 6, needle);
  EXPECT_EQ(4, filled[0]);
  cxx14::fill(filled, filled + 6, 9);
  EXPECT_EQ(9, filled[5]);

  EXPECT_EQ(values + 5, cxx14::search_n(values, values + 6, 1, 9));
  EXPECT_EQ(23, cxx14::accumulate(values, values + 6, 0));
  EXPECT_EQ(27, cxx14::accumulate(values, values + 6, needle));
}

TEST(AlgorithmRefBinding, IteratorValueCategories)
{
  int values[6] = { 3, 1, 4, 1, 5, 9 };
  EXPECT_EQ(values + 2, cxx14::find(values, values + 6, 4));
  int* first = values;
  int* last = values + 6;
  EXPECT_EQ(values + 1, cxx14::min_element(first, last));
  const int* cfirst = values;
  const int* clast = values + 6;
  EXPECT_EQ(2, cxx14::count(cfirst, clast, 1));

  const cxx14::vector<int> frozen(values, values + 6);
  cxx14::vector<int>::const_iterator ci = frozen.begin();
  EXPECT_EQ(2u, cxx14::count(ci, frozen.end(), 1));

  cxx14::vector<int> out;
  cxx14::copy(values, values + 6, cxx14::back_inserter(out));
  EXPECT_EQ(cxx14::size_t(6), out.size());
  EXPECT_EQ(9, out[5]);
  cxx14::transform(values, values + 6, cxx14::back_inserter(out), even_mutable());
  EXPECT_EQ(cxx14::size_t(12), out.size());
}

TEST(AlgorithmRefBinding, ComparatorValueCategories)
{
  int values[5] = { 4, 1, 3, 2, 5 };
  less_const constant_object;
  less_mutable mutable_object;

  cxx14::sort(values, values + 5, constant_object);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 5));
  cxx14::sort(values + 0, values + 5, less_const());
  EXPECT_TRUE(cxx14::is_sorted(values, values + 5));
  cxx14::stable_sort(values, values + 5, mutable_object);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 5));
  cxx14::stable_sort(values, values + 5, less_mutable());
  EXPECT_TRUE(cxx14::is_sorted(values, values + 5));
  cxx14::sort(values, values + 5, less_function);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 5));

  cxx14::sort(values, values + 5, less_const());
  cxx14::reverse(values, values + 5);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 5, less_function) == false);
}

TEST(AlgorithmRefBinding, PredicateValueCategories)
{
  int values[5] = { 1, 2, 3, 4, 5 };
  const even_mutable const_predicate = even_mutable();
  even_mutable mutable_predicate;

  EXPECT_EQ(2, cxx14::count_if(values, values + 5, mutable_predicate));
  EXPECT_EQ(2, cxx14::count_if(values, values + 5, const_predicate));
  EXPECT_EQ(2, cxx14::count_if(values, values + 5, even_mutable()));
  EXPECT_EQ(2, cxx14::count_if(values, values + 5, const_even()));
  EXPECT_EQ(2, cxx14::count_if(values, values + 5, even_function));
  EXPECT_TRUE(cxx14::any_of(values, values + 5, even_mutable()));
  EXPECT_FALSE(cxx14::all_of(values, values + 5, const_even()));
  EXPECT_EQ(values + 1, cxx14::find_if(values, values + 5, even_mutable()));

  int filtered[5] = { 0 };
  EXPECT_EQ(filtered + 2, cxx14::copy_if(values, values + 5, filtered,
                                         even_mutable()));
}

TEST(AlgorithmRefBinding, MinMaxReturnReferenceBinding)
{
  int a = 3;
  int b = 8;
  const int ca = 4;

  const int& min_ref = (cxx14::min)(a, b);
  const int& max_ref = (cxx14::max)(a, b);
  EXPECT_EQ(&a, &min_ref);
  EXPECT_EQ(&b, &max_ref);
  const int& const_min_ref = (cxx14::min)(ca, b);
  EXPECT_EQ(&ca, &const_min_ref);

  EXPECT_EQ(3, (cxx14::min)(3, 8));
  EXPECT_EQ(8, (cxx14::max)(3, 8));

  const int& comp_ref = (cxx14::min)(a, b, less_const());
  EXPECT_EQ(&a, &comp_ref);
  EXPECT_EQ(8, (cxx14::max)(a, b, less_function));
}

TEST(AlgorithmRefBinding, MinMaxValueCategoryMix)
{
  int a = 3;
  int b = 8;

  cxx14::pair<const int&, const int&> left_pair = (cxx14::minmax)(a, b);
  EXPECT_EQ(&a, &left_pair.first);
  EXPECT_EQ(&b, &left_pair.second);

  EXPECT_EQ(3, (cxx14::minmax)(7, 3).first);
  EXPECT_EQ(8, (cxx14::minmax)(a, b, less_const()).second);

  cxx14::pair<const int&, const int&> selected =
      (cxx14::minmax)(b, a, less_const());
  EXPECT_EQ(&a, &selected.first);
  EXPECT_EQ(&b, &selected.second);
}

TEST(AlgorithmRefBinding, ForEachFunctorValueCategories)
{
  int values[4] = { 1, 2, 3, 4 };
  counting_functor original;
  counting_functor returned = cxx14::for_each(values, values + 4, original);
  EXPECT_EQ(4, returned.calls);
  EXPECT_EQ(0, original.calls);

  counting_functor returned_rvalue =
      cxx14::for_each(values, values + 4, counting_functor());
  EXPECT_EQ(4, returned_rvalue.calls);

  const counting_functor const_original;
  counting_functor returned_const =
      cxx14::for_each(values, values + 4, const_original);
  EXPECT_EQ(4, returned_const.calls);
}

TEST(AlgorithmRefBinding, GenerateGeneratorValueCategories)
{
  int values[4] = { 0, 0, 0, 0 };
  counting_generator generator;
  cxx14::generate(values, values + 4, generator);
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(3, values[3]);

  cxx14::generate_n(values, 4, counting_generator());
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(3, values[3]);

  EXPECT_EQ(0, generator.state);
}

TEST(AlgorithmRefBinding, ShuffleEngineLvalueBinding)
{
  int values[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
  counter_engine engine;
  cxx14::shuffle(values, values + 8, engine);
  EXPECT_TRUE(engine.calls > 0);

  int values2[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
  const const_callable_engine const_engine;
  cxx14::shuffle(values2, values2 + 8, const_engine);
  EXPECT_TRUE(const_engine.state != 0);
}

TEST(AlgorithmRefBinding, IterSwapValueCategories)
{
  int values[4] = { 1, 2, 3, 4 };
  cxx14::iter_swap(values, values + 1);
  EXPECT_EQ(2, values[0]);
  EXPECT_EQ(1, values[1]);

  int other[4] = { 9, 8, 7, 6 };
  int* first = values;
  int* second = other;
  EXPECT_EQ(other + 4, cxx14::swap_ranges(first, first + 4, second));
  EXPECT_EQ(9, values[0]);
  EXPECT_EQ(2, other[0]);
}

TEST(AlgorithmRefBinding, NumericParameterValueCategories)
{
  int values[4] = { 1, 2, 3, 4 };
  EXPECT_EQ(10, cxx14::accumulate(values, values + 4, 0));
  EXPECT_EQ(11, cxx14::accumulate(values, values + 4, 1));
  EXPECT_EQ(10, cxx14::accumulate(values, values + 4, 0, add_op()));
  EXPECT_EQ(14, cxx14::accumulate(values, values + 4, 0, add_one()));

  int prefix[4] = { 0 };
  EXPECT_EQ(prefix + 4, cxx14::partial_sum(values, values + 4, prefix));
  EXPECT_EQ(10, prefix[3]);

  int diff[4] = { 0 };
  EXPECT_EQ(diff + 4,
            cxx14::adjacent_difference(values, values + 4, diff));
  EXPECT_EQ(1, diff[0]);
  EXPECT_EQ(1, diff[1]);
}

TEST(AlgorithmRefBinding, AlgorithmReturnValueBinding)
{
  int values[5] = { 5, 1, 4, 2, 3 };

  int* found = cxx14::find(values, values + 5, 4);
  EXPECT_EQ(4, *found);
  int* smallest = cxx14::min_element(values, values + 5);
  EXPECT_EQ(1, *smallest);

  const int& total = cxx14::accumulate(values, values + 5, 0);
  EXPECT_EQ(15, total);
}
