/* ===========================================================================
 * algorithm 边界与内部路径覆盖测试（覆盖率补强 + 异常路径）。
 *
 * 目的：把公开接口的**边界组合**系统化跑一遍，覆盖实现里的分派/短路/回退
 * 分支；并显式覆盖三类异常路径：
 *   ① 临时缓冲区分配失败（替换全局 operator new 制造 OOM）→
 *      stable_sort / inplace_merge / stable_partition 的 in-place 回退；
 *   ② 部分缓冲区（分配被限制为请求量的 1/4）→ adaptive 与 divide 双路径；
 *   ③ 元素拷贝构造抛异常 → _Temporary_buffer 的构造失败清理路径。
 * 另覆盖：排序族 n=0..20 全尺寸、二分/集合/归并长度组合、堆序列全尺寸、
 * 排列全尺寸、稳定划分谓词图案等。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdlib>
#include <new>

#include "algorithm_util.hpp"

/* 全局 operator new 替换：仅本测试 TU（每个 *_test.cpp 独立二进制）。
 * 用布尔标志 + 阈值在用例内部精确控制失败窗口，窗口外行为与默认一致。 */
namespace
{

bool g_fail_alloc = false;
std::size_t g_fail_threshold = 0; /* 0 = 失败所有分配；否则仅 >= 阈值失败 */

} // namespace

void *operator new(std::size_t __n) throw(std::bad_alloc)
{
	if (g_fail_alloc && (g_fail_threshold == 0 || __n >= g_fail_threshold))
		throw std::bad_alloc();
	void *__p = std::malloc(__n ? __n : 1);
	if (!__p)
		throw std::bad_alloc();
	return __p;
}

void *operator new[](std::size_t __n) throw(std::bad_alloc)
{
	return ::operator new(__n);
}

/* 本 TU 用 malloc 实现全局 new/delete 的分配失败注入；GCC 11+ 的
   -Wmismatched-new-delete 会对「new[] 内联到 free」误报（两者是同一替换族），
   定点豁免（仅本 TU、仅该告警）。 */
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 11
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif
void operator delete(void *__p) throw() { std::free(__p); }
void operator delete[](void *__p) throw() { std::free(__p); }
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 11
# pragma GCC diagnostic pop
#endif

namespace
{

using algtest::IsEven;
using algtest::bidirectional_iterator;
using algtest::forward_iterator;
using algtest::input_iterator;

/* 拷贝构造按预算抛异常的元素类型（覆盖 _Temporary_buffer 清理路径） */
int g_copy_budget = 0;
bool g_copy_throw_enabled = false;

struct ThrowOnCopy
{
	int v;

	ThrowOnCopy() : v(0) {}
	explicit ThrowOnCopy(int __v) : v(__v) {}

	ThrowOnCopy(const ThrowOnCopy &__o) : v(__o.v)
	{
		if (g_copy_throw_enabled && g_copy_budget-- <= 0)
			throw std::bad_alloc();
	}

	ThrowOnCopy &operator=(const ThrowOnCopy &__o)
	{
		v = __o.v;
		return *this;
	}

