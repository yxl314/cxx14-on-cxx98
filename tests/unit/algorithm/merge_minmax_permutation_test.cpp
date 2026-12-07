/* ===========================================================================
 * algorithm 归并 / 集合 / 极值 / 字典序比较 / 排列黑盒测试
 * （[alg.merge] 25.4.4、[alg.set.operations] 25.4.5、
 *   [alg.min.max] 25.4.7、[alg.lex.comparison] 25.4.8、[alg.permutation.generators] 25.4.9）。
 *
 * 边界：空区间、单元素、重复元素（多重集合语义）、已排序/逆序、
 *       谓词版本、min/max 相等时返回首参、minmax_element 的 (first min, last max)
 *       语义、排列回绕（全降序 → 全升序 / 反之）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "algorithm_util.hpp"

namespace
{

using algtest::Greater;
using algtest::Less;

/* ------------------------------------------------------------------------- */
/* merge / inplace_merge                                                     */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMerge, Merge)
{
	const int a[4] = {1, 3, 5, 7};
	const int b[3] = {2, 4, 6};
	int out[7] = {0, 0, 0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::merge(a, a + 4, b, b + 3, out), out + 7);
	const int expected[7] = {1, 2, 3, 4, 5, 6, 7};
	EXPECT_TRUE(algtest::range_equals(out, out + 7, expected, 7));

	/* 空区间组合 */
	int out2[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::merge(a, a, b, b, out2), out2);
	EXPECT_EQ(cxx14::merge(a, a + 4, b, b, out2), out2 + 4);
	const int expected2[4] = {1, 3, 5, 7};
	EXPECT_TRUE(algtest::range_equals(out2, out2 + 4, expected2, 4));

	/* 重复元素（多重集合语义：相等时取第一区间元素） */
	const int c[3] = {1, 2, 2};
	const int d[3] = {2, 2, 3};
	int out3[6] = {0, 0, 0, 0, 0, 0};
	cxx14::merge(c, c + 3, d, d + 3, out3);
	const int expected3[6] = {1, 2, 2, 2, 2, 3};
	EXPECT_TRUE(algtest::range_equals(out3, out3 + 6, expected3, 6));

	/* 谓词版本（降序合并） */
	const int e[3] = {9, 5, 1};
	const int f[2] = {8, 2};
	int out4[5] = {0, 0, 0, 0, 0};
	cxx14::merge(e, e + 3, f, f + 2, out4, Greater());
	const int expected4[5] = {9, 8, 5, 2, 1};
	EXPECT_TRUE(algtest::range_equals(out4, out4 + 5, expected4, 5));
}

TEST(AlgorithmMerge, InplaceMerge)
{
	int a[6] = {1, 4, 2, 3, 5, 6}; /* [0,2) 与 [2,6) 各自有序 */
	cxx14::inplace_merge(a, a + 2, a + 6);
	const int expected[6] = {1, 2, 3, 4, 5, 6};
	EXPECT_TRUE(algtest::range_equals(a, a + 6, expected, 6));

	/* 空左半 / 空右半 / 空区间 */
	int b[4] = {1, 2, 3, 4};
	cxx14::inplace_merge(b, b, b + 4);
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected, 4));
	cxx14::inplace_merge(b, b + 4, b + 4);
	EXPECT_EQ(b[0], 1);
	cxx14::inplace_merge(b, b, b);

	/* 谓词版本 */
	int c[6] = {9, 5, 8, 2, 1, 0};
	cxx14::inplace_merge(c, c + 2, c + 6, Greater());
	const int expected2[6] = {9, 8, 5, 2, 1, 0};
	EXPECT_TRUE(algtest::range_equals(c, c + 6, expected2, 6));

	/* 大规模（分配临时缓冲区的 adaptive 路径） */
	static int big[500];
	for (int i = 0; i < 250; ++i)
	{
		big[i] = i * 2;
		big[250 + i] = i * 2 + 1;
	}
	cxx14::inplace_merge(big, big + 250, big + 500);
	bool ok = true;
	for (int i = 0; i < 500; ++i)
		ok = ok && big[i] == i;
	EXPECT_TRUE(ok);
}

