// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>
#include <type_traits>
#include <utility>

namespace
{

constexpr int kData[] = {3, 1, 4, 1, 5, 9, 2, 6};
constexpr int kExtremes[] = {0, -2147483647 - 1, 2147483647, 0};
constexpr int kA = 10;
constexpr int kB = 20;

struct ConstexprGreater
{
  constexpr bool operator()(int a, int b) const { return a > b; }
};

struct LiteralValue
{
  int value;
  constexpr LiteralValue(int x) : value(x) {}
  constexpr bool operator<(const LiteralValue& other) const
  {
    return value < other.value;
  }
};

constexpr LiteralValue kLiterals[] = {
    LiteralValue(7), LiteralValue(2), LiteralValue(9), LiteralValue(2)};

struct CountingFunctor
{
  int calls;
  CountingFunctor() : calls(0) {}
  void operator()(int) { ++calls; }
};

struct IsOdd
{
  bool operator()(int x) const { return (x & 1) != 0; }
};

struct CountingGen
{
  int operator()() const { return 5; }
};

struct DoubleOp
{
  int operator()(int x) const { return x * 2; }
};

struct AddOp
{
  int operator()(int a, int b) const { return a + b; }
};

struct MulOp
{
  int operator()(int a, int b) const { return a * b; }
};

struct FixedEngine
{
  unsigned long operator()(unsigned long n) const
  {
    return n == 0 ? 0ul : 1ul % n;
  }
};

struct NonCopyable
{
  int value;
  explicit NonCopyable(int x) : value(x) {}
  NonCopyable(const NonCopyable&) = delete;
  NonCopyable& operator=(const NonCopyable&) = delete;
  bool operator<(const NonCopyable& other) const { return value < other.value; }
};

const auto kTrailingMinmaxElement = [](const int* first, const int* last)
    -> decltype(cxx14::minmax_element(first, last))
{
  return cxx14::minmax_element(first, last);
};

const auto kAutoMinmax = [](const int& a, const int& b)
{
  return cxx14::minmax(a, b);
};

const auto kDecltypeAutoMinmaxComp = [](const int& a, const int& b) -> decltype(auto)
{
  return cxx14::minmax(a, b, ConstexprGreater());
};

const cxx14::pair<const int&, const int&> kMinMax = cxx14::minmax(kA, kB);
const cxx14::pair<const int&, const int&> kMinMaxGreater =
    cxx14::minmax(kA, kB, ConstexprGreater());
const int* kMinElem = cxx14::min_element(kData, kData + 8);
const int* kMaxElem = cxx14::max_element(kData, kData + 8);
const int* kMinElemGreater =
    cxx14::min_element(kData, kData + 8, ConstexprGreater());
const int* kMaxElemGreater =
    cxx14::max_element(kData, kData + 8, ConstexprGreater());
const cxx14::pair<const int*, const int*> kMinMaxElem =
    cxx14::minmax_element(kData, kData + 8);
const cxx14::pair<const int*, const int*> kMinMaxElemGreater =
    cxx14::minmax_element(kData, kData + 8, ConstexprGreater());
TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)
{
  EXPECT_EQ(cxx14::min(kA, kB), std::min(kA, kB));
  EXPECT_EQ(cxx14::max(kA, kB), std::max(kA, kB));
  EXPECT_EQ(cxx14::min(kA, kB, ConstexprGreater()),
            std::min(kA, kB, ConstexprGreater()));
  EXPECT_EQ(cxx14::max(kA, kB, ConstexprGreater()),
            std::max(kA, kB, ConstexprGreater()));

  cxx14::pair<const int&, const int&> mm = cxx14::minmax(kA, kB);
  std::pair<const int&, const int&> smm = std::minmax(kA, kB);
  EXPECT_EQ(&mm.first, &kA);
  EXPECT_EQ(&mm.second, &kB);
  EXPECT_EQ(&smm.first, &kA);
  EXPECT_EQ(&smm.second, &kB);

  cxx14::pair<const int&, const int&> mmg =
      cxx14::minmax(kA, kB, ConstexprGreater());
  std::pair<const int&, const int&> smmg =
      std::minmax(kA, kB, ConstexprGreater());
  EXPECT_EQ(&mmg.first, &kB);
  EXPECT_EQ(&mmg.second, &kA);
  EXPECT_EQ(&smmg.first, &kB);
  EXPECT_EQ(&smmg.second, &kA);

  cxx14::pair<const int&, const int&> mmeq = cxx14::minmax(kA, kA);
  EXPECT_EQ(&mmeq.first, &kA);
  EXPECT_EQ(&mmeq.second, &kA);
  EXPECT_EQ(&cxx14::min(kA, kA), &kA);
  EXPECT_EQ(&cxx14::max(kA, kA), &kA);

  const NonCopyable n1(1);
  const NonCopyable n2(2);
  cxx14::pair<const NonCopyable&, const NonCopyable&> nmm =
      cxx14::minmax(n1, n2);
  std::pair<const NonCopyable&, const NonCopyable&> snmm =
      std::minmax(n1, n2);
  EXPECT_EQ(&nmm.first, &n1);
  EXPECT_EQ(&nmm.second, &n2);
  EXPECT_EQ(&snmm.first, &n1);
  EXPECT_EQ(&snmm.second, &n2);
}