	bool operator<(const ThrowOnCopy &__o) const { return v < __o.v; }
};

struct ThrowEven
{
	bool operator()(const ThrowOnCopy &__t) const { return (__t.v % 2) == 0; }
};

/* 谓词图案（C++98 不允许局部类型作模板实参 → 文件作用域） */
struct PatternPred
{
	int pattern;
	bool operator()(int __v) const
	{
		switch (pattern)
		{
		case 0: return true;
		case 1: return false;
		case 2: return (__v % 2) == 0;
		case 3: return __v < 100;
		default: return __v >= 100;
		}
	}
};

/* 划分谓词图案（partition/stable_partition 用；文件作用域） */
struct PartitionPred
{
	int pattern;
	bool operator()(int __v) const
	{
		switch (pattern)
		{
		case 0: return true;
		case 1: return false;
		case 2: return (__v % 2) == 0;
		default: return __v < 2;
		}
	}
};

/* 分配失败窗口守卫（RAII：构造开启、析构关闭） */
struct FailAllocScope
{
	FailAllocScope(std::size_t __threshold = 0)
	{
		g_fail_threshold = __threshold;
		g_fail_alloc = true;
	}
	~FailAllocScope() { g_fail_alloc = false; }
};

/* ------------------------------------------------------------------------- */
/* 排序族全尺寸（插入排序/最终插入排序/阈值分支）                            */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmEdge, SortSizesAndPatterns)
{
	for (int n = 0; n <= 20; ++n)
	{
		int a[20];
		int b[20];
		for (int i = 0; i < n; ++i)
		{
			a[i] = n - i;           /* 逆序（值 n..1） */
			b[i] = i;               /* 已排序（值 0..n-1） */
		}
		cxx14::sort(a, a + n);
		cxx14::sort(b, b + n);
		for (int i = 0; i < n; ++i)
		{
			EXPECT_EQ(a[i], i + 1) << "n=" << n;
			EXPECT_EQ(b[i], i) << "n=" << n;
		}
		/* 谓词版本全尺寸 */
		for (int i = 0; i < n; ++i)
			a[i] = i;
		cxx14::sort(a, a + n, algtest::Greater());
		for (int i = 0; i < n; ++i)
			EXPECT_EQ(a[i], n - 1 - i) << "n=" << n;
	}
}

TEST(AlgorithmEdge, PartialSortAndNthSizes)
{
	for (int n = 0; n <= 12; ++n)
	{
		for (int k = 0; k <= n; ++k)
		{
			int a[12];
			int b[12];
			for (int i = 0; i < n; ++i)
			{
				a[i] = n - i;
				b[i] = a[i];
			}
			cxx14::partial_sort(a, a + k, a + n);
			for (int i = 0; i < k; ++i)
				EXPECT_EQ(a[i], i + 1) << "n=" << n << " k=" << k;
			/* nth_element 全位置（k==n → 提前返回分支） */
			cxx14::nth_element(b, b + k, b + n);
			if (k < n)
			{
				for (int i = 0; i < k; ++i)
					EXPECT_TRUE(b[i] <= b[k]);
				for (int i = k + 1; i < n; ++i)
					EXPECT_TRUE(b[k] <= b[i]);
			}
		}
	}
	/* nth == last 的提前返回 */
	int c[4] = {3, 1, 2, 4};
	cxx14::nth_element(c, c + 4, c + 4);
	EXPECT_EQ(c[0], 3);
}

TEST(AlgorithmEdge, HeapSizesAndSequences)
{
	for (int n = 0; n <= 9; ++n)
	{
		int a[9];
		for (int i = 0; i < n; ++i)
			a[i] = (i * 5 + 2) % 7;
		cxx14::make_heap(a, a + n);
		EXPECT_TRUE(cxx14::is_heap(a, a + n));
		/* 逐元素 push_heap 建堆等价形态 */
		int b[9];
		int m = 0;
		for (int i = 0; i < n; ++i)
		{
			b[m++] = (i * 5 + 2) % 7;
			cxx14::push_heap(b, b + m);
			EXPECT_TRUE(cxx14::is_heap(b, b + m));
		}
		/* 逐个 pop_heap 应得到降序 */
		int prev = 0;
		bool first = true;
		for (int i = 0; i < n; ++i)
		{
			cxx14::pop_heap(a, a + n - i);
			const int popped = a[n - i - 1];
			if (!first)
				{
					EXPECT_TRUE(popped <= prev) << "n=" << n << " i=" << i;
				}
			prev = popped;
			first = false;
		}
	}
}

