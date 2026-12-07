/* ===========================================================================
 * algorithm 复制 / 移动 / 变换 / 填充类算法黑盒测试（[alg.copy] 25.3、
 * [alg.transform] 25.4、[alg.fill] 25.6、[alg.generate] 25.7）。
 *
 * 覆盖：copy / copy_backward / copy_if / copy_n / move（算法版）/
 *       move_backward / swap_ranges / transform（一元/二元）/
 *       fill / fill_n / generate / generate_n。
 * 边界：空区间、单元素、重叠区间、n=0、（move）平凡类型 = 拷贝语义、
 *       tag 移动类型真正搬走资源、const 源退化为拷贝、输入/前向迭代器分派。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "algorithm_util.hpp"

namespace
{

using algtest::ConstGen;
using algtest::IsEven;
using algtest::SequenceGen;
using algtest::forward_iterator;
using algtest::input_iterator;

/* 支持 tag 移动的 C++98 资源类型（B 类 move 算法边界：类类型经 tag 搬运） */
class Movable
{
public:
	int *res;

	Movable() : res(new int(0)) {}
	explicit Movable(int __v) : res(new int(__v)) {}
	Movable(const Movable &__o) : res(new int(*__o.res)) {}
	~Movable() { delete res; }

	Movable &operator=(const Movable &__o)
	{
		if (this != &__o)
			*res = *__o.res;
		return *this;
	}

	/* tag 移动构造/赋值：窃取资源并把源置空 */
	Movable(const cxx14::tag<Movable> &__t) : res(__t.get().res)
	{
		__t.get().res = 0;
	}
	Movable &operator=(const cxx14::tag<Movable> &__t)
	{
		if (this != &__t.get())
		{
			delete res;
			res = __t.get().res;
			__t.get().res = 0;
		}
		return *this;
	}

	int value() const { return res ? *res : -1; }
};

/* ------------------------------------------------------------------------- */
/* copy / copy_backward / copy_if / copy_n                                   */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmCopy, Copy)
{
	int a[5] = {1, 2, 3, 4, 5};
	int b[5] = {0, 0, 0, 0, 0};
	int *end = cxx14::copy(a, a + 5, b);
	EXPECT_EQ(end, b + 5);
	const int expected[5] = {1, 2, 3, 4, 5};
	EXPECT_TRUE(algtest::range_equals(b, b + 5, expected, 5));

	/* 空区间：返回 result */
	EXPECT_EQ(cxx14::copy(a, a, b), b);

	/* 单元素 */
	int one = 7;
	int dst = 0;
	cxx14::copy(&one, &one + 1, &dst);
	EXPECT_EQ(dst, 7);
}

TEST(AlgorithmCopy, CopyBackwardWithOverlap)
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	/* 目标区间右移 2（copy_backward 支持这种重叠） */
	int *end = cxx14::copy_backward(a, a + 4, a + 6);
	EXPECT_EQ(end, a + 2);
	const int expected[6] = {1, 2, 1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(a, a + 6, expected, 6));

	/* 自重叠（首尾相同）无操作 */
	int b[3] = {9, 8, 7};
	EXPECT_EQ(cxx14::copy_backward(b, b + 3, b + 3), b);
	EXPECT_EQ(b[0], 9);

	/* 空区间 */
	int c[1] = {1};
	EXPECT_EQ(cxx14::copy_backward(c, c, c), c);
}

TEST(AlgorithmCopy, CopyIf)
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	int even[6] = {0, 0, 0, 0, 0, 0};
	int *end = cxx14::copy_if(a, a + 6, even, IsEven());
	EXPECT_EQ(end - even, 3);
	const int expected[3] = {2, 4, 6};
	EXPECT_TRUE(algtest::range_equals(even, end, expected, 3));

	/* 全不满足 / 全满足 / 空区间 */
	int *end2 = cxx14::copy_if(a, a + 6, even, algtest::IsOdd());
	EXPECT_EQ(end2 - even, 3);
	EXPECT_EQ(cxx14::copy_if(a, a, even, IsEven()), even);
}

