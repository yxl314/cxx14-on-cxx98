/* ===========================================================================
 * reverse_iterator（[reverse.iterator] 24.5.1）契约：
 *   - 五件套 typedef / base() / 构造（默认、显式、拷贝、跨类型转换）；
 *   - operator* 语义（*r == *(base()-1)）、operator-> 返回真实元素地址
 *     （DR 2188：绕过用户重载 operator&；BUG-ITERATOR-002 回归三形态）；
 *   - ++/--/+=/-=/+/-/[]、混合 const/非 const 比较与差；
 *   - make_reverse_iterator（C++14）；
 *   - 容器/数组上的反向遍历。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

#include "iterator_util.hpp"

using itest::same_type;

TEST(IteratorReverse, TypedefsAndConstruction)
{
	typedef cxx14::reverse_iterator<int *> R;
	EXPECT_TRUE((same_type<R::iterator_type, int *>::value));
	EXPECT_TRUE((same_type<R::iterator_category, cxx14::random_access_iterator_tag>::value));
	EXPECT_TRUE((same_type<R::value_type, int>::value));
	EXPECT_TRUE((same_type<R::difference_type, std::ptrdiff_t>::value));
	EXPECT_TRUE((same_type<R::pointer, int *>::value));
	EXPECT_TRUE((same_type<R::reference, int &>::value));

	/* 默认构造：底层指针值初始化（不要求可解引用） */
	R def;
	EXPECT_EQ(def.base(), (int *)0);

	int a[3] = {1, 2, 3};
	R r(a + 3);
	EXPECT_EQ(r.base(), a + 3);
	R copy(r);
	EXPECT_EQ(copy.base(), a + 3);

	/* 跨类型转换：reverse_iterator<int*> → reverse_iterator<const int*> */
	cxx14::reverse_iterator<const int *> cr(a + 3);
	EXPECT_EQ(cr.base(), a + 3);
	EXPECT_EQ(*cr, 3);
}

TEST(IteratorReverse, DereferenceAndArithmetic)
{
	/* [expr.add]：指针算术只允许落在 [a, a + sizeof(a)/sizeof(a[0])]（one-past
	 * 合法）。原写法 int a[5] 时 (r - 2).base() == a + 7 越过 one-past，是 UB，
	 * gcc -Warray-bounds 会在内联的 operator- 处报错；把数组扩到 8 个元素，
	 * 使 a + 7 成为合法的 one-past（hunt/iterator 发现 P3-1）。 */
	int a[8] = {10, 20, 30, 40, 50, 60, 70, 80};
	cxx14::reverse_iterator<int *> r(a + 5);
	EXPECT_EQ(*r, 50);
	EXPECT_EQ(r[0], 50);
	EXPECT_EQ(r[1], 40);
	EXPECT_EQ(r[4], 10);
	EXPECT_EQ((r + 2).base(), a + 3);
	EXPECT_EQ(*(r + 2), 30);
	EXPECT_EQ((r - 2).base(), a + 7); /* r-2 向尾部退（底层 +2，标准语义） */

	cxx14::reverse_iterator<int *> i(a + 5);
	++i;
	EXPECT_EQ(*i, 40);
	i++;
	EXPECT_EQ(*i, 30);
	--i;
	EXPECT_EQ(*i, 40);
	i--;
	EXPECT_EQ(*i, 50);
	i += 2;
	EXPECT_EQ(*i, 30);
	i -= 1;
	EXPECT_EQ(*i, 40);

	/* 差与混合比较 */
	cxx14::reverse_iterator<int *> begin(a);
	/* 反向迭代器方向：base 越大越“小”。r=[5]、begin=[0] → r-begin = -5，r < begin */
	EXPECT_EQ(r - begin, -5);
	EXPECT_TRUE(r < begin);
	EXPECT_TRUE(begin > r);
	EXPECT_TRUE(r <= begin);
	EXPECT_TRUE(begin >= r);
	EXPECT_TRUE(begin != r);
	EXPECT_FALSE(begin == r);

	cxx14::reverse_iterator<const int *> cr(a);
	EXPECT_TRUE(cr == begin);       /* 跨 const 比较 */
	EXPECT_FALSE(cr < r);
	EXPECT_TRUE(r < cr);
	EXPECT_EQ(r - cr, -5);
	EXPECT_EQ(cr - r, 5);
	/* 偏移映射断言改用更大的缓冲区，保证所有中间指针都落在
	 * [big, big + 16] 内（原写法 a - 2 / a - 4 越过数组头，是 UB）。 */
	{
		int big[16] = {0};
		cxx14::reverse_iterator<const int *> cr2(big + 4);
		cxx14::reverse_iterator<int *> b2(big + 4);
		cxx14::reverse_iterator<int *> r2(big + 6);
		EXPECT_EQ((cr2 + 2).base(), big + 2);
		EXPECT_EQ((2 + b2).base(), big + 2);
		EXPECT_EQ((r2 - 3).base(), big + 9);
		EXPECT_EQ((b2 + 4).base(), big + 0);
	}

	/* make_reverse_iterator（C++14） */
	cxx14::reverse_iterator<int *> made = cxx14::make_reverse_iterator(a + 4);
	EXPECT_EQ(made.base(), a + 4);
	EXPECT_EQ(*made, 40);
}

