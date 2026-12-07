/* ===========================================================================
 * algorithm 修改序列算法黑盒测试（[alg.modifying.operations] 25.3、
 * [alg.partitions] 25.5）。
 *
 * 覆盖：replace / replace_if / replace_copy / replace_copy_if /
 *       remove / remove_if / remove_copy / remove_copy_if /
 *       unique / unique_copy（含谓词）/ reverse / reverse_copy /
 *       rotate / rotate_copy（前向/双向/随机访问三路径）/ shuffle /
 *       partition / stable_partition / partition_copy / is_partitioned /
 *       partition_point。
 * 边界：空区间、单元素、全相同、无匹配、稳定性、rotate 各 k 值、
 *       前向/双向/随机访问迭代器分派、返回值/返回对。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "algorithm_util.hpp"

namespace
{

using algtest::IsEven;
using algtest::bidirectional_iterator;
using algtest::forward_iterator;

struct SameAbs
{
	bool operator()(int __a, int __b) const
	{
		int __x = __a < 0 ? -__a : __a;
		int __y = __b < 0 ? -__b : __b;
		return __x == __y;
	}
};

/* 奇偶等价（unique 谓词版用；C++98 不允许局部类型作模板实参） */
struct SameParity
{
	bool operator()(int __a, int __b) const
	{
		return (__a % 2) == (__b % 2);
	}
};

/* ------------------------------------------------------------------------- */
/* replace 族                                                                */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmModify, Replace)
{
	int a[5] = {1, 2, 1, 3, 1};
	cxx14::replace(a, a + 5, 1, 9);
	const int expected[5] = {9, 2, 9, 3, 9};
	EXPECT_TRUE(algtest::range_equals(a, a + 5, expected, 5));

	/* 无匹配 → 不变；空区间 */
	int b[2] = {4, 5};
	cxx14::replace(b, b + 2, 7, 8);
	EXPECT_EQ(b[0], 4);
	cxx14::replace(b, b, 4, 0);
	EXPECT_EQ(b[0], 4);

	int c[5] = {1, 2, 3, 4, 5};
	cxx14::replace_if(c, c + 5, IsEven(), 0);
	const int expected2[5] = {1, 0, 3, 0, 5};
	EXPECT_TRUE(algtest::range_equals(c, c + 5, expected2, 5));
	cxx14::replace_if(c, c, IsEven(), 7);
	EXPECT_EQ(c[0], 1);
}

TEST(AlgorithmModify, ReplaceCopy)
{
	const int a[4] = {1, 2, 1, 3};
	int b[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::replace_copy(a, a + 4, b, 1, 9), b + 4);
	const int expected[4] = {9, 2, 9, 3};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected, 4));
	/* 源不被修改 */
	const int expected_src[4] = {1, 2, 1, 3};
	EXPECT_TRUE(algtest::range_equals(a, a + 4, expected_src, 4));

	int c[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::replace_copy_if(a, a + 4, c, IsEven(), 7), c + 4);
	const int expected2[4] = {1, 7, 1, 3};
	EXPECT_TRUE(algtest::range_equals(c, c + 4, expected2, 4));

	/* 空区间 */
	EXPECT_EQ(cxx14::replace_copy(a, a, b, 1, 9), b);
	EXPECT_EQ(cxx14::replace_copy_if(a, a, b, IsEven(), 9), b);
}

/* ------------------------------------------------------------------------- */
/* remove 族                                                                 */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmModify, Remove)
{
	int a[6] = {1, 2, 1, 3, 1, 4};
	int *end = cxx14::remove(a, a + 6, 1);
	EXPECT_EQ(end - a, 3);
	const int expected[3] = {2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(a, end, expected, 3));

	/* 全删除 / 无删除 / 空区间 */
	int b[3] = {5, 5, 5};
	EXPECT_EQ(cxx14::remove(b, b + 3, 5), b);
	int c[2] = {1, 2};
	EXPECT_EQ(cxx14::remove(c, c + 2, 9), c + 2);
	EXPECT_EQ(cxx14::remove(c, c, 1), c);

	/* remove_if */
	int d[5] = {1, 2, 3, 4, 5};
	int *end2 = cxx14::remove_if(d, d + 5, IsEven());
	EXPECT_EQ(end2 - d, 3);
	const int expected2[3] = {1, 3, 5};
	EXPECT_TRUE(algtest::range_equals(d, end2, expected2, 3));
	EXPECT_EQ(cxx14::remove_if(d, d, IsEven()), d);
}