TEST(AlgorithmCopy, CopyN)
{
	int a[5] = {10, 20, 30, 40, 50};
	int b[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::copy_n(a, 3, b), b + 3);
	const int expected[3] = {10, 20, 30};
	EXPECT_TRUE(algtest::range_equals(b, b + 3, expected, 3));

	/* n = 0 → 不读不写 */
	EXPECT_EQ(cxx14::copy_n(a, 0, b), b);
	EXPECT_EQ(b[0], 10); /* 已由上面的 copy_n 写入，验证第二次未改 */

	/* 全量 + 输入迭代器分派（input_iterator_tag 版本） */
	int src[3] = {7, 8, 9};
	int dst[3] = {0, 0, 0};
	input_iterator ib(src), ie(src + 3);
	EXPECT_EQ(cxx14::copy_n(ib, 3, dst), dst + 3);
	const int expected2[3] = {7, 8, 9};
	EXPECT_TRUE(algtest::range_equals(dst, dst + 3, expected2, 3));

	/* 前向迭代器输出 */
	int dst2[3] = {0, 0, 0};
	forward_iterator ob(dst2);
	EXPECT_EQ(cxx14::copy_n(a, 3, ob), ob + 3);
}

/* ------------------------------------------------------------------------- */
/* move / move_backward（B 类：tag 搬运；平凡类型 = 拷贝）                    */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmCopy, MoveTrivialTypes)
{
	int a[4] = {1, 2, 3, 4};
	int b[4] = {0, 0, 0, 0};
	int *end = cxx14::move(a, a + 4, b);
	EXPECT_EQ(end, b + 4);
	const int expected[4] = {1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected, 4));
	/* 平凡类型 move 即拷贝：源不变 */
	EXPECT_TRUE(algtest::range_equals(a, a + 4, expected, 4));

	EXPECT_EQ(cxx14::move(a, a, b), b);

	/* const 源退化为拷贝 */
	const int ca[2] = {5, 6};
	int cb[2] = {0, 0};
	cxx14::move(ca, ca + 2, cb);
	EXPECT_EQ(cb[0], 5);
	EXPECT_EQ(cb[1], 6);
}

TEST(AlgorithmCopy, MoveTagType)
{
	Movable a[3];
	a[0] = Movable(10);
	a[1] = Movable(20);
	a[2] = Movable(30);
	int *p0 = a[0].res;

	Movable b[3];
	b[0] = Movable(1);
	cxx14::move(a, a + 3, b);

	/* 资源被搬走：目标拿到指针，源被置空（tag 移动语义） */
	EXPECT_TRUE(b[0].res == p0);
	EXPECT_TRUE(a[0].res == 0);
	EXPECT_EQ(b[0].value(), 10);
	EXPECT_EQ(b[2].value(), 30);
	EXPECT_EQ(a[1].value(), -1);
	EXPECT_EQ(a[2].value(), -1);
}

TEST(AlgorithmCopy, MoveBackwardWithOverlap)
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	int *end = cxx14::move_backward(a, a + 4, a + 6);
	EXPECT_EQ(end, a + 2);
	const int expected[6] = {1, 2, 1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(a, a + 6, expected, 6));

	/* tag 类型：向后搬运到独立缓冲区（真正转移资源） */
	Movable src[2];
	src[0] = Movable(11);
	src[1] = Movable(22);
	int *keep0 = src[0].res;
	int *keep1 = src[1].res;
	Movable dst[2];
	dst[0] = Movable(1);
	dst[1] = Movable(2);
	cxx14::move_backward(src, src + 2, dst + 2);
	EXPECT_TRUE(dst[0].res == keep0);
	EXPECT_TRUE(dst[1].res == keep1);
	EXPECT_EQ(dst[0].value(), 11);
	EXPECT_EQ(dst[1].value(), 22);
	EXPECT_TRUE(src[0].res == 0);
	EXPECT_TRUE(src[1].res == 0);
}