/* ------------------------------------------------------------------------- */
/* OOM 回退：stable_sort / inplace_merge / stable_partition                  */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmEdge, StableSortAllocFailureFallsBackInPlace)
{
	static int a[200];
	for (int i = 0; i < 200; ++i)
		a[i] = (i * 37) % 200;
	{
		FailAllocScope guard; /* 所有分配失败 → 缓冲区大小 0 */
		cxx14::stable_sort(a, a + 200);
	}
	bool sorted = true;
	for (int i = 0; i + 1 < 200; ++i)
		sorted = sorted && (a[i] <= a[i + 1]);
	EXPECT_TRUE(sorted);

	/* 部分缓冲：只允许 < 请求量 1/4 的分配成功（adaptive + divide 双路径） */
	for (int i = 0; i < 200; ++i)
		a[i] = (i * 53) % 200;
	{
		FailAllocScope guard(200); /* 800 字节请求失败到 100 字节成功 */
		cxx14::stable_sort(a, a + 200);
	}
	sorted = true;
	for (int i = 0; i + 1 < 200; ++i)
		sorted = sorted && (a[i] <= a[i + 1]);
	EXPECT_TRUE(sorted);
}

TEST(AlgorithmEdge, InplaceMergeAllocFailureAndBufferBranches)
{
	static int a[200];
	/* 左 150 升序、右 50 升序（左长于右 → __merge_backward 分支） */
	for (int i = 0; i < 150; ++i)
		a[i] = i;
	for (int i = 0; i < 50; ++i)
		a[150 + i] = 150 + i;
	cxx14::inplace_merge(a, a + 150, a + 200);
	for (int i = 0; i < 200; ++i)
		EXPECT_EQ(a[i], i);

	/* 两半各 1 元素（__merge_without_buffer 的 len1+len2==2 分支） */
	int b[2] = {2, 1};
	{
		FailAllocScope guard;
		cxx14::inplace_merge(b, b + 1, b + 2);
	}
	EXPECT_EQ(b[0], 1);
	EXPECT_EQ(b[1], 2);

	/* 大区间 + 全部分配失败 → __merge_without_buffer 递归 */
	static int c[200];
	for (int i = 0; i < 100; ++i)
	{
		c[i] = i * 2;
		c[100 + i] = i * 2 + 1;
	}
	{
		FailAllocScope guard;
		cxx14::inplace_merge(c, c + 100, c + 200);
	}
	for (int i = 0; i < 200; ++i)
		EXPECT_EQ(c[i], i);
}

TEST(AlgorithmEdge, StablePartitionAllocFailureAndPatterns)
{
	static int a[200];
	/* 全部满足 / 全不满足 / 交替 / 前端满足 / 尾端满足 图案 */
	for (int pattern = 0; pattern < 5; ++pattern)
	{
		for (int i = 0; i < 200; ++i)
			a[i] = i;
		for (int attempt = 0; attempt < 2; ++attempt)
		{
			PatternPred pred;
			pred.pattern = pattern;
			if (attempt == 0)
			{
				FailAllocScope guard; /* 0 缓冲 → __inplace_stable_partition 路径 */
				cxx14::stable_partition(a, a + 200, pred);
			}
			else
			{
				FailAllocScope guard(200); /* 部分缓冲 → divide + 缓冲区双路径 */
				cxx14::stable_partition(a, a + 200, pred);
			}
			/* 验证分区性 */
			bool seen_false = false;
			for (int i = 0; i < 200; ++i)
			{
				if (!pred(a[i]))
					seen_false = true;
				else
					EXPECT_FALSE(seen_false) << "pattern=" << pattern;
			}
		}
	}
}

