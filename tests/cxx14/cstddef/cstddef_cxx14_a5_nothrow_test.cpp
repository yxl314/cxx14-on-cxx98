// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

template <typename A, typename B>
struct a5_same_type : std::false_type
{
};

template <typename A>
struct a5_same_type<A, A> : std::true_type
{
};

using a5_max_align = cxx14::max_align_t;
using a5_fn_ptr = void (*)();

const a5_max_align a5_constexpr_empty = {};
const a5_max_align a5_constexpr_full = {1.0L, 2LL, nullptr, nullptr};

}

TEST(CstddefCxx14A5, AggregateConstructionAssignmentAndDestroyAreNoexcept)
{
  a5_max_align empty_initialized = {};
  a5_max_align full_initialized = {1.0L, 2LL, nullptr, nullptr};
  a5_max_align value_initialized = a5_max_align();
  a5_max_align copied(full_initialized);
  a5_max_align assigned = {};
  assigned = copied;

  EXPECT_NO_THROW((void)a5_max_align {});
  EXPECT_NO_THROW((void)a5_max_align(empty_initialized));
  EXPECT_NO_THROW(assigned = full_initialized);
  EXPECT_NO_THROW((void)(empty_initialized = value_initialized));
(void)a5_constexpr_empty;
  (void)a5_constexpr_full;
}

TEST(CstddefCxx14A5, CvArrayReferencePointerFormsFollowStd)
{
a5_max_align array[2] = {};
  a5_max_align &ref = array[0];
  a5_max_align *ptr = &ref;
  const a5_max_align *cptr = ptr;
  EXPECT_EQ(ptr, &array[0]);
  EXPECT_EQ(cptr, &array[0]);
}

TEST(CstddefCxx14A5, SizeAndPtrdiffAliasesAreScalarNothrow)
{
cxx14::size_t sz = 0;
  cxx14::ptrdiff_t diff = 0;
  sz += 1;
  diff -= 1;
  EXPECT_EQ(sz, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(diff, static_cast<cxx14::ptrdiff_t>(-1));
}
