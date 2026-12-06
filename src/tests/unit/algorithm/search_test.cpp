/* ===========================================================================
 * algorithm 非修改序列算法黑盒测试（[alg.nonmodifying] 25.2）。
 *
 * 覆盖：all_of / any_of / none_of / for_each / find / find_if / find_if_not /
 *       find_end / find_first_of / adjacent_find / search / search_n /
 *       count / count_if / mismatch（3/4 迭代器、带谓词）/ equal（3/4 迭代器、
 *       带谓词）/ is_permutation（3/4 迭代器、带谓词）。
 * 边界：空区间、单元素、全相同、匹配在首/尾、needle 空/比 haystack 长、
 *       谓词版本（且谓词必须真的被调用）、前向/双向/输入迭代器分派。
 * 只 include algorithm 模块聚合头（黑盒）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include "algorithm_util.hpp"

namespace
{

using algtest::CountingPred;
using algtest::IsEven;
using algtest::IsOdd;
using algtest::bidirectional_iterator;
using algtest::forward_iterator;
using algtest::input_iterator;

bool is_even_fn(int v) { return v % 2 == 0; }
bool less_than_3(int v) { return v < 3; }
bool same_sign(int a, int b) { return (a < 0) == (b < 0); }

/* ------------------------------------------------------------------------- */
/* all_of / any_of / none_of（C++11 新增，A 类纯算法）                        */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, AllOf)
{
  /* less_than_3 为二分下界探针保留；显式取地址避免 unused 告警。 */
  (void)&less_than_3;
	const int empty[1] = {0};
	EXPECT_TRUE(cxx14::all_of(empty, empty, IsEven()));

	const int all_even[4] = {2, 4, 6, 8};
	EXPECT_TRUE(cxx14::all_of(all_even, all_even + 4, IsEven()));

	const int not_all[4] = {2, 4, 5, 8};
	EXPECT_FALSE(cxx14::all_of(not_all, not_all + 4, IsEven()));

	/* 短路：第一个不满足后不再调用谓词 */
	int calls = 0;
	EXPECT_FALSE(cxx14::all_of(not_all, not_all + 4,
	                           CountingPred(&calls, is_even_fn)));
	EXPECT_EQ(calls, 3);

	/* 单元素 */
	const int one[1] = {2};
	EXPECT_TRUE(cxx14::all_of(one, one + 1, IsEven()));

	/* input tag 分派路径 */
	int ip[3] = {2, 4, 6};
	input_iterator ib(ip), ie(ip + 3);
	EXPECT_TRUE(cxx14::all_of(ib, ie, IsEven()));
}

TEST(AlgorithmSearch, AnyOf)
{
	const int empty[1] = {0};
	EXPECT_FALSE(cxx14::any_of(empty, empty, IsEven()));

	const int some_even[4] = {1, 3, 4, 7};
	EXPECT_TRUE(cxx14::any_of(some_even, some_even + 4, IsEven()));

	const int none_even[3] = {1, 3, 5};
	EXPECT_FALSE(cxx14::any_of(none_even, none_even + 3, IsEven()));

	int calls = 0;
	EXPECT_TRUE(cxx14::any_of(some_even, some_even + 4,
	                          CountingPred(&calls, is_even_fn)));
	EXPECT_EQ(calls, 3);

	/* input tag 分派路径 */
	int ip[2] = {1, 2};
	input_iterator ib(ip), ie(ip + 2);
	EXPECT_TRUE(cxx14::any_of(ib, ie, IsEven()));
}

TEST(AlgorithmSearch, NoneOf)
{
	const int empty[1] = {0};
	EXPECT_TRUE(cxx14::none_of(empty, empty, IsEven()));

	const int none_even[3] = {1, 3, 5};
	EXPECT_TRUE(cxx14::none_of(none_even, none_even + 3, IsEven()));

	const int one_even[3] = {1, 2, 5};
	EXPECT_FALSE(cxx14::none_of(one_even, one_even + 3, IsEven()));

	int calls = 0;
	EXPECT_FALSE(cxx14::none_of(one_even, one_even + 3,
	                            CountingPred(&calls, is_even_fn)));
	EXPECT_EQ(calls, 2);

	/* input tag 分派路径 */
	int ip[2] = {1, 2};
	input_iterator ib(ip), ie(ip + 2);
	EXPECT_FALSE(cxx14::none_of(ib, ie, IsEven()));
}

/* ------------------------------------------------------------------------- */
/* for_each                                                                  */
/* ------------------------------------------------------------------------- */
struct AddOne
{
	void operator()(int &v) const { ++v; }
};

