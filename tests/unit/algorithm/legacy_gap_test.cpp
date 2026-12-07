/* ===========================================================================
 * legacy_gap_test.cpp —— 合并回归映射补齐的 5 条覆盖缺口（task-125）
 *
 * 来源：git 历史归档（merge-regression-mapping.md） 的 5 条 🔴 缺口（旧回归测试
 * `algorithm_fix_regression_test.cpp` 的 nodefault_* / hetero_* 语义在合并时
 * 随旧套件删除，新契约套件无等价断言）。本 TU 按 C++14 标准语义补齐：
 *   1) stable_sort / partial_sort 作用于**无默认构造**元素；
 *   2) stable_partition 作用于无默认构造元素（临时缓冲区路径）；
 *   3) inplace_merge 作用于无默认构造元素；
 *   4) 异构键 binary_search / lower_bound / upper_bound / equal_range
 *      （int 键查 double 区间；默认比较器即标准要求的异构比较）；
 *   5) 异构键 merge / set_union / set_intersection / set_difference /
 *      set_symmetric_difference / includes（int 区间 + double 区间）。
 *
 * 判据：g++ -std=c++14 下 std:: 同名算法均可编译且结果如断言（见
 * git 历史归档（coverage-gaps-merge.md）），本库 C++98 移植结果与之逐位一致。
 * =========================================================================== */
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

/* 无默认构造元素：仅显式 (key, seq) 构造；key 参与排序，seq 记录原始顺序
 * （用于验证稳定算法不破坏相等键的先后关系）。 */
struct NoDefault
{
  int key;
  int seq;

  explicit NoDefault(int __key, int __seq) : key(__key), seq(__seq) { }
  NoDefault(const NoDefault &__o) : key(__o.key), seq(__o.seq) { }
  NoDefault &operator=(const NoDefault &__o)
  {
    key = __o.key;
    seq = __o.seq;
    return *this;
  }
};

struct NoDefaultLess
{
  bool operator()(const NoDefault &__a, const NoDefault &__b) const
  { return __a.key < __b.key; }
};

struct EvenKey
{
  bool operator()(const NoDefault &__a) const { return (__a.key % 2) == 0; }
};

} // namespace

/* ---------------------------------------------------------------------------
 * 1) 无默认构造元素：stable_sort（稳定性）+ partial_sort
 * ------------------------------------------------------------------------- */
TEST(LegacyGap, NonDefaultStableSort)
{
  NoDefault __a[6] = {
    NoDefault(3, 0), NoDefault(1, 1), NoDefault(3, 2),
    NoDefault(2, 3), NoDefault(2, 4), NoDefault(1, 5)
  };
  cxx14::stable_sort(__a, __a + 6, NoDefaultLess());

  for (int __i = 1; __i < 6; ++__i)
    EXPECT_TRUE(!NoDefaultLess()(__a[__i], __a[__i - 1])) << "未有序 @" << __i;
  /* 稳定性：相等键保持原 seq 升序（3,3 与 2,2 与 1,1 三组） */
  for (int __i = 1; __i < 6; ++__i)
    if (__a[__i - 1].key == __a[__i].key)
      {
        EXPECT_LT(__a[__i - 1].seq, __a[__i].seq) << "稳定性被破坏 @" << __i;
      }

  /* partial_sort：前 3 个为最小 3 个且有序（无默认构造元素同样可用） */
  NoDefault __b[6] = {
    NoDefault(5, 0), NoDefault(1, 1), NoDefault(4, 2),
    NoDefault(2, 3), NoDefault(6, 4), NoDefault(3, 5)
  };
  cxx14::partial_sort(__b, __b + 3, __b + 6, NoDefaultLess());
  EXPECT_EQ(1, __b[0].key);
  EXPECT_EQ(2, __b[1].key);
  EXPECT_EQ(3, __b[2].key);
}

/* ---------------------------------------------------------------------------
 * 2) 无默认构造元素：stable_partition（返回划分点 + 相对顺序保持）
 * ------------------------------------------------------------------------- */
