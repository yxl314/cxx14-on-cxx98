// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "algorithm_cxx14_template_instantiation_shared.hpp"

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

extern template void cxx14::sort<int*>(int*, int*);
extern template void cxx14::sort<int*, algorithm_template_instantiation_test::Descending>(
    int*, int*, algorithm_template_instantiation_test::Descending);
extern template void cxx14::sort<int*, bool (*)(int, int)>(int*, int*, bool (*)(int, int));
extern template void cxx14::stable_sort<int*>(int*, int*);
extern template void cxx14::reverse<int*>(int*, int*);
extern template const int& cxx14::min<int>(const int&, const int&);
extern template const int& cxx14::max<int>(const int&, const int&);
extern template int cxx14::accumulate<int*, int>(int*, int*, int);
extern template int* cxx14::transform<int*, int*, algorithm_template_instantiation_test::Square>(
    int*, int*, int*, algorithm_template_instantiation_test::Square);

namespace {

using algorithm_template_instantiation_test::Descending;
using algorithm_template_instantiation_test::Square;

}

TEST(AlgorithmCxx14TemplateInstantiation, ExplicitInstantiationSharesSingleAddressAcrossTUs)
{
  typedef void (*sort_fn)(int*, int*);
  typedef void (*sort_desc_fn)(int*, int*, Descending);
  typedef void (*sort_fp_fn)(int*, int*, bool (*)(int, int));
  typedef void (*stable_sort_fn)(int*, int*);
  typedef void (*reverse_fn)(int*, int*);
  typedef const int& (*min_fn)(const int&, const int&);
  typedef const int& (*max_fn)(const int&, const int&);
  typedef int (*accumulate_fn)(int*, int*, int);
  typedef int* (*transform_square_fn)(int*, int*, int*, Square);
  sort_fn sort_address = &cxx14::sort<int*>;
  sort_desc_fn sort_desc_address = &cxx14::sort<int*, Descending>;
  sort_fp_fn sort_fp_address = &cxx14::sort<int*, bool (*)(int, int)>;
  stable_sort_fn stable_sort_address = &cxx14::stable_sort<int*>;
  reverse_fn reverse_address = &cxx14::reverse<int*>;
  min_fn min_address = &cxx14::min<int>;
  max_fn max_address = &cxx14::max<int>;
  accumulate_fn accumulate_address = &cxx14::accumulate<int*, int>;
  transform_square_fn transform_square_address =
      &cxx14::transform<int*, int*, Square>;
  EXPECT_EQ(sort_address,
            algorithm_template_instantiation_test::tu2_sort_int_address());
  EXPECT_EQ(sort_desc_address,
            algorithm_template_instantiation_test::tu2_sort_int_desc_address());
  EXPECT_EQ(sort_fp_address,
            algorithm_template_instantiation_test::tu2_sort_int_fp_address());
  EXPECT_EQ(stable_sort_address,
            algorithm_template_instantiation_test::tu2_stable_sort_int_address());
  EXPECT_EQ(reverse_address,
            algorithm_template_instantiation_test::tu2_reverse_int_address());
  EXPECT_EQ(min_address,
            algorithm_template_instantiation_test::tu2_min_int_address());
  EXPECT_EQ(max_address,
            algorithm_template_instantiation_test::tu2_max_int_address());
  EXPECT_EQ(accumulate_address,
            algorithm_template_instantiation_test::tu2_accumulate_int_address());
  EXPECT_EQ(transform_square_address,
            algorithm_template_instantiation_test::tu2_transform_square_address());
}

TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)
{
  int ascending_values[5] = {5, 3, 4, 1, 2};
  cxx14::sort<int*>(ascending_values, ascending_values + 5);
  EXPECT_EQ(ascending_values[0], 1);
  EXPECT_EQ(ascending_values[1], 2);
  EXPECT_EQ(ascending_values[2], 3);
  EXPECT_EQ(ascending_values[3], 4);
  EXPECT_EQ(ascending_values[4], 5);

  int descending_values[5] = {5, 3, 4, 1, 2};
  cxx14::sort<int*, Descending>(descending_values, descending_values + 5,
                                Descending());
  EXPECT_EQ(descending_values[0], 5);
  EXPECT_EQ(descending_values[1], 4);
  EXPECT_EQ(descending_values[2], 3);
  EXPECT_EQ(descending_values[3], 2);
  EXPECT_EQ(descending_values[4], 1);

  int function_pointer_values[4] = {4, 1, 3, 2};
  cxx14::sort<int*, bool (*)(int, int)>(
      function_pointer_values, function_pointer_values + 4,
      &algorithm_template_instantiation_test::ascending);
  EXPECT_EQ(function_pointer_values[0], 1);
  EXPECT_EQ(function_pointer_values[3], 4);

  int stable_values[5] = {3, 1, 2, 1, 3};
  cxx14::stable_sort<int*>(stable_values, stable_values + 5);
  EXPECT_EQ(stable_values[0], 1);
  EXPECT_EQ(stable_values[1], 1);
  EXPECT_EQ(stable_values[2], 2);
  EXPECT_EQ(stable_values[3], 3);
  EXPECT_EQ(stable_values[4], 3);

  int reverse_values[4] = {1, 2, 3, 4};
  cxx14::reverse<int*>(reverse_values, reverse_values + 4);
  EXPECT_EQ(reverse_values[0], 4);
  EXPECT_EQ(reverse_values[1], 3);
  EXPECT_EQ(reverse_values[2], 2);
  EXPECT_EQ(reverse_values[3], 1);

  int low = 7;
  int high = 9;
  EXPECT_EQ(&cxx14::min<int>(low, high), &low);
  EXPECT_EQ(&cxx14::max<int>(low, high), &high);

  int numbers[4] = {1, 2, 3, 4};
  EXPECT_EQ((cxx14::accumulate<int*, int>(numbers, numbers + 4, 10)), 20);

  int squares[4] = {0, 0, 0, 0};
  EXPECT_EQ((cxx14::transform<int*, int*, Square>(numbers, numbers + 4, squares,
                                                  Square())),
            squares + 4);
  EXPECT_EQ(squares[0], 1);
  EXPECT_EQ(squares[1], 4);
  EXPECT_EQ(squares[2], 9);
  EXPECT_EQ(squares[3], 16);
}

TEST(AlgorithmCxx14TemplateInstantiation, GenericLambdaCallbacksDeduceTemplateArguments)
{
  int values[6] = {5, 1, 4, 2, 3, 0};
  auto descending = [](const auto& lhs, const auto& rhs) { return lhs > rhs; };
  cxx14::sort(values, values + 6, descending);
  for (int i = 0; i < 6; ++i) {
    EXPECT_EQ(values[i], 5 - i);
  }

  int source[5] = {1, 2, 3, 4, 5};
  int squared[5] = {0, 0, 0, 0, 0};
  auto square = [](auto value) { return value * value; };
  EXPECT_EQ(cxx14::transform(source, source + 5, squared, square), squared + 5);
  EXPECT_EQ(squared[0], 1);
  EXPECT_EQ(squared[4], 25);

  auto twice_sum = [](auto acc, auto value) { return acc + 2 * value; };
  EXPECT_EQ(cxx14::accumulate(source, source + 5, 0, twice_sum), 30);

  auto even = [](auto value) { return value % 2 == 0; };
  int mixed[5] = {1, 3, 4, 5, 6};
  EXPECT_EQ(cxx14::find_if(mixed, mixed + 5, even), mixed + 2);
  EXPECT_FALSE(cxx14::all_of(mixed, mixed + 5, even));
  EXPECT_TRUE(cxx14::any_of(mixed, mixed + 5, even));

  auto bump = [](auto& value) { value += 10; };
  int bumped[3] = {1, 2, 3};
  cxx14::for_each(bumped, bumped + 3, bump);
  EXPECT_EQ(bumped[0], 11);
  EXPECT_EQ(bumped[1], 12);
  EXPECT_EQ(bumped[2], 13);

  auto less = [](const auto& lhs, const auto& rhs) { return lhs < rhs; };
  int a = 7;
  int b = 3;
  auto extrema = cxx14::minmax(a, b, less);
  EXPECT_EQ(&extrema.first, &b);
  EXPECT_EQ(&extrema.second, &a);

  int calls = 0;
  auto identity_engine = [&calls](auto n) {
    ++calls;
    return n > 1 ? n - 1 : 0;
  };
  int shuffled[5] = {1, 2, 3, 4, 5};
  cxx14::shuffle(shuffled, shuffled + 5, identity_engine);
  EXPECT_EQ(calls, 4);
  EXPECT_EQ(shuffled[0], 1);
  EXPECT_EQ(shuffled[1], 2);
  EXPECT_EQ(shuffled[2], 3);
  EXPECT_EQ(shuffled[3], 4);
  EXPECT_EQ(shuffled[4], 5);

  int next_value = 0;
  int generated[4] = {0, 0, 0, 0};
  cxx14::generate(generated, generated + 4,
                  [&next_value]() { return ++next_value; });
  EXPECT_EQ(next_value, 4);
  EXPECT_EQ(generated[0], 1);
  EXPECT_EQ(generated[3], 4);
}
