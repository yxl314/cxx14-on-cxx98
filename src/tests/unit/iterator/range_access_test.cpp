/* ===========================================================================
 * range access（[iterator.range] 24.7）契约：
 *   - begin/end/cbegin/cend/rbegin/rend/crbegin/crend 对容器、宿主 std 容器、
 *     C 数组（含 const/多维）、std::valarray；
 *   - 返回类型/const 语义、写穿透、空容器/空 valarray 边界；
 *   - BUG-ITERATOR-005 回归：std::valarray 的 begin/end/cbegin/cend 互操作；
 *   - BUG-ITERATOR-002 同源：元素重载 operator& 时必须取真实地址（addressof）。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <valarray>
#include <vector>

#include "iterator_util.hpp"

using itest::same_type;

TEST(IteratorRange, ContainerBeginEnd)
{
	std::vector<int> v;
	for (int i = 0; i < 4; ++i)
		v.push_back(i);
	EXPECT_EQ(cxx14::begin(v), v.begin());
	EXPECT_EQ(cxx14::end(v), v.end());
	EXPECT_EQ(cxx14::end(v) - cxx14::begin(v), 4);
	std::vector<int>::const_iterator ci_begin = cxx14::cbegin(v);
	std::vector<int>::const_iterator ci_end = cxx14::cend(v);
	EXPECT_EQ(ci_begin, v.begin());
	EXPECT_EQ(ci_end, v.end());
	/* const 容器 */
	const std::vector<int> &cv = v;
	EXPECT_EQ(cxx14::begin(cv), cv.begin());
	EXPECT_EQ(cxx14::cbegin(cv), cv.begin());
	EXPECT_EQ(cxx14::cend(cv), cv.end());
	/* 写穿透 */
	*cxx14::begin(v) = 100;
	EXPECT_EQ(v[0], 100);

	std::string s("abc");
	EXPECT_EQ((std::size_t)(cxx14::end(s) - cxx14::begin(s)), 3u);
	EXPECT_EQ(*cxx14::begin(s), 'a');
}

TEST(IteratorRange, Arrays)
{
	int a[5] = {1, 2, 3, 4, 5};
	EXPECT_EQ(cxx14::begin(a), a);
	EXPECT_EQ(cxx14::end(a), a + 5);
	EXPECT_EQ(cxx14::end(a) - cxx14::begin(a), 5);
	EXPECT_EQ(*cxx14::begin(a), 1);

	const int ca[3] = {7, 8, 9};
	EXPECT_EQ(cxx14::begin(ca), ca);
	EXPECT_EQ(cxx14::end(ca), ca + 3);
	EXPECT_EQ(cxx14::cbegin(ca), ca);

	/* 多维数组：begin 作用于外层数组（元素类型 int[2]） */
	int m[3][2] = {{1, 2}, {3, 4}, {5, 6}};
	EXPECT_EQ(cxx14::end(m) - cxx14::begin(m), 3);
	EXPECT_EQ((*cxx14::begin(m))[1], 2);
	EXPECT_EQ((*cxx14::cbegin(m))[0], 1);
}

TEST(IteratorRange, ReverseAccess)
{
	std::vector<int> v;
	for (int i = 0; i < 4; ++i)
		v.push_back(i * 10);
	EXPECT_EQ(*cxx14::rbegin(v), 30);
	EXPECT_EQ(cxx14::rend(v) - cxx14::rbegin(v), 4);
	EXPECT_EQ(*cxx14::crbegin(v), 30);
	EXPECT_EQ(cxx14::crend(v) - cxx14::crbegin(v), 4);

	std::string s("xyz");
	EXPECT_EQ(*cxx14::rbegin(s), 'z');
	EXPECT_EQ(cxx14::rend(s) - cxx14::rbegin(s), 3);

	/* 数组：rbegin 返回 cxx14::reverse_iterator<T*> */
	int a[3] = {1, 2, 3};
	cxx14::reverse_iterator<int *> ra = cxx14::rbegin(a);
	EXPECT_TRUE((same_type<cxx14::reverse_iterator<int *>, cxx14::reverse_iterator<int *> >::value));
	EXPECT_EQ(*ra, 3);
	EXPECT_EQ(cxx14::rend(a) - cxx14::rbegin(a), 3);

	const int ca[2] = {4, 5};
	cxx14::reverse_iterator<const int *> rca = cxx14::crbegin(ca);
	EXPECT_EQ(*rca, 5);
	EXPECT_EQ(cxx14::crend(ca) - cxx14::crbegin(ca), 2);
}

TEST(IteratorRange, ValarrayInterop)
{
	std::valarray<int> va(3);
	va[0] = 1;
	va[1] = 2;
	va[2] = 3;

	int *b = cxx14::begin(va);
	int *e = cxx14::end(va);
	EXPECT_EQ(e - b, 3);
	EXPECT_EQ(*b, 1);
	EXPECT_EQ(b[2], 3);
	/* 写穿透 */
	*b = 10;
	EXPECT_EQ(va[0], 10);

	const std::valarray<int> &cva = va;
	const int *cb = cxx14::begin(cva);
	EXPECT_EQ(*cb, 10);
	EXPECT_EQ(cxx14::end(cva) - cxx14::begin(cva), 3);
	EXPECT_EQ(cxx14::cbegin(cva), cxx14::begin(cva));
	EXPECT_EQ(cxx14::cend(cva), cxx14::end(cva));

	/* 单元素 valarray */
	std::valarray<int> one(1);
	one[0] = 7;
	EXPECT_EQ(cxx14::end(one) - cxx14::begin(one), 1);
	EXPECT_EQ(*cxx14::begin(one), 7);

	/* 元素类型重载 operator&：必须取真实地址（addressof，DR 2188 同源） */
	std::valarray<itest::AddrProxy> evil(2);
	evil[0].v = 1;
	evil[1].v = 2;
	itest::AddrProxy *eb = cxx14::begin(evil);
	EXPECT_EQ(eb[0].v, 1);
	EXPECT_EQ(eb[1].v, 2);
}
