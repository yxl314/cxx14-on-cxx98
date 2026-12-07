/* ===========================================================================
 * algorithm move-only 元素矩阵：stable_sort / inplace_merge / remove /
 * remove_if / unique / stable_partition（R4 A-R4-ALGO-001/002/003 回归）。
 *
 * 元素类型与 probe/round4/traits_algo_iter/mo/mo.hpp 同构造：
 *   - 拷贝构造/拷贝赋值私有且不定义（不可拷贝）；
 *   - 仅 tag<MoveOnly> 移动构造/移动赋值（真搬移、源对象置 -1）。
 * C++14 [alg.sorting]（stable_sort 只要求 MoveConstructible + MoveAssignable）
 * 与 [alg.modifying.operations]（remove/remove_if/unique/stable_partition 的
 * 搬移语义）都允许 move-only 元素，本 TU 验证 cxx14 移植版同样成立。
 *
 * 覆盖矩阵：
 *   stable_sort      : 2 元素最小丢元素用例、小/中规模、已排序、逆序、
 *                      含重复、降序比较器；
 *   inplace_merge    : 1+1 / 2+2 最小丢元素用例、含重复、较大双半区；
 *   remove/remove_if : 全删、无删、中间/尾部删、重复值；
 *   unique           : 空/单元素、全不重复（原实现自移动风险）、前导重复组、
 *                      多组重复、谓词版；
 *   stable_partition : 混合奇偶、全 true、全 false、单元素、含重复；
 *   另附 copy-only 类型非 move 路径的行为对照（保持既有语义）。
 *
 * 判定口径：只比较“存活前缀”的值序列与算法返回迭代器；moved-from 的尾部
 * 元素状态属“未指定”，不参与比较（与 C++14 标准一致）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

/* v8.1 warning 矩阵：该用例刻意触发 -Wbind-to-temporary-copy 形态（语义不变），仅 clang 对该诊断告警 → 文件内定点抑制。 */
#if defined(__clang__)
# pragma clang diagnostic ignored "-Wbind-to-temporary-copy"
#endif

#include <cstddef>

namespace
{

/* ------------------------------------------------------------------------- */
/* move-only 元素（与 lead 探针同构造）                                       */
/* ------------------------------------------------------------------------- */
struct MoveOnly
{
	int v;

	MoveOnly(int __x = 0) : v(__x) {}

	MoveOnly(const cxx14::tag<MoveOnly> &__o) : v(__o.get().v)
	{ __o.get().v = -1; }

	MoveOnly &operator=(const cxx14::tag<MoveOnly> &__o)
	{
		v = __o.get().v;
		__o.get().v = -1;
		return *this;
	}

	bool operator<(const MoveOnly &__o) const { return v < __o.v; }
	bool operator==(const MoveOnly &__o) const { return v == __o.v; }

private:
	MoveOnly(const MoveOnly &);
	MoveOnly &operator=(const MoveOnly &);
};

/* 纯拷贝类型（无可用的 tag 移动入口 → move_if_noexcept 回退拷贝） */
struct CopyOnly
{
	int v;

	CopyOnly(int __x = 0) : v(__x) {}
	CopyOnly(const CopyOnly &__o) : v(__o.v) {}
	CopyOnly &operator=(const CopyOnly &__o)
	{
		v = __o.v;
		return *this;
	}