/* ------------------------------------------------------------------------- */
/* 集合运算                                                                  */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMerge, SetUnion)
{
	const int a[4] = {1, 3, 5, 7};
	const int b[3] = {2, 3, 6};
	int out[7] = {0, 0, 0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_union(a, a + 4, b, b + 3, out), out + 6);
	const int expected[6] = {1, 2, 3, 5, 6, 7};
	EXPECT_TRUE(algtest::range_equals(out, out + 6, expected, 6));

	/* 空输入 */
	int out2[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_union(a, a, b, b, out2), out2);
	EXPECT_EQ(cxx14::set_union(a, a + 4, b, b, out2), out2 + 4);
	const int expected2[4] = {1, 3, 5, 7};
	EXPECT_TRUE(algtest::range_equals(out2, out2 + 4, expected2, 4));

	/* 重复元素（多重集合：max(count) 次） */
	const int c[3] = {1, 1, 2};
	const int d[3] = {1, 2, 2};
	int out3[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_union(c, c + 3, d, d + 3, out3), out3 + 4);
	const int expected3[4] = {1, 1, 2, 2};
	EXPECT_TRUE(algtest::range_equals(out3, out3 + 4, expected3, 4));

	/* 谓词版本 */
	int out4[6] = {0, 0, 0, 0, 0, 0};
	cxx14::set_union(a, a + 4, b, b + 3, out4, Less());
	EXPECT_EQ(out4[0], 1);
}

TEST(AlgorithmMerge, SetIntersection)
{
	const int a[5] = {1, 2, 3, 4, 5};
	const int b[4] = {2, 4, 4, 6};
	int out[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_intersection(a, a + 5, b, b + 4, out), out + 2);
	const int expected[2] = {2, 4};
	EXPECT_TRUE(algtest::range_equals(out, out + 2, expected, 2));

	/* 无交集 */
	const int c[2] = {8, 9};
	int out2[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_intersection(a, a + 5, c, c + 2, out2), out2);

	/* 重复元素（min(count)） */
	const int d[3] = {1, 1, 2};
	const int e[3] = {1, 1, 1};
	int out3[3] = {0, 0, 0};
	EXPECT_EQ(cxx14::set_intersection(d, d + 3, e, e + 3, out3), out3 + 2);
	const int expected3[2] = {1, 1};
	EXPECT_TRUE(algtest::range_equals(out3, out3 + 2, expected3, 2));

	/* 谓词版本：降序区间 + Greater */
	const int da[5] = {5, 4, 3, 2, 1};
	const int db[4] = {6, 4, 4, 2};
	int out4[2] = {0, 0};
	EXPECT_EQ(cxx14::set_intersection(da, da + 5, db, db + 4, out4, Greater()),
	          out4 + 2);
	const int expected4[2] = {4, 2};
	EXPECT_TRUE(algtest::range_equals(out4, out4 + 2, expected4, 2));
}

TEST(AlgorithmMerge, SetDifference)
{
	const int a[5] = {1, 2, 3, 4, 5};
	const int b[3] = {2, 4, 6};
	int out[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_difference(a, a + 5, b, b + 3, out), out + 3);
	const int expected[3] = {1, 3, 5};
	EXPECT_TRUE(algtest::range_equals(out, out + 3, expected, 3));

	/* 重复元素计数差 */
	const int c[4] = {1, 1, 1, 2};
	const int d[2] = {1, 2};
	int out2[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_difference(c, c + 4, d, d + 2, out2), out2 + 2);
	const int expected2[2] = {1, 1};
	EXPECT_TRUE(algtest::range_equals(out2, out2 + 2, expected2, 2));

	/* 谓词版本 + 空输入 */
	int out3[5] = {0, 0, 0, 0, 0};
	cxx14::set_difference(a, a + 5, b, b + 3, out3, Less());
	EXPECT_EQ(out3[0], 1);
	EXPECT_EQ(cxx14::set_difference(a, a, b, b + 3, out3), out3);
}

