// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 模块 ref 属性 1.1.2 回归测试：construct 的左右值转发边界。
//
// C++14 变参构造 `new T(args...)` 的实参来自普通表达式：非 const 左值保持
// 左值、右值保持右值。C++98 无转发引用，本库以两族重载近似：
//   * 左值族（1.1.2 新增）：非 const 左值实参按引用（`A&`/`volatile A&`/
//     `A(&)[N]`/成员指针 `M&`）传给目标构造函数，对齐 C++14 对左值的折叠；
//   * const& 族（原有）：右值与 const 左值按 `const A&` 绑定（不模拟移动）。
// 本文件锁定左值族的正例、`paramN`/`lparamN` 类型契约与既有语义回归。
//
// 契约行：docs/test-contract/variadic.md #16 / #19 / #20 / #21 / #22 / #24 /
// #25 / #26。
// 只包含模块聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_targets.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

// 目标构造函数要求非 const 左值引用：C++14 `new T(lvalue)` 可直接构造。
struct IntRefTarget
{
  explicit IntRefTarget(int &r) : pointer(&r) { ++r; }
  int *pointer;
};

// 8 元全非 const 引用：左值族应逐位按 A& 传递。
struct EightRefTarget
{
  EightRefTarget(int &a1, int &a2, int &a3, int &a4, int &a5, int &a6,
                 int &a7, int &a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
  int sum;
};

// 数组非 const 引用：对齐 C++14 对数组左值的折叠（不再统一加 const）。
struct ArrayRefTarget
{
  explicit ArrayRefTarget(int (&a)[3]) : first(0)
  {
    a[0] = 9;    // 经非 const 引用写穿
    first = a[0];
  }
  int first;
};

// volatile 非 const 引用：对齐 C++14 对 volatile 左值的折叠。
struct VolatileRefTarget
{
  explicit VolatileRefTarget(volatile int &v) : read(0)
  {
    v = 7;      // 经 volatile 非 const 引用写穿
    read = v;
  }
  int read;
};

struct C
{
  int member;
};

// 成员指针非 const 引用。
struct MemberPtrRefTarget
{
  explicit MemberPtrRefTarget(int C::*&pm) : pointer(pm) {}
  int C::*pointer;
};

// 类类型非 const 引用。
struct Widget
{
  int value;
  Widget() : value(0) {}
};

struct WidgetRefTarget
{
  explicit WidgetRefTarget(Widget &w) : pointer(&w) { w.value = 5; }
  Widget *pointer;
};

// 右值/const 左值路径（const& 族）回归：只读绑定。
struct ConstRefTarget
{
  explicit ConstRefTarget(const int &v) : value(v) {}
  int value;
};

// 按值目标：左值实参经引用族传入后仍恰好一次拷贝。
struct CopySink
{
  explicit CopySink(vtest::CopyCounter c) : copies(vtest::copy_ctor_count()),
                                            value(c.value) {}
  int copies;
  int value;
};

// 按值接收两元目标（混合左右值实参的 const& 族回退用例）。
struct TwoInts
{
  explicit TwoInts(int a, int b) : first(a), second(b) {}
  int first;
  int second;
};

} // namespace

// CONTRACT: variadic:21
// CONTRACT: variadic:22
// 值元素 + 非 const 左值实参：目标要求 `int&` 时可构造（C++14 `new T(lvalue)`
// 语义；1.1.2 前 const& 族无法绑定 int&，该合法构造被拒绝）。
TEST(VariadicLValueForward, ValueLvalueToNonConstReference)
{
  int value = 1;
  IntRefTarget *p =
      cxx14::variadic::construct<IntRefTarget,
                                 cxx14::typelist<int> >::apply(value);
  EXPECT_TRUE(p->pointer == &value);
  EXPECT_EQ(2, value); // 构造函数内写穿原对象
  delete p;

  // 显式 const 左值实参：只应走 const& 族（本例目标要求 int&，故不提供该用例；
  // 由 const& 族正例在 variadic_forward_test 覆盖）。
}

// CONTRACT: variadic:21
// 8 元全非 const 左值：逐位以 A& 传入（对齐转发折叠）。
TEST(VariadicLValueForward, EightLvalueReferences)
{
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;
  typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
      cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
      cxx14::typelist<int, cxx14::typelist<int> > > > > > > > eight_ints;
  EightRefTarget *p =
      cxx14::variadic::construct<EightRefTarget, eight_ints>::apply(
          a1, a2, a3, a4, a5, a6, a7, a8);
  EXPECT_EQ(36, p->sum);
  delete p;
}

// CONTRACT: variadic:24
// 数组元素 + 非 const 数组左值：目标可用 `int(&)[3]` 接收（1.1.2 前只有
// `const int(&)[3]`）。
TEST(VariadicLValueForward, ArrayLvalueNonConstReference)
{
  int array[3] = {1, 2, 3};
  ArrayRefTarget *p =
      cxx14::variadic::construct<ArrayRefTarget,
                                 cxx14::typelist<int[3]> >::apply(array);
  EXPECT_EQ(9, p->first); // 构造函数内写穿数组
  EXPECT_EQ(9, array[0]);
  delete p;
}

