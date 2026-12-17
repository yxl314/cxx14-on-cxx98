// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/smart_ptr/hunt_r1_c4_02_test.cpp
//
// 回归：HUNT-R1-C4-02 —— `__shared_ptr<T, Lp>` 与 nullptr/0 的有序比较
// （< <= > >= 两方向共 8 个重载）曾把字面量 0 透传给 lt_null（_N 推导为
// int），`std::less<_P>()(_P, int)` 无法绑定而不可实例化。本用例在三档锁
// 策略下断言 8 个重载可实例化，且与「按空指针值比较的严格全序」一致。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <functional>

namespace
{

template <cxx14::_Lock_policy _Lp>
void check_internal_shared_null_ordered()
{
  cxx14::__shared_ptr<int, _Lp> nonnull(new int(10));
  cxx14::__shared_ptr<int, _Lp> empty;

  // 空值与 0：8 个重载全部可实例化。
  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);
  EXPECT_TRUE(empty == 0);
  EXPECT_FALSE(empty != 0);

  // 非空值与 0：与「空指针值」比较的三歧性（严格全序 → 恰有一支成立）。
  EXPECT_TRUE((nonnull < 0) != (0 < nonnull));
  EXPECT_FALSE(nonnull == 0);
  EXPECT_TRUE(nonnull != 0);

  // <= / > / >= 必须与 < 的语义保持对称一致（标准定义）。
  EXPECT_EQ(!(0 < nonnull), nonnull <= 0);
  EXPECT_EQ(!(nonnull < 0), 0 <= nonnull);
  EXPECT_EQ(0 < nonnull, nonnull > 0);
  EXPECT_EQ(nonnull < 0, 0 > nonnull);
  EXPECT_EQ(!(nonnull < 0), nonnull >= 0);
  EXPECT_EQ(!(0 < nonnull), 0 >= nonnull);

  // 与元素指针的 std::less 一致（nullptr 形式即 get() 与空指针值比较）。
  EXPECT_EQ(std::less<int *>()(nonnull.get(), 0), nonnull < 0);
  EXPECT_EQ(std::less<int *>()(0, nonnull.get()), 0 < nonnull);
  EXPECT_EQ(std::less<int *>()(empty.get(), 0), empty < 0);
}

} // namespace

// REGRESSION: HUNT-R1-C4-02
TEST(SmartPtrRegression, HuntR1C402InternalSharedNullptrOrderedComparison)
{
  check_internal_shared_null_ordered<cxx14::_S_single>();
  check_internal_shared_null_ordered<cxx14::_S_mutex>();
  check_internal_shared_null_ordered<cxx14::_S_atomic>();
}