TEST(AlgorithmMerge, SetSymmetricDifference)
{
	const int a[4] = {1, 2, 3, 5};
	const int b[4] = {2, 3, 4, 6};
	int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_symmetric_difference(a, a + 4, b, b + 4, out),
	          out + 4);
	const int expected[4] = {1, 4, 5, 6};
	EXPECT_TRUE(algtest::range_equals(out, out + 4, expected, 4));

	/* 重复元素：对称差 = 计数绝对差 */
	const int c[4] = {1, 1, 2, 3};
	const int d[2] = {1, 3};
	int out2[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::set_symmetric_difference(c, c + 4, d, d + 2, out2),
	          out2 + 2);
	const int expected2[2] = {1, 2};
	EXPECT_TRUE(algtest::range_equals(out2, out2 + 2, expected2, 2));

	/* 谓词版本 + 空输入 */
	int out3[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	cxx14::set_symmetric_difference(a, a + 4, b, b + 4, out3, Less());
	EXPECT_EQ(out3[0], 1);
	EXPECT_EQ(cxx14::set_symmetric_difference(a, a, b, b, out3), out3);
}

TEST(AlgorithmMerge, Includes)
{
	const int big[5] = {1, 2, 3, 4, 5};
	const int sub[3] = {2, 3, 5};
	const int nosub[2] = {2, 6};
	EXPECT_TRUE(cxx14::includes(big, big + 5, sub, sub + 3));
	EXPECT_FALSE(cxx14::includes(big, big + 5, nosub, nosub + 2));
	/* 空子集恒 true；空超集 + 非空子集 false */
	EXPECT_TRUE(cxx14::includes(big, big + 5, sub, sub));
	EXPECT_TRUE(cxx14::includes(big, big, sub, sub));
	EXPECT_FALSE(cxx14::includes(big, big, sub, sub + 3));
	/* 重复计数 */
	const int dup[3] = {2, 2, 3};
	EXPECT_TRUE(cxx14::includes(dup, dup + 3, dup, dup + 3));
	const int one2[1] = {2};
	EXPECT_TRUE(cxx14::includes(dup, dup + 3, one2, one2 + 1));
	/* 谓词版本 */
	EXPECT_TRUE(cxx14::includes(big, big + 5, sub, sub + 3, Less()));
	EXPECT_FALSE(cxx14::includes(big, big + 5, nosub, nosub + 2, Less()));
}

/* ------------------------------------------------------------------------- */
/* min / max / min_element / max_element / minmax_element / minmax          */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMinMax, MinMaxValues)
{
	EXPECT_EQ(cxx14::min(3, 5), 3);
	EXPECT_EQ(cxx14::min(5, 3), 3);
	EXPECT_EQ(cxx14::max(3, 5), 5);
	EXPECT_EQ(cxx14::max(5, 3), 5);
	/* 相等时均返回首参（标准要求 min/max 返回 a） */
	const int a = 7;
	const int b = 7;
	EXPECT_TRUE(&cxx14::min(a, b) == &a);
	EXPECT_TRUE(&cxx14::max(a, b) == &a);

	/* 谓词版本 */
	EXPECT_EQ(cxx14::min(3, 5, Greater()), 5);
	EXPECT_EQ(cxx14::max(3, 5, Greater()), 3);
	EXPECT_EQ(cxx14::min(3, 5, Less()), 3);
}

