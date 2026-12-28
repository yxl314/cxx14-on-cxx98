// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

  EXPECT_EQ(first < second,
            (std::less<cxx14::__shared_ptr<int, _Lp> >()(first, second)));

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

}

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

  EXPECT_EQ(std::less<int *>()(dynamic_array.get(), fixed_array.get()),
            dynamic_array < fixed_array);
  EXPECT_EQ(std::less<int *>()(fixed_array.get(), dynamic_array.get()),
            fixed_array < dynamic_array);

  EXPECT_FALSE(std::less<cxx14::shared_ptr<int[]> >()(dynamic_array,
                                                      dynamic_array));
  EXPECT_EQ(dynamic_array < first,
            std::less<cxx14::shared_ptr<int[]> >()(dynamic_array, first));
}
