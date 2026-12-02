// ===========================================================================
// numeric_test.cpp —— <cxx14/algorithm/numeric.hpp> 自测 + std 差分
// 覆盖 accumulate/inner_product/partial_sum/adjacent_difference/iota 的
// 两形态（默认/自定义二元运算）、空区间/单元素/负数；
// C++14 下每个算法 ≥ 400 组随机序列与 std:: 差分（el6 g++-9 手动跑）。
// ===========================================================================
#include <gtest/gtest.h>
#ifndef CHECK_MSG
# define CHECK_MSG(cond, msg) EXPECT_TRUE(cond) << msg
#endif
#ifndef CXX14_CHECK_MSG
# define CXX14_CHECK_MSG(cond, msg) EXPECT_TRUE(cond) << msg
#endif
#include <cxx14/algorithm/algorithm.hpp>

#include <cstddef>
#include <cstdio>
#include <cstdlib>

#if __cplusplus >= 201103L
#include <numeric>
#endif

static long g_diff_cases = 0;

struct Add { int operator()(int a, int b) const { return a + b; } };
struct Sub { int operator()(int a, int b) const { return a - b; } };
struct Mul { int operator()(int a, int b) const { return a * b; } };


TEST(Numeric, main_cases)
{

  {
    int a[] = {1,2,3,4};
    EXPECT_TRUE(cxx14::accumulate(a, a, 7) == 7);
    EXPECT_TRUE(cxx14::accumulate(a, a+4, 0) == 10);
    EXPECT_TRUE(cxx14::accumulate(a, a+4, 1, Mul()) == 24);
    EXPECT_TRUE(cxx14::accumulate(a, a+4, 0, Add()) == 10);
    EXPECT_TRUE(cxx14::inner_product(a, a+4, a, 0) == 30);
    EXPECT_TRUE(cxx14::inner_product(a, a+4, a, 1, Mul(), Add()) == 384); // 1* (1+1)*(2+2)... 逐次累乘
    int out[8] = {0};
    EXPECT_TRUE(cxx14::partial_sum(a, a+4, out) == out+4);
    EXPECT_TRUE(out[0] == 1 && out[3] == 10);
    EXPECT_TRUE(cxx14::partial_sum(a, a+4, out, Mul()) == out+4);
    EXPECT_TRUE(out[0] == 1 && out[3] == 24);
    EXPECT_TRUE(cxx14::adjacent_difference(a, a+4, out) == out+4);
    EXPECT_TRUE(out[0] == 1 && out[3] == 1);
    EXPECT_TRUE(cxx14::adjacent_difference(a, a+4, out, Sub()) == out+4);
    EXPECT_TRUE(out[0] == 1 && out[1] == 1 && out[2] == 1 && out[3] == 1);
    int iota_a[5];
    cxx14::iota(iota_a, iota_a+5, -2);
    EXPECT_TRUE(iota_a[0] == -2 && iota_a[4] == 2);
    EXPECT_TRUE(cxx14::partial_sum(iota_a, iota_a, out) == out);
    EXPECT_TRUE(cxx14::adjacent_difference(iota_a, iota_a, out) == out);
  }

#if __cplusplus >= 201103L
  std::srand(777);
  for (int iter = 0; iter < 400; ++iter)
    {
      const int n = std::rand() % 20;
      int a[24];
      for (int i = 0; i < n; ++i) a[i] = std::rand() % 19 - 9;
      CHECK_MSG(cxx14::accumulate(a, a+n, 0) == std::accumulate(a, a+n, 0),
		"accumulate");
      CHECK_MSG(cxx14::accumulate(a, a+n, 3, Add()) ==
		std::accumulate(a, a+n, 3, Add()), "accumulate-op");
      CHECK_MSG(cxx14::inner_product(a, a+n, a, 0) ==
		std::inner_product(a, a+n, a, 0), "inner_product");
      CHECK_MSG(cxx14::inner_product(a, a+n, a, 0, Add(), Mul()) ==
		std::inner_product(a, a+n, a, 0, Add(), Mul()),
		"inner_product-op");
      int p1[24], p2[24];
      cxx14::partial_sum(a, a+n, p1);
      std::partial_sum(a, a+n, p2);
      for (int i = 0; i < n; ++i) CHECK_MSG(p1[i] == p2[i], "partial_sum");
      cxx14::partial_sum(a, a+n, p1, Add());
      std::partial_sum(a, a+n, p2, Add());
      for (int i = 0; i < n; ++i) CHECK_MSG(p1[i] == p2[i], "partial_sum-op");
      cxx14::adjacent_difference(a, a+n, p1);
      std::adjacent_difference(a, a+n, p2);
      for (int i = 0; i < n; ++i)
	CHECK_MSG(p1[i] == p2[i], "adjacent_difference");
      cxx14::adjacent_difference(a, a+n, p1, Sub());
      std::adjacent_difference(a, a+n, p2, Sub());
      for (int i = 0; i < n; ++i)
	CHECK_MSG(p1[i] == p2[i], "adjacent_difference-op");
      int i1[24], i2[24];
      int start = std::rand() % 11 - 5;
      cxx14::iota(i1, i1+n, start);
      std::iota(i2, i2+n, start);
      for (int i = 0; i < n; ++i) CHECK_MSG(i1[i] == i2[i], "iota");
      ++g_diff_cases;
    }
#endif

  // gtest 已逐条判定断言；这里只保留 C++14 差分模式的样本计数信息。
  std::printf("numeric_test: diff cases=%ld\n", g_diff_cases);

}

