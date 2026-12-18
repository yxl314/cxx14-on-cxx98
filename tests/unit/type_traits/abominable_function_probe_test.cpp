// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// type_traits 单元测试 · abominable（cv 限定函数类型）在左右值探针中的边界
// （1.1.2 属性轮：ref/cv/ref-qualified trait 与左右值探针）
//
// 契约行：B30（is_convertible 无内建时「绝不硬错误」）、B01/B02/B03
// （is_constructible / is_trivially_constructible / is_nothrow_constructible）、
// B13/B14/B15（is_assignable / is_trivially_assignable / is_nothrow_assignable）、
// A39（add_lvalue_reference）/B34（add_rvalue_reference）的 abominable 形态。
//
// 回归背景（1.1.2 P0，BUG-TT-ABOMINABLE）：cv 限定函数类型（C++11 术语
// abominable function，C++98 语法也可拼写，如 `void() const`）作为转换源/
// 构造实参时，std 对全部转换/构造/赋值判定为 false；旧实现的无内建档探针在
// 未值上下文直接实例化 `declval<void() const>()`，形成“引用限定函数类型的
// 引用”而**硬错误**（违反契约 B30「绝不硬错误」）。修复：探针入口先按
// `is_abominable_function` 分派为 false，绝不实例化该 declval。
//
// 本文件在有无 `__is_convertible`/`__is_constructible` 内建的两类编译器上都
// 有效：有内建档按内建值断言 false；无内建档（GCC 4.4–12 等老编译器）走修复后
// 的探针路径——修复前这些断言所在 TU 会直接编译失败（回归面）。
// ref-qualified 形式（`void() &`/`&&` 等）是 C++11 独有语法，本 TU 保持纯
// C++98 不拼写；标准模式下的 ref-qualified 行为由 docs/验证/1.1.2/type_traits.md
// 记录的 C++11/14 探针（1054 项 std 对拍）覆盖。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

struct ProbePod
{
  int value;
};

// cv 限定函数类型（abominable）：C++98 语法可拼写（cv 限定函数类型作为类型标
// 识符）；它们不能形成引用/指针，也不能作为任何表达式的转换源。
typedef void PlainVoidFn();
typedef void ConstVoidFn() const;
typedef void VolatileVoidFn() volatile;
typedef void ConstVolatileVoidFn() const volatile;
typedef int PlainIntFn(int);
typedef int ConstIntFn(int) const;

// 0~16 元形态匹配上界内的多参数 cv 限定函数类型（探针形态匹配覆盖 0~16 元）。
typedef int Arg16Fn(int, int, int, int, int, int, int, int, int, int, int, int,
                    int, int, int, int);
typedef int ConstArg16Fn(int, int, int, int, int, int, int, int, int, int, int,
                         int, int, int, int, int) const;

} // namespace

// CONTRACT: type_traits:B30
TEST(TypeTraitsAbominableProbe, ConvertibleFromAbominableIsFalse)
{
  // std 口径：cv 限定函数类型作为 From 时 is_convertible 恒为 false
  // （C++14 内建实测全 0；C++98 无内建档旧探针在此硬错误）。
  ttfix::static_check<!cxx14::is_convertible<ConstVoidFn, void (*)()>::value>();
  ttfix::static_check<!cxx14::is_convertible<VolatileVoidFn, void (*)()>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<ConstVolatileVoidFn, void (*)()>::value>();
  ttfix::static_check<!cxx14::is_convertible<ConstVoidFn, int>::value>();
  ttfix::static_check<
      !cxx14::is_convertible<ConstVoidFn, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_convertible<ConstIntFn, int (*)(int)>::value>();
  // 目标为 abominable 函数类型同样恒假（目标形态分派）。
  ttfix::static_check<!cxx14::is_convertible<int, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_convertible<PlainVoidFn, ConstVoidFn>::value>();

  EXPECT_FALSE((cxx14::is_convertible<ConstVoidFn, void (*)()>::value));
  EXPECT_FALSE((cxx14::is_convertible<ConstVoidFn, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<ConstIntFn, int (*)(int)>::value));
}

// CONTRACT: type_traits:B30
TEST(TypeTraitsAbominableProbe, MultiArgumentAbominableProbeBoundary)
{
  // 0~16 元 cv 限定函数类型（形态匹配上界）同样不得硬错误。
  ttfix::static_check<
      !cxx14::is_convertible<ConstArg16Fn, int (*)(int, int, int, int, int, int,
                                                  int, int, int, int, int, int,
                                                  int, int, int, int)>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, ConstArg16Fn>::value>();

  EXPECT_FALSE((cxx14::is_convertible<
                ConstArg16Fn, int (*)(int, int, int, int, int, int, int, int,
                                      int, int, int, int, int, int, int,
                                      int)>::value));
}