	bool operator<(const CopyOnly &__o) const { return v < __o.v; }
	bool operator==(const CopyOnly &__o) const { return v == __o.v; }
};

struct IsEvenMO
{
	bool operator()(const MoveOnly &__m) const { return __m.v % 2 == 0; }
};

struct GreaterMO
{
	bool operator()(const MoveOnly &__a, const MoveOnly &__b) const
	{ return __b.v < __a.v; }
};

struct IsEvenCopy
{
	bool operator()(const CopyOnly &__m) const { return __m.v % 2 == 0; }
};

/* 二元等价谓词：相邻同奇偶视为重复（unique 谓词版；C++98 不允许局部类型
 * 作模板实参，故放命名空间作用域） */
struct SameParityMO
{
	bool operator()(const MoveOnly &__a, const MoveOnly &__b) const
	{ return (__a.v % 2) == (__b.v % 2); }
};

/* ------------------------------------------------------------------------- */
/* 工具                                                                       */
/* ------------------------------------------------------------------------- */
void fill_mo(MoveOnly *__a, int __n, const int *__vals)
{
	for (int __i = 0; __i < __n; ++__i)
		__a[__i].v = __vals[__i];
}

void fill_copy(CopyOnly *__a, int __n, const int *__vals)
{
	for (int __i = 0; __i < __n; ++__i)
		__a[__i].v = __vals[__i];
}

template <typename _Tp>
bool prefix_equals(const _Tp *__a, int __n, const int *__expected,
		   int __expected_n)
{
	if (__n != __expected_n)
		return false;
	for (int __i = 0; __i < __n; ++__i)
		if (__a[__i].v != __expected[__i])
			return false;
	return true;
}

/* 稳定插入排序（参考实现，ints） */
void reference_stable_sort(int *__v, int __n)
{
	for (int __i = 1; __i < __n; ++__i)
	{
		int __key = __v[__i];
		int __j = __i - 1;
		while (__j >= 0 && __v[__j] > __key)
		{
			__v[__j + 1] = __v[__j];
			--__j;
		}
		__v[__j + 1] = __key;
	}
}

/* 降序稳定插入排序（参考实现） */
void reference_stable_sort_desc(int *__v, int __n)
{
	for (int __i = 1; __i < __n; ++__i)
	{
		int __key = __v[__i];
		int __j = __i - 1;
		while (__j >= 0 && __v[__j] < __key)
		{
			__v[__j + 1] = __v[__j];
			--__j;
		}
		__v[__j + 1] = __key;
	}
}

/* ------------------------------------------------------------------------- */
/* stable_sort                                                               */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMoveOnly, StableSortMinimalTwo) // A-R4-ALGO-001 最小复现
{
	{
		MoveOnly a[2];
		const int in[2] = {2, 7};
		fill_mo(a, 2, in);
		cxx14::stable_sort(a, a + 2);
		const int exp[2] = {2, 7};
		EXPECT_TRUE(prefix_equals(a, 2, exp, 2));
	}
	{
		MoveOnly a[2];
		const int in[2] = {7, 2};
		fill_mo(a, 2, in);
		cxx14::stable_sort(a, a + 2);
		const int exp[2] = {2, 7};
		EXPECT_TRUE(prefix_equals(a, 2, exp, 2));
	}
}

TEST(AlgorithmMoveOnly, StableSortSmallMixed)
{
	const int in[9] = {5, 3, 8, 1, 9, 2, 7, 4, 6};
	MoveOnly a[9];
	fill_mo(a, 9, in);
	cxx14::stable_sort(a, a + 9);
	int exp[9];
	for (int i = 0; i < 9; ++i)
		exp[i] = in[i];
	reference_stable_sort(exp, 9);
	EXPECT_TRUE(prefix_equals(a, 9, exp, 9));
}

TEST(AlgorithmMoveOnly, StableSortAlreadySorted)
{
	const int in[7] = {1, 2, 3, 4, 5, 6, 7};
	MoveOnly a[7];
	fill_mo(a, 7, in);
	cxx14::stable_sort(a, a + 7);
	EXPECT_TRUE(prefix_equals(a, 7, in, 7));
}

TEST(AlgorithmMoveOnly, StableSortReversed)
{
	const int in[7] = {7, 6, 5, 4, 3, 2, 1};
	int exp[7];
	MoveOnly a[7];
	fill_mo(a, 7, in);
	for (int i = 0; i < 7; ++i)
		exp[i] = in[i];
	reference_stable_sort(exp, 7);
	cxx14::stable_sort(a, a + 7);
	EXPECT_TRUE(prefix_equals(a, 7, exp, 7));
}

TEST(AlgorithmMoveOnly, StableSortDuplicatesMedium)
{
	/* 33 个元素、多组重复，覆盖 __merge_sort_with_buffer 的双步长路径 */
	const int in[33]
		= {3, 1, 2, 3, 1, 2, 3, 1, 2, 0, 3, 1, 2, 3, 1, 2, 3,
		   1, 2, 0, 3, 1, 2, 3, 1, 2, 3, 1, 2, 0, 3, 1, 2};
	int exp[33];
	MoveOnly a[33];
	fill_mo(a, 33, in);
	for (int i = 0; i < 33; ++i)
		exp[i] = in[i];
	reference_stable_sort(exp, 33);
	cxx14::stable_sort(a, a + 33);
	EXPECT_TRUE(prefix_equals(a, 33, exp, 33));
}