TEST(AlgorithmModify, RemoveCopy)
{
	const int a[5] = {1, 2, 1, 3, 1};
	int b[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::remove_copy(a, a + 5, b, 1), b + 2);
	const int expected[2] = {2, 3};
	EXPECT_TRUE(algtest::range_equals(b, b + 2, expected, 2));

	int c[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::remove_copy_if(a, a + 5, c, algtest::IsOdd()), c + 1);
	EXPECT_EQ(c[0], 2);

	EXPECT_EQ(cxx14::remove_copy(a, a, b, 1), b);
	EXPECT_EQ(cxx14::remove_copy_if(a, a, b, IsEven()), b);
}

/* ------------------------------------------------------------------------- */
/* unique / unique_copy                                                      */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmModify, Unique)
{
	int a[8] = {1, 1, 2, 2, 2, 3, 1, 1};
	int *end = cxx14::unique(a, a + 8);
	EXPECT_EQ(end - a, 4);
	const int expected[4] = {1, 2, 3, 1};
	EXPECT_TRUE(algtest::range_equals(a, end, expected, 4));

	/* 空 / 单元素 / 全相同 */
	int b[1] = {7};
	EXPECT_EQ(cxx14::unique(b, b), b);
	EXPECT_EQ(cxx14::unique(b, b + 1), b + 1);
	int c[4] = {3, 3, 3, 3};
	EXPECT_EQ(cxx14::unique(c, c + 4), c + 1);
	EXPECT_EQ(c[0], 3);

	/* 谓词版本：|x| 相同视为重复（等价关系） */
	int d[6] = {-1, 1, 2, -2, 3, 4};
	int *end2 = cxx14::unique(d, d + 6, SameAbs());
	EXPECT_EQ(end2 - d, 4);
	const int expected_d[4] = {-1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(d, end2, expected_d, 4));

	int e[5] = {1, 1, 2, 2, 3};
	int *end3 = cxx14::unique(e, e + 5, SameParity());
	EXPECT_EQ(end3 - e, 3);
	const int expected3[3] = {1, 2, 3};
	EXPECT_TRUE(algtest::range_equals(e, end3, expected3, 3));
}

TEST(AlgorithmModify, UniqueCopy)
{
	const int a[7] = {1, 1, 2, 3, 3, 3, 4};
	int b[7] = {0, 0, 0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::unique_copy(a, a + 7, b), b + 4);
	const int expected[4] = {1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected, 4));

	/* 谓词版本 */
	const int c[5] = {1, 3, 2, 4, 5};
	int d[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::unique_copy(c, c + 5, d, SameParity()), d + 3);
	const int expected2[3] = {1, 2, 5};
	EXPECT_TRUE(algtest::range_equals(d, d + 3, expected2, 3));

	/* 空区间 */
	EXPECT_EQ(cxx14::unique_copy(a, a, b), b);
	EXPECT_EQ(cxx14::unique_copy(a, a, b, SameParity()), b);
}

/* ------------------------------------------------------------------------- */
/* reverse / reverse_copy（随机访问 + 双向分派）                             */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmModify, Reverse)
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	cxx14::reverse(a, a + 6);
	const int expected[6] = {6, 5, 4, 3, 2, 1};
	EXPECT_TRUE(algtest::range_equals(a, a + 6, expected, 6));

	/* 奇数长度 */
	int b[3] = {1, 2, 3};
	cxx14::reverse(b, b + 3);
	EXPECT_EQ(b[0], 3);
	EXPECT_EQ(b[1], 2);
	EXPECT_EQ(b[2], 1);

	/* 空/单元素 */
	int c[1] = {9};
	cxx14::reverse(c, c);
	EXPECT_EQ(c[0], 9);
	cxx14::reverse(c, c + 1);
	EXPECT_EQ(c[0], 9);

	/* 双向迭代器分派 */
	int d[5] = {1, 2, 3, 4, 5};
	bidirectional_iterator db(d), de(d + 5);
	cxx14::reverse(db, de);
	const int expected2[5] = {5, 4, 3, 2, 1};
	EXPECT_TRUE(algtest::range_equals(d, d + 5, expected2, 5));

	/* 双向空区间 */
	cxx14::reverse(db, db);
	cxx14::reverse(de, de);
}