struct SumInto
{
	long *sum;
	explicit SumInto(long *s) : sum(s) {}
	void operator()(int v) const { *sum += v; }
};

TEST(AlgorithmSearch, ForEach)
{
	int a[4] = {1, 2, 3, 4};
	cxx14::for_each(a, a + 4, AddOne());
	const int expected[4] = {2, 3, 4, 5};
	EXPECT_TRUE(algtest::range_equals(a, a + 4, expected, 4));

	long sum = 0;
	int empty[1] = {0};
	cxx14::for_each(empty, empty, SumInto(&sum));
	EXPECT_EQ(sum, 0L);

	/* 返回值 = 传入的函数对象（标准要求返回 f 的副本） */
	long sum2 = 0;
	SumInto ret = cxx14::for_each(a, a + 4, SumInto(&sum2));
	ret(1);
	EXPECT_EQ(sum2, 15L); /* 2+3+4+5 + 1 */
}

/* ------------------------------------------------------------------------- */
/* find / find_if / find_if_not                                              */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, Find)
{
	const int a[5] = {10, 20, 30, 40, 50};
	EXPECT_EQ(cxx14::find(a, a + 5, 30) - a, 2);
	EXPECT_EQ(cxx14::find(a, a + 5, 50) - a, 4);
	EXPECT_EQ(cxx14::find(a, a + 5, 99), a + 5);
	EXPECT_EQ(cxx14::find(a, a, 10), a);

	/* 前向迭代器分派（自研 forward tag） */
	int buf[5] = {10, 20, 30, 40, 50};
	forward_iterator fbegin(buf), fend(buf + 5);
	forward_iterator fit = cxx14::find(fbegin, fend, 40);
	EXPECT_EQ(*fit, 40);
	EXPECT_EQ(cxx14::find(fbegin, fend, 7), fend);
}

TEST(AlgorithmSearch, FindIfAndFindIfNot)
{
	const int a[6] = {1, 3, 6, 8, 9, 10};
	EXPECT_EQ(cxx14::find_if(a, a + 6, IsEven()) - a, 2);
	EXPECT_EQ(cxx14::find_if_not(a, a + 6, IsOdd()) - a, 2);
	EXPECT_EQ(cxx14::find_if(a, a + 6, IsOdd()) - a, 0);
	EXPECT_EQ(cxx14::find_if_not(a, a + 6, IsEven()) - a, 0);
	EXPECT_EQ(cxx14::find_if(a, a, IsEven()), a);
	EXPECT_EQ(cxx14::find_if_not(a, a, IsEven()), a);

	/* 谓词计数：线性扫描次数 */
	int calls = 0;
	EXPECT_EQ(cxx14::find_if(a, a + 6, CountingPred(&calls, is_even_fn)) - a,
	          2);
	EXPECT_EQ(calls, 3);

	/* 随机访问迭代器分派下的 switch 路径（1..4 个剩余元素 + 4 的整数倍） */
	for (std::size_t n = 0; n <= 9; ++n)
	{
		int buf[9] = {1, 1, 1, 1, 1, 1, 1, 1, 1};
		EXPECT_EQ(cxx14::find_if(buf, buf + n, IsEven()), buf + n)
		    << "n=" << n;
		if (n > 0)
		{
			buf[n - 1] = 2;
			EXPECT_EQ(cxx14::find_if(buf, buf + n, IsEven()) - buf,
			          (std::ptrdiff_t)n - 1)
			    << "n=" << n;
		}
	}
}

