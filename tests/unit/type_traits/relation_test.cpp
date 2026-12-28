// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

TEST(TypeTraitsRelation, IsPolymorphic)
{

  EXPECT_FALSE(cxx14::is_polymorphic<int>::value);
}

TEST(TypeTraitsRelation, IsAbstract)
{

  EXPECT_FALSE(cxx14::is_abstract<int>::value);
}

TEST(TypeTraitsRelation, IsConvertible)
{

  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_TRUE((cxx14::is_convertible<long, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, void*>::value));
}

TEST(TypeTraitsRelation, ConvertibleAccessBoundaryNeverHardErrors)
{
  ttfix::static_check<
      cxx14::is_base_of<ttfix::InaccessibleBase,
                        ttfix::InaccessibleDerived>::value>();
  ttfix::static_check<
      cxx14::is_base_of<ttfix::PrivateBase, ttfix::PrivateDerived>::value>();

  (void)cxx14::is_convertible<ttfix::InaccessibleDerived&,
                              ttfix::InaccessibleBase&>::value;
  (void)cxx14::is_convertible<ttfix::InaccessibleDerived*,
                              ttfix::InaccessibleBase*>::value;
  (void)cxx14::is_convertible<ttfix::NoCopy&, ttfix::NoCopy>::value;
  (void)cxx14::is_convertible<ttfix::PrivateDerived&,
                              ttfix::PrivateBase&>::value;

  EXPECT_TRUE((cxx14::is_base_of<ttfix::InaccessibleBase,
                                 ttfix::InaccessibleDerived>::value));
  EXPECT_TRUE((cxx14::is_base_of<ttfix::PrivateBase,
                                 ttfix::PrivateDerived>::value));
}