TEST(AlgorithmModify, ReverseCopy)
{
	const int a[4] = {1, 2, 3, 4};
	int b[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::reverse_copy(a, a + 4, b), b + 4);
	const int expected[4] = {4, 3, 2, 1};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected, 4));
	EXPECT_EQ(cxx14::reverse_copy(a, a, b), b);
}

/* ------------------------------------------------------------------------- */
/* rotate / rotate_copy（前向/双向/随机访问三路径）                          */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmModify, RotateRandomAccess)
{
	/* 所有 k：返回 first + (last - middle)，内容 = [middle,last)+[first,middle) */
	for (int k = 0; k <= 5; ++k)
	{
		int a[5] = {1, 2, 3, 4, 5};
		int *ret = cxx14::rotate(a, a + k, a + 5);
		EXPECT_EQ(ret, a + (5 - k)) << "k=" << k;
		int expected[5];
		for (int i = 0; i < 5; ++i)
			expected[i] = ((i + k) % 5) + 1;
		EXPECT_TRUE(algtest::range_equals(a, a + 5, expected, 5))
		    << "k=" << k;
	}
	/* 返回值 = first + (last - middle)：
	   middle==first → last；middle==last → first（内容均不变） */
	int b[3] = {1, 2, 3};
	EXPECT_EQ(cxx14::rotate(b, b, b + 3), b + 3);
	EXPECT_EQ(b[0], 1);
	EXPECT_EQ(cxx14::rotate(b, b + 3, b + 3), b);
	EXPECT_EQ(b[0], 1);
	/* 空区间 */
	int c[1] = {1};
	EXPECT_EQ(cxx14::rotate(c, c, c), c);
	/* 全相同 */
	int d[4] = {7, 7, 7, 7};
	cxx14::rotate(d, d + 2, d + 4);
	EXPECT_EQ(d[0], 7);
}

TEST(AlgorithmModify, RotateBidirectionalAndForward)
{
	/* 双向分派：rotate 的 bidirectional 实现路径 */
	int a[5] = {1, 2, 3, 4, 5};
	bidirectional_iterator ab(a), ae(a + 5);
	bidirectional_iterator am(a + 2);
	bidirectional_iterator ret = cxx14::rotate(ab, am, ae);
	EXPECT_TRUE(ret == ab + 3);
	const int expected[5] = {3, 4, 5, 1, 2};
	EXPECT_TRUE(algtest::range_equals(a, a + 5, expected, 5));

	/* 前向分派：rotate 的 forward 实现路径（gcd 环搬移） */
	int b[6] = {1, 2, 3, 4, 5, 6};
	forward_iterator fb(b), fe(b + 6);
	forward_iterator fm(b + 4);
	forward_iterator fret = cxx14::rotate(fb, fm, fe);
	EXPECT_TRUE(fret == fb + 2);
	const int expected2[6] = {5, 6, 1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(b, b + 6, expected2, 6));

	/* 前向 + middle == first / middle == last 分支（返回值同标准公式） */
	forward_iterator f0(b);
	EXPECT_TRUE(cxx14::rotate(f0, f0, fe) == fe);
	EXPECT_TRUE(cxx14::rotate(f0, fe, fe) == f0);
	/* 前向 + middle == last-1（单元素搬移） */
	forward_iterator f1(b + 5);
	forward_iterator ret1 = cxx14::rotate(f0, f1, fe);
	EXPECT_TRUE(ret1 == fb + 1);
}