/* ------------------------------------------------------------------------- */
/* find_end                                                                  */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, FindEnd)
{
	const int hay[8] = {1, 2, 3, 1, 2, 3, 1, 2};
	const int needle[3] = {1, 2, 3};
	const int needle_tail[2] = {1, 2};
	const int missing[2] = {9, 9};

	/* 最后一次出现的起点 */
	EXPECT_EQ(cxx14::find_end(hay, hay + 8, needle, needle + 3) - hay, 3);
	EXPECT_EQ(cxx14::find_end(hay, hay + 8, needle_tail, needle_tail + 2) - hay,
	          6);
	EXPECT_EQ(cxx14::find_end(hay, hay + 8, missing, missing + 2), hay + 8);

	/* 空 needle → 返回 last */
	EXPECT_EQ(cxx14::find_end(hay, hay + 8, missing, missing), hay + 8);

	/* 空 haystack */
	EXPECT_EQ(cxx14::find_end(hay, hay, needle, needle + 3), hay);

	/* needle 比 haystack 长 */
	EXPECT_EQ(cxx14::find_end(hay, hay + 2, needle, needle + 3), hay + 2);

	/* 匹配出现在开头 */
	const int hay2[4] = {5, 6, 7, 8};
	const int needle2[2] = {5, 6};
	EXPECT_EQ(cxx14::find_end(hay2, hay2 + 4, needle2, needle2 + 2), hay2);

	/* 双向迭代器分派 + 谓词版本 */
	int bhay[4] = {5, 6, 7, 8};
	int bneedle[2] = {5, 6};
	bidirectional_iterator bb(bhay), be(bhay + 4);
	bidirectional_iterator nb(bneedle), ne(bneedle + 2);
	bidirectional_iterator bit = cxx14::find_end(bb, be, nb, ne);
	EXPECT_EQ(*bit, 5);

	/* 全正数据 + same_sign：任意等长子序列都"匹配"，最后起点 = 8-3 = 5 */
	EXPECT_EQ(cxx14::find_end(hay, hay + 8, needle, needle + 3, same_sign) - hay,
	          5);
	EXPECT_EQ(cxx14::find_end(hay, hay + 8, missing, missing + 2, same_sign) - hay,
	          6);
	EXPECT_EQ(cxx14::find_end(hay, hay + 8, missing, missing, same_sign),
	          hay + 8);

	/* 前向迭代器分派（forward tag 版本） */
	int fhay[8] = {1, 2, 3, 1, 2, 3, 1, 2};
	int fneedle[3] = {1, 2, 3};
	forward_iterator fb(fhay), fe(fhay + 8);
	forward_iterator fnb(fneedle), fne(fneedle + 3);
	forward_iterator ffit = cxx14::find_end(fb, fe, fnb, fne);
	EXPECT_EQ(*ffit, 1);
	/* 全正 + same_sign：最后起点 = 8-3 = 5 → fhay[5] == 3 */
	ffit = cxx14::find_end(fb, fe, fnb, fne, same_sign);
	EXPECT_EQ(*ffit, 3);
}

/* ------------------------------------------------------------------------- */
/* find_first_of                                                             */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, FindFirstOf)
{
	int a[6] = {1, 3, 5, 7, 9, 11};
	int set1[3] = {8, 9, 10};
	const int empty[1] = {0};
	EXPECT_EQ(cxx14::find_first_of(a, a + 6, set1, set1 + 3) - a, 4);
	EXPECT_EQ(cxx14::find_first_of(a, a + 6, empty, empty), a + 6);
	EXPECT_EQ(cxx14::find_first_of(a, a, set1, set1 + 3), a);

	/* 谓词版本（|x| 相等） */
	const int neg[4] = {-1, -3, -5, -7};
	EXPECT_EQ(cxx14::find_first_of(a, a + 6, neg, neg + 4) - a, 6);
	/* 正序区间 vs 负值集合：same_sign 恒 false → 返回 last */
	EXPECT_EQ(cxx14::find_first_of(a, a + 6, neg, neg + 4, same_sign) - a, 6);

	/* 输入/前向迭代器组合（tag 组合） */
	input_iterator ia(a), ie(a + 6);
	forward_iterator sb(set1), se(set1 + 3);
	EXPECT_EQ(cxx14::find_first_of(ia, ie, sb, se) - ia, 4);
}

/* ------------------------------------------------------------------------- */
/* adjacent_find                                                             */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, AdjacentFind)
{
	const int dup[6] = {1, 2, 2, 3, 4, 4};
	EXPECT_EQ(cxx14::adjacent_find(dup, dup + 6) - dup, 1);

	const int nodup[4] = {1, 2, 3, 4};
	EXPECT_EQ(cxx14::adjacent_find(nodup, nodup + 4), nodup + 4);
	EXPECT_EQ(cxx14::adjacent_find(nodup, nodup), nodup);
	EXPECT_EQ(cxx14::adjacent_find(nodup, nodup + 1), nodup + 1);

	/* 谓词版本 */
	EXPECT_EQ(cxx14::adjacent_find(dup, dup + 6, same_sign) - dup, 0);
	const int mixed[4] = {1, -2, 3, -4};
	EXPECT_EQ(cxx14::adjacent_find(mixed, mixed + 4, same_sign), mixed + 4);

	/* 前向迭代器分派 */
	int buf[6] = {1, 2, 2, 3, 4, 4};
	forward_iterator fb(buf), fe(buf + 6);
	EXPECT_EQ(*cxx14::adjacent_find(fb, fe), 2);
}

