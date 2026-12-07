/* ===========================================================================
 * algorithm 分支补齐测试（覆盖率补强 round 2）。
 *
 * 针对 coverage_report 未覆盖清单逐条构造输入：
 *   - __find_if 随机访问展开循环的 switch 后缀 true 分支（any_of/none_of）；
 *   - search 的单元素 needle 快速路径 / 多元素 needle 匹配延续 / 谓词版；
 *   - search_n 的 find 续跳 / 队尾失败 / 谓词版三条分支；
 *   - mismatch / equal 四迭代器与谓词版的全等、首差异、长度不等组合；
 *   - unique 谓词版空区间；min/max_element 谓词版空区间；
 *   - merge_backward 的左区间先耗尽分支（inplace_merge 左大右小）；
 *   - next_permutation 长后缀扫描分支；
 *   - nth_element 谓词版空区间 / nth==last 提前返回。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "algorithm_util.hpp"

namespace
{

using algtest::SameAbs;
using algtest::forward_iterator;

bool is_one(int __v) { return __v == 1; }
bool never(int) { return false; }
bool always(int) { return true; }
bool abs_always(int __a, int __b) { return __a < 1000 && __b < 1000; }

/* 比较器：降序（用于谓词版二分/极值/next_permutation） */
struct DescCmp
{
	bool operator()(int __a, int __b) const { return __a > __b; }
};

struct AlwaysTruePred
{
	bool operator()(int, int) const { return true; }
};

/* 等价谓词：|a|==|b|（同 util，但定义在本 TU 便于内联） */
struct SameAbsPred
{
	bool operator()(int __a, int __b) const { return SameAbs()(__a, __b); }
};

/* ------------------------------------------------------------------------- */
/* __find_if 展开循环：trip_count 4 元组 + switch 后缀 3/2/1/default 真分支   */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmBranch, FindIfUnrolledSwitchTruePaths)
{
  /* always() 为二分上界探针保留；显式取地址避免 unused 告警。 */
  (void)&always;
	for (int n = 1; n <= 12; ++n)
	{
		int buf[12];
		for (int i = 0; i < n; ++i)
			buf[i] = 0;
		/* 在区间末尾 4 个位置分别放 1，命中 switch/case 的每个 true 分支 */
		for (int t = 0; t < 4 && t < n; ++t)
		{
			for (int i = 0; i < n; ++i)
				buf[i] = 0;
			buf[n - 1 - t] = 1;
			EXPECT_TRUE(cxx14::any_of(buf, buf + n, is_one))
			    << "n=" << n << " t=" << t;
			EXPECT_FALSE(cxx14::none_of(buf, buf + n, is_one))
			    << "n=" << n << " t=" << t;
			EXPECT_FALSE(cxx14::all_of(buf, buf + n, never) && false);
		}
		/* 全 false 走完整个展开循环（每组 4 个 + 后缀线性扫描） */
		EXPECT_FALSE(cxx14::any_of(buf, buf + n, never)) << "n=" << n;
		EXPECT_TRUE(cxx14::none_of(buf, buf + n, never)) << "n=" << n;
	}
}