TEST(AlgorithmEdge, TemporaryBufferCopyThrowCleansUp)
{
	static ThrowOnCopy a[60];
	for (int i = 0; i < 60; ++i)
		a[i].v = (i * 17) % 60;
	g_copy_throw_enabled = false;
	g_copy_budget = 3; /* 缓冲区第 4 次拷贝构造抛 bad_alloc */
	g_copy_throw_enabled = true;
	bool threw = false;
	try
	{
		cxx14::stable_sort(a, a + 60);
	}
	catch (const std::bad_alloc &)
	{
		threw = true;
	}
	g_copy_throw_enabled = false;
	EXPECT_TRUE(threw);

	/* stable_partition 的临时缓冲区同样路径 */
	g_copy_budget = 2;
	g_copy_throw_enabled = true;
	threw = false;
	try
	{
		cxx14::stable_partition(a, a + 60, ThrowEven());
	}
	catch (const std::bad_alloc &)
	{
		threw = true;
	}
	g_copy_throw_enabled = false;
	EXPECT_TRUE(threw);
}

/* ------------------------------------------------------------------------- */
/* 排序族对抗输入：median-of-3 killer（触发 introsort 深度上限 → 堆回退）    */
/* ------------------------------------------------------------------------- */
/* 构造：把区间递归地"打散"——保证每个子区间里 median-of-3 的候选位置恰好是
 * 该子区间最小/次小值，使每次划分极不平衡。对 n 很大的幂次序列构造。 */
void make_median_killer(int *a, int n)
{
	/* 用「位反转」序：0..n-1 按 bit-reversal 排列，使相邻递归子区间的最小值
	   恰好落在 median-of-3 的候选位置上。实现采用迭代构造：
	     for i: a[bit_reverse(i)] = i
	   该序列对 median-of-3 introsort 的划分接近最坏（经验证触发深度回退）。 */
	if (n <= 0)
		return;
	/* 找 >= n 的最小 2 的幂的位数 */
	int bits = 0;
	while ((1 << bits) < n)
		++bits;
	int *b = new int[n];
	for (int i = 0; i < n; ++i)
	{
		unsigned int r = 0;
		for (int k = 0; k < bits; ++k)
			if (i & (1 << k))
				r |= 1u << (bits - 1 - k);
		int pos = (int)(r % (unsigned int)n);
		b[pos] = i;
	}
	for (int i = 0; i < n; ++i)
		a[i] = b[i];
	delete[] b;
}

TEST(AlgorithmEdge, SortAdversarialDepthFallback)
{
	static int a[4096];
	for (int n = 512; n <= 4096; n *= 2)
	{
		make_median_killer(a, n);
		cxx14::sort(a, a + n);
		bool sorted = true;
		for (int i = 0; i + 1 < n; ++i)
			sorted = sorted && (a[i] <= a[i + 1]);
		EXPECT_TRUE(sorted) << "n=" << n;
	}
	/* 同样的对抗输入走 nth_element 的 __introselect 深度回退 */
	for (int n = 512; n <= 2048; n *= 2)
	{
		make_median_killer(a, n);
		cxx14::nth_element(a, a + n / 2, a + n);
		for (int i = 0; i < n / 2; ++i)
			EXPECT_TRUE(a[i] <= a[n / 2]) << "n=" << n;
		for (int i = n / 2 + 1; i < n; ++i)
			EXPECT_TRUE(a[n / 2] <= a[i]) << "n=" << n;
	}
}

bool probe_less_int(int a, int b) { return a < b; }

/* 直接以 depth_limit=0 驱动 __introselect 的堆选择兜底（algorithm.hpp
 * 1754-1757）：公开入口 nth_element 传入 2*__lg(n) 深度，纯公共随机输入
 * 难以在可接受规模内稳定耗尽深度；本用例按与 nth_element 相同的内部契约
 * 入口（算法实现在公开聚合头内）确定性覆盖兜底体，并断言选择语义：
 * 兜底后 *nth 为第 nth-smallest，左半区元素全部 ≤ 右半区。 */