TEST(AlgorithmMinMax, MinMaxElement)
{
	int a[6] = {3, 1, 4, 1, 5, 9};
	EXPECT_EQ(cxx14::min_element(a, a + 6) - a, 1);
	EXPECT_EQ(cxx14::max_element(a, a + 6) - a, 5);
	/* 相等元素：min_element 返回首个最小，max_element 返回首个最大 */
	int eq[4] = {2, 2, 2, 2};
	EXPECT_EQ(cxx14::min_element(eq, eq + 4), eq);
	EXPECT_EQ(cxx14::max_element(eq, eq + 4), eq);
	/* 空区间返回 last */
	EXPECT_EQ(cxx14::min_element(a, a), a);
	EXPECT_EQ(cxx14::max_element(a, a), a);
	/* 谓词版本 */
	EXPECT_EQ(cxx14::min_element(a, a + 6, Greater()) - a, 5);
	EXPECT_EQ(cxx14::max_element(a, a + 6, Greater()) - a, 1);
}

TEST(AlgorithmMinMax, MinMaxElementPair)
{
	/* 标准语义：first = 首个最小，second = 最后一个最大 */
	int a[7] = {3, 1, 9, 1, 5, 9, 2};
	cxx14::pair<int *, int *> r = cxx14::minmax_element(a, a + 7);
	EXPECT_EQ(r.first - a, 1);
	EXPECT_EQ(r.second - a, 5);

	/* 空/单元素/双元素 */
	int b[1] = {5};
	cxx14::pair<int *, int *> r2 = cxx14::minmax_element(b, b + 1);
	EXPECT_EQ(r2.first, b);
	EXPECT_EQ(r2.second, b);
	cxx14::pair<int *, int *> r3 = cxx14::minmax_element(b, b);
	EXPECT_EQ(r3.first, b);
	int c[2] = {5, 3};
	cxx14::pair<int *, int *> r4 = cxx14::minmax_element(c, c + 2);
	EXPECT_EQ(r4.first - c, 1);
	EXPECT_EQ(r4.second - c, 0);

	/* 偶数长度 + 谓词版本 */
	int d[6] = {4, 2, 6, 1, 5, 3};
	cxx14::pair<int *, int *> r5 = cxx14::minmax_element(d, d + 6, Less());
	EXPECT_EQ(r5.first - d, 3);
	EXPECT_EQ(r5.second - d, 2);
	cxx14::pair<int *, int *> r6 = cxx14::minmax_element(d, d + 6, Greater());
	EXPECT_EQ(r6.first - d, 2);
	EXPECT_EQ(r6.second - d, 3);
}

TEST(AlgorithmMinMax, MinMaxTwoValues)
{
	/* B 类：本库 minmax 两值版返回 pair<T,T>（按值），C++14 为 pair<const T&,const T&> */
	cxx14::pair<int, int> r = cxx14::minmax(3, 5);
	EXPECT_EQ(r.first, 3);
	EXPECT_EQ(r.second, 5);
	r = cxx14::minmax(5, 3);
	EXPECT_EQ(r.first, 3);
	EXPECT_EQ(r.second, 5);
	/* 相等 */
	r = cxx14::minmax(4, 4);
	EXPECT_EQ(r.first, 4);
	EXPECT_EQ(r.second, 4);
	/* 谓词版本 */
	r = cxx14::minmax(3, 5, Greater());
	EXPECT_EQ(r.first, 5);
	EXPECT_EQ(r.second, 3);
}

