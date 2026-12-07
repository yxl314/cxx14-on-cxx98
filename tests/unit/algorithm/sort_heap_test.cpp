/* ===========================================================================
 * algorithm 排序族 / 堆族 / 二分查找黑盒测试（[alg.sorting] 25.4）。
 *
 * 覆盖：sort / stable_sort / partial_sort / partial_sort_copy / nth_element /
 *       is_sorted / is_sorted_until / lower_bound / upper_bound / equal_range /
 *       binary_search / make_heap / push_heap / pop_heap / sort_heap /
 *       is_heap / is_heap_until。
 * 边界：空/单元素/已排序/逆序/全相同/含重复键；带谓词；稳定性（stable_sort）；
 *       nth_element 划分不变量；堆序列操作；二分查找重复元素区间。
 * 复杂度契约见 complexity_test.cpp（与 std 计次对比，同阶断言）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "algorithm_util.hpp"

namespace
{

using algtest::Greater;
using algtest::IsEven;

/* 稳定性探针元素：key 参与排序，seq 记录原始顺序 */
struct StableItem
{
	int key;
	int seq;
};

struct StableItemLess
{
	bool operator()(const StableItem &__a, const StableItem &__b) const
	{
		return __a.key < __b.key;
	}
};

struct StableLess
{
	bool operator()(const StableItem &__a, const StableItem &__b) const
	{
		return __a.key < __b.key;
	}
};

/* 生成固定伪随机数据（确定性） */
unsigned int lcg_next(unsigned int &__state)
{
	__state = __state * 1664525u + 1013904223u;
	return __state;
}

/* ------------------------------------------------------------------------- */
/* sort                                                                      */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSort, SortBasic)
{
	int a[8] = {5, 2, 8, 1, 9, 3, 7, 4};
	cxx14::sort(a, a + 8);
	const int expected[8] = {1, 2, 3, 4, 5, 7, 8, 9};
	EXPECT_TRUE(algtest::range_equals(a, a + 8, expected, 8));

	/* 空/单元素 */
	int b[1] = {5};
	cxx14::sort(b, b);
	EXPECT_EQ(b[0], 5);
	cxx14::sort(b, b + 1);
	EXPECT_EQ(b[0], 5);

	/* 已排序 / 逆序 / 全相同 */
	int c[5] = {1, 2, 3, 4, 5};
	cxx14::sort(c, c + 5);
	const int expected2[5] = {1, 2, 3, 4, 5};
	EXPECT_TRUE(algtest::range_equals(c, c + 5, expected2, 5));

	int d[5] = {5, 4, 3, 2, 1};
	cxx14::sort(d, d + 5);
	EXPECT_TRUE(algtest::range_equals(d, d + 5, expected2, 5));

	int e[4] = {7, 7, 7, 7};
	cxx14::sort(e, e + 4);
	EXPECT_EQ(e[0], 7);
	EXPECT_EQ(e[3], 7);

	/* 带谓词：降序 */
	int f[6] = {3, 1, 4, 1, 5, 9};
	cxx14::sort(f, f + 6, Greater());
	const int expected3[6] = {9, 5, 4, 3, 1, 1};
	EXPECT_TRUE(algtest::range_equals(f, f + 6, expected3, 6));
}

TEST(AlgorithmSort, SortAllSizes)
{
	/* 阈值附近 + 随机数据：验证与 std::sort 相同的排序结果 */
	for (int n = 0; n <= 40; ++n)
	{
		int a[64];
		unsigned int state = 12345u + (unsigned int)n;
		for (int i = 0; i < n; ++i)
			a[i] = (int)(lcg_next(state) % 97u) - 48;
		cxx14::sort(a, a + n);
		bool sorted = true;
		for (int i = 0; i + 1 < n; ++i)
			sorted = sorted && !(a[i + 1] < a[i]);
		EXPECT_TRUE(sorted) << "n=" << n;
	}
}

