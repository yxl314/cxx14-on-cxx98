/* ===========================================================================
 * distance / advance / next / prev（[iterator.operations] 24.4.4）契约：
 *   - 4 类迭代器类别各自的最优路径（random O(1) 一次 -/+=，input 线性 ++）；
 *   - distance 符号性/正负、advance 负向（bidi/random）；
 *   - next/prev 默认参数与显式参数；
 *   - 宿主 std 迭代器互操作（BUG-ITERATOR-001 回归：std::istream_iterator /
 *     std::istreambuf_iterator / std::vector / std::list 经 cxx14::advance/
 *     distance/next/prev 可用）；
 *   - 反向互操作：std::distance/std::advance 作用于 cxx14 迭代器。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

#include "iterator_util.hpp"

using itest::Counters;
using itest::CountingBidiIter;
using itest::CountingInputIter;
using itest::CountingRandomIter;

/* ------------------------------------------------------------------------- */
/* 最优路径计次：random_access = 1 次 -/+=；bidi = |n| 次 ++/--；input = n 次 ++ */
/* ------------------------------------------------------------------------- */
TEST(IteratorOps, DistanceUsesOptimalPathPerCategory)
{
	int a[8] = {0, 1, 2, 3, 4, 5, 6, 7};

	Counters cin;
	CountingInputIter in_first(a, &cin), in_last(a + 5, &cin);
	EXPECT_EQ(cxx14::distance(in_first, in_last), 5);
	EXPECT_EQ(cin.inc, 5);
	EXPECT_EQ(cin.sub, 0);

	Counters cb;
	CountingBidiIter b_first(a, &cb), b_last(a + 5, &cb);
	EXPECT_EQ(cxx14::distance(b_first, b_last), 5);
	EXPECT_EQ(cb.inc, 5);

	Counters cr;
	CountingRandomIter r_first(a, &cr), r_last(a + 5, &cr);
	EXPECT_EQ(cxx14::distance(r_first, r_last), 5);
	EXPECT_EQ(cr.sub, 1); /* 1 次 operator- */
	EXPECT_EQ(cr.inc, 0);

	/* 裸指针 random_access 偏特化：直接指针相减 */
	EXPECT_EQ(cxx14::distance(a, a + 8), 8);
}

TEST(IteratorOps, AdvanceUsesOptimalPathPerCategory)
{
	int a[8] = {0, 1, 2, 3, 4, 5, 6, 7};

	Counters cin;
	CountingInputIter in(a, &cin);
	cxx14::advance(in, 4);
	EXPECT_EQ(*in, 4);
	EXPECT_EQ(cin.inc, 4);

	Counters cb;
	CountingBidiIter b(a + 7, &cb);
	cxx14::advance(b, -3);
	EXPECT_EQ(*b, 4);
	EXPECT_EQ(cb.dec, 3);

	Counters cr;
	CountingRandomIter r(a, &cr);
	cxx14::advance(r, 5);
	EXPECT_EQ(*r, 5);
	EXPECT_EQ(cr.add, 1); /* 1 次 += */
	EXPECT_EQ(cr.inc, 0);

	cxx14::advance(r, -2);
	EXPECT_EQ(*r, 3);
	EXPECT_EQ(cr.add, 2);
}

TEST(IteratorOps, NextPrevDefaultsAndExpressions)
{
	int a[6] = {10, 20, 30, 40, 50, 60};
	int *p = a;
	EXPECT_EQ(*cxx14::next(p), 20);
	EXPECT_EQ(*cxx14::next(p, 3), 40);
	EXPECT_EQ(*cxx14::prev(a + 5), 50);
	EXPECT_EQ(*cxx14::prev(a + 5, 4), 20);
	/* next/prev 不改变实参 */
	EXPECT_EQ(p, a);

	/* bidi 负数路径 */
	std::list<int> l;
	l.push_back(1);
	l.push_back(2);
	l.push_back(3);
	std::list<int>::iterator li = l.begin();
	cxx14::advance(li, 2);
	EXPECT_EQ(*li, 3);
	cxx14::advance(li, -2);
	EXPECT_EQ(*li, 1);
	EXPECT_EQ(*cxx14::next(li, 2), 3);
	EXPECT_EQ(*cxx14::prev(l.end(), 2), 2);
}

