/* ===========================================================================
 * algorithm 小规模穷举分支覆盖（search/find_end/search_n/mismatch/equal）。
 *
 * 对长度 ≤5 的二进制模式区间做**穷举**，与非优化暴力实现逐项比对；穷举能
 * 系统覆盖 search 族内层循环的每个短路/命中/失败组合（分支覆盖率补强），
 * 同时是比随机测试更强的语义回归（所有 ≤5 长度输入与朴素定义一致）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "algorithm_util.hpp"

namespace
{

using algtest::SameAbs;

/* 生成第 __bits 号二进制模式到数组（长度 n，低位为第一个元素） */
void fill_pattern(int *__p, int __n, unsigned int __bits, int __base)
{
	for (int i = 0; i < __n; ++i)
		__p[i] = __base + ((__bits >> i) & 1u);
}

/* 朴素 search（不优化，直接暴力） */
int brute_search(const int *h, int hn, const int *n, int nn)
{
	for (int s = 0; s + nn <= hn; ++s)
	{
		bool ok = true;
		for (int j = 0; j < nn; ++j)
			if (!SameAbs()(h[s + j], n[j]))
				ok = false;
		if (ok)
			return s;
	}
	return hn;
}

int brute_find_end(const int *h, int hn, const int *n, int nn)
{
	for (int s = hn - nn; s >= 0; --s)
	{
		bool ok = true;
		for (int j = 0; j < nn; ++j)
			if (!SameAbs()(h[s + j], n[j]))
				ok = false;
		if (ok)
			return s;
	}
	return hn;
}

int brute_search_n(const int *a, int n, int count, int val)
{
	if (count <= 0)
		return 0;
	for (int s = 0; s + count <= n; ++s)
	{
		bool ok = true;
		for (int j = 0; j < count; ++j)
			if (!SameAbs()(a[s + j], val))
				ok = false;
		if (ok)
			return s;
	}
	return n;
}

/* 朴素 4 迭代器 mismatch 位置 */
int brute_mismatch(const int *a, int n, const int *b, int m)
{
	int i = 0;
	while (i < n && i < m && SameAbs()(a[i], b[i]))
		++i;
	return i;
}

TEST(AlgorithmExhaustive, SearchAndFindEndAllSmallPatterns)
{
	int h[6] = {0, 0, 0, 0, 0, 0};
	int ne[4] = {0, 0, 0, 0};
	for (int hn = 0; hn <= 5; ++hn)
	{
		const unsigned int hm = 1u << hn;
		for (unsigned int hb = 0; hb < hm; ++hb)
		{
			fill_pattern(h, hn, hb, 0);
			for (int nn = 0; nn <= 3; ++nn)
			{
				const unsigned int nm = 1u << nn;
				for (unsigned int nb = 0; nb < nm; ++nb)
				{
					fill_pattern(ne, nn, nb, 0);
					const int es = brute_search(h, hn, ne, nn);
					const int ee = brute_find_end(h, hn, ne, nn);
					EXPECT_EQ(cxx14::search(h, h + hn, ne, ne + nn) - h, es)
					    << "hn=" << hn << " hb=" << hb << " nn=" << nn
					    << " nb=" << nb;
					EXPECT_EQ(cxx14::find_end(h, h + hn, ne, ne + nn) - h, ee)
					    << "hn=" << hn << " hb=" << hb << " nn=" << nn
					    << " nb=" << nb;
					EXPECT_EQ(cxx14::search(h, h + hn, ne, ne + nn,
					                        SameAbs()) -
					              h,
					          es);
					EXPECT_EQ(cxx14::find_end(h, h + hn, ne, ne + nn,
					                          SameAbs()) -
					              h,
					          ee);
					/* 前向/双向迭代器分派同输入 */
					algtest::forward_iterator fh(h), fe(h + hn);
					algtest::forward_iterator fn(ne), fne(ne + nn);
					EXPECT_EQ(cxx14::find_end(fh, fe, fn, fne) - fh, ee);
					EXPECT_EQ(cxx14::find_end(fh, fe, fn, fne, SameAbs()) - fh,
					          ee);
					algtest::bidirectional_iterator bh(h), be(h + hn);
					algtest::bidirectional_iterator bn(ne), bne(ne + nn);
					EXPECT_EQ(cxx14::find_end(bh, be, bn, bne) - bh, ee);
					EXPECT_EQ(cxx14::find_end(bh, be, bn, bne, SameAbs()) - bh,
					          ee);
				}
			}
		}
	}
}

TEST(AlgorithmExhaustive, SearchNAllSmallPatterns)
{
	int a[6];
	for (int n = 0; n <= 5; ++n)
	{
		const unsigned int am = 1u << n;
		for (unsigned int ab = 0; ab < am; ++ab)
		{
			fill_pattern(a, n, ab, 0);
			for (int count = 0; count <= 6; ++count)
			{
				for (int val = 0; val <= 1; ++val)
				{
					const int es = brute_search_n(a, n, count, val);
					EXPECT_EQ(cxx14::search_n(a, a + n, count, val) - a, es)
					    << "n=" << n << " ab=" << ab << " count=" << count
					    << " val=" << val;
					EXPECT_EQ(cxx14::search_n(a, a + n, count, val,
					                           SameAbs()) -
					              a,
					          es);
				}
			}
		}
	}
}

TEST(AlgorithmExhaustive, MismatchEqualAllSmallPatterns)
{
	int a[5];
	int b[5];
	for (int n = 0; n <= 4; ++n)
	{
		for (unsigned int ab = 0; ab < (1u << n); ++ab)
		{
			fill_pattern(a, n, ab, 0);
			for (int m = 0; m <= 4; ++m)
			{
				for (unsigned int bb = 0; bb < (1u << m); ++bb)
				{
					fill_pattern(b, m, bb, 0);
					const int pos = brute_mismatch(a, n, b, m);
					cxx14::pair<int *, int *> r =
					    cxx14::mismatch(a, a + n, b, b + m);
					EXPECT_EQ(r.first - a, pos);
					EXPECT_EQ(r.second - b, pos);
					cxx14::pair<int *, int *> r2 =
					    cxx14::mismatch(a, a + n, b, b + m, SameAbs());
					EXPECT_EQ(r2.first - a, pos);
					const bool eq = (n == m) && pos == n;
					EXPECT_EQ((int)cxx14::equal(a, a + n, b, b + m), eq);
					EXPECT_EQ((int)cxx14::equal(a, a + n, b, b + m, SameAbs()),
					          eq);
				}
			}
		}
	}
}

} // namespace