TEST(AlgorithmCxx14ConstexprReturn, ConstexprElementAlgorithms)
{
  EXPECT_EQ(cxx14::min_element(kData, kData + 8),
            std::min_element(kData, kData + 8));
  EXPECT_EQ(cxx14::max_element(kData, kData + 8),
            std::max_element(kData, kData + 8));

  auto mm = cxx14::minmax_element(kData, kData + 8);
  auto smm = std::minmax_element(kData, kData + 8);
EXPECT_EQ(mm.first, smm.first);
  EXPECT_EQ(mm.second, smm.second);
  EXPECT_EQ(mm.first, kData + 1);
  EXPECT_EQ(mm.second, kData + 5);

  auto mmg = cxx14::minmax_element(kData, kData + 8, ConstexprGreater());
  auto smmg = std::minmax_element(kData, kData + 8, ConstexprGreater());
  EXPECT_EQ(mmg.first, smmg.first);
  EXPECT_EQ(mmg.second, smmg.second);
  EXPECT_EQ(mmg.first, kData + 5);
  EXPECT_EQ(mmg.second, kData + 3);

  EXPECT_EQ(cxx14::min_element(kLiterals, kLiterals + 4),
            std::min_element(kLiterals, kLiterals + 4));
  EXPECT_EQ(cxx14::max_element(kLiterals, kLiterals + 4),
            std::max_element(kLiterals, kLiterals + 4));
  auto lmm = cxx14::minmax_element(kLiterals, kLiterals + 4);
  auto slmm = std::minmax_element(kLiterals, kLiterals + 4);
  EXPECT_EQ(lmm.first, kLiterals + 1);
  EXPECT_EQ(lmm.second, kLiterals + 2);
  EXPECT_EQ(lmm.first, slmm.first);
  EXPECT_EQ(lmm.second, slmm.second);

  EXPECT_EQ(cxx14::min_element(kData, kData), kData);
  EXPECT_EQ(cxx14::max_element(kData, kData), kData);
  EXPECT_EQ(cxx14::min_element(kData, kData, ConstexprGreater()), kData);
  EXPECT_EQ(cxx14::max_element(kData, kData, ConstexprGreater()), kData);
  auto emm = cxx14::minmax_element(kData, kData);
  EXPECT_EQ(emm.first, kData);
  EXPECT_EQ(emm.second, kData);
  auto emmg = cxx14::minmax_element(kData, kData, ConstexprGreater());
  EXPECT_EQ(emmg.first, kData);
  EXPECT_EQ(emmg.second, kData);

  EXPECT_EQ(cxx14::min_element(kExtremes, kExtremes + 4),
            std::min_element(kExtremes, kExtremes + 4));
  EXPECT_EQ(cxx14::max_element(kExtremes, kExtremes + 4),
            std::max_element(kExtremes, kExtremes + 4));
  auto emm2 = cxx14::minmax_element(kExtremes, kExtremes + 4);
  auto semm2 = std::minmax_element(kExtremes, kExtremes + 4);
  EXPECT_EQ(emm2.first, kExtremes + 1);
  EXPECT_EQ(emm2.second, kExtremes + 2);
  EXPECT_EQ(emm2.first, semm2.first);
  EXPECT_EQ(emm2.second, semm2.second);
}

TEST(AlgorithmCxx14ConstexprReturn, AutoAndDecltypeAutoDeduction)
{
  auto it = cxx14::min_element(kData, kData + 8);
EXPECT_EQ(it, kData + 1);

  auto mm = cxx14::minmax_element(kData, kData + 8);
EXPECT_EQ(mm.first, kData + 1);
  EXPECT_EQ(mm.second, kData + 5);

  decltype(auto) min_ref = cxx14::min(kA, kB);
EXPECT_EQ(&min_ref, &kA);

  decltype(auto) max_ref = cxx14::max(kA, kB);
EXPECT_EQ(&max_ref, &kB);

EXPECT_EQ(kTrailingMinmaxElement(kData, kData + 8).first, kData + 1);

EXPECT_EQ(&kAutoMinmax(kA, kB).first, &kA);
  EXPECT_EQ(&kAutoMinmax(kA, kB).second, &kB);

EXPECT_EQ(&kDecltypeAutoMinmaxComp(kA, kB).first, &kB);
  EXPECT_EQ(&kDecltypeAutoMinmaxComp(kA, kB).second, &kA);

  int vals[] = {1, 2, 3};
  CountingFunctor cf = cxx14::for_each(vals, vals + 3, CountingFunctor());
  CountingFunctor sf = std::for_each(vals, vals + 3, CountingFunctor());
EXPECT_EQ(cf.calls, 3);
  EXPECT_EQ(sf.calls, 3);
}

