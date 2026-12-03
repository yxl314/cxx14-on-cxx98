/* ===========================================================================
 * move_iterator（[move.iterator] 24.5.5）契约：
 *   - 五件套 typedef：普通迭代器 reference = tag<T>（类）/T（非类）、proxy 迭代器
 *     原样保留底层 reference（BUG-ITERATOR-004 回归）、pointer = 底层迭代器；
 *   - base()/构造（默认、显式、跨类型转换）/解引用/->/算术/比较；
 *   - make_move_iterator（A）；
 *   - tag 移动语义：*mi 可移动构造目标对象并搬空源（后端用 Counted 计数）；
 *   - 代理引用（vector<bool> 形态）写穿透与 operator[]（BUG-ITERATOR-004 回归）；
 *   - 已知 B 边界：move_iterator<const 类*> 的 reference 仍是 tag<T>（文档化）。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include "iterator_util.hpp"

using itest::same_type;

TEST(IteratorMove, Typedefs)
{
	typedef cxx14::move_iterator<int *> M;
	EXPECT_TRUE((same_type<M::iterator_type, int *>::value));
	EXPECT_TRUE((same_type<M::iterator_category, cxx14::random_access_iterator_tag>::value));
	EXPECT_TRUE((same_type<M::value_type, int>::value));
	EXPECT_TRUE((same_type<M::pointer, int *>::value));
	EXPECT_TRUE((same_type<M::reference, int>::value)); /* 非类 → 值 */

	typedef cxx14::move_iterator<itest::Counted *> MC;
	EXPECT_TRUE((same_type<MC::reference, cxx14::tag<itest::Counted> >::value)); /* 类 → tag */

	/* 代理引用迭代器：reference 原样保留（不得退化为 value_type） */
	typedef cxx14::move_iterator<itest::BitProxyIter> MP;
	EXPECT_TRUE((same_type<MP::reference, itest::BitRef>::value));
	EXPECT_TRUE((same_type<MP::value_type, bool>::value));

	/* 宿主 std::vector<bool> 代理 */
	typedef std::vector<bool>::iterator HBit;
	typedef cxx14::move_iterator<HBit> MH;
	EXPECT_TRUE((same_type<MH::reference, HBit::reference>::value));
	EXPECT_TRUE((same_type<MH::value_type, bool>::value));
}

TEST(IteratorMove, BaseAndConstruction)
{
	int a[3] = {1, 2, 3};
	cxx14::move_iterator<int *> def;
	EXPECT_EQ(def.base(), (int *)0);
	cxx14::move_iterator<int *> m(a);
	EXPECT_EQ(m.base(), a);
	/* 跨类型转换 */
	cxx14::move_iterator<const int *> cm(a);
	EXPECT_EQ(cm.base(), a);
	EXPECT_EQ(*cm, 1);
}

TEST(IteratorMove, ArithmeticAndComparisons)
{
	int a[5] = {10, 20, 30, 40, 50};
	cxx14::move_iterator<int *> m(a);
	EXPECT_EQ(*m, 10);
	EXPECT_EQ(m[2], 30);
	EXPECT_EQ(*(m + 3), 40);
	EXPECT_EQ((m + 3) - m, 3);
	EXPECT_EQ((m + 2).base(), a + 2);

	cxx14::move_iterator<int *> i(a);
	++i;
	EXPECT_EQ(*i, 20);
	i++;
	EXPECT_EQ(*i, 30);
	--i;
	EXPECT_EQ(*i, 20);
	i--;
	EXPECT_EQ(*i, 10);
	i += 3;
	EXPECT_EQ(*i, 40);
	i -= 2;
	EXPECT_EQ(*i, 20);
	i = i + 2;
	EXPECT_EQ(*i, 40);
	i = i - 1;
	EXPECT_EQ(*i, 30);

	EXPECT_TRUE(m == cxx14::move_iterator<int *>(a));
	EXPECT_TRUE(m != i);
	EXPECT_TRUE(m < i);
	EXPECT_TRUE(i > m);
	EXPECT_TRUE(m <= i);
	EXPECT_TRUE(i >= m);
	EXPECT_TRUE(cxx14::move_iterator<const int *>(a) == m);
}

TEST(IteratorMove, TagMoveSemantics)
{
	itest::Counted::reset();
	itest::Counted a[3] = {itest::Counted(1), itest::Counted(2), itest::Counted(3)};
	cxx14::move_iterator<itest::Counted *> m(a);

	/* *mi 是 tag<Counted>，可直接初始化目标对象（tag 移动构造） */
	itest::Counted x(*m);
	EXPECT_EQ(x.v, 1);
	EXPECT_EQ(a[0].v, -1); /* 源被搬空 */
	EXPECT_EQ(itest::Counted::moves(), 1);

	itest::Counted y(*cxx14::make_move_iterator(a + 1));
	EXPECT_EQ(y.v, 2);
	EXPECT_EQ(a[1].v, -1);

	/* operator-> 返回底层迭代器（Counted*） */
	itest::Counted *raw = m.operator->();
	EXPECT_EQ(raw, a);
}

TEST(IteratorMove, ProxyReferencePreserved)
{
	/* 自足代理迭代器（vector<bool> 形态）：写穿透 + operator[] */
	unsigned char bytes[2] = {0, 0};
	itest::BitProxyIter bit(bytes, 0);
	cxx14::move_iterator<itest::BitProxyIter> mb(bit);
	EXPECT_FALSE((bool)*mb);
	*mb = true;
	EXPECT_TRUE((bool)*mb);
	mb[1] = true;
	mb += 2;
	mb[0] = false;
	EXPECT_FALSE((bool)mb[0]);

	/* 宿主 std::vector<bool>：代理写穿透 */
	std::vector<bool> vb;
	vb.push_back(false);
	vb.push_back(false);
	typedef std::vector<bool>::iterator HBit;
	cxx14::move_iterator<HBit> hb(vb.begin());
	*hb = true;
	EXPECT_TRUE(vb[0]);
	hb[1] = true;
	EXPECT_TRUE(vb[1]);
	hb += 2;
	EXPECT_EQ(hb.base(), vb.end());
}

TEST(IteratorMove, MakeMoveIteratorAndKnownBoundary)
{
	int a[2] = {1, 2};
	cxx14::move_iterator<int *> m = cxx14::make_move_iterator(a);
	EXPECT_EQ(m.base(), a);
	EXPECT_EQ(*m, 1);

	/* 已知 B 边界（fix_iterator 报告 §未解决 2）：const 类指针的 reference
	 * 仍映射为 tag<T>（判据 value_type 去 cv），不承诺解引用消费；类型层面锁定。 */
	typedef cxx14::move_iterator<const itest::Counted *> MC;
	EXPECT_TRUE((same_type<MC::reference, cxx14::tag<itest::Counted> >::value));
}