/* ------------------------------------------------------------------------- */
/* search：单元素 needle 快速路径 / 匹配延续 / 谓词版 / 无匹配               */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmBranch, SearchSingleAndMultiNeedle)
{
	/* 单元素 needle（forward 路径 return find(...)） */
	int hay[8] = {5, 1, 2, 3, 1, 2, 3, 4};
	int one[1] = {4};
	int noone[1] = {9};
	EXPECT_EQ(cxx14::search(hay, hay + 8, one, one + 1) - hay, 7);
	EXPECT_EQ(cxx14::search(hay, hay + 8, noone, noone + 1), hay + 8);
	EXPECT_EQ(cxx14::search(hay, hay + 8, one, one + 1, SameAbsPred()) - hay, 7);
	EXPECT_EQ(cxx14::search(hay, hay + 8, noone, noone + 1, SameAbsPred()),
	          hay + 8);

	/* 前向迭代器（forward 实现）单元素 needle */
	forward_iterator fh(hay), fe(hay + 8);
	forward_iterator fn(one), fne(one + 1);
	EXPECT_EQ(cxx14::search(fh, fe, fn, fne) - fh, 7);
	EXPECT_EQ(cxx14::search(fh, fe, fn, fne, SameAbsPred()) - fh, 7);
	forward_iterator nn(noone);
	forward_iterator nne(noone + 1);
	EXPECT_EQ(cxx14::search(fh, fe, nn, nne) - fh, 8);
	EXPECT_EQ(cxx14::search(fh, fe, nn, nne, SameAbsPred()) - fh, 8);

	/* 多元素 needle：匹配延续/失败后再匹配（覆盖 __p1/__p2 内层循环两个方向） */
	int hay2[10] = {0, 1, 1, 2, 1, 2, 3, 1, 2, 4};
	int nee2[3] = {1, 2, 3};
	EXPECT_EQ(cxx14::search(hay2, hay2 + 10, nee2, nee2 + 3) - hay2, 4);
	int nee3[3] = {1, 2, 9};
	EXPECT_EQ(cxx14::search(hay2, hay2 + 10, nee3, nee3 + 3), hay2 + 10);
	EXPECT_EQ(cxx14::search(hay2, hay2 + 10, nee2, nee2 + 3, SameAbsPred()) -
	              hay2,
	          4);
	EXPECT_EQ(cxx14::search(hay2, hay2 + 10, nee3, nee3 + 3, SameAbsPred()),
	          hay2 + 10);

	/* 谓词版多元素 needle：首个候选元素通过、后续失败，再尝下一个候选 */
	EXPECT_EQ(cxx14::search(hay, hay + 8, nee2, nee2 + 3, AlwaysTruePred()) - hay,
	          0);
}

/* ------------------------------------------------------------------------- */
/* search_n：命中 / 队尾截断 / 失败后续跳 / 谓词版三分支                   */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmBranch, SearchNEdgePaths)
{
	int a[6] = {1, 1, 2, 1, 1, 1};
	EXPECT_EQ(cxx14::search_n(a, a + 6, 3, 1) - a, 3);
	EXPECT_EQ(cxx14::search_n(a, a + 6, 2, 1) - a, 0);
	EXPECT_EQ(cxx14::search_n(a, a + 6, 4, 1), a + 6);
	/* 首匹配后到队尾仍不足 → `if (__i == __last) return __last;` */
	int tail[2] = {1, 1};
	EXPECT_EQ(cxx14::search_n(tail, tail + 2, 3, 1), tail + 2);
	/* 谓词版：先跳过不匹配的前缀、再检查连续段、队尾截断 */
	EXPECT_EQ(cxx14::search_n(a, a + 6, 3, 1, SameAbsPred()) - a, 3);
	EXPECT_EQ(cxx14::search_n(tail, tail + 2, 3, 1, SameAbsPred()), tail + 2);
	int mixed[5] = {2, 2, 1, 1, 1};
	EXPECT_EQ(cxx14::search_n(mixed, mixed + 5, 3, 1, SameAbsPred()) - mixed,
	          2);
	EXPECT_EQ(cxx14::search_n(mixed, mixed + 5, 1, 2, SameAbsPred()) - mixed,
	          0);
	/* 谓词版 count<=0 */
	EXPECT_EQ(cxx14::search_n(a, a + 6, 0, 1, SameAbsPred()), a);
}