TEST(LegacyGap, NonDefaultStablePartition)
{
  NoDefault __a[6] = {
    NoDefault(1, 0), NoDefault(2, 1), NoDefault(3, 2),
    NoDefault(4, 3), NoDefault(5, 4), NoDefault(6, 5)
  };
  NoDefault *__p = cxx14::stable_partition(__a, __a + 6, EvenKey());
  EXPECT_EQ(3, static_cast<int>(__p - __a));

  const int __want[6] = { 2, 4, 6, 1, 3, 5 };
  for (int __i = 0; __i < 6; ++__i)
    EXPECT_EQ(__want[__i], __a[__i].key) << "稳定划分顺序 @" << __i;
  /* 每段内部保持原相对顺序（seq 升序） */
  for (int __i = 1; __i < 6; ++__i)
    if (__i != 3)
      {
        EXPECT_LT(__a[__i - 1].seq, __a[__i].seq) << "段内顺序 @" << __i;
      }
}

/* ---------------------------------------------------------------------------
 * 3) 无默认构造元素：inplace_merge（两有序半区合并 + 稳定）
 * ------------------------------------------------------------------------- */
TEST(LegacyGap, NonDefaultInplaceMerge)
{
  NoDefault __a[6] = {
    NoDefault(1, 0), NoDefault(3, 1), NoDefault(5, 2),
    NoDefault(2, 3), NoDefault(4, 4), NoDefault(6, 5)
  };
  cxx14::inplace_merge(__a, __a + 3, __a + 6, NoDefaultLess());

  const int __want[6] = { 1, 2, 3, 4, 5, 6 };
  for (int __i = 0; __i < 6; ++__i)
    EXPECT_EQ(__want[__i], __a[__i].key) << "inplace_merge 结果 @" << __i;

  /* 相等键的稳定合并（左半 seq < 右半 seq） */
  NoDefault __b[4] = {
    NoDefault(1, 0), NoDefault(2, 1), NoDefault(1, 2), NoDefault(2, 3)
  };
  cxx14::inplace_merge(__b, __b + 2, __b + 4, NoDefaultLess());
  EXPECT_EQ(0, __b[0].seq);
  EXPECT_EQ(2, __b[1].seq);
  EXPECT_EQ(1, __b[2].seq);
  EXPECT_EQ(3, __b[3].seq);
}

/* ---------------------------------------------------------------------------
 * 4) 异构键二分查找（double 区间 + int/double 键；默认比较器即异构比较）
 * ------------------------------------------------------------------------- */
TEST(LegacyGap, HeteroBinarySearch)
{
  double __v[5] = { 1.5, 2.5, 3.5, 4.5, 5.5 };

  /* int 键（不得截断成 double 同型比较：3 应落在 2.5 与 3.5 之间） */
  EXPECT_EQ(2, static_cast<int>(cxx14::lower_bound(__v, __v + 5, 3) - __v));
  EXPECT_EQ(2, static_cast<int>(cxx14::upper_bound(__v, __v + 5, 3) - __v));
  EXPECT_FALSE(cxx14::binary_search(__v, __v + 5, 3));

  /* double 键：命中 3.5 */
  EXPECT_EQ(2, static_cast<int>(cxx14::lower_bound(__v, __v + 5, 3.5) - __v));
  EXPECT_EQ(3, static_cast<int>(cxx14::upper_bound(__v, __v + 5, 3.5) - __v));
  EXPECT_TRUE(cxx14::binary_search(__v, __v + 5, 3.5));

  cxx14::pair<double *, double *> __er =
      cxx14::equal_range(__v, __v + 5, 3.5);
  EXPECT_EQ(2, static_cast<int>(__er.first - __v));
  EXPECT_EQ(3, static_cast<int>(__er.second - __v));

  /* 越界键 */
  EXPECT_FALSE(cxx14::binary_search(__v, __v + 5, 30));
  EXPECT_EQ(5, static_cast<int>(cxx14::lower_bound(__v, __v + 5, 30) - __v));
  EXPECT_EQ(0, static_cast<int>(cxx14::upper_bound(__v, __v + 5, 0.5) - __v));
}

/* ---------------------------------------------------------------------------
 * 5) 异构键 merge / set_union / set_intersection / set_difference /
 *    set_symmetric_difference / includes（int 区间 + double 区间）
 * ------------------------------------------------------------------------- */