TEST(AlgorithmMoveOnly, StableSortWithCompare)
{
	const int in[8] = {5, 3, 8, 1, 9, 2, 7, 4};
	int exp[8];
	MoveOnly a[8];
	fill_mo(a, 8, in);
	for (int i = 0; i < 8; ++i)
		exp[i] = in[i];
	reference_stable_sort_desc(exp, 8);
	cxx14::stable_sort(a, a + 8, GreaterMO());
	EXPECT_TRUE(prefix_equals(a, 8, exp, 8));
}

TEST(AlgorithmMoveOnly, StableSortCopyOnlyUnchanged)
{
	/* 拷贝-only 类型走拷贝回退分支，语义与旧实现一致 */
	const int in[6] = {4, 2, 6, 2, 4, 0};
	int exp[6];
	CopyOnly a[6];
	fill_copy(a, 6, in);
	for (int i = 0; i < 6; ++i)
		exp[i] = in[i];
	reference_stable_sort(exp, 6);
	cxx14::stable_sort(a, a + 6);
	for (int i = 0; i < 6; ++i)
		EXPECT_EQ(exp[i], a[i].v);
}

/* ------------------------------------------------------------------------- */
/* inplace_merge                                                             */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMoveOnly, InplaceMergeMinimalFour) // A-R4-ALGO-002 最小复现
{
	MoveOnly b[4];
	const int in[4] = {1, 2, 3, 4};
	fill_mo(b, 4, in);
	cxx14::inplace_merge(b, b + 2, b + 4);
	const int exp[4] = {1, 2, 3, 4};
	EXPECT_TRUE(prefix_equals(b, 4, exp, 4));
}

TEST(AlgorithmMoveOnly, InplaceMergeOnePlusOne)
{
	{
		MoveOnly a[2];
		const int in[2] = {2, 7};
		fill_mo(a, 2, in);
		cxx14::inplace_merge(a, a + 1, a + 2);
		const int exp[2] = {2, 7};
		EXPECT_TRUE(prefix_equals(a, 2, exp, 2));
	}
	{
		MoveOnly a[2];
		const int in[2] = {7, 2};
		fill_mo(a, 2, in);
		cxx14::inplace_merge(a, a + 1, a + 2);
		const int exp[2] = {2, 7};
		EXPECT_TRUE(prefix_equals(a, 2, exp, 2));
	}
}

TEST(AlgorithmMoveOnly, InplaceMergeDuplicates)
{
	const int in[8] = {1, 2, 2, 4, 2, 2, 3, 5};
	MoveOnly a[8];
	fill_mo(a, 8, in);
	cxx14::inplace_merge(a, a + 4, a + 8);
	int exp[8];
	for (int i = 0; i < 8; ++i)
		exp[i] = in[i];
	reference_stable_sort(exp, 8); // 两半各自有序时整体有序
	EXPECT_TRUE(prefix_equals(a, 8, exp, 8));
}

TEST(AlgorithmMoveOnly, InplaceMergeLargeTwoHalves)
{
	int exp[32];
	MoveOnly a[32];
	/* 左半 16 个偶数（升序），右半 16 个奇数（升序）→ 交错合并 */
	for (int i = 0; i < 16; ++i)
	{
		a[i].v = 2 * i;
		exp[i] = 2 * i;
	}
	for (int i = 0; i < 16; ++i)
	{
		a[16 + i].v = 2 * i + 1;
		exp[16 + i] = 2 * i + 1;
	}
	reference_stable_sort(exp, 32);
	cxx14::inplace_merge(a, a + 16, a + 32);
	EXPECT_TRUE(prefix_equals(a, 32, exp, 32));
}

/* ------------------------------------------------------------------------- */
/* remove / remove_if                                                        */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMoveOnly, RemoveMiddle)
{
	const int in[9] = {5, 3, 8, 1, 9, 2, 7, 4, 6};
	MoveOnly a[9];
	fill_mo(a, 9, in);
	MoveOnly *end = cxx14::remove(a, a + 9, MoveOnly(3));
	const int exp[8] = {5, 8, 1, 9, 2, 7, 4, 6};
	EXPECT_EQ(8, int(end - a));
	EXPECT_TRUE(prefix_equals(a, int(end - a), exp, 8));
}