/* ------------------------------------------------------------------------- */
/* stable_sort                                                               */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSort, StableSort)
{
	const int n = 8;
	StableItem a[8] = {{3, 0}, {1, 1}, {2, 2}, {3, 3}, {1, 4}, {2, 5},
	                   {3, 6}, {1, 7}};
	cxx14::stable_sort(a, a + n, StableLess());
	const int expected_keys[8] = {1, 1, 1, 2, 2, 3, 3, 3};
	for (int i = 0; i < n; ++i)
		EXPECT_EQ(a[i].key, expected_keys[i]) << "i=" << i;
	/* 稳定性：同 key 内 seq 递增 */
	for (int i = 0; i + 1 < n; ++i)
		if (a[i].key == a[i + 1].key)
			{
				EXPECT_TRUE(a[i].seq < a[i + 1].seq) << "i=" << i;
			}

	/* 空/单元素/全相同 */
	StableItem b[1] = {{5, 0}};
	cxx14::stable_sort(b, b, StableLess());
	cxx14::stable_sort(b, b + 1, StableLess());
	EXPECT_EQ(b[0].key, 5);
	StableItem c[3] = {{2, 0}, {2, 1}, {2, 2}};
	cxx14::stable_sort(c, c + 3, StableLess());
	EXPECT_EQ(c[0].seq, 0);
	EXPECT_EQ(c[2].seq, 2);

	/* 无谓词版本（int，含大规模 adaptive 路径） */
	const int big_n = 1000;
	static int big[big_n];
	unsigned int state = 777u;
	for (int i = 0; i < big_n; ++i)
		big[i] = (int)(lcg_next(state) % 1000u);
	cxx14::stable_sort(big, big + big_n);
	bool sorted = true;
	for (int i = 0; i + 1 < big_n; ++i)
		sorted = sorted && big[i] <= big[i + 1];
	EXPECT_TRUE(sorted);

	int small[4] = {4, 2, 3, 1};
	cxx14::stable_sort(small, small + 4);
	const int expected2[4] = {1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(small, small + 4, expected2, 4));
}

/* ------------------------------------------------------------------------- */
/* partial_sort / partial_sort_copy / nth_element                            */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSort, PartialSort)
{
	int a[7] = {5, 2, 8, 1, 9, 3, 7};
	cxx14::partial_sort(a, a + 3, a + 7);
	const int expected[3] = {1, 2, 3};
	EXPECT_TRUE(algtest::range_equals(a, a + 3, expected, 3));

	/* middle == first：空范围（无操作） */
	int b[4] = {4, 3, 2, 1};
	cxx14::partial_sort(b, b, b + 4);
	const int expected_b[4] = {4, 3, 2, 1};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected_b, 4));

	/* middle == last：完整排序 */
	int c[5] = {5, 3, 1, 4, 2};
	cxx14::partial_sort(c, c + 5, c + 5);
	const int expected2[5] = {1, 2, 3, 4, 5};
	EXPECT_TRUE(algtest::range_equals(c, c + 5, expected2, 5));

	/* 逆序谓词：前 k 个为最大 k 个的降序 */
	int d[6] = {3, 1, 4, 1, 5, 9};
	cxx14::partial_sort(d, d + 3, d + 6, Greater());
	EXPECT_EQ(d[0], 9);
	EXPECT_EQ(d[1], 5);
	EXPECT_EQ(d[2], 4);

	/* 空/单元素 */
	int e[1] = {1};
	cxx14::partial_sort(e, e, e + 1);
	cxx14::partial_sort(e, e + 1, e + 1);
	EXPECT_EQ(e[0], 1);
}

TEST(AlgorithmSort, PartialSortCopy)
{
	const int src[6] = {3, 1, 4, 1, 5, 9};
	int dst[3] = {0, 0, 0};
	EXPECT_EQ(cxx14::partial_sort_copy(src, src + 6, dst, dst + 3), dst + 3);
	const int expected[3] = {1, 1, 3};
	EXPECT_TRUE(algtest::range_equals(dst, dst + 3, expected, 3));

	/* 目标区间大于源：只填前 6 个 */
	int dst2[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::partial_sort_copy(src, src + 6, dst2, dst2 + 8),
	          dst2 + 6);
	const int expected2[6] = {1, 1, 3, 4, 5, 9};
	EXPECT_TRUE(algtest::range_equals(dst2, dst2 + 6, expected2, 6));

	/* 谓词版本 */
	int dst3[2] = {0, 0};
	cxx14::partial_sort_copy(src, src + 6, dst3, dst3 + 2, Greater());
	EXPECT_EQ(dst3[0], 9);
	EXPECT_EQ(dst3[1], 5);

	/* 空源/空目标 */
	EXPECT_EQ(cxx14::partial_sort_copy(src, src, dst, dst + 3), dst);
	EXPECT_EQ(cxx14::partial_sort_copy(src, src + 6, dst, dst), dst);
}