TEST(LegacyGap, HeteroMergeAndSetOps)
{
  int __a[4] = { 1, 3, 5, 7 };
  double __b[4] = { 2.5, 3.5, 4.5, 6.5 };
  double output[8];

  double *__e = cxx14::merge(__a, __a + 4, __b, __b + 4, output);
  ASSERT_EQ(8, static_cast<int>(__e - output));
  const double __merged[8] = { 1.0, 2.5, 3.0, 3.5, 4.5, 5.0, 6.5, 7.0 };
  for (int __i = 0; __i < 8; ++__i)
    EXPECT_DOUBLE_EQ(__merged[__i], output[__i]) << "merge @" << __i;

  __e = cxx14::set_union(__a, __a + 4, __b, __b + 4, output);
  ASSERT_EQ(8, static_cast<int>(__e - output));
  for (int __i = 0; __i < 8; ++__i)
    EXPECT_DOUBLE_EQ(__merged[__i], output[__i]) << "set_union @" << __i;

  __e = cxx14::set_intersection(__b, __b + 4, __a, __a + 4, output);
  EXPECT_EQ(0, static_cast<int>(__e - output));

  __e = cxx14::set_intersection(__a, __a + 4, __b, __b + 4, output);
  EXPECT_EQ(0, static_cast<int>(__e - output));

  /* difference：a 中不在 b 的元素（int 区间视角 4 个） */
  __e = cxx14::set_difference(__a, __a + 4, __b, __b + 4, output);
  ASSERT_EQ(4, static_cast<int>(__e - output));
  for (int __i = 0; __i < 4; ++__i)
    EXPECT_DOUBLE_EQ(static_cast<double>(__a[__i]), output[__i]) << "set_difference @" << __i;

  /* symmetric_difference：两侧全部 8 个（无公共元素） */
  __e = cxx14::set_symmetric_difference(__a, __a + 4, __b, __b + 4, output);
  ASSERT_EQ(8, static_cast<int>(__e - output));
  for (int __i = 0; __i < 8; ++__i)
    EXPECT_DOUBLE_EQ(__merged[__i], output[__i]) << "set_symmetric_difference @" << __i;

  /* includes：异构子集判定 */
  int __sub[2] = { 1, 3 };
  EXPECT_TRUE(cxx14::includes(__a, __a + 4, __sub, __sub + 2));
  double __sub2[2] = { 2.5, 3.5 };
  EXPECT_TRUE(cxx14::includes(__b, __b + 4, __sub2, __sub2 + 2));
  EXPECT_FALSE(cxx14::includes(__a, __a + 2, __b, __b + 1));
}

/* ---------------------------------------------------------------------------
 * __lg（GCC bits/stl_algobase.h 内部辅助：向下取 log2）边界：
 * int/long 内建 clz 快速路径 + 其它整型（long long 等价）模板兜底路径。
 * 覆盖变异 algorithm-001/003（内建 clz 返回式算术翻转 → 全值域 +1）与
 * algorithm-005（模板兜底 while 条件 >1 → >=1 → __lg(1) 误返回 1）。
 * ------------------------------------------------------------------------- */
TEST(AlgorithmLgBoundary, LgOverloadsAndFallback)
{
	EXPECT_EQ(0, cxx14::__lg(1));
	EXPECT_EQ(1, cxx14::__lg(2));
	EXPECT_EQ(1, cxx14::__lg(3));
	EXPECT_EQ(2, cxx14::__lg(4));
	EXPECT_EQ(7, cxx14::__lg(255));
	EXPECT_EQ(8, cxx14::__lg(256));
	EXPECT_EQ(10, cxx14::__lg(1024));

	/* long 重载（内建 clzl 路径） */
	EXPECT_EQ(0, cxx14::__lg(1L));
	EXPECT_EQ(3, cxx14::__lg(8L));
	EXPECT_EQ(10, cxx14::__lg(1024L));

	/* 非 int/long 整型 → 模板兜底（GCC 6.4 的 long long 重载 C++98 等价路径） */
	EXPECT_EQ(0, cxx14::__lg(static_cast<unsigned short>(1)));
	EXPECT_EQ(3, cxx14::__lg(static_cast<unsigned short>(8)));
	EXPECT_EQ(15, cxx14::__lg(static_cast<unsigned short>(65535)));
}
