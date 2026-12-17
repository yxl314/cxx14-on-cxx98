// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 关系 / 多态属性判定（[meta.rel] + [meta.unary.prop] B 类）
//
// 契约行：B28 is_polymorphic、B29 is_abstract、B30 is_convertible。
//
// B 类边界（契约 §2.2、§2.4）：
//   * is_polymorphic/is_abstract 依赖 __is_polymorphic/__is_abstract 内建
//     （GCC 4.4+/Clang 均提供，CXX14_TT_CLASSIC）；无内建时为恒 false 的
//     诚实近似，本测试按「有内建」的契约 A/B 语义断言多态/抽象类为真；
//   * is_convertible 的私有/保护基类访问形态是「假阳性优先」近似档
//     （§2.2 #3/#4）：有内建精确 / 无内建宽判真，跨编译器取值不同，
//     测试不硬编码档位值，只断言「不硬错误」+ 前置的 is_base_of 访问无关。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

// CONTRACT: type_traits:B28
TEST(TypeTraitsRelation, IsPolymorphic)
{
  ttfix::static_check<cxx14::is_polymorphic<ttfix::Poly>::value>();
  ttfix::static_check<cxx14::is_polymorphic<ttfix::Abstract>::value>();
  ttfix::static_check<cxx14::is_polymorphic<ttfix::VirtualDtor>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<ttfix::NonEmpty>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<ttfix::Empty>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<ttfix::Base>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<int>::value>();

  EXPECT_TRUE(cxx14::is_polymorphic<ttfix::Poly>::value);
  EXPECT_TRUE(cxx14::is_polymorphic<ttfix::Abstract>::value);
  EXPECT_FALSE(cxx14::is_polymorphic<ttfix::NonEmpty>::value);
  EXPECT_FALSE(cxx14::is_polymorphic<int>::value);
}

// CONTRACT: type_traits:B29
TEST(TypeTraitsRelation, IsAbstract)
{
  ttfix::static_check<cxx14::is_abstract<ttfix::Abstract>::value>();
  ttfix::static_check<!cxx14::is_abstract<ttfix::Poly>::value>();
  ttfix::static_check<!cxx14::is_abstract<ttfix::NonEmpty>::value>();
  ttfix::static_check<!cxx14::is_abstract<ttfix::Base>::value>();
  ttfix::static_check<!cxx14::is_abstract<int>::value>();

  EXPECT_TRUE(cxx14::is_abstract<ttfix::Abstract>::value);
  EXPECT_FALSE(cxx14::is_abstract<ttfix::Poly>::value);
  EXPECT_FALSE(cxx14::is_abstract<ttfix::NonEmpty>::value);
  EXPECT_FALSE(cxx14::is_abstract<int>::value);
}

// CONTRACT: type_traits:B30
TEST(TypeTraitsRelation, IsConvertible)
{
  // 算术隐式转换。
  ttfix::static_check<cxx14::is_convertible<int, long>::value>();
  ttfix::static_check<cxx14::is_convertible<long, int>::value>();
  ttfix::static_check<cxx14::is_convertible<int, double>::value>();
  ttfix::static_check<cxx14::is_convertible<double, int>::value>();
  ttfix::static_check<cxx14::is_convertible<int, bool>::value>();
  ttfix::static_check<cxx14::is_convertible<int, int>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, void*>::value>();
  ttfix::static_check<!cxx14::is_convertible<void, int>::value>();

  // 指针 / 引用 / 类值形态。
  ttfix::static_check<
      cxx14::is_convertible<ttfix::Derived*, ttfix::Base*>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<ttfix::Base*, ttfix::Derived*>::value>();
  ttfix::static_check<
      cxx14::is_convertible<ttfix::Derived&, ttfix::Base&>::value>();
  ttfix::static_check<
      cxx14::is_convertible<ttfix::Derived, ttfix::Base>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<ttfix::Base, ttfix::Derived>::value>();
  ttfix::static_check<
      cxx14::is_convertible<int*, const int*>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<const int*, int*>::value>();
  ttfix::static_check<cxx14::is_convertible<int*, void*>::value>();

  // 用户定义转换：explicit 构造不参与隐式转换。
  ttfix::static_check<
      cxx14::is_convertible<int, ttfix::ImplicitIntCtor>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<int, ttfix::ExplicitIntCtorForConv>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<ttfix::ImplicitIntCtor, int>::value>();

  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_TRUE((cxx14::is_convertible<long, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, void*>::value));
  EXPECT_TRUE((cxx14::is_convertible<ttfix::Derived*, ttfix::Base*>::value));
  EXPECT_FALSE((cxx14::is_convertible<ttfix::Base*, ttfix::Derived*>::value));
  EXPECT_TRUE((cxx14::is_convertible<ttfix::Derived&, ttfix::Base&>::value));
  EXPECT_FALSE((cxx14::is_convertible<int,
                                      ttfix::ExplicitIntCtorForConv>::value));
}

// CONTRACT: type_traits:B30
TEST(TypeTraitsRelation, ConvertibleAccessBoundaryNeverHardErrors)
{
  // 契约 §2.2 #3/#4：私有基类的引用/指针目标形态为「假阳性优先」近似档。
  // 有内建（GCC 13+/Clang/MSVC）走内建、无内建（GCC 4.4–12）宽判真——
  // 两档取值不同，故不硬编码档位值；本用例断言的是修复后的保守承诺：
  //   1) 前置的 is_base_of 访问无关（私有基类仍判真，标准语义）；
  //   2) 访问风险形态的 is_convertible 可实例化、绝不硬错误（若回退到
  //      硬编译错误，本 TU 编译失败即红）。
  ttfix::static_check<
      cxx14::is_base_of<ttfix::InaccessibleBase,
                        ttfix::InaccessibleDerived>::value>();
  ttfix::static_check<
      cxx14::is_base_of<ttfix::PrivateBase, ttfix::PrivateDerived>::value>();

  // 仅实例化（值属契约登记的近似档，不在此断言具体 0/1）。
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