TEST(AlgorithmCxx14ConstexprReturn, PairReturningFamilies)
{
  int sorted[] = {1, 3, 3, 5, 7};
  auto er = cxx14::equal_range(sorted, sorted + 5, 3);
EXPECT_EQ(er.first, sorted + 1);
  EXPECT_EQ(er.second, sorted + 3);

  auto mmis = cxx14::mismatch(sorted, sorted + 5, sorted);
EXPECT_EQ(mmis.first, sorted + 5);
  EXPECT_EQ(mmis.second, sorted + 5);

  int mixed[] = {1, 2, 3, 4, 5};
  int odds[5] = {0, 0, 0, 0, 0};
  int evens[5] = {0, 0, 0, 0, 0};
  int std_odds[5] = {0, 0, 0, 0, 0};
  int std_evens[5] = {0, 0, 0, 0, 0};
  auto pc = cxx14::partition_copy(mixed, mixed + 5, odds, evens, IsOdd());
  auto spc = std::partition_copy(mixed, mixed + 5, std_odds, std_evens, IsOdd());
EXPECT_EQ(pc.first, odds + 3);
  EXPECT_EQ(pc.second, evens + 2);
  EXPECT_EQ(spc.first - std_odds, 3);
  EXPECT_EQ(spc.second - std_evens, 2);
  EXPECT_EQ(odds[0], 1);
  EXPECT_EQ(odds[1], 3);
  EXPECT_EQ(odds[2], 5);
  EXPECT_EQ(evens[0], 2);
  EXPECT_EQ(evens[1], 4);

  auto same = cxx14::minmax_element(mixed, mixed + 5);
  auto ssame = std::minmax_element(mixed, mixed + 5);
  EXPECT_EQ(same.first, ssame.first);
  EXPECT_EQ(same.second, ssame.second);

cxx14::reverse(mixed, mixed + 5);
  EXPECT_EQ(mixed[0], 5);
  EXPECT_EQ(mixed[4], 1);
  cxx14::sort(mixed, mixed + 5);
  EXPECT_EQ(mixed[0], 1);
  EXPECT_EQ(mixed[4], 5);
}

TEST(AlgorithmCxx14ConstexprReturn, NumericFamilies)
{
  int src[] = {1, 2, 3, 4};
  int dst[4] = {0, 0, 0, 0};
  int std_dst[4] = {0, 0, 0, 0};

  int acc = cxx14::accumulate(src, src + 4, 0);
EXPECT_EQ(acc, 10);
  EXPECT_EQ(acc, std::accumulate(src, src + 4, 0));
  EXPECT_EQ(cxx14::accumulate(src, src + 4, 100, AddOp()),
            std::accumulate(src, src + 4, 100, AddOp()));

  int ip = cxx14::inner_product(src, src + 4, src, 0);
EXPECT_EQ(ip, 30);
  EXPECT_EQ(ip, std::inner_product(src, src + 4, src, 0));
  EXPECT_EQ(cxx14::inner_product(src, src + 4, src, 100, AddOp(), MulOp()),
            std::inner_product(src, src + 4, src, 100, AddOp(), MulOp()));

  auto ps = cxx14::partial_sum(src, src + 4, dst);
  auto sps = std::partial_sum(src, src + 4, std_dst);
EXPECT_EQ(ps, dst + 4);
  EXPECT_EQ(sps, std_dst + 4);
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(dst[i], std_dst[i]);
  }
  EXPECT_EQ(dst[0], 1);
  EXPECT_EQ(dst[3], 10);

  auto ad = cxx14::adjacent_difference(src, src + 4, dst);
  auto sad = std::adjacent_difference(src, src + 4, std_dst);
EXPECT_EQ(ad, dst + 4);
  EXPECT_EQ(sad, std_dst + 4);
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(dst[i], std_dst[i]);
  }
  EXPECT_EQ(dst[0], 1);
  EXPECT_EQ(dst[3], 1);

  int iota_arr[4] = {0, 0, 0, 0};
  int std_iota_arr[4] = {0, 0, 0, 0};
cxx14::iota(iota_arr, iota_arr + 4, 5);
  std::iota(std_iota_arr, std_iota_arr + 4, 5);
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(iota_arr[i], std_iota_arr[i]);
  }
  EXPECT_EQ(iota_arr[0], 5);
  EXPECT_EQ(iota_arr[3], 8);

  int gen_arr[3] = {0, 0, 0};
  auto g = cxx14::generate_n(gen_arr, 3, CountingGen());
EXPECT_EQ(g, gen_arr + 3);
  EXPECT_EQ(gen_arr[0], 5);
  EXPECT_EQ(gen_arr[1], 5);
  EXPECT_EQ(gen_arr[2], 5);
}

}