/* ------------------------------------------------------------------------- */
/* lexicographical_compare                                                   */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMinMax, LexicographicalCompare)
{
	const int a[3] = {1, 2, 3};
	const int b[3] = {1, 2, 4};
	const int c[2] = {1, 2};
	EXPECT_TRUE(cxx14::lexicographical_compare(a, a + 3, b, b + 3));
	EXPECT_FALSE(cxx14::lexicographical_compare(b, b + 3, a, a + 3));
	EXPECT_FALSE(cxx14::lexicographical_compare(a, a + 3, a, a + 3));
	/* 前缀更短者小 */
	EXPECT_TRUE(cxx14::lexicographical_compare(c, c + 2, a, a + 3));
	EXPECT_FALSE(cxx14::lexicographical_compare(a, a + 3, c, c + 2));
	/* 空区间 */
	EXPECT_TRUE(cxx14::lexicographical_compare(c, c, a, a + 3));
	EXPECT_FALSE(cxx14::lexicographical_compare(c, c, c, c));
	/* 谓词版本 */
	EXPECT_TRUE(cxx14::lexicographical_compare(a, a + 3, b, b + 3, Less()));
	EXPECT_FALSE(cxx14::lexicographical_compare(b, b + 3, a, a + 3, Less()));
	EXPECT_TRUE(cxx14::lexicographical_compare(b, b + 3, a, a + 3, Greater()));
}

/* ------------------------------------------------------------------------- */
/* next_permutation / prev_permutation                                       */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMerge, NextPermutation)
{
	int a[3] = {1, 2, 3};
	EXPECT_TRUE(cxx14::next_permutation(a, a + 3));
	const int p1[3] = {1, 3, 2};
	EXPECT_TRUE(algtest::range_equals(a, a + 3, p1, 3));
	EXPECT_TRUE(cxx14::next_permutation(a, a + 3));
	const int p2[3] = {2, 1, 3};
	EXPECT_TRUE(algtest::range_equals(a, a + 3, p2, 3));

	/* 全降序 → 回绕到升序并返回 false */
	int b[3] = {3, 2, 1};
	EXPECT_FALSE(cxx14::next_permutation(b, b + 3));
	const int asc[3] = {1, 2, 3};
	EXPECT_TRUE(algtest::range_equals(b, b + 3, asc, 3));

	/* 空 / 单元素 */
	int c[1] = {1};
	EXPECT_FALSE(cxx14::next_permutation(c, c));
	EXPECT_FALSE(cxx14::next_permutation(c, c + 1));
	EXPECT_EQ(c[0], 1);

	/* 全相同 */
	int d[3] = {2, 2, 2};
	EXPECT_FALSE(cxx14::next_permutation(d, d + 3));

	/* 谓词版本（降序字典序的 next） */
	int e[3] = {3, 2, 1};
	EXPECT_TRUE(cxx14::next_permutation(e, e + 3, Greater()));
	const int e2[3] = {3, 1, 2};
	EXPECT_TRUE(algtest::range_equals(e, e + 3, e2, 3));
}

TEST(AlgorithmMerge, PrevPermutation)
{
	int a[3] = {1, 2, 3};
	EXPECT_FALSE(cxx14::prev_permutation(a, a + 3));
	const int desc[3] = {3, 2, 1};
	EXPECT_TRUE(algtest::range_equals(a, a + 3, desc, 3));

	int b[3] = {3, 2, 1};
	EXPECT_TRUE(cxx14::prev_permutation(b, b + 3));
	const int p1[3] = {3, 1, 2};
	EXPECT_TRUE(algtest::range_equals(b, b + 3, p1, 3));

	/* 空 / 单元素 / 全相同 */
	int c[1] = {1};
	EXPECT_FALSE(cxx14::prev_permutation(c, c + 1));
	EXPECT_EQ(c[0], 1);
	cxx14::prev_permutation(c, c);
	int d[2] = {5, 5};
	EXPECT_FALSE(cxx14::prev_permutation(d, d + 2));

	/* 谓词版本：Greater 定义降序字典序，{1,2,3} 是最后一个排列 →
	   prev 返回 true 并给出前一个 {1,3,2}（std 同语义） */
	int e[3] = {1, 2, 3};
	EXPECT_TRUE(cxx14::prev_permutation(e, e + 3, Greater()));
	const int e2[3] = {1, 3, 2};
	EXPECT_TRUE(algtest::range_equals(e, e + 3, e2, 3));
}

} // namespace
