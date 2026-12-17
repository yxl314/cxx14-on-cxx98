// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 赋值族 + 析构族 + trivial/nothrow 属性族
//
// 契约行：B13–B21（is_assignable / is_trivially_assignable / is_nothrow_assignable
// 及 copy/move 变体）、B22–B24（is_destructible / is_trivially_destructible /
// is_nothrow_destructible）、B25–B27（is_trivial / is_trivially_copyable /
// is_standard_layout）。
//
// B 类边界（契约 §2.1 #2~#4、§2.4 #1）：
//   * 含 const/引用成员的类在 C++98 语义下赋值判真（GCC）而 MSVC 判假；
//     测试用「is_copy_assignable<T> 与 is_assignable<T&, T> 必须同档」的关系
//     覆盖，不硬编码编译器结果；
//   * 析构族对非平凡/虚析构类是编译器能力档（GCC 保守假阴性 / Clang 精确），
//     本测试只断言跨编译器稳定的标量/数组/平凡类形态；
//   * 无界数组（int[] / int[][4]）属标准 UB 域，按契约 §2.3 登记的本库行为
//     （trivially_destructible 判真）断言。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

// CONTRACT: type_traits:B13
TEST(TypeTraitsAssign, IsAssignable)
{
  ttfix::static_check<cxx14::is_assignable<int&, int>::value>();
  ttfix::static_check<cxx14::is_assignable<int&, double>::value>();
  ttfix::static_check<cxx14::is_assignable<int&, int&>::value>();
  ttfix::static_check<!cxx14::is_assignable<int&, void*>::value>();
  ttfix::static_check<!cxx14::is_assignable<int, int>::value>();
  ttfix::static_check<!cxx14::is_assignable<const int&, int>::value>();

  // §2.1 #2/#4 方言边界：两个接口在同一编译器上必须同档（不锁死档位）。
  // 类 referent 的近似实现把 `value` 放在匿名 enum 里（避免旧 g++ -O0 下
  // gtest 绑定 ::value 的 ODR 未定义引用），跨实例比较前必须显式转 bool，
  // 否则老 gcc 报 -Wenum-compare、老 clang 报 -Wunnamed-type-template-args。
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_assignable<ttfix::ConstMember>::value)
      == static_cast<bool>(
             cxx14::is_assignable<ttfix::ConstMember&,
                                  ttfix::ConstMember>::value)>();

  EXPECT_TRUE((cxx14::is_assignable<int&, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<int&, double>::value));
  EXPECT_FALSE((cxx14::is_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_assignable<int, int>::value));
  EXPECT_FALSE((cxx14::is_assignable<const int&, int>::value));
  EXPECT_TRUE(
      static_cast<bool>(cxx14::is_copy_assignable<ttfix::ConstMember>::value)
      == static_cast<bool>(
             cxx14::is_assignable<ttfix::ConstMember&,
                                  ttfix::ConstMember>::value));
}

// CONTRACT: type_traits:B14
TEST(TypeTraitsAssign, IsTriviallyAssignable)
{
  // 契约 B14 边界：有 __is_trivially_assignable 内建时精确；无内建时恒假
  // （保守假阴性，见实现注释）。两档共同承诺：
  //   1) 非法形态恒假；
  //   2) trivial ⇒ assignable（蕴含关系）；
  //   3) 两个合法标量赋值形态同档（不硬编码内建可达性）。
  ttfix::static_check<!cxx14::is_trivially_assignable<int&, void*>::value>();
  ttfix::static_check<!cxx14::is_trivially_assignable<int, int>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_assignable<ttfix::UserCopyAssign&,
                                      ttfix::UserCopyAssign>::value>();
  ttfix::static_check<
      (!cxx14::is_trivially_assignable<int&, int>::value
       || cxx14::is_assignable<int&, int>::value)
      && (!cxx14::is_trivially_assignable<int&, double>::value
          || cxx14::is_assignable<int&, double>::value)>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_trivially_assignable<int&, int>::value)
      == static_cast<bool>(
             cxx14::is_trivially_assignable<int&, double>::value)>();

  EXPECT_FALSE((cxx14::is_trivially_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_trivially_assignable<int, int>::value));
  EXPECT_FALSE((cxx14::is_trivially_assignable<ttfix::UserCopyAssign&,
                                               ttfix::UserCopyAssign>::value));
  EXPECT_TRUE((!cxx14::is_trivially_assignable<int&, int>::value
               || cxx14::is_assignable<int&, int>::value));
  EXPECT_TRUE(
      static_cast<bool>(cxx14::is_trivially_assignable<int&, int>::value)
      == static_cast<bool>(
             cxx14::is_trivially_assignable<int&, double>::value));
}

