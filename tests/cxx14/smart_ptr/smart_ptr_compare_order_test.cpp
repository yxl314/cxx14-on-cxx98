// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr · C++14 标准模式测试：有序比较与 std::less 严格全序对拍。
//
// 对拍口径：C++14 [util.smartptr.shared] 规定 shared_ptr/__shared_ptr 的有序
// 比较等价于按存储指针的 std::less 严格全序；本文件在 C++14 标准模式下用
// 宿主 std::less 做 oracle 逐项断言（GCC 6.4 参考实现 `bits/shared_ptr.h`
// 的 operator< 等亦以 std::less 定义）。
//
// 覆盖（与 C++98 回归 tests/regression/smart_ptr/hunt_r1_c4_0{1,2,3}_test.cpp
// 的代数不变量互补，std oracle 只在此 C++14 目录出现）：
//   * 双 __shared_ptr 的 < <= > >= 与 std::less<element_type*> 一致；
//   * __shared_ptr 与 nullptr/0 的 8 个重载与 std::less<element_type*> 一致；
//   * shared_ptr<T[]>/<T[N]>/<const T[]> 及异型数组比较与 std::less 一致；
//   * 泛型 std::less<__shared_ptr<T, Lp>> / std::less<shared_ptr<T[]>> 可用。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <functional>

namespace
{

struct CompareBase
{
  virtual ~CompareBase() { }
};

struct CompareDerived : CompareBase
{
};

template <cxx14::_Lock_policy _Lp>
void check_internal_shared_ordered()
{
  cxx14::__shared_ptr<int, _Lp> first(new int(10));
  cxx14::__shared_ptr<int, _Lp> second(new int(20));
  cxx14::__shared_ptr<int, _Lp> third(new int(30));

  EXPECT_EQ(std::less<int *>()(first.get(), second.get()), first < second);
  EXPECT_EQ(std::less<int *>()(second.get(), first.get()), second < first);
  EXPECT_EQ(!(second < first), first <= second);
  EXPECT_EQ(!(first < second), second <= first);
  EXPECT_EQ(second < first, first > second);
  EXPECT_EQ(!(first < second), first >= second);
  EXPECT_EQ(first < third, std::less<int *>()(first.get(), third.get()));

  // 泛型 std::less 主模板走 operator<（沿用 HUNT-R1-C4-01 缺陷形态）。
  EXPECT_EQ(first < second,
            (std::less<cxx14::__shared_ptr<int, _Lp> >()(first, second)));

  // 异型 Derived/Base：common_type 取复合指针类型（地址调整后仍按存储指针）。
  cxx14::__shared_ptr<CompareDerived, _Lp> as_derived(new CompareDerived);
  cxx14::__shared_ptr<CompareBase, _Lp> as_base(as_derived, as_derived.get());
  cxx14::__shared_ptr<CompareBase, _Lp> unrelated_base(new CompareBase);
  EXPECT_EQ(as_derived < as_base,
            std::less<CompareBase *>()(as_derived.get(), as_base.get()));
  EXPECT_EQ(as_derived < unrelated_base,
            std::less<CompareBase *>()(as_derived.get(),
                                       unrelated_base.get()));
  EXPECT_EQ(unrelated_base < as_derived,
            std::less<CompareBase *>()(unrelated_base.get(),
                                       as_derived.get()));

  // 异型 const 元素：common_type<int*, const int*> == const int*。
  cxx14::__shared_ptr<int, _Lp> as_mutable(new int(5));
  cxx14::__shared_ptr<const int, _Lp> as_const(as_mutable, as_mutable.get());
  EXPECT_EQ(as_const < as_mutable,
            std::less<const int *>()(as_const.get(), as_mutable.get()));
  EXPECT_EQ(as_mutable < as_const,
            std::less<const int *>()(as_mutable.get(), as_const.get()));
}

template <cxx14::_Lock_policy _Lp>
void check_internal_shared_null_ordered()
{
  cxx14::__shared_ptr<int, _Lp> nonnull(new int(10));
  cxx14::__shared_ptr<int, _Lp> empty;

  // 定义：a < b 与 std::less<T*>()(a.get(), b.get()) 一致；其余关系由 < 导出。
  EXPECT_EQ(std::less<int *>()(nonnull.get(), 0), nonnull < 0);
  EXPECT_EQ(std::less<int *>()(0, nonnull.get()), 0 < nonnull);
  EXPECT_EQ(std::less<int *>()(empty.get(), 0), empty < 0);
  EXPECT_EQ(std::less<int *>()(0, nonnull.get()), nonnull > 0);
  EXPECT_EQ(std::less<int *>()(nonnull.get(), 0), 0 > nonnull);
  EXPECT_EQ(!std::less<int *>()(nonnull.get(), 0), nonnull >= 0);
  EXPECT_EQ(!std::less<int *>()(0, nonnull.get()), 0 >= nonnull);
  EXPECT_EQ(!std::less<int *>()(0, nonnull.get()), nonnull <= 0);
  EXPECT_EQ(!std::less<int *>()(nonnull.get(), 0), 0 <= nonnull);
}

} // namespace

