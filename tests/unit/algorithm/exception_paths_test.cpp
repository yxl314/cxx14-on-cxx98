/* ===========================================================================
 * algorithm 异常路径测试：谓词/比较器/元素拷贝构造抛异常时必须「异常透明」
 * （不吞异常、不崩溃；标准允许谓词抛异常，算法只保证基本保证）。
 *
 * 这些用例同时把实现里的异常边（gcov throw-edge 分支）变成可执行覆盖：
 *   - 比较器/谓词在排序、搜索、划分、删除、极值、排列算法中的抛出点；
 *   - 元素拷贝构造在稳定排序临时缓冲区/插入排序中的抛出点。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <stdexcept>

namespace
{

/* ---- 元素类型：拷贝构造按预算抛 bad_alloc ---- */
int g_copy_budget = 0;
int g_copy_limit = -1;
bool g_copy_throw_enabled = false;

struct ThrowCopy
{
	int v;
	ThrowCopy() : v(0) {}
	explicit ThrowCopy(int __x) : v(__x) {}
	ThrowCopy(const ThrowCopy &__o) : v(__o.v)
	{
		if (g_copy_throw_enabled && g_copy_budget-- <= g_copy_limit)
			throw std::bad_alloc();
	}
	ThrowCopy &operator=(const ThrowCopy &__o)
	{
		v = __o.v;
		return *this;
	}
	bool operator<(const ThrowCopy &__o) const { return v < __o.v; }
};

/* ---- 比较器：第 limit+1 次调用抛 runtime_error ---- */
struct ThrowLess
{
	int *calls;
	int limit;
	ThrowLess(int *__c, int __limit) : calls(__c), limit(__limit) {}
	bool operator()(int __a, int __b) const
	{
		if (limit >= 0 && ++(*calls) > limit)
			throw std::runtime_error("boom");
		return __a < __b;
	}
};

/* ---- 谓词：第 limit+1 次调用抛 runtime_error ---- */
struct ThrowPred
{
	int *calls;
	int limit;
	ThrowPred(int *__c, int __limit) : calls(__c), limit(__limit) {}
	bool operator()(int) const
	{
		if (++(*calls) > limit)
			throw std::runtime_error("boom");
		return true;
	}
};

/* ---- 二元谓词：第 limit+1 次调用抛 ---- */
struct ThrowBinaryPred
{
	int *calls;
	int limit;
	ThrowBinaryPred(int *__c, int __limit) : calls(__c), limit(__limit) {}
	bool operator()(int __a, int __b) const
	{
		if (++(*calls) > limit)
			throw std::runtime_error("boom");
		return __a == __b;
	}
};

/* 在 try/catch 中执行 run()，返回是否捕获到 runtime_error */
struct Runner
{
	bool reraised;
	Runner() : reraised(false) {}
};

#define ALG_EXPECT_THROWS_RUNTIME(stmt)                                        \
	do                                                                     \
	{                                                                      \
		bool __threw = false;                                          \
		try                                                            \
		{                                                              \
			stmt;                                                  \
		}                                                              \
		catch (const std::runtime_error &)                             \
		{                                                              \
			__threw = true;                                        \
		}                                                              \
		EXPECT_TRUE(__threw);                                          \
	} while (0)

} // namespace

TEST(AlgorithmException, ComparePredicateThrowPropagates)
{
	int a[10] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 0};

	/* 排序族：比较器抛出必须传播 */
	{
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(cxx14::sort(a, a + 10, ThrowLess(&calls, 3)));
		EXPECT_TRUE(calls >= 4);
	}
	{
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::stable_sort(a, a + 10, ThrowLess(&calls, 2)));
	}
	{
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::partial_sort(a, a + 5, a + 10, ThrowLess(&calls, 2)));
	}
	{
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::nth_element(a, a + 5, a + 10, ThrowLess(&calls, 2)));
	}
	{
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::make_heap(a, a + 10, ThrowLess(&calls, 2)));
	}
	{
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::minmax_element(a, a + 10, ThrowLess(&calls, 1)));
	}
	/* 排列生成：长后缀扫描中的 comp 抛 */
	{
		int p[5] = {1, 5, 4, 3, 2};
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::next_permutation(p, p + 5, ThrowLess(&calls, 1)));
	}
	{
		int p[5] = {5, 1, 2, 3, 4};
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::prev_permutation(p, p + 5, ThrowLess(&calls, 1)));
	}

	/* 搜索族：谓词抛出必须传播（内层循环/4 迭代器谓词版） */
	{
		int hay[6] = {0, 0, 1, 2, 3, 4};
		int ne[3] = {1, 2, 3};
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::search(hay, hay + 6, ne, ne + 3, ThrowBinaryPred(&calls, 2)));
	}
	{
		int x[4] = {1, 2, 3, 4};
		int y[4] = {1, 2, 3, 4};
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::mismatch(x, x + 4, y, y + 4, ThrowBinaryPred(&calls, 2)));
		calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::equal(x, x + 4, y, y + 4, ThrowBinaryPred(&calls, 2)));
		calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::is_permutation(x, x + 4, y, y + 4, ThrowBinaryPred(&calls, 2)));
	}
	{
		int calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(cxx14::find_if(a, a + 10, ThrowPred(&calls, 0)));
		calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::partition(a, a + 10, ThrowPred(&calls, 2)));
		calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::remove_if(a, a + 10, ThrowPred(&calls, 2)));
		calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::stable_partition(a, a + 10, ThrowPred(&calls, 2)));
		calls = 0;
		ALG_EXPECT_THROWS_RUNTIME(
		    cxx14::partition_point(a, a + 10, ThrowPred(&calls, 1)));
	}
}

TEST(AlgorithmException, ElementCopyThrowPropagates)
{
	static ThrowCopy a[40];
	for (int i = 0; i < 40; ++i)
		a[i].v = (i * 13) % 40;

	/* sort 的插入排序路径：拷贝构造抛 bad_alloc 必须传播 */
	g_copy_limit = 2;
	g_copy_budget = 2;
	g_copy_throw_enabled = true;
	{
		bool threw = false;
		try
		{
			cxx14::sort(a, a + 40);
		}
		catch (const std::bad_alloc &)
		{
			threw = true;
		}
		g_copy_throw_enabled = false;
		EXPECT_TRUE(threw);
	}

	/* stable_sort 的 _Temporary_buffer 构造路径 */
	for (int i = 0; i < 40; ++i)
		a[i].v = (i * 13) % 40;
	g_copy_limit = 1;
	g_copy_budget = 1;
	g_copy_throw_enabled = true;
	{
		bool threw = false;
		try
		{
			cxx14::stable_sort(a, a + 40);
		}
		catch (const std::bad_alloc &)
		{
			threw = true;
		}
		g_copy_throw_enabled = false;
		EXPECT_TRUE(threw);
	}
}