// CONTRACT: type_traits:B15
TEST(TypeTraitsAssign, IsNothrowAssignable)
{
  // 契约 B15 边界：无 __is_nothrow_assignable 内建时恒假（保守假阴性）。
  // 两档共同承诺：非法形态恒假，且 nothrow ⇒ assignable（蕴含关系）。
  ttfix::static_check<!cxx14::is_nothrow_assignable<int&, void*>::value>();
  ttfix::static_check<!cxx14::is_nothrow_assignable<int, int>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_assignable<int&, int>::value
      || cxx14::is_assignable<int&, int>::value>();

  EXPECT_FALSE((cxx14::is_nothrow_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int, int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_assignable<int&, int>::value
               || cxx14::is_assignable<int&, int>::value));
}

// CONTRACT: type_traits:B16
TEST(TypeTraitsAssign, IsCopyAssignable)
{
  ttfix::static_check<cxx14::is_copy_assignable<int>::value>();
  ttfix::static_check<cxx14::is_copy_assignable<ttfix::Empty>::value>();
  ttfix::static_check<
      cxx14::is_copy_assignable<ttfix::UserCopyAssign>::value>();
  ttfix::static_check<!cxx14::is_copy_assignable<const int>::value>();
  // std 定义：is_copy_assignable<T> == is_assignable<T&, const T&>（引用折叠）。
  ttfix::static_check<
      cxx14::is_copy_assignable<int>::value
      == cxx14::is_assignable<int&, const int&>::value>();

  // 类目标形态的近似 `value` 是匿名 enum（见 B13 注释），进 gtest 前显式转 bool。
  EXPECT_TRUE(static_cast<bool>(cxx14::is_copy_assignable<int>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_copy_assignable<ttfix::Empty>::value));
  EXPECT_TRUE(
      static_cast<bool>(cxx14::is_copy_assignable<ttfix::UserCopyAssign>::value));
  EXPECT_FALSE(static_cast<bool>(cxx14::is_copy_assignable<const int>::value));
}

// CONTRACT: type_traits:B17
TEST(TypeTraitsAssign, IsTriviallyCopyAssignable)
{
  ttfix::static_check<cxx14::is_trivially_copy_assignable<int>::value>();
  ttfix::static_check<cxx14::is_trivially_copy_assignable<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_copy_assignable<ttfix::UserCopyAssign>::value>();

  EXPECT_TRUE(cxx14::is_trivially_copy_assignable<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_copy_assignable<ttfix::Empty>::value);
  EXPECT_FALSE(
      cxx14::is_trivially_copy_assignable<ttfix::UserCopyAssign>::value);
}

// CONTRACT: type_traits:B18
TEST(TypeTraitsAssign, IsNothrowCopyAssignable)
{
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<int>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_copy_assignable<ttfix::UserCopyAssign>::value>();
  ttfix::static_check<!cxx14::is_nothrow_copy_assignable<const int>::value>();

  EXPECT_TRUE(cxx14::is_nothrow_copy_assignable<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_assignable<ttfix::Empty>::value);
  EXPECT_FALSE(
      cxx14::is_nothrow_copy_assignable<ttfix::UserCopyAssign>::value);
}

// CONTRACT: type_traits:B19
// CONTRACT: type_traits:B21
TEST(TypeTraitsAssign, MoveAssignableFollowsCopyBoundary)
{
  // C++98 单一语义：无移动赋值，「移动即拷贝」（契约 B19/B21 边界）。
  // 类目标形态的近似 `value` 是匿名 enum（见 B13 注释），跨实例比较显式转 bool。
  ttfix::static_check<
      cxx14::is_move_assignable<int>::value
      == cxx14::is_copy_assignable<int>::value>();
  ttfix::static_check<
      cxx14::is_move_assignable<const int>::value
      == cxx14::is_copy_assignable<const int>::value>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_move_assignable<ttfix::Empty>::value)
      == static_cast<bool>(cxx14::is_copy_assignable<ttfix::Empty>::value)>();
  ttfix::static_check<
      cxx14::is_nothrow_move_assignable<int>::value
      == cxx14::is_nothrow_copy_assignable<int>::value>();
  ttfix::static_check<
      cxx14::is_nothrow_move_assignable<ttfix::Empty>::value
      == cxx14::is_nothrow_copy_assignable<ttfix::Empty>::value>();

  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
  EXPECT_TRUE(static_cast<bool>(cxx14::is_move_assignable<ttfix::Empty>::value)
              == static_cast<bool>(
                     cxx14::is_copy_assignable<ttfix::Empty>::value));
  EXPECT_TRUE(cxx14::is_nothrow_move_assignable<int>::value);
  EXPECT_TRUE(
      static_cast<bool>(cxx14::is_nothrow_move_assignable<int>::value)
      == static_cast<bool>(cxx14::is_nothrow_copy_assignable<int>::value));
}