TEST(AlgorithmMoveOnly, RemoveAll)
{
	MoveOnly a[5];
	const int in[5] = {3, 3, 3, 3, 3};
	fill_mo(a, 5, in);
	MoveOnly *end = cxx14::remove(a, a + 5, MoveOnly(3));
	EXPECT_EQ(a, end);
}

TEST(AlgorithmMoveOnly, RemoveNone)
{
	const int in[6] = {1, 2, 4, 5, 7, 8};
	MoveOnly a[6];
	fill_mo(a, 6, in);
	MoveOnly *end = cxx14::remove(a, a + 6, MoveOnly(9));
	EXPECT_EQ(a + 6, end);
	EXPECT_TRUE(prefix_equals(a, 6, in, 6));
}

TEST(AlgorithmMoveOnly, RemoveIfEven)
{
	const int in[9] = {5, 3, 8, 1, 9, 2, 7, 4, 6};
	MoveOnly a[9];
	fill_mo(a, 9, in);
	MoveOnly *end = cxx14::remove_if(a, a + 9, IsEvenMO());
	const int exp[5] = {5, 3, 1, 9, 7};
	EXPECT_EQ(5, int(end - a));
	EXPECT_TRUE(prefix_equals(a, 5, exp, 5));
}

TEST(AlgorithmMoveOnly, RemoveIfTail)
{
	const int in[5] = {1, 3, 5, 2, 4};
	MoveOnly a[5];
	fill_mo(a, 5, in);
	MoveOnly *end = cxx14::remove_if(a, a + 5, IsEvenMO());
	const int exp[3] = {1, 3, 5};
	EXPECT_EQ(3, int(end - a));
	EXPECT_TRUE(prefix_equals(a, 3, exp, 3));
}

/* ------------------------------------------------------------------------- */
/* unique                                                                    */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMoveOnly, UniqueAllDistinct) // 旧实现此处对 move-only 自移动搬空
{
	const int in[6] = {1, 2, 3, 4, 5, 6};
	MoveOnly a[6];
	fill_mo(a, 6, in);
	MoveOnly *end = cxx14::unique(a, a + 6);
	EXPECT_EQ(a + 6, end);
	EXPECT_TRUE(prefix_equals(a, 6, in, 6));
}

TEST(AlgorithmMoveOnly, UniqueLeadingGroup)
{
	const int in[9] = {1, 1, 1, 2, 3, 3, 4, 5, 5};
	MoveOnly a[9];
	fill_mo(a, 9, in);
	MoveOnly *end = cxx14::unique(a, a + 9);
	const int exp[5] = {1, 2, 3, 4, 5};
	EXPECT_EQ(5, int(end - a));
	EXPECT_TRUE(prefix_equals(a, 5, exp, 5));
}

TEST(AlgorithmMoveOnly, UniqueMultipleGroups)
{
	const int in[10] = {1, 2, 2, 3, 3, 3, 4, 5, 5, 6};
	MoveOnly a[10];
	fill_mo(a, 10, in);
	MoveOnly *end = cxx14::unique(a, a + 10);
	const int exp[6] = {1, 2, 3, 4, 5, 6};
	EXPECT_EQ(6, int(end - a));
	EXPECT_TRUE(prefix_equals(a, 6, exp, 6));
}

TEST(AlgorithmMoveOnly, UniqueWithPredicate)
{
	/* 相邻同奇偶视为重复：{2,4,1,3,5,6} → {2,1,6} */
	const int in[6] = {2, 4, 1, 3, 5, 6};
	MoveOnly a[6];
	fill_mo(a, 6, in);
	MoveOnly *end = cxx14::unique(a, a + 6, SameParityMO());
	const int exp[3] = {2, 1, 6};
	EXPECT_EQ(3, int(end - a));
	EXPECT_TRUE(prefix_equals(a, 3, exp, 3));
}

TEST(AlgorithmMoveOnly, UniqueEmptyAndSingle)
{
	MoveOnly empty[1];
	EXPECT_EQ(empty, cxx14::unique(empty, empty));
	empty[0].v = 7;
	EXPECT_EQ(empty + 1, cxx14::unique(empty, empty + 1));
}