TEST(SmartPtrCompareOrder, InternalSharedOrderedMatchesStdLess)
{
  check_internal_shared_ordered<cxx14::_S_single>();
  check_internal_shared_ordered<cxx14::_S_mutex>();
  check_internal_shared_ordered<cxx14::_S_atomic>();
}

TEST(SmartPtrCompareOrder, InternalSharedNullOrderedMatchesStdLess)
{
  check_internal_shared_null_ordered<cxx14::_S_single>();
  check_internal_shared_null_ordered<cxx14::_S_mutex>();
  check_internal_shared_null_ordered<cxx14::_S_atomic>();
}

TEST(SmartPtrCompareOrder, ArraySharedOrderedMatchesStdLess)
{
  cxx14::shared_ptr<int[]> first(new int[2]);
  cxx14::shared_ptr<int[]> second(new int[2]);
  cxx14::shared_ptr<int[]> empty;
  cxx14::shared_ptr<int[3]> fixed_first(new int[3]);
  cxx14::shared_ptr<int[3]> fixed_second(new int[3]);
  cxx14::shared_ptr<const int[]> const_first(new int[2]);
  cxx14::shared_ptr<int[]> dynamic_array(new int[2]);
  cxx14::shared_ptr<int[3]> fixed_array(new int[3]);

  EXPECT_EQ(std::less<int *>()(first.get(), second.get()), first < second);
  EXPECT_EQ(std::less<int *>()(second.get(), first.get()), second < first);
  EXPECT_EQ(!(second < first), first <= second);
  EXPECT_EQ(!(first < second), second <= first);
  EXPECT_EQ(second < first, first > second);
  EXPECT_EQ(!(first < second), first >= second);

  EXPECT_EQ(std::less<int *>()(first.get(), 0), first < 0);
  EXPECT_EQ(std::less<int *>()(0, first.get()), 0 < first);
  EXPECT_EQ(std::less<int *>()(empty.get(), 0), empty < 0);
  EXPECT_EQ(!std::less<int *>()(0, first.get()), first <= 0);
  EXPECT_EQ(std::less<int *>()(0, first.get()), first > 0);
  EXPECT_EQ(!std::less<int *>()(first.get(), 0), first >= 0);

  EXPECT_EQ(std::less<int *>()(fixed_first.get(), fixed_second.get()),
            fixed_first < fixed_second);
  EXPECT_EQ(std::less<int *>()(fixed_first.get(), 0), fixed_first < 0);
  EXPECT_FALSE(std::less<const int *>()(const_first.get(), 0));
  EXPECT_EQ(std::less<const int *>()(const_first.get(), 0), const_first < 0);

  // 异型数组：common_type<int*, int*> == int*。
  EXPECT_EQ(std::less<int *>()(dynamic_array.get(), fixed_array.get()),
            dynamic_array < fixed_array);
  EXPECT_EQ(std::less<int *>()(fixed_array.get(), dynamic_array.get()),
            fixed_array < dynamic_array);

  // 泛型 std::less<shared_ptr<T[]>> 走 operator<（沿用 HUNT-R1-C4-03 缺陷形态）。
  EXPECT_FALSE(std::less<cxx14::shared_ptr<int[]> >()(dynamic_array,
                                                      dynamic_array));
  // 异型数组直接走 operator<；std::less<shared_ptr<T[]>> 形态用同型数组对拍
  // （shared_ptr<int[3]> -> shared_ptr<int[]> 的转换约束依赖 is_convertible 的
  //  数组指针判定，GCC 与 Clang 存在分歧，见报告 B 类边界）。
  EXPECT_EQ(dynamic_array < first,
            std::less<cxx14::shared_ptr<int[]> >()(dynamic_array, first));
}