/* ------------------------------------------------------------------------- */
/* search                                                                    */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, Search)
{
	const int hay[7] = {1, 2, 3, 4, 2, 3, 9};
	const int needle[2] = {2, 3};
	const int none[2] = {8, 9};
	EXPECT_EQ(cxx14::search(hay, hay + 7, needle, needle + 2) - hay, 1);
	EXPECT_EQ(cxx14::search(hay, hay + 7, none, none + 2), hay + 7);
	/* 空 needle → first1 */
	EXPECT_EQ(cxx14::search(hay, hay + 7, none, none), hay);
	/* needle 等于整个 haystack */
	EXPECT_EQ(cxx14::search(hay, hay + 7, hay, hay + 7), hay);
	/* 匹配在结尾 */
	const int tail[2] = {2, 3};
	const int hay2[3] = {1, 2, 3};
	EXPECT_EQ(cxx14::search(hay2, hay2 + 3, tail, tail + 2) - hay2, 1);

	/* 谓词版本 */
	EXPECT_EQ(cxx14::search(hay, hay + 7, needle, needle + 2, same_sign) - hay,
	          0);

	/* 前向迭代器分派 */
	int hay_c[7] = {1, 2, 3, 4, 2, 3, 9};
	int needle_c[2] = {2, 3};
	forward_iterator fb(hay_c), fe(hay_c + 7);
	forward_iterator nb(needle_c), ne(needle_c + 2);
	EXPECT_EQ(*cxx14::search(fb, fe, nb, ne), 2);
	EXPECT_EQ(*cxx14::search(fb, fe, nb, ne, same_sign), 1);
}

/* ------------------------------------------------------------------------- */
/* search_n                                                                  */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, SearchN)
{
	const int a[8] = {1, 2, 2, 2, 3, 3, 4, 4};
	EXPECT_EQ(cxx14::search_n(a, a + 8, 3, 2) - a, 1);
	EXPECT_EQ(cxx14::search_n(a, a + 8, 2, 3) - a, 4);
	EXPECT_EQ(cxx14::search_n(a, a + 8, 2, 4) - a, 6);
	EXPECT_EQ(cxx14::search_n(a, a + 8, 4, 2), a + 8);
	EXPECT_EQ(cxx14::search_n(a, a + 8, 1, 1) - a, 0);
	/* count == 0 → first */
	EXPECT_EQ(cxx14::search_n(a, a + 8, 0, 9), a);
	/* count 大于区间 */
	EXPECT_EQ(cxx14::search_n(a, a + 8, 100, 1), a + 8);
	EXPECT_EQ(cxx14::search_n(a, a, 2, 1), a);

	/* 谓词版本 */
	EXPECT_EQ(cxx14::search_n(a, a + 8, 3, 2, same_sign) - a, 0);
	EXPECT_EQ(cxx14::search_n(a, a + 8, 2, 3, same_sign) - a, 0);
	EXPECT_EQ(cxx14::search_n(a, a + 8, 9, 1, same_sign), a + 8);
	EXPECT_EQ(cxx14::search_n(a, a + 8, 0, 9, same_sign), a);
}

/* ------------------------------------------------------------------------- */
/* count / count_if                                                          */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, CountCountIf)
{
	const int a[7] = {1, 2, 2, 3, 2, 4, 2};
	EXPECT_EQ(cxx14::count(a, a + 7, 2), 4);
	EXPECT_EQ(cxx14::count(a, a + 7, 99), 0);
	EXPECT_EQ(cxx14::count(a, a, 2), 0);
	EXPECT_EQ(cxx14::count_if(a, a + 7, IsEven()), 5);
	EXPECT_EQ(cxx14::count_if(a, a + 7, IsOdd()), 2);
	EXPECT_EQ(cxx14::count_if(a, a, IsEven()), 0);
}

/* ------------------------------------------------------------------------- */
/* mismatch（C++14 四迭代器重载）                                            */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, Mismatch)
{
	const int a[4] = {1, 2, 3, 4};
	const int b[4] = {1, 2, 9, 4};
	EXPECT_EQ(cxx14::mismatch(a, a + 4, a).first, a + 4);
	EXPECT_EQ(cxx14::mismatch(a, a + 4, b).first, a + 2);
	EXPECT_EQ(cxx14::mismatch(a, a + 4, b).second - b, 2);
	EXPECT_EQ(cxx14::mismatch(a, a, b).first, a);

	EXPECT_EQ(cxx14::mismatch(a, a + 4, a, same_sign).first, a + 4);
	EXPECT_EQ(cxx14::mismatch(a, a + 4, b, same_sign).first, a + 4);

	/* 四迭代器（C++14）：长度不等 */
	const int c[2] = {1, 2};
	EXPECT_EQ(cxx14::mismatch(a, a + 4, c, c + 2).first, a + 2);
	EXPECT_EQ(cxx14::mismatch(a, a + 4, c, c + 2).second - c, 2);
	EXPECT_EQ(cxx14::mismatch(a, a + 4, a, a + 4).first, a + 4);

	/* 四迭代器 + 谓词 */
	EXPECT_EQ(cxx14::mismatch(a, a + 4, c, c + 2, same_sign).first, a + 2);
	EXPECT_EQ(cxx14::mismatch(a, a + 4, a, a + 4, same_sign).first, a + 4);
}