TEST(AlgorithmModify, RotateCopy)
{
	const int a[5] = {1, 2, 3, 4, 5};
	int b[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::rotate_copy(a, a + 2, a + 5, b), b + 5);
	const int expected[5] = {3, 4, 5, 1, 2};
	EXPECT_TRUE(algtest::range_equals(b, b + 5, expected, 5));
	/* middle == first → 原序 */
	int c[3] = {0, 0, 0};
	cxx14::rotate_copy(a, a, a + 3, c);
	const int expected2[3] = {1, 2, 3};
	EXPECT_TRUE(algtest::range_equals(c, c + 3, expected2, 3));
}

/* ------------------------------------------------------------------------- */
/* shuffle（B 类：引擎形态为 operator()(n) 的 0..n-1 均匀整数）              */
/* ------------------------------------------------------------------------- */
class DeterministicEngine
{
public:
	unsigned int state;
	int calls;

	explicit DeterministicEngine(unsigned int __seed) : state(__seed), calls(0) {}

	unsigned int operator()(unsigned int __n)
	{
		++calls;
		if (__n == 0)
			return 0;
		state = state * 1103515245u + 12345u;
		return (state >> 16) % __n;
	}
};

TEST(AlgorithmModify, Shuffle)
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	DeterministicEngine eng(42u);
	cxx14::shuffle(a, a + 6, eng);
	/* 结果必须是同元素的一个排列 */
	int sorted[6];
	cxx14::copy(a, a + 6, sorted);
	cxx14::sort(sorted, sorted + 6);
	const int expected[6] = {1, 2, 3, 4, 5, 6};
	EXPECT_TRUE(algtest::range_equals(sorted, sorted + 6, expected, 6));
	/* 实现按 i=1..n-1 调用引擎 n-1 次 */
	EXPECT_EQ(eng.calls, 5);

	/* 空区间/单元素不调用引擎 */
	DeterministicEngine eng2(7u);
	cxx14::shuffle(a, a, eng2);
	EXPECT_EQ(eng2.calls, 0);
	cxx14::shuffle(a, a + 1, eng2);
	EXPECT_EQ(eng2.calls, 0);

	/* 同一个 seed 结果可复现（引擎确定性） */
	int b[6] = {1, 2, 3, 4, 5, 6};
	DeterministicEngine eng3(42u);
	cxx14::shuffle(b, b + 6, eng3);
	EXPECT_TRUE(algtest::range_equals(a, a + 6, b, 6));
}

/* ------------------------------------------------------------------------- */
/* partition 族                                                              */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmModify, Partition)
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	int *point = cxx14::partition(a, a + 6, IsEven());
	EXPECT_EQ(point - a, 3);
	for (int *it = a; it != point; ++it)
		EXPECT_TRUE((*it % 2) == 0);
	for (int *it = point; it != a + 6; ++it)
		EXPECT_TRUE((*it % 2) != 0);

	/* 空 / 单元素 / 全 true / 全 false */
	int b[1] = {2};
	EXPECT_EQ(cxx14::partition(b, b, IsEven()), b);
	EXPECT_EQ(cxx14::partition(b, b + 1, IsEven()), b + 1);
	int c[3] = {2, 4, 6};
	EXPECT_EQ(cxx14::partition(c, c + 3, IsEven()), c + 3);
	int d[3] = {1, 3, 5};
	EXPECT_EQ(cxx14::partition(d, d + 3, IsEven()), d);

	/* 前向分派 */
	int e[5] = {1, 2, 3, 4, 5};
	forward_iterator fb(e), fe(e + 5);
	forward_iterator fp = cxx14::partition(fb, fe, IsEven());
	EXPECT_EQ(fp - fb, 2);
}

/* 稳定分区：相对顺序必须保持（标准强要求） */
struct ByLastDigit
{
	bool operator()(int __a) const { return (__a % 10) < 5; }
};