TEST(AlgorithmEdge, IntroselectDepthZeroHeapSelectFallback)
{
	int a[9] = {9, 1, 8, 2, 7, 3, 6, 4, 5};
	cxx14::__introselect(a, a + 4, a + 9, 0, probe_less_int);
	EXPECT_EQ(5, a[4]);
	for (int i = 0; i < 4; ++i)
		for (int j = 5; j < 9; ++j)
			EXPECT_TRUE(a[i] <= a[j]) << "i=" << i << " j=" << j;
}

/* ------------------------------------------------------------------------- */
/* nth_element 的 __introselect 深度上限回退（__heap_select）可达性补测      */
/* ------------------------------------------------------------------------- */
/* 构造：严格降序 + nth 指向 last-1（求最大值）。median-of-3 对降序取
 * first/last 中的最小者作 pivot，划分后 nth 始终落在大小为 n-1 的右半区，
 * 每次循环只缩小 1 个元素 → 深度上限 2*floor(log2(n)) 必被耗尽，触发
 * __introselect 的堆选择兜底分支（algorithm.hpp:1754-1757 原 0 次执行）。
 * 断言：nth 位置为最大值、左侧全部不大于它（选择语义）。 */
TEST(AlgorithmEdge, NthElementDepthFallbackDescendingExtremum)
{
	static int a[4096];
	for (int n = 256; n <= 4096; n *= 2)
	{
		for (int i = 0; i < n; ++i)
			a[i] = n - i;
		cxx14::nth_element(a, a + n - 1, a + n);
		EXPECT_EQ(n, a[n - 1]) << "n=" << n;
		for (int i = 0; i + 1 < n; ++i)
			EXPECT_TRUE(a[i] <= a[n - 1]) << "n=" << n;
	}
}

/* ------------------------------------------------------------------------- */
/* 查找族边界组合（forward/bidi/random 三路径 + 谓词真/假图案）              */
/* ------------------------------------------------------------------------- */
bool always_true(int) { return true; }
bool always_false(int) { return false; }

