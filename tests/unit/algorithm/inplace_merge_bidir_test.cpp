/* ===========================================================================
 * inplace_merge 双向迭代器黑盒测试（[alg.merge] 25.4.4；A 类契约：
 * 与 C++14 std::inplace_merge 语义一致）。
 *
 * 回归 BUG-ALGO-001：底层 __move_merge_backward 曾用 *(last-1) 随机访问运算，
 * 使 std::list / cxx14::list（BidirectionalIterator）调用公开 inplace_merge
 * 时模板实例化编译失败。本文件锁定：
 *   1) std::list（宿主 std 迭代器类别）基本归并、稳定性、边界；
 *   2) cxx14::list（本库双向迭代器）基本归并；
 *   3) 随机访问路径（std::vector）行为与 list 结果一致（不回归）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <list>
#include <vector>

namespace
{

struct Rec
{
	int key;
	int id;
	Rec() : key(0), id(0) {}
	Rec(int k, int i) : key(k), id(i) {}
};

struct RecByKey
{
	bool operator()(const Rec &a, const Rec &b) const { return a.key < b.key; }
};

struct GreaterInt
{
	bool operator()(int a, int b) const { return a > b; }
};

template <typename _Container>
std::vector<int> ToValues(const _Container &c)
{
	std::vector<int> v;
	typename _Container::const_iterator it = c.begin();
	for (; it != c.end(); ++it) v.push_back(*it);
	return v;
}

std::vector<int> SortedValues(const std::vector<int> &v)
{
	std::vector<int> r(v);
	cxx14::sort(r.begin(), r.end());
	return r;
}

} // namespace

// 双向迭代器（宿主 std::list）：两个有序半区原地稳定归并。
TEST(AlgorithmInplaceMergeBidir, StdListBasic)
{
	std::list<int> l;
	for (int i = 1; i <= 7; i += 2) l.push_back(i); // 1 3 5 7
	l.push_back(2);
	l.push_back(4);
	l.push_back(6);
	l.push_back(8);

	std::list<int>::iterator mid = l.begin();
	for (int i = 0; i < 4; ++i) ++mid; // 左侧 4 个

	cxx14::inplace_merge(l.begin(), mid, l.end());

	const int expect[] = {1, 2, 3, 4, 5, 6, 7, 8};
	std::vector<int> got = ToValues(l);
	ASSERT_EQ(8u, got.size());
	for (int i = 0; i < 8; ++i) EXPECT_EQ(expect[i], got[i]);
}

// 双向迭代器 + 比较器：稳定性（相等 key 上左侧元素保持在右侧之前）。
TEST(AlgorithmInplaceMergeBidir, StdListStability)
{
	std::list<Rec> l;
	// 左半区（按 key 有序；相等 key 内 id 递增）：(1,10) (2,20) (2,21) (4,40)
	l.push_back(Rec(1, 10));
	l.push_back(Rec(2, 20));
	l.push_back(Rec(2, 21));
	l.push_back(Rec(4, 40));
	// 右半区：(2,22) (2,23) (3,30) (5,50)
	l.push_back(Rec(2, 22));
	l.push_back(Rec(2, 23));
	l.push_back(Rec(3, 30));
	l.push_back(Rec(5, 50));

	std::list<Rec>::iterator mid = l.begin();
	for (int i = 0; i < 4; ++i) ++mid;

	cxx14::inplace_merge(l.begin(), mid, l.end(), RecByKey());

	const int expect_key[] = {1, 2, 2, 2, 2, 3, 4, 5}; // 4+4=8 个元素，key=2 共 4 个
	std::size_t n = 0;
	std::list<Rec>::const_iterator it = l.begin();
	for (; it != l.end(); ++it, ++n)
	{
		ASSERT_LT(n, 8u);
		EXPECT_EQ(expect_key[n], it->key);
	}
	EXPECT_EQ(8u, n);

	// 稳定性判定：key 相等的 4 个元素 id 必须递增（左组 20,21 在右组 22,23 之前）。
	static const int stable_ids[] = {20, 21, 22, 23};
	std::size_t k = 0;
	it = l.begin();
	for (; it != l.end(); ++it)
	{
		if (it->key == 2)
		{
			EXPECT_EQ(stable_ids[k++], it->id);
		}
	}
	EXPECT_EQ(4u, k);
}

// 双向迭代器边界：整段/单元素/空；半区为空时提前返回分支。
TEST(AlgorithmInplaceMergeBidir, StdListBoundaries)
{
	// 空 list
	{
		std::list<int> l;
		cxx14::inplace_merge(l.begin(), l.begin(), l.end());
		EXPECT_TRUE(l.empty());
	}
	// 单元素
	{
		std::list<int> l;
		l.push_back(42);
		cxx14::inplace_merge(l.begin(), l.begin(), l.end());
		EXPECT_EQ(1u, l.size());
		EXPECT_EQ(42, *l.begin());
	}
	// middle == last（右半区为空）
	{
		std::list<int> l;
		l.push_back(1);
		l.push_back(2);
		l.push_back(3);
		cxx14::inplace_merge(l.begin(), l.end(), l.end());
		EXPECT_EQ(3u, l.size());
		EXPECT_EQ(1, *l.begin());
	}
	// middle == first（左半区为空）
	{
		std::list<int> l;
		l.push_back(1);
		l.push_back(2);
		cxx14::inplace_merge(l.begin(), l.begin(), l.end());
		EXPECT_EQ(2u, l.size());
	}
	// 1+1
	{
		std::list<int> l;
		l.push_back(2);
		l.push_back(1);
		std::list<int>::iterator mid = l.begin();
		++mid;
		cxx14::inplace_merge(l.begin(), mid, l.end());
		EXPECT_EQ(1, *l.begin());
		EXPECT_EQ(2, *++l.begin());
	}
}

// 谓词版本 + 逆序半区。
TEST(AlgorithmInplaceMergeBidir, StdListPredicate)
{
	std::list<int> l;
	l.push_back(7);
	l.push_back(5);
	l.push_back(3);
	l.push_back(8);
	l.push_back(6);
	l.push_back(4);

	std::list<int>::iterator mid = l.begin();
	for (int i = 0; i < 3; ++i) ++mid;

	cxx14::inplace_merge(l.begin(), mid, l.end(), GreaterInt());

	const int expect[] = {8, 7, 6, 5, 4, 3};
	std::vector<int> got = ToValues(l);
	ASSERT_EQ(6u, got.size());
	for (int i = 0; i < 6; ++i) EXPECT_EQ(expect[i], got[i]);
}

// 本库双向迭代器（cxx14::list）：同一修复路径的另一迭代器类别。
TEST(AlgorithmInplaceMergeBidir, Cxx14ListBasic)
{
	cxx14::list<int> l;
	l.push_back(1);
	l.push_back(4); // 左半区有序
	l.push_back(2);
	l.push_back(3);
	l.push_back(5);
	l.push_back(6); // 右半区有序

	cxx14::list<int>::iterator mid = l.begin();
	for (int i = 0; i < 2; ++i) ++mid; // 左侧 1 4

	cxx14::inplace_merge(l.begin(), mid, l.end());

	const int expect[] = {1, 2, 3, 4, 5, 6};
	cxx14::list<int>::const_iterator it = l.begin();
	for (int i = 0; i < 6; ++i, ++it) EXPECT_EQ(expect[i], *it);
}

// 随机访问路径不回归：与 list 双向路径结果逐元素一致（含重复元素）。
TEST(AlgorithmInplaceMergeBidir, RandomAccessMatchesBidir)
{
	const int data[] = {1, 2, 2, 4, 7, 2, 2, 3, 9};
	const int n = 9;

	std::vector<int> v(data, data + n);
	cxx14::inplace_merge(v.begin(), v.begin() + 5, v.end());

	std::list<int> l;
	for (int i = 0; i < n; ++i) l.push_back(data[i]);
	std::list<int>::iterator mid = l.begin();
	for (int i = 0; i < 5; ++i) ++mid;
	cxx14::inplace_merge(l.begin(), mid, l.end());

	const std::vector<int> lv = ToValues(l);
	ASSERT_EQ(static_cast<std::size_t>(n), v.size());
	ASSERT_EQ(v.size(), lv.size());
	for (int i = 0; i < n; ++i) EXPECT_EQ(v[i], lv[i]);

	// 结果必须与整体排序一致（重复元素的多重集语义）。
	EXPECT_EQ(SortedValues(std::vector<int>(data, data + n)), lv);
}
