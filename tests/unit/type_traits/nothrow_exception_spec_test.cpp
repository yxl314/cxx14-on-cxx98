// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试（纯 C++98 口径）· 异常规范（throw()/throw(T)）与 nothrow 族
//
// 契约行：B03 is_nothrow_constructible、B06 is_nothrow_default_constructible、
// B09 is_nothrow_copy_constructible、B12 is_nothrow_move_constructible、
// B15 is_nothrow_assignable、B18 is_nothrow_copy_assignable、
// B21 is_nothrow_move_assignable、B24 is_nothrow_destructible、B27 nothrow 关系。
//
// 目的：锁定 C++98 异常规范（动态异常规范是 C++98 的唯一异常规范机制）对
// trait 的影响，且不硬编码编译器档位：
//   * 措辞为 `throw()` 的默认/拷贝构造与拷贝赋值 → 对应 nothrow 族判真；
//   * `throw(T)`（可抛）→ 对应 nothrow 族判假（不得把可抛函数误报为不抛）；
//   * 析构 `throw(T)` → is_nothrow_destructible 判假（所有档位稳定）；
//   * 不抛 ⇒ 可用（nothrow 族不得在 is_constructible/is_assignable/is_destructible
//     为假时返回真）——取交关系；
//   * C++98 CLASSIC 档（GCC 4.4–4.9）的边界：is_nothrow_destructible 只认平凡
//     析构（用户提供 `~T() throw()` 的非平凡类在旧档保守判假）、
//     is_nothrow_assignable 恒假（无内建、无 C++11 表达式探针），故对这两处
//     只断言跨档稳定的负向值与关系，不锁正值。
//
// 编译标准：纯 C++98（tests/unit/ 口径）；C++14 精确对拍见
// tests/cxx14/type_traits/type_traits_cxx14_a5_nothrow_expr_test.cpp。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"
#include "support/cxx14_trait_exact.hpp"

namespace
{

struct NothrowDefault
{
  NothrowDefault() throw() {}
};

struct ThrowDefault
{
  ThrowDefault() throw(int) {}
};

struct NothrowCopy
{
  NothrowCopy() throw() {}
  NothrowCopy(const NothrowCopy&) throw() {}
  NothrowCopy& operator=(const NothrowCopy&) throw() { return *this; }
};

struct ThrowCopy
{
  ThrowCopy() throw() {}
  ThrowCopy(const ThrowCopy&) throw(int) {}
  ThrowCopy& operator=(const ThrowCopy&) throw(int) { return *this; }
};

struct NothrowAssignOnly
{
  NothrowAssignOnly() throw() {}
  NothrowAssignOnly(const NothrowAssignOnly&) throw() {}
  NothrowAssignOnly& operator=(const NothrowAssignOnly&) throw() { return *this; }
};

struct ThrowAssignOnly
{
  ThrowAssignOnly() throw() {}
  ThrowAssignOnly(const ThrowAssignOnly&) throw() {}
  ThrowAssignOnly& operator=(const ThrowAssignOnly&) throw(int) { return *this; }
};

struct NothrowIntCtor
{
  explicit NothrowIntCtor(int) throw() {}
};

struct ThrowIntCtor
{
  explicit ThrowIntCtor(int) throw(int) {}
};

struct NothrowDtor
{
  ~NothrowDtor() throw() {}
};

struct ThrowDtor
{
  ~ThrowDtor() throw(int) {}
};

struct NothrowDtorArrayElem
{
  ~NothrowDtorArrayElem() throw() {}
};

} // namespace

// CONTRACT: type_traits:B06
TEST(TypeTraitsNothrowExceptionSpec, DefaultCtorRespectsThrowSpec)
{
  // 旧编译器（GCC 4.4–4.9 / Clang 3.x）CLASSIC 档：0 元/1 元类构造与
  // nothrow-default 为保守假阴性（B 类近似边界），按 tests/support/
  // cxx14_trait_exact.hpp 的 CXX14_TEST_TT_TRAIT_EXACT 闸门跳过正值断言；
  // 负值与关系断言在旧档仍生效。
  ttfix::static_check<
      CXX14_TT_EXACT_OR((cxx14::is_nothrow_default_constructible<NothrowDefault>::value))>();
  ttfix::static_check<
      !cxx14::is_nothrow_default_constructible<ThrowDefault>::value>();
  ttfix::static_check<
      CXX14_TT_EXACT_OR((cxx14::is_default_constructible<NothrowDefault>::value))>();
  ttfix::static_check<
      CXX14_TT_EXACT_OR((cxx14::is_default_constructible<ThrowDefault>::value))>();
  ttfix::static_check<
      CXX14_TT_EXACT_OR((cxx14::is_nothrow_constructible<NothrowDefault>::value))>();
  ttfix::static_check<!cxx14::is_nothrow_constructible<ThrowDefault>::value>();

  CXX14_EXPECT_TRAIT_TRUE(
      (cxx14::is_nothrow_default_constructible<NothrowDefault>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<ThrowDefault>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<ThrowDefault>::value));
}