TEST(AlgorithmSort, NthElement)
{
	/* nth_element 后：[first,nth) 均 <= *nth，(nth,last) 均 >= *nth */
	for (int k = 0; k < 7; ++k)
	{
		int a[7] = {5, 2, 8, 1, 9, 3, 7};
		cxx14::nth_element(a, a + k, a + 7);
		for (int i = 0; i < k; ++i)
			EXPECT_TRUE(a[i] <= a[k]) << "k=" << k << " i=" << i;
		for (int i = k + 1; i < 7; ++i)
			EXPECT_TRUE(a[k] <= a[i]) << "k=" << k << " i=" << i;
	}

	/* 空/单元素/两端 */
	int b[1] = {3};
	cxx14::nth_element(b, b, b + 1);
	EXPECT_EQ(b[0], 3);
	int c[3] = {3, 1, 2};
	cxx14::nth_element(c, c + 2, c + 3);
	EXPECT_EQ(c[2], 3);
	int d[3] = {3, 1, 2};
	cxx14::nth_element(d, d, d + 3);
	EXPECT_EQ(d[0], 1);

	/* 谓词版本（降序：nth 位置为第 k 大） */
	int e[5] = {5, 1, 4, 2, 3};
	cxx14::nth_element(e, e + 2, e + 5, Greater());
	EXPECT_EQ(e[2], 3);
}

TEST(AlgorithmSort, IsSorted)
{
	const int sorted[4] = {1, 2, 3, 4};
	const int unsorted[4] = {1, 3, 2, 4};
	const int equal[3] = {2, 2, 2};

	EXPECT_TRUE(cxx14::is_sorted(sorted, sorted + 4));
	EXPECT_FALSE(cxx14::is_sorted(unsorted, unsorted + 4));
	EXPECT_TRUE(cxx14::is_sorted(sorted, sorted));
	EXPECT_TRUE(cxx14::is_sorted(sorted, sorted + 1));
	EXPECT_TRUE(cxx14::is_sorted(equal, equal + 3));

	EXPECT_EQ(cxx14::is_sorted_until(sorted, sorted + 4), sorted + 4);
	EXPECT_EQ(cxx14::is_sorted_until(unsorted, unsorted + 4) - unsorted, 2);
	EXPECT_EQ(cxx14::is_sorted_until(sorted, sorted), sorted);

	/* 谓词版本 */
	EXPECT_TRUE(cxx14::is_sorted(sorted, sorted + 4, algtest::Less()));
	EXPECT_FALSE(cxx14::is_sorted(sorted, sorted + 4, Greater()));
	EXPECT_EQ(cxx14::is_sorted_until(sorted, sorted + 4, Greater()), sorted + 1);
	EXPECT_EQ(cxx14::is_sorted_until(sorted, sorted + 4, algtest::Less()),
	          sorted + 4);
}

/* ------------------------------------------------------------------------- */
/* 二分查找（[lower.bound]/[upper.bound]/[equal.range]/[binary.search]）      */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSort, BinarySearchFamily)
{
	const int a[8] = {1, 2, 2, 2, 4, 5, 5, 9};
	const int *first = a;
	const int *last = a + 8;

	/* 重复键边界 */
	EXPECT_EQ(cxx14::lower_bound(first, last, 2) - a, 1);
	EXPECT_EQ(cxx14::upper_bound(first, last, 2) - a, 4);
	EXPECT_EQ(cxx14::lower_bound(first, last, 3) - a, 4);
	EXPECT_EQ(cxx14::upper_bound(first, last, 3) - a, 4);
	EXPECT_EQ(cxx14::lower_bound(first, last, 0) - a, 0);
	EXPECT_EQ(cxx14::upper_bound(first, last, 10) - a, 8);

	EXPECT_TRUE(cxx14::binary_search(first, last, 4));
	EXPECT_TRUE(cxx14::binary_search(first, last, 2));
	EXPECT_FALSE(cxx14::binary_search(first, last, 3));
	EXPECT_FALSE(cxx14::binary_search(first, last, 0));
	EXPECT_FALSE(cxx14::binary_search(first, last, 10));

	cxx14::pair<const int *, const int *> er =
	    cxx14::equal_range(first, last, 5);
	EXPECT_EQ(er.first - a, 5);
	EXPECT_EQ(er.second - a, 7);
	er = cxx14::equal_range(first, last, 3);
	EXPECT_EQ(er.first - a, 4);
	EXPECT_EQ(er.second - a, 4);

	/* 空区间 */
	EXPECT_EQ(cxx14::lower_bound(first, first, 2), first);
	EXPECT_EQ(cxx14::upper_bound(first, first, 2), first);
	EXPECT_FALSE(cxx14::binary_search(first, first, 2));
	EXPECT_EQ(cxx14::equal_range(first, first, 2).first, first);

	/* 谓词版本（降序数组 + Greater） */
	const int desc[6] = {9, 5, 4, 3, 2, 1};
	EXPECT_EQ(cxx14::lower_bound(desc, desc + 6, 4, Greater()) - desc, 2);
	EXPECT_EQ(cxx14::upper_bound(desc, desc + 6, 4, Greater()) - desc, 3);
	EXPECT_TRUE(cxx14::binary_search(desc, desc + 6, 3, Greater()));
	EXPECT_FALSE(cxx14::binary_search(desc, desc + 6, 8, Greater()));

	/* 全相同元素 */
	const int same[4] = {7, 7, 7, 7};
	EXPECT_EQ(cxx14::lower_bound(same, same + 4, 7), same);
	EXPECT_EQ(cxx14::upper_bound(same, same + 4, 7), same + 4);
	cxx14::pair<const int *, const int *> er2 =
	    cxx14::equal_range(same, same + 4, 7);
	EXPECT_EQ(er2.first, same);
	EXPECT_EQ(er2.second, same + 4);
}