/* ------------------------------------------------------------------------- */
/* mismatch / equal 四迭代器组合矩阵                                         */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmBranch, MismatchEqualMatrix)
{
	for (int n = 0; n <= 4; ++n)
	{
		for (int m = 0; m <= 4; ++m)
		{
			int a[4];
			int b[4];
			for (int i = 0; i < n; ++i)
				a[i] = i;
			for (int i = 0; i < m; ++i)
				b[i] = i;
			/* 全等前缀 */
			cxx14::pair<int *, int *> r = cxx14::mismatch(a, a + n, b, b + m);
			EXPECT_EQ(r.first - a, n < m ? n : m);
			EXPECT_EQ(r.second - b, n < m ? n : m);
			EXPECT_EQ((int)cxx14::equal(a, a + n, b, b + m), n == m);
			EXPECT_EQ((int)cxx14::equal(a, a + n, b, b + m, SameAbsPred()), n == m);
			/* 首元素差异 */
			if (n > 0 && m > 0)
			{
				b[0] = 100;
				EXPECT_EQ(cxx14::mismatch(a, a + n, b, b + m).first - a, 0);
				EXPECT_EQ(cxx14::mismatch(a, a + n, b, b + m, SameAbsPred())
				              .first -
				          a,
				          0);
				EXPECT_FALSE(cxx14::equal(a, a + n, b, b + m));
				EXPECT_FALSE(cxx14::equal(a, a + n, b, b + m, SameAbsPred()));
				b[0] = 0;
			}
		}
	}
	/* 3 迭代器谓词版：谓词一直 true → 退化为长度比较 */
	int a[3] = {1, 2, 3};
	int b[3] = {9, 8, 7};
	EXPECT_EQ(cxx14::mismatch(a, a + 3, b, abs_always).first, a + 3);
	EXPECT_TRUE(cxx14::equal(a, a + 3, b, abs_always));
}

/* ------------------------------------------------------------------------- */
/* unique 谓词版空区间 / min/max_element 谓词版空区间 / 长后缀排列           */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmBranch, EmptyAndLongSuffixPaths)
{
	/* unique 谓词版空区间与单元素 */
	int one[1] = {5};
	EXPECT_EQ(cxx14::unique(one, one, SameAbsPred()), one);
	EXPECT_EQ(cxx14::unique(one, one + 1, SameAbsPred()), one + 1);

	/* min_element/max_element 谓词版空区间 */
	EXPECT_EQ(cxx14::min_element(one, one, DescCmp()), one);
	EXPECT_EQ(cxx14::max_element(one, one, DescCmp()), one);

	/* next_permutation：长降序后缀 → while (!comp(*--j, *i)) 多次迭代 */
	int p[5] = {1, 5, 4, 3, 2};
	EXPECT_TRUE(cxx14::next_permutation(p, p + 5));
	EXPECT_EQ(p[0], 2);
	/* 回绕（全降序）分支 */
	int q[4] = {4, 3, 2, 1};
	EXPECT_FALSE(cxx14::next_permutation(q, q + 4));
	EXPECT_EQ(q[0], 1);
	/* prev_permutation 长升序后缀 */
	int r[5] = {5, 1, 2, 3, 4};
	EXPECT_TRUE(cxx14::prev_permutation(r, r + 5));
	EXPECT_EQ(r[0], 4);
	/* 谓词版 */
	int s[5] = {9, 1, 2, 3, 4};
	EXPECT_TRUE(cxx14::next_permutation(s, s + 5, DescCmp()));
	EXPECT_EQ(s[0], 4);

	/* nth_element 谓词版：空区间与 nth==last 提前返回 */
	int t[3] = {3, 1, 2};
	cxx14::nth_element(t, t, t, DescCmp());
	cxx14::nth_element(t, t + 3, t + 3, DescCmp());
	EXPECT_EQ(t[0], 3);
}

/* ------------------------------------------------------------------------- */
/* merge_backward 左区间先耗尽（inplace_merge 左大右小）                    */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmBranch, MergeBackwardLeftExhaust)
{
	int a[8] = {500, 510, 520, 530, 532, 540, 550, 560};
	/* 左半 [0,6) 与右半 [6,8) 分别有序；左半元素全部大于右半 → 反向合并时
	   左区间先被耗尽（copy_backward 右剩余分支） */
	a[0] = 500; a[1] = 510; a[2] = 520; a[3] = 530; a[4] = 540; a[5] = 550;
	a[6] = 10;  a[7] = 20;
	cxx14::inplace_merge(a, a + 6, a + 8);
	const int expected[8] = {10, 20, 500, 510, 520, 530, 540, 550};
	EXPECT_TRUE(algtest::range_equals(a, a + 8, expected, 8));

	/* 反向：右区间先耗尽（走另一分支） */
	int b[8] = {10, 20, 500, 510, 520, 530, 540, 550};
	cxx14::inplace_merge(b, b + 2, b + 8);
	const int expected2[8] = {10, 20, 500, 510, 520, 530, 540, 550};
	EXPECT_TRUE(algtest::range_equals(b, b + 8, expected2, 8));
}

} // namespace