TEST(IteratorReverse, OperatorArrowUsesAddressof)
{
	/* 形态 1：operator& 返回代理对象地址（裸 & 会返回错误地址） */
	{
		itest::AddrProxy a[2];
		a[0].v = 11;
		a[1].v = 22;
		cxx14::reverse_iterator<itest::AddrProxy *> r(a + 2);
		EXPECT_EQ(r->v, 22);
		EXPECT_EQ((r + 1)->v, 11);
		EXPECT_EQ((void *)r.operator->(), (void *)(a + 1));
	}

	/* 形态 2：operator& 返回 0（裸 & 会空指针段错误） */
	{
		itest::NullAddr a[2];
		a[0].v = 31;
		a[1].v = 41;
		cxx14::reverse_iterator<itest::NullAddr *> r(a + 2);
		EXPECT_TRUE(r.operator->() != 0);
		EXPECT_EQ(r->v, 41);
		EXPECT_EQ((r + 1)->v, 31);
	}

	/* 形态 3：仅 const 版 operator&（裸 & 会编译错误） */
	{
		itest::ConstAddr a[2];
		a[0].v = 51;
		a[1].v = 61;
		cxx14::reverse_iterator<itest::ConstAddr *> r(a + 2);
		EXPECT_EQ(r->v, 61);
		cxx14::reverse_iterator<const itest::ConstAddr *> cr(
		    const_cast<const itest::ConstAddr *>(a + 2));
		EXPECT_EQ(cr->v, 61);
	}
}

TEST(IteratorReverse, ContainerTraversal)
{
	std::vector<int> v;
	for (int i = 0; i < 5; ++i)
		v.push_back(i * 10);

	int sum = 0;
	for (std::vector<int>::reverse_iterator it = v.rbegin(); it != v.rend(); ++it)
		sum += *it;
	EXPECT_EQ(sum, 100);

	/* 使用 cxx14 适配器的反向遍历（cxx14::distance/next 验证） */
	cxx14::reverse_iterator<std::vector<int>::iterator> first(v.end());
	cxx14::reverse_iterator<std::vector<int>::iterator> last(v.begin());
	EXPECT_EQ(cxx14::distance(first, last), 5);
	EXPECT_EQ(*first, 40);
	EXPECT_EQ(*cxx14::next(first, 4), 0);

	/* std::string 反向遍历（宿主容器 + cxx14 适配器） */
	std::string s("abcd");
	cxx14::reverse_iterator<std::string::iterator> rs(s.end());
	std::string rev;
	for (; rs != cxx14::reverse_iterator<std::string::iterator>(s.begin()); ++rs)
		rev += *rs;
	EXPECT_EQ(rev, "dcba");
}

/* 混合（不同底层迭代器类型、可比较）reverse_iterator 的不等比较：
 * 只有 operator!= 的混合重载（iterator.hpp 的 _IteratorL/_IteratorR 版）
 * 会被实例化——同型比较走同型重载。覆盖变异 iterator-body-007
 * （混合 operator!= 体从 !(__x == __y) 翻成 !(__x != __y) → 无限递归）。 */
TEST(IteratorReverse, MixedTypeInequalityOperator)
{
	int __a[3] = {10, 20, 30};
	cxx14::reverse_iterator<int *> __r(__a + 3);
	cxx14::reverse_iterator<const int *> __rc(__a + 3);
	EXPECT_FALSE(__r != __rc);
	EXPECT_TRUE(__r != cxx14::reverse_iterator<const int *>(__a + 2));
	EXPECT_TRUE(cxx14::reverse_iterator<const int *>(__a + 2) != __r);
}