/* ------------------------------------------------------------------------- */
/* equal（3 迭代器 + C++14 四迭代器，带谓词）                                */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, Equal)
{
	int a[4] = {1, 2, 3, 4};
	int b[4] = {1, 2, 3, 4};
	const int d[4] = {1, 2, 3, 5};
	EXPECT_TRUE(cxx14::equal(a, a + 4, b));
	EXPECT_FALSE(cxx14::equal(a, a + 4, d));
	EXPECT_TRUE(cxx14::equal(a, a, d));

	EXPECT_TRUE(cxx14::equal(a, a + 4, b, same_sign));
	EXPECT_TRUE(cxx14::equal(a, a + 4, d, same_sign));

	/* 四迭代器（C++14）：长度不同必须 false */
	const int shorter[2] = {1, 2};
	EXPECT_FALSE(cxx14::equal(a, a + 4, shorter, shorter + 2));
	EXPECT_FALSE(cxx14::equal(a, a + 4, shorter, shorter + 2, same_sign));
	EXPECT_TRUE(cxx14::equal(a, a + 4, b, b + 4));
	EXPECT_TRUE(cxx14::equal(a, a + 4, b, b + 4, same_sign));
	EXPECT_TRUE(cxx14::equal(a, a, shorter, shorter));

	/* 输入迭代器分派 */
	input_iterator ib(b), ie(b + 4);
	EXPECT_TRUE(cxx14::equal(a, a + 4, ib));
	EXPECT_TRUE(cxx14::equal(a, a + 4, ib, same_sign));
}

/* ------------------------------------------------------------------------- */
/* is_permutation（3/4 迭代器 + 谓词）                                       */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmSearch, IsPermutation)
{
	const int a[4] = {1, 2, 3, 4};
	const int perm[4] = {3, 1, 4, 2};
	const int other[4] = {1, 2, 3, 5};
	const int dup1[4] = {1, 1, 2, 3};
	const int dup2[4] = {1, 2, 2, 3};
	EXPECT_TRUE(cxx14::is_permutation(a, a + 4, perm));
	EXPECT_FALSE(cxx14::is_permutation(a, a + 4, other));
	EXPECT_TRUE(cxx14::is_permutation(a, a, other));
	EXPECT_FALSE(cxx14::is_permutation(dup1, dup1 + 4, dup2));

	/* 四迭代器（C++14）：长度不等为 false（即使前缀相同） */
	const int prefix[2] = {1, 2};
	EXPECT_FALSE(cxx14::is_permutation(a, a + 4, prefix, prefix + 2));
	EXPECT_TRUE(cxx14::is_permutation(a, a + 4, perm, perm + 4));

	/* 谓词版本（same_sign）：全正 vs 全负 → 不是排列；全正 vs 全正 → 是排列 */
	const int negperm[4] = {-3, -1, -4, -2};
	EXPECT_FALSE(cxx14::is_permutation(a, a + 4, negperm, same_sign));
	EXPECT_TRUE(cxx14::is_permutation(a, a + 4, other, same_sign));
	EXPECT_TRUE(cxx14::is_permutation(a, a, other, same_sign));
	EXPECT_FALSE(cxx14::is_permutation(a, a + 4, prefix, prefix + 2,
	                                   same_sign));
	EXPECT_TRUE(cxx14::is_permutation(dup1, dup1 + 4, dup1, dup1 + 4));

	/* 前向迭代器分派 */
	int perm_c[4] = {3, 1, 4, 2};
	int other_c[4] = {1, 2, 3, 5};
	forward_iterator fb(perm_c), fe(perm_c + 4);
	EXPECT_TRUE(cxx14::is_permutation(a, a + 4, fb));
	forward_iterator gb(other_c), ge(other_c + 4);
	EXPECT_FALSE(cxx14::is_permutation(a, a + 4, gb));
}

} // namespace
