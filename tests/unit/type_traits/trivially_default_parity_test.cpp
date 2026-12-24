// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 1.1.10 类型/成员属性复核（纯 C++98 主交付档）：
// 平凡默认构造族（trivially default constructible / trivially constructible 0 元）
// 与 is_trivial / is_trivially_copyable / is_trivially_destructible 的一致性。
//
// 契约行：`docs/test-contract/type_traits.md` §1 B02（is_trivially_constructible）、
// B08（is_trivially_copy_constructible）、B05（is_trivially_default_constructible）、
// B23（is_trivially_destructible）、B25（is_trivial）、B26（is_trivially_copyable）、
// B40（C++98 档 0 元内建保守近似边界）、§7 #26。
//
// 口径（C++98 档，无 = default / = delete）：夹具只用隐式或用户声明的特殊成员。
// 1.1.10 修复（BUG-TT-018）只影响 GCC 5+ 的 -std=c++11/14 档走精确 0 元内建；
// -std=c++98 档仍按 GCC 5–9 的 0 元内建安全边界用 __is_trivial 保守近似（B40）。
// 因此本文件对「隐式平凡默认构造 + 用户拷贝赋值」类（UserAssignOnly）与含非平凡
// 析构类（UserDtorOnly）只断言 cxx14 与宿主 std 的行为边界（tdc 与 tc 一致、标准
// 强制值），不写与编译器分支相关的 0 元内建绝对值断言；C++14 标准模式下的精确
// 值对拍见 tests/cxx14/type_traits/type_traits_cxx14_trivially_default_parity_test.cpp。
//
// 只使用公开聚合头；不引用实现细节名（铁面测试规范 R14），无条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace tt110_unit
{

/* 隐式平凡默认构造 + 用户声明的拷贝赋值/析构/拷贝构造：C++98 档可表达的边界。 */
struct UserAssignOnly
{
  UserAssignOnly& operator=(const UserAssignOnly&) { return *this; }
};

struct UserCopyCtorOnly
{
  UserCopyCtorOnly(const UserCopyCtorOnly&) {}
};

struct UserDtorOnly
{
  ~UserDtorOnly() {}
};

struct UserAssignAndDtor
{
  ~UserAssignAndDtor() {}
  UserAssignAndDtor& operator=(const UserAssignAndDtor&) { return *this; }
};

struct EmptyClass
{
};

struct Aggregate2
{
  int a;
  double b;
};

}  // namespace tt110_unit

// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B25
// CONTRACT: type_traits:B26
// CONTRACT: type_traits:B08
TEST(TypeTraitsTriviallyDefaultUnit, PlainFixturesAreTrivial)
{
  ttfix::static_check<cxx14::is_trivial<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_copy_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivial<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivial<int>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<int>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<int>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<int*>::value>();

  EXPECT_TRUE(cxx14::is_trivial<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivial<tt110_unit::Aggregate2>::value);
  EXPECT_TRUE(cxx14::is_trivially_copyable<tt110_unit::Aggregate2>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_trivially_default_constructible<void>::value);
  EXPECT_FALSE(cxx14::is_trivial<void>::value);
}

// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B40
TEST(TypeTraitsTriviallyDefaultUnit, ImplicitTrivialDefaultWithUserAssign)
{
  /* 隐式平凡默认构造 + 用户拷贝赋值：默认构造仍平凡；is_trivial/copyable 为 false。 */
  ttfix::static_check<cxx14::is_default_constructible<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<!cxx14::is_trivial<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_copyable<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
      tt110_unit::UserAssignOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value>();

  EXPECT_TRUE(cxx14::is_default_constructible<tt110_unit::UserAssignOnly>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserAssignOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserAssignOnly>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserAssignOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value);
  /* 显式非模板赋值（C++98 档）会抑制平凡拷贝赋值。 */
  EXPECT_FALSE(cxx14::is_trivially_copy_assignable<tt110_unit::UserAssignOnly>::value);
}

// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B26
TEST(TypeTraitsTriviallyDefaultUnit, UserCopyCtorSuppressesImplicitDefault)
{
  /* 用户声明拷贝构造会抑制隐式默认构造（C++98 [class.ctor]）。 */
  ttfix::static_check<!cxx14::is_default_constructible<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_default_constructible<
      tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_constructible<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivial<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_copyable<tt110_unit::UserCopyCtorOnly>::value>();

  EXPECT_FALSE(cxx14::is_default_constructible<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_default_constructible<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_constructible<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserCopyCtorOnly>::value);
}

// CONTRACT: type_traits:B23
// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B40
TEST(TypeTraitsTriviallyDefaultUnit, UserDtorMakesCopyableNonTrivial)
{
  /* 用户析构：默认构造仍可构造；析构/可拷贝平凡性为 false；is_trivial 为 false。 */
  ttfix::static_check<cxx14::is_default_constructible<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_destructible<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_copyable<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivial<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<tt110_unit::UserDtorOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value>();

  EXPECT_TRUE(cxx14::is_default_constructible<tt110_unit::UserDtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_destructible<tt110_unit::UserDtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserDtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserDtorOnly>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserDtorOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value);

  /* 用户析构 + 用户拷贝赋值：同一保守边界。 */
  EXPECT_TRUE(cxx14::is_default_constructible<tt110_unit::UserAssignAndDtor>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserAssignAndDtor>::value);
  EXPECT_FALSE(cxx14::is_trivially_destructible<tt110_unit::UserAssignAndDtor>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserAssignAndDtor>::value);
}

// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B05
TEST(TypeTraitsTriviallyDefaultUnit, ZeroArgFormsAgreeAndTypeMembers)
{
  /* 0 元 is_trivially_constructible<T> 与 is_trivially_default_constructible<T>
   * 在所有夹具上取同一值（公开面口径一致，C++98 档同样成立）。 */
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::EmptyClass>::value
                      == cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::Aggregate2>::value
                      == cxx14::is_trivially_constructible<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::UserAssignOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::UserCopyCtorOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::UserDtorOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value>();

  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value
              == cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::Aggregate2>::value
              == cxx14::is_trivially_constructible<tt110_unit::Aggregate2>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserAssignOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserDtorOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value);

  /* 公开 trait 的类型成员：type 为 integral_constant<bool, value> 别名。 */
  ttfix::static_check<cxx14::is_same<
      cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::type,
      cxx14::integral_constant<
          bool, cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value>
      >::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value_type,
      bool>::value>();
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value);
}