// CONTRACT: variadic:25
// volatile 元素 + volatile 左值：目标可用 `volatile int&` 接收。
TEST(VariadicLValueForward, VolatileLvalueNonConstReference)
{
  volatile int value = 1;
  VolatileRefTarget *p =
      cxx14::variadic::construct<VolatileRefTarget,
                                 cxx14::typelist<volatile int> >::apply(value);
  EXPECT_EQ(7, p->read);
  EXPECT_EQ(7, value);
  delete p;
}

// CONTRACT: variadic:26
// 成员指针元素 + 非 const 成员指针左值：目标可用 `int C::*&` 接收。
TEST(VariadicLValueForward, MemberPointerLvalueReference)
{
  int C::*pointer = &C::member;
  MemberPtrRefTarget *p =
      cxx14::variadic::construct<MemberPtrRefTarget,
                                 cxx14::typelist<int C::*> >::apply(pointer);
  EXPECT_TRUE(p->pointer == &C::member);
  delete p;
}

// CONTRACT: variadic:21
// 类类型元素 + 非 const 类左值：目标可用 `Widget&` 接收并写穿。
TEST(VariadicLValueForward, ClassLvalueReference)
{
  Widget widget;
  WidgetRefTarget *p =
      cxx14::variadic::construct<WidgetRefTarget,
                                 cxx14::typelist<Widget> >::apply(widget);
  EXPECT_TRUE(p->pointer == &widget);
  EXPECT_EQ(5, widget.value);
  delete p;
}

// CONTRACT: variadic:21
// 右值/const 左值仍走 const& 族：目标按 `const int&` 只读绑定。
TEST(VariadicLValueForward, RvalueAndConstLvalueStayConstReference)
{
  ConstRefTarget *from_rvalue =
      cxx14::variadic::construct<ConstRefTarget,
                                 cxx14::typelist<int> >::apply(42);
  EXPECT_EQ(42, from_rvalue->value);
  delete from_rvalue;

  const int const_value = 7;
  ConstRefTarget *from_const_lvalue =
      cxx14::variadic::construct<ConstRefTarget,
                                 cxx14::typelist<int> >::apply(const_value);
  EXPECT_EQ(7, from_const_lvalue->value);
  delete from_const_lvalue;
}

// CONTRACT: variadic:21
// 目标按值接收时：左值实参经引用族传入后恰好一次拷贝（转发折叠不改变拷贝数）。
TEST(VariadicLValueForward, LvalueByValueOneCopy)
{
  vtest::CopyCounter source(42);
  vtest::reset_copy_ctor_count();
  CopySink *p =
      cxx14::variadic::construct<CopySink,
                                 cxx14::typelist<vtest::CopyCounter> >::apply(
          source);
  EXPECT_EQ(1, vtest::copy_ctor_count());
  EXPECT_EQ(42, p->value);
  delete p;
}

// CONTRACT: variadic:19
// 左值族同样覆盖 in_place 路径（就地构造 + 非 const 引用形参）。
TEST(VariadicLValueForward, InPlaceLvalueReference)
{
  int value = 10;
  vtest::storage<IntRefTarget> storage;
  IntRefTarget *p =
      cxx14::variadic::construct<IntRefTarget, cxx14::typelist<int> >::in_place(
          storage.address(), value);
  EXPECT_EQ(storage.address(), static_cast<void *>(p));
  EXPECT_TRUE(p->pointer == &value);
  EXPECT_EQ(11, value);
  p->~IntRefTarget();
}

// CONTRACT: variadic:20
// 公开元数据类型契约：`paramN` 仍为 `const A&`（右值/const 左值族）；1.1.2
// 新增 `lparamN`（`A&` 左值族），二者共存。
TEST(VariadicLValueForward, ParamTypedefs)
{
  typedef cxx14::variadic::construct<IntRefTarget,
                                     cxx14::typelist<int> > target_construct;
  EXPECT_TRUE((cxx14::is_same<target_construct::param1, const int &>::value));
  EXPECT_TRUE((cxx14::is_same<target_construct::lparam1, int &>::value));

  typedef cxx14::variadic::construct<ConstRefTarget,
                                     cxx14::typelist<const int> > const_element;
  EXPECT_TRUE((cxx14::is_same<const_element::param1, const int &>::value));
  EXPECT_TRUE((cxx14::is_same<const_element::lparam1, const int &>::value));
}

// CONTRACT: variadic:21
// 混合左值/右值实参的既有近似（登记 B）：全部落 const& 族。目标按值接收时
// 仍可构造（引用族不模拟逐位置转发折叠）。
TEST(VariadicLValueForward, MixedLvalueRvalueFallback)
{
  int left = 3;
  typedef cxx14::typelist<int, cxx14::typelist<int> > two_ints;
  TwoInts *p =
      cxx14::variadic::construct<TwoInts, two_ints>::apply(left, 4);
  EXPECT_EQ(3, p->first);
  EXPECT_EQ(4, p->second);
  delete p;
}