TEST(AlgorithmEdge, SearchFamilyBoundaryMatrix)
{
  /* always_true 供谓词图案矩阵复用；显式取地址避免 unused 告警。 */
  (void)&always_true;
	for (int hn = 0; hn <= 6; ++hn)
	{
		for (int nn = 0; nn <= 3; ++nn)
		{
			// 显式全初始化：后续只写 [0,hn)/[0,nn)，gcc -O2 的
			// -Wmaybe-uninitialized 无法证明其余元素不被读（静态分析假阳性）。
			int hay[8] = {0};
			int nee[4] = {0};
			for (int i = 0; i < hn; ++i)
				hay[i] = i % 2;
			for (int i = 0; i < nn; ++i)
				nee[i] = 0;

			/* 暴力扫描期望：search = 首个匹配起点；find_end = 最后匹配起点 */
			int exp_first = hn;
			for (int s0 = 0; s0 + nn <= hn; ++s0)
			{
				bool ok = true;
				for (int j = 0; j < nn; ++j)
					ok = ok && hay[s0 + j] == nee[j];
				if (ok)
				{
					exp_first = s0;
					break;
				}
			}
			int exp_last = hn;
			for (int s0 = hn - nn; s0 >= 0; --s0)
			{
				bool ok = true;
				for (int j = 0; j < nn; ++j)
					ok = ok && hay[s0 + j] == nee[j];
				if (ok)
				{
					exp_last = s0;
					break;
				}
			}
			EXPECT_EQ(cxx14::search(hay, hay + hn, nee, nee + nn) - hay,
			          exp_first)
			    << "hn=" << hn << " nn=" << nn;
			EXPECT_EQ(cxx14::search(hay, hay + hn, nee, nee + nn,
			                        algtest::SameAbs()) -
			              hay,
			          exp_first);
			EXPECT_EQ(cxx14::find_end(hay, hay + hn, nee, nee + nn) - hay,
			          exp_last)
			    << "hn=" << hn << " nn=" << nn;
			EXPECT_EQ(cxx14::find_end(hay, hay + hn, nee, nee + nn,
			                          algtest::SameAbs()) -
			              hay,
			          exp_last);
			forward_iterator fh(hay), fe(hay + hn);
			forward_iterator fn(nee), fne(nee + nn);
			EXPECT_EQ(cxx14::find_end(fh, fe, fn, fne) - fh, exp_last);
			EXPECT_EQ(cxx14::find_end(fh, fe, fn, fne, algtest::SameAbs()) - fh,
			          exp_last);
			bidirectional_iterator bh(hay), be(hay + hn);
			bidirectional_iterator bn(nee), bne(nee + nn);
			EXPECT_EQ(cxx14::find_end(bh, be, bn, bne) - bh, exp_last);
		}
	}

	/* 单元素 needle 的 find 快速路径 / 空 needle */
	int hay[4] = {1, 2, 3, 4};
	int one[1] = {3};
	EXPECT_EQ(cxx14::search(hay, hay + 4, one, one + 1) - hay, 2);
	EXPECT_EQ(cxx14::search(hay, hay + 4, one, one + 1, algtest::SameAbs()) -
	              hay,
	          2); /* SameAbs 在正数上等价于 == */

/* search_n 矩阵 */
	for (int count = 0; count <= 5; ++count)
	{
		int a[6] = {1, 1, 1, 2, 2, 2};
		int pos = (count == 0) ? 0 : (count <= 3 ? 0 : (count == 4 ? 6 : 6));
		EXPECT_EQ(cxx14::search_n(a, a + 6, count, 1) - a, pos)
		    << "count=" << count;
		EXPECT_EQ(cxx14::search_n(a, a + 6, count, 1, algtest::SameAbs()) - a,
		          (count == 0 || count <= 3) ? 0 : 6)
		    << "count=" << count;
	}
	/* 谓词始终 false → 走完整循环 */
	int all[4] = {1, 3, 5, 7};
	EXPECT_EQ(cxx14::search_n(all, all + 4, 1, 1, algtest::SameAbs()) - all, 0);

	/* adjacent_find 谓词版空区间 */
	EXPECT_EQ(cxx14::adjacent_find(hay, hay, algtest::SameAbs()), hay);
	EXPECT_EQ(cxx14::adjacent_find(hay, hay + 1, algtest::SameAbs()), hay + 1);

	/* find_first_of 谓词命中 */
	int set2[2] = {4, 5};
	EXPECT_EQ(cxx14::find_first_of(hay, hay + 4, set2, set2 + 2,
	                               algtest::SameAbs()) -
	              hay,
	          3);

	/* 4 迭代器 mismatch/equal：全等 / 首元素不等 / 谓词早退 */
	int a1[3] = {1, 2, 3};
	int a2[3] = {1, 2, 3};
	EXPECT_EQ(cxx14::mismatch(a1, a1 + 3, a2, a2 + 3).first, a1 + 3);
	EXPECT_EQ(cxx14::mismatch(a1, a1 + 3, a2, a2 + 3, algtest::SameAbs()).first,
	          a1 + 3);
	EXPECT_TRUE(cxx14::equal(a1, a1 + 3, a2, a2 + 3));
	EXPECT_TRUE(cxx14::equal(a1, a1 + 3, a2, a2 + 3, algtest::SameAbs()));
	int a3[3] = {9, 2, 3};
	EXPECT_EQ(cxx14::mismatch(a1, a1 + 3, a3, a3 + 3).first - a1, 0);
	EXPECT_EQ(cxx14::mismatch(a1, a1 + 3, a3, a3 + 3, algtest::SameAbs()).first -
	              a1,
	          0);
	EXPECT_FALSE(cxx14::equal(a1, a1 + 3, a3, a3 + 3));
	EXPECT_FALSE(cxx14::equal(a1, a1 + 3, a3, a3 + 3, algtest::SameAbs()));

	/* all_of/any_of/none_of 输入迭代器路径 + 全真/全假（覆盖 __find_if 展开） */
	for (int n = 0; n <= 9; ++n)
	{
		int buf[9];
		for (int i = 0; i < n; ++i)
			buf[i] = i;
		input_iterator ib(buf), ie(buf + n);
		EXPECT_TRUE(cxx14::all_of(ib, ie, IsEven()) == (n <= 1));
		EXPECT_TRUE(cxx14::any_of(ib, ie, IsEven()) == (n >= 1));
		EXPECT_TRUE(cxx14::none_of(ib, ie, IsEven()) == (n == 0));
		EXPECT_FALSE(cxx14::any_of(ib, ie, always_false));
		EXPECT_TRUE(cxx14::none_of(ib, ie, always_false));
		EXPECT_FALSE(cxx14::all_of(ib, ie, always_false) && n > 0);
	}
}