TEST(AlgorithmCopy, SwapRanges)
{
	int a[4] = {1, 2, 3, 4};
	int b[4] = {5, 6, 7, 8};
	int *end = cxx14::swap_ranges(a, a + 4, b);
	EXPECT_EQ(end, b + 4);
	const int ea[4] = {5, 6, 7, 8};
	const int eb[4] = {1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(a, a + 4, ea, 4));
	EXPECT_TRUE(algtest::range_equals(b, b + 4, eb, 4));

	/* 空区间 */
	EXPECT_EQ(cxx14::swap_ranges(a, a, b), b);
}

/* ------------------------------------------------------------------------- */
/* transform                                                                 */
/* ------------------------------------------------------------------------- */
struct Negate
{
	int operator()(int v) const { return -v; }
};

struct Plus
{
	int operator()(int a, int b) const { return a + b; }
};

TEST(AlgorithmCopy, Transform)
{
	int a[4] = {1, 2, 3, 4};
	int b[4] = {0, 0, 0, 0};
	EXPECT_EQ(cxx14::transform(a, a + 4, b, Negate()), b + 4);
	const int expected[4] = {-1, -2, -3, -4};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected, 4));

	/* 二元 transform（第二区间与第一区间可重叠） */
	int c[4] = {10, 20, 30, 40};
	EXPECT_EQ(cxx14::transform(a, a + 4, c, b, Plus()), b + 4);
	const int expected2[4] = {11, 22, 33, 44};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected2, 4));

	/* 原位 transform（result == first） */
	cxx14::transform(a, a + 4, a, Negate());
	EXPECT_EQ(a[0], -1);
	EXPECT_EQ(a[3], -4);

	/* 空区间 */
	EXPECT_EQ(cxx14::transform(b, b, a, Negate()), a);
	EXPECT_EQ(cxx14::transform(b, b, c, a, Plus()), a);
}

/* ------------------------------------------------------------------------- */
/* fill / fill_n / generate / generate_n                                     */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmCopy, FillAndFillN)
{
	int a[5] = {0, 0, 0, 0, 0};
	cxx14::fill(a, a + 5, 9);
	const int expected[5] = {9, 9, 9, 9, 9};
	EXPECT_TRUE(algtest::range_equals(a, a + 5, expected, 5));

	cxx14::fill(a, a, 1); /* 空区间 */
	EXPECT_EQ(a[0], 9);

	int b[5] = {0, 0, 0, 0, 0};
	EXPECT_EQ(cxx14::fill_n(b, 3, 4), b + 3);
	const int expected2[5] = {4, 4, 4, 0, 0};
	EXPECT_TRUE(algtest::range_equals(b, b + 5, expected2, 5));

	/* n = 0 */
	EXPECT_EQ(cxx14::fill_n(b, 0, 1), b);

	/* 输出迭代器分派 */
	int c[3] = {0, 0, 0};
	forward_iterator ob(c);
	EXPECT_EQ(cxx14::fill_n(ob, 3, 6), ob + 3);
	const int expected3[3] = {6, 6, 6};
	EXPECT_TRUE(algtest::range_equals(c, c + 3, expected3, 3));
}

TEST(AlgorithmCopy, GenerateAndGenerateN)
{
	int a[4] = {0, 0, 0, 0};
	int state = 0;
	cxx14::generate(a, a + 4, SequenceGen(&state));
	const int expected[4] = {1, 2, 3, 4};
	EXPECT_TRUE(algtest::range_equals(a, a + 4, expected, 4));

	/* 空区间不调用生成器 */
	int state2 = 0;
	cxx14::generate(a, a, SequenceGen(&state2));
	EXPECT_EQ(state2, 0);

	/* generate_n */
	int b[4] = {0, 0, 0, 0};
	int state3 = 100;
	EXPECT_EQ(cxx14::generate_n(b, 3, SequenceGen(&state3)), b + 3);
	const int expected2[4] = {101, 102, 103, 0};
	EXPECT_TRUE(algtest::range_equals(b, b + 4, expected2, 4));

	EXPECT_EQ(cxx14::generate_n(b, 0, SequenceGen(&state3)), b);
}

} // namespace
