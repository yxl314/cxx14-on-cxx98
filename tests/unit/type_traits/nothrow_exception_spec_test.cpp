// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试（纯 C++98 口径）· nothrow 族基础类型与取交关系
//
// 契约行：B03/B06/B09/B12/B15/B18/B21/B24/B27。
// 口径：unit 只保留 C++98 可严格判定的基础类型（int/指针/数组/引用/void/函数）
// 断言与「不抛 ⇒ 可用」语言契约；依赖精确类类型构造/赋值/析构路径的类夹具
// 断言已迁往 tests/cxx14/type_traits/ 以 C++14 严格 std 对拍，不在此重复。
//
// 编译标准：纯 C++98（tests/unit/ 口径）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

// CONTRACT: type_traits:B06
TEST(TypeTraitsNothrowExceptionSpec, DefaultCtorRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<int*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<void>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<int>::value));
  EXPECT_FALSE((cxx14::is_default_constructible<int&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
}

// CONTRACT: type_traits:B09
TEST(TypeTraitsNothrowExceptionSpec, CopyCtorRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<int>::value));
  EXPECT_FALSE((cxx14::is_copy_constructible<int[3]>::value));
}

// CONTRACT: type_traits:B18
TEST(TypeTraitsNothrowExceptionSpec, CopyAssignRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<const int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_assignable<int&, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int, int>::value));
}

// CONTRACT: type_traits:B03
TEST(TypeTraitsNothrowExceptionSpec, ConstructibleFromIntRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, double>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int*, int*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
  // 引用绑定不抛（std: is_nothrow_constructible<int&, int&> == true）。
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int&, int&>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
}

// CONTRACT: type_traits:B24
TEST(TypeTraitsNothrowExceptionSpec, DestructibleRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int[2][3]>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<int()>::value));
  EXPECT_TRUE((cxx14::is_destructible<int[3]>::value));
  EXPECT_FALSE((cxx14::is_destructible<void>::value));
}

// CONTRACT: type_traits:B27
TEST(TypeTraitsNothrowExceptionSpec, NothrowImpliesUsable)
{
  // nothrow 族与可用性 trait 取交（语言契约，任何档位都不得在不可用时判真）。
  EXPECT_TRUE((!cxx14::is_nothrow_default_constructible<int>::value
               || cxx14::is_default_constructible<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_constructible<int>::value
               || cxx14::is_copy_constructible<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_assignable<int>::value
               || cxx14::is_copy_assignable<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_destructible<int[2]>::value
               || cxx14::is_destructible<int[2]>::value));
}