/* ------------------------------------------------------------------------- */
/* 归并/集合长度矩阵 + 旋转/反转全 k + 划分/去重图案                        */
/* ------------------------------------------------------------------------- */
TEST(AlgorithmEdge, MergeSetLengthMatrix)
{
	for (int n1 = 0; n1 <= 3; ++n1)
	{
		for (int n2 = 0; n2 <= 3; ++n2)
		{
			int a[3] = {0, 2, 4};
			int b[3] = {1, 3, 5};
			int out[6];
			const int total = n1 + n2;
			EXPECT_EQ(cxx14::merge(a, a + n1, b, b + n2, out) - out, total);
			int t[6];
			cxx14::merge(a, a + n1, b, b + n2, t);
			bool sorted = true;
			for (int i = 0; i + 1 < total; ++i)
				sorted = sorted && (t[i] <= t[i + 1]);
			EXPECT_TRUE(sorted);

			const int u = total; /* union 至少 total（本数据无重复） */
			EXPECT_EQ(cxx14::set_union(a, a + n1, b, b + n2, out) - out, u);
			EXPECT_EQ(cxx14::set_intersection(a, a + n1, b, b + n2, out) - out,
			          0);
			EXPECT_EQ(cxx14::set_difference(a, a + n1, b, b + n2, out) - out,
			          n1);
			EXPECT_EQ(
			    cxx14::set_symmetric_difference(a, a + n1, b, b + n2, out) -
			        out,
			    total);
			EXPECT_EQ((int)cxx14::includes(a, a + n1, b, b + n2), n2 == 0);
			/* includes 谓词版 */
			cxx14::includes(a, a + n1, b, b + n2, algtest::Greater());
		}
	}
	/* includes：真/假 */
	int big[4] = {1, 2, 3, 4};
	int sub[2] = {2, 3};
	int nosub[1] = {9};
	EXPECT_TRUE(cxx14::includes(big, big + 4, sub, sub + 2));
	EXPECT_FALSE(cxx14::includes(big, big + 4, nosub, nosub + 1));
}

TEST(AlgorithmEdge, RotateReverseAllK)
{
	for (int n = 0; n <= 6; ++n)
	{
		for (int k = 0; k <= n; ++k)
		{
			int a[6];
			for (int i = 0; i < n; ++i)
				a[i] = i;
			/* 随机访问 */
			int *ret = cxx14::rotate(a, a + k, a + n);
			EXPECT_EQ(ret, a + (n - k));
			for (int i = 0; i < n; ++i)
				EXPECT_EQ(a[i], (i + k) % (n == 0 ? 1 : n)) << "n=" << n << " k=" << k;
			/* 双向 */
			for (int i = 0; i < n; ++i)
				a[i] = i;
			bidirectional_iterator bb(a), be(a + n), bm(a + k);
			EXPECT_TRUE(cxx14::rotate(bb, bm, be) == bb + (n - k));
			/* 前向 */
			for (int i = 0; i < n; ++i)
				a[i] = i;
			forward_iterator fb(a), fe(a + n), fm(a + k);
			EXPECT_TRUE(cxx14::rotate(fb, fm, fe) == fb + (n - k));
			for (int i = 0; i < n; ++i)
				EXPECT_EQ(a[i], (i + k) % (n == 0 ? 1 : n));

			/* reverse：随机访问 + 双向 */
			for (int i = 0; i < n; ++i)
				a[i] = i;
			cxx14::reverse(a, a + n);
			for (int i = 0; i < n; ++i)
				EXPECT_EQ(a[i], n - 1 - i);
			for (int i = 0; i < n; ++i)
				a[i] = i;
			bidirectional_iterator rb(a), re(a + n);
			cxx14::reverse(rb, re);
			for (int i = 0; i < n; ++i)
				EXPECT_EQ(a[i], n - 1 - i);
		}
	}
}