/* ------------------------------------------------------------------------- */
/* 堆族（[alg.heap.operations]）                                             */
/* ------------------------------------------------------------------------- */
bool is_max_heap(const int *__first, const int *__last)
{
	const std::ptrdiff_t __n = __last - __first;
	for (std::ptrdiff_t __i = 0; __i < __n; ++__i)
	{
		const std::ptrdiff_t __l = 2 * __i + 1;
		const std::ptrdiff_t __r = 2 * __i + 2;
		if (__l < __n && __first[__i] < __first[__l])
			return false;
		if (__r < __n && __first[__i] < __first[__r])
			return false;
	}
	return true;
}

TEST(AlgorithmSort, HeapOperations)
{
	int a[7] = {5, 2, 8, 1, 9, 3, 7};
	cxx14::make_heap(a, a + 7);
	EXPECT_TRUE(is_max_heap(a, a + 7));
	EXPECT_EQ(a[0], 9);
	EXPECT_TRUE(cxx14::is_heap(a, a + 7));

	/* push_heap 维持堆 */
	int b[8];
	cxx14::copy(a, a + 7, b);
	b[7] = 10;
	cxx14::push_heap(b, b + 8);
	EXPECT_EQ(b[0], 10);
	EXPECT_TRUE(is_max_heap(b, b + 8));

	/* pop_heap：最大值移到末尾，堆缩小 1 */
	int c[7];
	cxx14::copy(a, a + 7, c);
	cxx14::pop_heap(c, c + 7);
	EXPECT_EQ(c[6], 9);
	EXPECT_TRUE(is_max_heap(c, c + 6));

	/* sort_heap 得到升序 */
	int d[7];
	cxx14::copy(a, a + 7, d);
	cxx14::sort_heap(d, d + 7);
	const int expected[7] = {1, 2, 3, 5, 7, 8, 9};
	EXPECT_TRUE(algtest::range_equals(d, d + 7, expected, 7));

	/* 空/单元素 */
	int e[1] = {3};
	cxx14::make_heap(e, e);
	cxx14::make_heap(e, e + 1);
	EXPECT_EQ(e[0], 3);
	cxx14::push_heap(e, e + 1);
	EXPECT_EQ(e[0], 3);
	cxx14::pop_heap(e, e + 1);
	cxx14::sort_heap(e, e + 1);
	EXPECT_EQ(e[0], 3);

	/* is_heap_until */
	int f[5] = {9, 8, 7, 10, 6};
	EXPECT_EQ(cxx14::is_heap_until(f, f + 5) - f, 3);
	EXPECT_FALSE(cxx14::is_heap(f, f + 5));
	int g[3] = {9, 8, 7};
	EXPECT_EQ(cxx14::is_heap_until(g, g + 3), g + 3);
	EXPECT_EQ(cxx14::is_heap_until(g, g), g);
}

TEST(AlgorithmSort, HeapWithCompare)
{
	int a[6] = {5, 2, 8, 1, 9, 3};
	cxx14::make_heap(a, a + 6, Greater());
	/* 最小堆：a[0] 为最小值 */
	EXPECT_EQ(a[0], 1);
	EXPECT_TRUE(cxx14::is_heap(a, a + 6, Greater()));

	int b[7];
	cxx14::copy(a, a + 6, b);
	b[6] = 0;
	cxx14::push_heap(b, b + 7, Greater());
	EXPECT_EQ(b[0], 0);

	cxx14::pop_heap(b, b + 7, Greater());
	EXPECT_EQ(b[6], 0);

	int c[6];
	cxx14::copy(a, a + 6, c);
	cxx14::sort_heap(c, c + 6, Greater());
	/* 最小堆 sort_heap 得到降序 */
	const int expected[6] = {9, 8, 5, 3, 2, 1};
	EXPECT_TRUE(algtest::range_equals(c, c + 6, expected, 6));

	/* is_heap_until 谓词版 */
	int d[4] = {1, 2, 3, 0};
	EXPECT_EQ(cxx14::is_heap_until(d, d + 4, Greater()) - d, 3);
}

} // namespace