// CONTRACT: type_traits:B01
// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B03
TEST(TypeTraitsAbominableProbe, ConstructibleWithAbominableOperandIsFalse)
{
  // 目标为 abominable 函数类型：不可构造。
  ttfix::static_check<!cxx14::is_constructible<ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_constructible<ConstVoidFn, int>::value>();
  ttfix::static_check<!cxx14::is_default_constructible<ConstVoidFn>::value>();
  // 实参为 abominable 函数类型：不存在可接受它的构造函数。
  ttfix::static_check<!cxx14::is_constructible<int, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, VolatileVoidFn>::value>();
  ttfix::static_check<!cxx14::is_constructible<ProbePod, ConstVoidFn>::value>();
  ttfix::static_check<
      !cxx14::is_constructible<ProbePod, int, ConstVoidFn>::value>();
  ttfix::static_check<
      !cxx14::is_constructible<ProbePod, ConstVoidFn, int>::value>();
  // trivial / nothrow 变体同口径。
  ttfix::static_check<!cxx14::is_trivially_constructible<
      int, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_nothrow_constructible<
      int, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_nothrow_constructible<
      ProbePod, ConstVoidFn>::value>();

  EXPECT_FALSE((cxx14::is_constructible<int, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_constructible<ProbePod, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_trivially_constructible<int, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, ConstVoidFn>::value));
}

// CONTRACT: type_traits:B13
// CONTRACT: type_traits:B14
// CONTRACT: type_traits:B15
TEST(TypeTraitsAbominableProbe, AssignableWithAbominableOperandIsFalse)
{
  ttfix::static_check<!cxx14::is_assignable<int&, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_assignable<int&, VolatileVoidFn>::value>();
  ttfix::static_check<!cxx14::is_assignable<ConstVoidFn, int>::value>();
  ttfix::static_check<!cxx14::is_assignable<ConstVoidFn, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_trivially_assignable<
      int&, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_nothrow_assignable<
      int&, ConstVoidFn>::value>();
  ttfix::static_check<!cxx14::is_copy_assignable<ConstVoidFn>::value>();

  EXPECT_FALSE((cxx14::is_assignable<int&, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_trivially_assignable<int&, ConstVoidFn>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int&, ConstVoidFn>::value));
}

// CONTRACT: type_traits:A39
// CONTRACT: type_traits:B34
TEST(TypeTraitsAbominableProbe, TransformTraitsReturnAbominableUnchanged)
{
  // 标准语义：abominable 函数类型不可引用/不可取指针 → 变换类 trait 返回自身。
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_lvalue_reference<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_rvalue_reference<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_pointer<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::remove_pointer<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::decay<ConstVoidFn>::type,
                       ConstVoidFn>::value)>();
  ttfix::static_check<cxx14::is_function<ConstVoidFn>::value>();
  ttfix::static_check<cxx14::is_function<ConstVolatileVoidFn>::value>();

  EXPECT_TRUE((cxx14::is_same<
               cxx14::add_lvalue_reference<ConstVoidFn>::type,
               ConstVoidFn>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<VolatileVoidFn>::type,
                              VolatileVoidFn>::value));
}

// CONTRACT: type_traits:B30
TEST(TypeTraitsAbominableProbe, NonAbominableConversionsStillWork)
{
  // 修复只对 abominable 源分派为假；普通函数/标量转换不受影响。
  ttfix::static_check<cxx14::is_convertible<PlainVoidFn, void (*)()>::value>();
  ttfix::static_check<cxx14::is_convertible<PlainIntFn, int (*)(int)>::value>();
  ttfix::static_check<cxx14::is_convertible<int, double>::value>();
  ttfix::static_check<cxx14::is_convertible<double, int>::value>();
  ttfix::static_check<!cxx14::is_convertible<const int*, void*>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, void (*)()>::value>();
  ttfix::static_check<cxx14::is_constructible<int, int>::value>();
  ttfix::static_check<cxx14::is_constructible<int, int>::value>();
  ttfix::static_check<cxx14::is_assignable<int&, int>::value>();
  ttfix::static_check<(cxx14::is_same<
                       cxx14::add_pointer<PlainVoidFn>::type,
                       void (*)()>::value)>();

  EXPECT_TRUE((cxx14::is_convertible<PlainVoidFn, void (*)()>::value));
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<int&, int>::value));
}