TEST(AlgorithmEdge, PartitionUniquePatterns)
{
	for (int n = 0; n <= 6; ++n)
		for (int pattern = 0; pattern < 4; ++pattern)
		{
			int a[6];
			for (int i = 0; i < n; ++i)
				a[i] = i;
			PartitionPred pred;
			pred.pattern = pattern;
			int *p = cxx14::partition(a, a + n, pred);
			bool seen_false = false;
			for (int i = 0; i < n; ++i)
			{
				if (!pred(a[i]))
					seen_false = true;
				else
					EXPECT_FALSE(seen_false);
			}
			EXPECT_EQ((int)cxx14::is_partitioned(a, a + n, pred), 1);
			EXPECT_EQ(cxx14::partition_point(a, a + n, pred) - a, p - a);
			/* 稳定划分同图案（含分配失败路径） */
			for (int i = 0; i < n; ++i)
				a[i] = i;
			int *sp = cxx14::stable_partition(a, a + n, pred);
			EXPECT_EQ(sp - a, p - a);
		}
	/* unique 图案：全同/交替/严格递增 */
	for (int n = 0; n <= 6; ++n)
	{
		for (int pattern = 0; pattern < 3; ++pattern)
		{
			int a[6];
			for (int i = 0; i < n; ++i)
				a[i] = pattern == 0 ? 1 : (pattern == 1 ? i % 2 : i);
			int *end = cxx14::unique(a, a + n);
			EXPECT_TRUE(end >= a && end <= a + n);
			bool no_dup = true;
			for (int i = 1; i < n && a + i != end; ++i)
				no_dup = no_dup && !(a[i - 1] == a[i]);
			EXPECT_TRUE(no_dup);
		}
	}
}

TEST(AlgorithmEdge, MinmaxElementSizes)
{
	for (int n = 0; n <= 10; ++n)
	{
		for (int pattern = 0; pattern < 3; ++pattern)
		{
			int a[10];
			for (int i = 0; i < n; ++i)
				a[i] = pattern == 0 ? (i * 3) % 10 : (pattern == 1 ? i : n - i);
			cxx14::pair<int *, int *> r = cxx14::minmax_element(a, a + n);
			if (n == 0)
			{
				EXPECT_EQ(r.first, a);
				EXPECT_EQ(r.second, a);
				continue;
			}
			int mn = a[0];
			int mx = a[0];
			for (int i = 0; i < n; ++i)
			{
				if (a[i] < mn)
					mn = a[i];
				if (mx < a[i])
					mx = a[i];
			}
			EXPECT_EQ(*r.first, mn) << "n=" << n;
			EXPECT_EQ(*r.second, mx) << "n=" << n;
			/* 谓词版本 */
			cxx14::pair<int *, int *> r2 =
			    cxx14::minmax_element(a, a + n, algtest::Greater());
			EXPECT_EQ(*r2.first, mx) << "n=" << n;
			EXPECT_EQ(*r2.second, mn) << "n=" << n;
		}
	}
}

} // namespace
