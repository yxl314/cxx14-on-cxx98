/* ===========================================================================
 * algorithm 数值算法黑盒测试（[numeric.ops] 26.7 / <numeric>）。
 *
 * 覆盖：accumulate（2 形态）/ inner_product（2 形态）/ partial_sum（2 形态）/
 *       adjacent_difference（2 形态）/ iota。
 * 边界：空区间、单元素、自定义初值类型（long/double 提升）、自定义二元运算、
 *       返回值（输出迭代器终点）；C++17 的 gcd/lcm/reduce 等显式不提供
 *       由负向测试覆盖（tests/negative/algorithm/）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "algorithm_util.hpp"

namespace
{

/* 自定义二元运算（C++98 不允许局部类型作模板实参 -> 放命名空间作用域） */
struct Mul
{
	int operator()(int __acc, int __v) const { return __acc * __v; }
};

struct AddMul
{
	int operator()(int __acc, int __prod) const { return __acc + __prod; }
};

struct Mul2
{
	int operator()(int __x, int __y) const { return __x * __y; }
};

struct SubMul
{
	int operator()(int __acc, int __prod) const { return __acc - __prod; }
};

struct Add
{
	int operator()(int __x, int __prev) const { return __x + __prev; }
};

/* iota 的自增类型 */
struct Counter
{
	int n;
	explicit Counter(int __n) : n(__n) {}
	Counter &operator++()
	{
		++n;
		return *this;
	}
	operator int() const { return n; }
};

/* ------------------------------------------------------------------------- */
/* accumulate                                                                */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmNumeric, Accumulate)
{
	const int a[5] = {1, 2, 3, 4, 5};
	EXPECT_EQ(cxx14::accumulate(a, a + 5, 0), 15);
	EXPECT_EQ(cxx14::accumulate(a, a, 42), 42);

	/* 初值类型决定返回类型（long） */
	EXPECT_EQ(cxx14::accumulate(a, a + 5, 0L), 15L);

	EXPECT_EQ(cxx14::accumulate(a, a + 5, 1, Mul()), 120);
	EXPECT_EQ(cxx14::accumulate(a, a, 7, Mul()), 7);
}

/* ------------------------------------------------------------------------- */
/* inner_product                                                             */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmNumeric, InnerProduct)
{
	const int a[4] = {1, 2, 3, 4};
	const int b[4] = {5, 6, 7, 8};
	/* 1*5 + 2*6 + 3*7 + 4*8 = 70 */
	EXPECT_EQ(cxx14::inner_product(a, a + 4, b, 0), 70);
	EXPECT_EQ(cxx14::inner_product(a, a, b, 9), 9);
	EXPECT_EQ(cxx14::inner_product(a, a + 4, b, 0L), 70L);

	EXPECT_EQ(cxx14::inner_product(a, a + 4, b, 100, AddMul(), Mul2()), 170);

	/* 100 - 5 - 12 - 21 - 32 = 30 */
	EXPECT_EQ(cxx14::inner_product(a, a + 4, b, 100, SubMul(), Mul2()), 30);
}

/* ------------------------------------------------------------------------- */
/* partial_sum                                                               */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmNumeric, PartialSum)
{
	const int a[5] = {1, 2, 3, 4, 5};
	int out[6] = {0, 0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::partial_sum(a, a + 5, out), out + 5);
	const int expected[5] = {1, 3, 6, 10, 15};
	EXPECT_TRUE(algtest::range_equals(out, out + 5, expected, 5));
	/* 返回点之后不被写 */
	EXPECT_EQ(out[5], 0);

	/* 空 / 单元素 */
	EXPECT_EQ(cxx14::partial_sum(a, a, out), out);
	EXPECT_EQ(cxx14::partial_sum(a, a + 1, out), out + 1);
	EXPECT_EQ(out[0], 1);

	EXPECT_EQ(cxx14::partial_sum(a, a + 4, out, Mul()), out + 4);
	const int expected2[4] = {1, 2, 6, 24};
	EXPECT_TRUE(algtest::range_equals(out, out + 4, expected2, 4));
	EXPECT_EQ(cxx14::partial_sum(a, a, out, Mul()), out);
}

/* ------------------------------------------------------------------------- */
/* adjacent_difference                                                       */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmNumeric, AdjacentDifference)
{
	const int a[5] = {2, 5, 9, 14, 20};
	int out[6] = {0, 0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::adjacent_difference(a, a + 5, out), out + 5);
	/* 首元素为原值，其后为相邻差 */
	const int expected[5] = {2, 3, 4, 5, 6};
	EXPECT_TRUE(algtest::range_equals(out, out + 5, expected, 5));
	EXPECT_EQ(out[5], 0);

	/* 空 / 单元素 */
	EXPECT_EQ(cxx14::adjacent_difference(a, a, out), out);
	EXPECT_EQ(cxx14::adjacent_difference(a, a + 1, out), out + 1);
	EXPECT_EQ(out[0], 2);

	EXPECT_EQ(cxx14::adjacent_difference(a, a + 3, out, Add()), out + 3);
	const int expected2[3] = {2, 7, 14};
	EXPECT_TRUE(algtest::range_equals(out, out + 3, expected2, 3));
	EXPECT_EQ(cxx14::adjacent_difference(a, a, out, Add()), out);
}

/* ------------------------------------------------------------------------- */
/* iota                                                                      */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmNumeric, Iota)
{
	int a[5] = {0, 0, 0, 0, 0};
	cxx14::iota(a, a + 5, 10);
	const int expected[5] = {10, 11, 12, 13, 14};
	EXPECT_TRUE(algtest::range_equals(a, a + 5, expected, 5));

	/* 空区间不写 |
	   返回值按 C++11 起规定为 void（本库与 std 一致） */
	int b[2] = {9, 9};
	cxx14::iota(b, b, 5);
	EXPECT_EQ(b[0], 9);

	Counter c[3] = {Counter(0), Counter(0), Counter(0)};
	cxx14::iota(c, c + 3, Counter(7));
	EXPECT_EQ((int)c[0], 7);
	EXPECT_EQ((int)c[1], 8);
	EXPECT_EQ((int)c[2], 9);
}

} // namespace