// CONTRACT: type_traits:B20
TEST(TypeTraitsAssign, IsTriviallyMoveAssignableFollowsTrivialCopy)
{
  ttfix::static_check<cxx14::is_trivially_move_assignable<int>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_move_assignable<ttfix::UserCopyAssign>::value>();
  ttfix::static_check<
      cxx14::is_trivially_move_assignable<ttfix::Empty>::value
      == cxx14::is_trivially_copy_assignable<ttfix::Empty>::value>();

  EXPECT_TRUE(cxx14::is_trivially_move_assignable<int>::value);
  EXPECT_FALSE(
      cxx14::is_trivially_move_assignable<ttfix::UserCopyAssign>::value);
}

// CONTRACT: type_traits:B22
TEST(TypeTraitsDestruct, IsDestructible)
{
  ttfix::static_check<cxx14::is_destructible<int>::value>();
  ttfix::static_check<cxx14::is_destructible<int*>::value>();
  ttfix::static_check<cxx14::is_destructible<int&>::value>();
  ttfix::static_check<cxx14::is_destructible<ttfix::Empty>::value>();
  // 已知界数组按元素递归（公开头文档化行为）。
  ttfix::static_check<cxx14::is_destructible<int[3]>::value>();
  ttfix::static_check<!cxx14::is_destructible<void>::value>();
  ttfix::static_check<!cxx14::is_destructible<void ()>::value>();

  EXPECT_TRUE(cxx14::is_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_destructible<int*>::value);
  EXPECT_TRUE(cxx14::is_destructible<ttfix::Empty>::value);
  EXPECT_TRUE(cxx14::is_destructible<int[3]>::value);
  EXPECT_FALSE(cxx14::is_destructible<void>::value);
}

// CONTRACT: type_traits:B23
TEST(TypeTraitsDestruct, IsTriviallyDestructible)
{
  ttfix::static_check<cxx14::is_trivially_destructible<int>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_destructible<ttfix::UserDtor>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<int[3]>::value>();
  // 无界数组（int[]/int[][4]）是不完整类型：契约 §2.3 把它登记为标准 UB 域，
  // 明确「无双方保证值」且不纳入跨编译器一致性对拍——本测试只断言完整数组
  // （按元素递归），不做 UB 域取值断言。

  EXPECT_TRUE(cxx14::is_trivially_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<ttfix::Empty>::value);
  EXPECT_FALSE(cxx14::is_trivially_destructible<ttfix::UserDtor>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<int[3]>::value);
}

// CONTRACT: type_traits:B24
TEST(TypeTraitsDestruct, IsNothrowDestructible)
{
  ttfix::static_check<cxx14::is_nothrow_destructible<int>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<int*>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<int[3]>::value>();
  ttfix::static_check<!cxx14::is_nothrow_destructible<void>::value>();

  EXPECT_TRUE(cxx14::is_nothrow_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<ttfix::Empty>::value);
  EXPECT_FALSE(cxx14::is_nothrow_destructible<void>::value);
}

// CONTRACT: type_traits:B25
TEST(TypeTraitsProperty, IsTrivial)
{
  ttfix::static_check<cxx14::is_trivial<int>::value>();
  ttfix::static_check<cxx14::is_trivial<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_trivial<ttfix::NonEmpty>::value>();
  ttfix::static_check<!cxx14::is_trivial<ttfix::WithDefaultCtor>::value>();
  ttfix::static_check<!cxx14::is_trivial<ttfix::UserDtor>::value>();

  EXPECT_TRUE(cxx14::is_trivial<int>::value);
  EXPECT_TRUE(cxx14::is_trivial<ttfix::Empty>::value);
  EXPECT_TRUE(cxx14::is_trivial<ttfix::NonEmpty>::value);
  EXPECT_FALSE(cxx14::is_trivial<ttfix::WithDefaultCtor>::value);
  EXPECT_FALSE(cxx14::is_trivial<ttfix::UserDtor>::value);
}

// CONTRACT: type_traits:B26
TEST(TypeTraitsProperty, IsTriviallyCopyable)
{
  ttfix::static_check<cxx14::is_trivially_copyable<int>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<ttfix::NonEmpty>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_copyable<ttfix::UserCopyCtor>::value>();
  ttfix::static_check<!cxx14::is_trivially_copyable<ttfix::UserDtor>::value>();

  EXPECT_TRUE(cxx14::is_trivially_copyable<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_copyable<ttfix::Empty>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<ttfix::UserCopyCtor>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<ttfix::UserDtor>::value);
}

// CONTRACT: type_traits:B27
TEST(TypeTraitsProperty, IsStandardLayout)
{
  ttfix::static_check<cxx14::is_standard_layout<int>::value>();
  ttfix::static_check<cxx14::is_standard_layout<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_standard_layout<ttfix::NonEmpty>::value>();
  ttfix::static_check<!cxx14::is_standard_layout<ttfix::Poly>::value>();

  EXPECT_TRUE(cxx14::is_standard_layout<int>::value);
  EXPECT_TRUE(cxx14::is_standard_layout<ttfix::Empty>::value);
  EXPECT_TRUE(cxx14::is_standard_layout<ttfix::NonEmpty>::value);
  EXPECT_FALSE(cxx14::is_standard_layout<ttfix::Poly>::value);
}