/* ------------------------------------------------------------------------- */
/* stable_partition                                                          */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMoveOnly, StablePartitionMixed)
{
	const int in[9] = {5, 3, 8, 1, 9, 2, 7, 4, 6};
	MoveOnly a[9];
	fill_mo(a, 9, in);
	MoveOnly *split = cxx14::stable_partition(a, a + 9, IsEvenMO());
	/* 稳定：偶数按原序（8,2,4,6）在前，奇数按原序（5,3,1,9,7）在后 */
	const int exp[9] = {8, 2, 4, 6, 5, 3, 1, 9, 7};
	EXPECT_EQ(4, int(split - a));
	EXPECT_TRUE(prefix_equals(a, 9, exp, 9));
}

TEST(AlgorithmMoveOnly, StablePartitionAllTrue)
{
	const int in[5] = {2, 4, 6, 8, 10};
	MoveOnly a[5];
	fill_mo(a, 5, in);
	MoveOnly *split = cxx14::stable_partition(a, a + 5, IsEvenMO());
	EXPECT_EQ(a + 5, split);
	EXPECT_TRUE(prefix_equals(a, 5, in, 5));
}

TEST(AlgorithmMoveOnly, StablePartitionAllFalse)
{
	const int in[5] = {1, 3, 5, 7, 9};
	MoveOnly a[5];
	fill_mo(a, 5, in);
	MoveOnly *split = cxx14::stable_partition(a, a + 5, IsEvenMO());
	EXPECT_EQ(a, split);
	EXPECT_TRUE(prefix_equals(a, 5, in, 5));
}

TEST(AlgorithmMoveOnly, StablePartitionSingle)
{
	MoveOnly a[1];
	a[0].v = 2;
	EXPECT_EQ(a + 1, cxx14::stable_partition(a, a + 1, IsEvenMO()));
	a[0].v = 1;
	EXPECT_EQ(a, cxx14::stable_partition(a, a + 1, IsEvenMO()));
}

TEST(AlgorithmMoveOnly, StablePartitionDuplicatesMedium)
{
	/* 17 个元素、多组重复：走“整段缓冲区搬移 + rotate”主路径 */
	int in[17];
	for (int i = 0; i < 17; ++i)
		in[i] = (i * 5 + 3) % 7;
	MoveOnly a[17];
	fill_mo(a, 17, in);
	MoveOnly *split = cxx14::stable_partition(a, a + 17, IsEvenMO());
	/* 参考：稳定划分（偶数原序在前、奇数原序在后） */
	int exp[17];
	int n_true = 0;
	for (int i = 0; i < 17; ++i)
		if (in[i] % 2 == 0)
			exp[n_true++] = in[i];
	int n_false = n_true;
	for (int i = 0; i < 17; ++i)
		if (in[i] % 2 != 0)
			exp[n_false++] = in[i];
	EXPECT_EQ(17, n_false);
	EXPECT_EQ(n_true, int(split - a));
	EXPECT_TRUE(prefix_equals(a, 17, exp, 17));
}

/* ------------------------------------------------------------------------- */
/* 拷贝-only 对照：move 感知改造不得改变既有 copyable 语义                     */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmMoveOnly, CopyOnlyRemoveUniquePartition)
{
	{
		const int in[6] = {1, 2, 1, 3, 1, 4};
		CopyOnly a[6];
		fill_copy(a, 6, in);
		CopyOnly *end = cxx14::remove(a, a + 6, CopyOnly(1));
		const int exp[3] = {2, 3, 4};
		EXPECT_EQ(3, int(end - a));
		for (int i = 0; i < 3; ++i)
			EXPECT_EQ(exp[i], a[i].v);
	}
	{
		const int in[6] = {1, 1, 2, 2, 3, 3};
		CopyOnly a[6];
		fill_copy(a, 6, in);
		CopyOnly *end = cxx14::unique(a, a + 6);
		const int exp[3] = {1, 2, 3};
		EXPECT_EQ(3, int(end - a));
		for (int i = 0; i < 3; ++i)
			EXPECT_EQ(exp[i], a[i].v);
	}
	{
		const int in[6] = {1, 2, 3, 4, 5, 6};
		CopyOnly a[6];
		fill_copy(a, 6, in);
		CopyOnly *split = cxx14::stable_partition(a, a + 6, IsEvenCopy());
		const int exp[6] = {2, 4, 6, 1, 3, 5};
		EXPECT_EQ(3, int(split - a));
		for (int i = 0; i < 6; ++i)
			EXPECT_EQ(exp[i], a[i].v);
	}
}

} // namespace