/* ------------------------------------------------------------------------- */
/* 宿主 std 迭代器互操作（BUG-ITERATOR-001 回归，P1）                        */
/* ------------------------------------------------------------------------- */
TEST(IteratorOps, HostStdInputIteratorInterop)
{
	/* std::istream_iterator（std::input_iterator_tag）→ cxx14::advance/next */
	std::istringstream iss("1 2 3 4 5");
	std::istream_iterator<int> it(iss), end;
	cxx14::advance(it, 2);
	EXPECT_EQ(*it, 3);
	std::istringstream iss_b("1 2 3 4 5");
	std::istream_iterator<int> it2(iss_b);
	EXPECT_EQ(*cxx14::next(it2), 2);

	/* std::istreambuf_iterator 同样可 advance */
	std::istringstream iss2("abcdef");
	std::istreambuf_iterator<char> sb(iss2), sbe;
	cxx14::advance(sb, 3);
	EXPECT_EQ(*sb, 'd');
	EXPECT_EQ(*cxx14::next(sb), 'e');
	(void)sbe;

	/* 宿主 std::vector（random）/std::list（bidi） */
	std::vector<int> v;
	for (int i = 0; i < 10; ++i)
		v.push_back(i);
	EXPECT_EQ(cxx14::distance(v.begin(), v.end()), 10);
	std::vector<int>::iterator vi = v.begin();
	cxx14::advance(vi, 7);
	EXPECT_EQ(*vi, 7);
	EXPECT_EQ(*cxx14::prev(v.end()), 9);

	std::list<int> l;
	for (int i = 0; i < 5; ++i)
		l.push_back(i);
	EXPECT_EQ(cxx14::distance(l.begin(), l.end()), 5);
	std::list<int>::iterator li = l.begin();
	cxx14::advance(li, 3);
	EXPECT_EQ(*li, 3);
	EXPECT_EQ(*cxx14::prev(l.end(), 2), 3);

	/* 自定义宿主 tag 迭代器（std::forward_iterator_tag 经 derived-to-base 归一） */
	itest::HostStdForwardIter hf(&v[0]), hfe(&v[0] + v.size());
	cxx14::advance(hf, 4);
	EXPECT_EQ(*hf, 4);
	EXPECT_EQ(cxx14::distance(itest::HostStdForwardIter(&v[0]), hfe), 10);
}

/* ------------------------------------------------------------------------- */
/* cxx14 适配器迭代器与 cxx14 设施的完整互操作（正向：宿主迭代器 → cxx14 设施）*/
/* 注：反向（宿主 std 设施对 cxx14 适配器做 tag 分派）是文档化 B 类边界，     */
/*     见 report §7；std::copy 这类不依赖 tag 的算法可用，已在 traits_test 覆盖。*/
/* ------------------------------------------------------------------------- */
TEST(IteratorOps, Cxx14AdaptersWithCxx14Ops)
{
	int a[5] = {0, 1, 2, 3, 4};
	cxx14::reverse_iterator<int *> r(a + 5);
	cxx14::advance(r, 2);
	EXPECT_EQ(*r, 2);
	EXPECT_EQ(cxx14::distance(r, cxx14::reverse_iterator<int *>(a)), 3);
	EXPECT_EQ(*cxx14::next(cxx14::reverse_iterator<int *>(a + 5)), 3);

	cxx14::move_iterator<int *> m(a);
	cxx14::advance(m, 3);
	EXPECT_EQ(m.base(), a + 3);
	EXPECT_EQ(cxx14::distance(m, cxx14::move_iterator<int *>(a + 5)), 2);
}