// CONTRACT: type_traits:B09
TEST(TypeTraitsNothrowExceptionSpec, CopyCtorRespectsThrowSpec)
{
  ttfix::static_check<
      cxx14::is_nothrow_copy_constructible<NothrowCopy>::value>();
  ttfix::static_check<!cxx14::is_nothrow_copy_constructible<ThrowCopy>::value>();
  ttfix::static_check<
      cxx14::is_nothrow_constructible<NothrowCopy,
                                      const NothrowCopy&>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_constructible<ThrowCopy, const ThrowCopy&>::value>();
  ttfix::static_check<cxx14::is_copy_constructible<ThrowCopy>::value>();

  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<NothrowCopy>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<ThrowCopy>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<ThrowCopy,
                                                const ThrowCopy&>::value));
}

// CONTRACT: type_traits:B18
TEST(TypeTraitsNothrowExceptionSpec, CopyAssignRespectsThrowSpec)
{
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<NothrowCopy>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<NothrowAssignOnly>::value>();
  ttfix::static_check<!cxx14::is_nothrow_copy_assignable<ThrowCopy>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_copy_assignable<ThrowAssignOnly>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_assignable<ThrowAssignOnly&,
                                    const ThrowAssignOnly&>::value>();

  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<NothrowCopy>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<ThrowCopy>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_copy_assignable<ThrowAssignOnly>::value));
  // 无内建档（CLASSIC）is_nothrow_assignable 恒假，此负向断言跨档稳定。
  EXPECT_FALSE(
      (cxx14::is_nothrow_assignable<ThrowAssignOnly&,
                                    const ThrowAssignOnly&>::value));
}

// CONTRACT: type_traits:B03
TEST(TypeTraitsNothrowExceptionSpec, ConstructibleFromIntRespectsThrowSpec)
{
  // 1 元非拷贝实参：CLASSIC 档保守假阴性（不锁正值），但可抛形态不得判真。
  ttfix::static_check<!cxx14::is_nothrow_constructible<ThrowIntCtor, int>::value>();
  ttfix::static_check<!cxx14::is_nothrow_constructible<ThrowCopy, ThrowCopy&>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_constructible<ThrowCopy, const ThrowCopy&>::value>();
  ttfix::static_check<
      CXX14_TT_EXACT_OR((cxx14::is_constructible<ThrowIntCtor, int>::value))>();
  ttfix::static_check<
      CXX14_TT_EXACT_OR((cxx14::is_constructible<NothrowIntCtor, int>::value))>();

  EXPECT_FALSE((cxx14::is_nothrow_constructible<ThrowIntCtor, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<ThrowCopy, ThrowCopy&>::value));
}

// CONTRACT: type_traits:B24
TEST(TypeTraitsNothrowExceptionSpec, DestructibleRespectsThrowSpec)
{
  ttfix::static_check<cxx14::is_nothrow_destructible<int>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<int*>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<int[3]>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<int&>::value>();
  ttfix::static_check<!cxx14::is_nothrow_destructible<void>::value>();
  ttfix::static_check<!cxx14::is_nothrow_destructible<int()>::value>();
  ttfix::static_check<!cxx14::is_nothrow_destructible<ThrowDtor>::value>();
  // 数组按元素：含可抛析构元素的有界数组判假（std 语义）。
  ttfix::static_check<
      !cxx14::is_nothrow_destructible<ThrowDtor[2]>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<int[2][3]>::value>();

  EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<ThrowDtor>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<ThrowDtor[2]>::value));
  // 用户提供 `~T() throw()` 的非平凡类：GCC C++98 CLASSIC 档保守判假、
  // C++14 精确档判真——两档均须满足「不抛析构 ⇒ 可析构」关系。
  EXPECT_TRUE((!cxx14::is_nothrow_destructible<NothrowDtor>::value
               || cxx14::is_destructible<NothrowDtor>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_destructible<NothrowDtorArrayElem[2]>::value
               || cxx14::is_destructible<NothrowDtorArrayElem[2]>::value));
}

// CONTRACT: type_traits:B27
TEST(TypeTraitsNothrowExceptionSpec, NothrowImpliesUsable)
{
  // nothrow 族与可用性 trait 取交（任何档位都不得在不满足可用性时判真）。
  EXPECT_TRUE((!cxx14::is_nothrow_default_constructible<NothrowDefault>::value
               || cxx14::is_default_constructible<NothrowDefault>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_constructible<NothrowCopy>::value
               || cxx14::is_copy_constructible<NothrowCopy>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_assignable<NothrowCopy>::value
               || cxx14::is_copy_assignable<NothrowCopy>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_destructible<ThrowDtor>::value
               || cxx14::is_destructible<ThrowDtor>::value));
}