TEST(AlgorithmModify, StablePartition)
{
	int a[7] = {13, 2, 7, 4, 9, 6, 1};
	int *point = cxx14::stable_partition(a, a + 7, ByLastDigit());
	/* 低位（个位 <5）：13,2,4,1；高位：7,9,6 —— 各自保序 */
	EXPECT_EQ(point - a, 4);
	const int expected[7] = {13, 2, 4, 1, 7, 9, 6};
	EXPECT_TRUE(algtest::range_equals(a, a + 7, expected, 7));

	/* 空 / 单元素 / 全 true / 全 false（含 BUG-ALGO-004 回归：
	   单元素 pred=true 必须返回 end） */
	int b[1] = {2};
	EXPECT_EQ(cxx14::stable_partition(b, b, IsEven()), b);
	EXPECT_EQ(cxx14::stable_partition(b, b + 1, IsEven()), b + 1);
	int c[1] = {1};
	EXPECT_EQ(cxx14::stable_partition(c, c + 1, IsEven()), c);
	int d[3] = {2, 4, 6};
	EXPECT_EQ(cxx14::stable_partition(d, d + 3, IsEven()), d + 3);
	int e[3] = {1, 3, 5};
	EXPECT_EQ(cxx14::stable_partition(e, e + 3, IsEven()), e);

	/* 前向迭代器分派（forward 路径） */
	int f[5] = {1, 2, 3, 4, 5};
	forward_iterator fb(f), fe(f + 5);
	forward_iterator fp = cxx14::stable_partition(fb, fe, IsEven());
	EXPECT_EQ(fp - fb, 2);

	/* 较大规模（分配临时缓冲区的 adaptive 路径）；稳定性 = 两组内部按原序 */
	int g[100];
	int expected_big[100];
	int nlow = 0;
	for (int i = 0; i < 100; ++i)
		g[i] = 100 - i;
	for (int i = 0; i < 100; ++i)
		if (ByLastDigit()(g[i]))
			expected_big[nlow++] = g[i];
	for (int i = 0; i < 100; ++i)
		if (!ByLastDigit()(g[i]))
			expected_big[nlow++] = g[i];
	int *gp = cxx14::stable_partition(g, g + 100, ByLastDigit());
	EXPECT_EQ(gp - g, 50);
	EXPECT_TRUE(algtest::range_equals(g, g + 100, expected_big, 100));
}

TEST(AlgorithmModify, PartitionCopy)
{
	const int a[5] = {1, 2, 3, 4, 5};
	int even[3] = {0, 0, 0};
	int odd[3] = {0, 0, 0};
	cxx14::pair<int *, int *> ends =
	    cxx14::partition_copy(a, a + 5, even, odd, IsEven());
	EXPECT_EQ(ends.first - even, 2);
	EXPECT_EQ(ends.second - odd, 3);
	const int ee[2] = {2, 4};
	const int eo[3] = {1, 3, 5};
	EXPECT_TRUE(algtest::range_equals(even, ends.first, ee, 2));
	EXPECT_TRUE(algtest::range_equals(odd, ends.second, eo, 3));

	/* 空区间 */
	cxx14::pair<int *, int *> e2 =
	    cxx14::partition_copy(a, a, even, odd, IsEven());
	EXPECT_TRUE(e2.first == even);
	EXPECT_TRUE(e2.second == odd);
}

TEST(AlgorithmModify, IsPartitionedAndPartitionPoint)
{
	int part[6] = {2, 4, 6, 1, 3, 5};
	EXPECT_TRUE(cxx14::is_partitioned(part, part + 6, IsEven()));
	const int notpart[4] = {2, 1, 4, 3};
	EXPECT_FALSE(cxx14::is_partitioned(notpart, notpart + 4, IsEven()));
	EXPECT_TRUE(cxx14::is_partitioned(part, part, IsEven()));
	/* 全 true / 全 false */
	EXPECT_TRUE(cxx14::is_partitioned(part, part + 3, IsEven()));
	EXPECT_TRUE(cxx14::is_partitioned(part + 3, part + 6, IsEven()));

	EXPECT_EQ(cxx14::partition_point(part, part + 6, IsEven()) - part, 3);
	EXPECT_EQ(cxx14::partition_point(part, part, IsEven()), part);
	EXPECT_EQ(cxx14::partition_point(part, part + 3, IsEven()), part + 3);
	EXPECT_EQ(cxx14::partition_point(part + 3, part + 6, IsEven()), part + 3);

	/* 前向迭代器分派 */
	forward_iterator fb(part), fe(part + 6);
	EXPECT_TRUE(cxx14::is_partitioned(fb, fe, IsEven()));
	EXPECT_EQ(cxx14::partition_point(fb, fe, IsEven()) - fb, 3);
}

} // namespace
