// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// type_traits 单元测试 · explicit / safe-bool / 隐式转换 / move-only 边界（1.1.4）
//
// 契约行：B30（is_convertible：仅隐式转换，explicit 构造/转换函数不参与）、
// B01（is_constructible：直接初始化，explicit 参与）、B07（is_copy_constructible）、
// B13（is_assignable）、B02/B04/B08（trivial 族与可行判定取交）。
//
// 覆盖维度（接口属性审查范围 §2.2 / §2.12）：
//   1. **safe-bool 惯用法**（C++98 可表达形态：`operator 成员函数指针()` + `operator!`）：
//      `is_convertible<SafeBool, bool>` 为真（用户转换到成员函数指针 + 标准指针→bool），
//      但不可转换为 `int`/`long`/`void*`（非 bool 目标不享受指针→bool 捷径）；
//      const 成员函数指针形态同理；`is_constructible<bool, SafeBool>` 真、
//      `is_constructible<void*, SafeBool>` 假、`is_assignable<bool&, SafeBool>` 真；
//   2. **隐式转换运算符**：`operator int()` → int/double 可转换；`operator bool()` →
//      bool/int 可转换；`operator void*()` → void* 可转换但 int 不可；模板转换运算符
//      可推导到 int/const char*；链式两级用户转换（TwoStep→IntConv→int）不合法；
//   3. **explicit 边界**：`explicit` 单参构造：`is_convertible<int, ExplicitCtor>` 假、
//      隐式构造对照为真；`is_assignable<ExplicitCtor&, int>` 假（赋值实参不走 explicit
//      转换）、`<ExplicitCtor&, ExplicitCtor>` 真；`explicit` 拷贝构造：直接初始化
//      `is_constructible<ExplicitCopy, const ExplicitCopy&>` 与 `is_copy_constructible`
//      均为真（explicit 拷贝构造可用于直接初始化）；
//   4. **非类目标直接初始化**：数组→指针（`is_constructible<int*, int[3]>`）、
//      函数→函数指针（`is_constructible<void(*)(), void()>`）标准退化；
//   5. **move-only 边界（C++98 可表达面）**：私有拷贝类 `NoCopy` 的
//      `is_convertible`/`is_constructible` 与 `is_copy_constructible` 同档关系
//      （C++11+ 的真实 rvalue/move-only 语义由 docs/验证/1.1.4/type_traits.md 的
//      C++11/14 探针覆盖；C++98 单元测试不拼写 `T&&`/`= delete`）。
//
// 纯 C++98，无平台/编译器/标准分支。老编译器非表达式档（GCC 4.4–4.9）的
// 已知 B 边界（显式拷贝构造 is_convertible 乐观判真、GCC 4.4 私有拷贝乐观判真、
// `is_constructible<ExplicitCtor,int>` 假阴性）不在此锁死绝对档位，只在
// docs/验证/1.1.4/type_traits.md 登记；本测试所有断言在 GCC 4.4/4.8/5/7/9/11/15
// 与 Clang 上一致成立。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

struct SafeBool
{
  typedef void (SafeBool::*safe_bool)();
  operator safe_bool() const { return 0; }
  bool operator!() const { return true; }
};

struct SafeBoolConst
{
  typedef void (SafeBoolConst::*safe_bool)() const;
  operator safe_bool() const { return 0; }
};

struct VoidPtrConv
{
  operator void *() const { return 0; }
};

struct IntConv
{
  operator int() const { return 0; }
};

struct BoolConv
{
  operator bool() const { return true; }
};

struct TwoStep
{
  operator IntConv() const { return IntConv(); }
};

struct TemplConv
{
  template <typename T>
  operator T() const
  {
    return T();
  }
};

struct ImplicitCtor
{
  ImplicitCtor(int) {}
};

struct ExplicitCtor
{
  explicit ExplicitCtor(int) {}
};

struct ExplicitCopy
{
  ExplicitCopy() {}
  explicit ExplicitCopy(const ExplicitCopy &) {}
  ExplicitCopy &operator=(const ExplicitCopy &) { return *this; }
};

struct Copyable
{
  Copyable() {}
  Copyable(const Copyable &) {}
  Copyable &operator=(const Copyable &) { return *this; }
};

struct NoCopy
{
  NoCopy() {}

private:
  NoCopy(const NoCopy &);
  NoCopy &operator=(const NoCopy &);
};

struct Base98
{
};

struct Derived98 : Base98
{
};

// 转换蕴含构造：std 中「可隐式转换到 T」必然「可由该源构造 T」。
template <typename From, typename To>
struct convertible_implies_constructible
{
  static const bool value =
      !cxx14::is_convertible<From, To>::value
      || cxx14::is_constructible<To, From>::value;
};

} // namespace

// CONTRACT: type_traits:B30
// CONTRACT: type_traits:B01
// CONTRACT: type_traits:B13
TEST(TypeTraitsExplicitSafeBool, SafeBoolIdiomConversions)
{
  // safe-bool：可转换到 bool（成员函数指针 + 指针→bool 标准转换），其它目标不可。
  ttfix::static_check<cxx14::is_convertible<SafeBool, bool>::value>();
  ttfix::static_check<cxx14::is_convertible<SafeBool &, bool>::value>();
  ttfix::static_check<cxx14::is_convertible<const SafeBool &, bool>::value>();
  ttfix::static_check<!cxx14::is_convertible<SafeBool, int>::value>();
  ttfix::static_check<!cxx14::is_convertible<SafeBool, long>::value>();
  ttfix::static_check<!cxx14::is_convertible<SafeBool, void *>::value>();
  ttfix::static_check<!cxx14::is_convertible<bool, SafeBool>::value>();
  ttfix::static_check<cxx14::is_convertible<SafeBoolConst, bool>::value>();
  ttfix::static_check<cxx14::is_constructible<bool, SafeBool>::value>();
  ttfix::static_check<cxx14::is_constructible<bool, SafeBoolConst>::value>();
  ttfix::static_check<!cxx14::is_constructible<void *, SafeBool>::value>();
  ttfix::static_check<cxx14::is_convertible<SafeBool, SafeBool>::value>();

  // 赋值：safe-bool 可赋给 bool&，不可赋给 int&。
  ttfix::static_check<cxx14::is_assignable<bool &, SafeBool>::value>();
  ttfix::static_check<!cxx14::is_assignable<int &, SafeBool>::value>();

  // 蕴含关系。
  ttfix::static_check<convertible_implies_constructible<SafeBool, bool>::value>();
  ttfix::static_check<
      convertible_implies_constructible<SafeBoolConst, bool>::value>();

  EXPECT_TRUE((cxx14::is_convertible<SafeBool, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<SafeBool, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<bool, SafeBool>::value));
  EXPECT_TRUE((cxx14::is_assignable<bool &, SafeBool>::value));
  EXPECT_FALSE((cxx14::is_assignable<int &, SafeBool>::value));
}

// CONTRACT: type_traits:B30
// CONTRACT: type_traits:B01
TEST(TypeTraitsExplicitSafeBool, ImplicitConversionOperatorsAndChains)
{
  // operator int() / operator bool() / operator void*()。
  ttfix::static_check<cxx14::is_convertible<IntConv, int>::value>();
  ttfix::static_check<cxx14::is_convertible<IntConv, double>::value>();
  ttfix::static_check<cxx14::is_convertible<IntConv, bool>::value>();
  ttfix::static_check<!cxx14::is_convertible<IntConv, void *>::value>();
  ttfix::static_check<cxx14::is_constructible<int, IntConv>::value>();
  ttfix::static_check<cxx14::is_convertible<BoolConv, bool>::value>();
  ttfix::static_check<cxx14::is_convertible<BoolConv, int>::value>();
  ttfix::static_check<cxx14::is_convertible<VoidPtrConv, void *>::value>();
  ttfix::static_check<!cxx14::is_convertible<VoidPtrConv, int>::value>();
  ttfix::static_check<cxx14::is_constructible<void *, VoidPtrConv>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, VoidPtrConv>::value>();

  // 链式两级用户定义转换不合法（TwoStep → IntConv → int）。
  ttfix::static_check<!cxx14::is_convertible<TwoStep, int>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, TwoStep>::value>();
  ttfix::static_check<cxx14::is_convertible<TwoStep, IntConv>::value>();

  // 模板转换运算符按目标类型推导。
  ttfix::static_check<cxx14::is_convertible<TemplConv, int>::value>();
  ttfix::static_check<cxx14::is_convertible<TemplConv, const char *>::value>();
  ttfix::static_check<cxx14::is_constructible<int, TemplConv>::value>();

  // 非类目标直接初始化：数组→指针、函数→函数指针（标准退化）。
  ttfix::static_check<cxx14::is_constructible<int *, int[3]>::value>();
  ttfix::static_check<cxx14::is_constructible<void (*)(), void()>::value>();
  ttfix::static_check<cxx14::is_convertible<int[3], int *>::value>();
  ttfix::static_check<cxx14::is_convertible<void(), void (*)()>::value>();

  ttfix::static_check<convertible_implies_constructible<IntConv, int>::value>();
  ttfix::static_check<convertible_implies_constructible<IntConv, double>::value>();
  ttfix::static_check<convertible_implies_constructible<BoolConv, int>::value>();
  ttfix::static_check<convertible_implies_constructible<VoidPtrConv, void *>::value>();
  ttfix::static_check<convertible_implies_constructible<TemplConv, int>::value>();
  ttfix::static_check<convertible_implies_constructible<TemplConv, const char *>::value>();

  EXPECT_TRUE((cxx14::is_convertible<IntConv, double>::value));
  EXPECT_FALSE((cxx14::is_convertible<TwoStep, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<TemplConv, const char *>::value));
  EXPECT_TRUE((cxx14::is_constructible<int *, int[3]>::value));
  EXPECT_TRUE((cxx14::is_constructible<void (*)(), void()>::value));
}

// CONTRACT: type_traits:B30
// CONTRACT: type_traits:B01
// CONTRACT: type_traits:B07
// CONTRACT: type_traits:B13
TEST(TypeTraitsExplicitSafeBool, ExplicitCtorAndCopyBoundaries)
{
  // explicit 单参构造：不参与隐式转换，但可赋值性/隐式构造对照正确。
  ttfix::static_check<cxx14::is_convertible<int, ImplicitCtor>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, ExplicitCtor>::value>();
  ttfix::static_check<cxx14::is_constructible<ImplicitCtor, int>::value>();
  ttfix::static_check<cxx14::is_assignable<ImplicitCtor &, int>::value>();
  ttfix::static_check<!cxx14::is_assignable<ExplicitCtor &, int>::value>();
  ttfix::static_check<cxx14::is_assignable<ExplicitCtor &, ExplicitCtor>::value>();

  // explicit 拷贝构造：可用于直接初始化 → 可拷贝构造真；拷贝构造同一性
  // （is_constructible<T,const T&> 与 is_copy_constructible 同档）。
  ttfix::static_check<cxx14::is_copy_constructible<ExplicitCopy>::value>();
  ttfix::static_check<
      cxx14::is_constructible<ExplicitCopy, const ExplicitCopy &>::value>();
  ttfix::static_check<cxx14::is_copy_constructible<Copyable>::value>();
  ttfix::static_check<
      cxx14::is_constructible<Copyable, const Copyable &>::value>();

  // move-only 边界（C++98 可表达面）：私有拷贝类的「可转换/可构造」与
  // is_copy_constructible 同档（GCC 4.4 复制探针乐观真 / GCC 5+ 与内建档精确假，
  // 两侧关系一致；C++11+ 的 rvalue 语义见验证报告探针）。
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_constructible<NoCopy>::value)
      == static_cast<bool>(
             cxx14::is_constructible<NoCopy, const NoCopy &>::value)>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_constructible<NoCopy>::value)
      == static_cast<bool>(cxx14::is_convertible<NoCopy &, NoCopy>::value)>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_constructible<Copyable>::value)
      == static_cast<bool>(cxx14::is_constructible<Copyable, const Copyable &>::value)>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_constructible<Copyable>::value)
      == static_cast<bool>(cxx14::is_convertible<Copyable &, Copyable>::value)>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_constructible<ExplicitCopy>::value)
      == static_cast<bool>(
             cxx14::is_constructible<ExplicitCopy, const ExplicitCopy &>::value)>();

  // 公开基类转换边界：派生→基类可隐式转换；基类→派生不可。
  ttfix::static_check<cxx14::is_convertible<Derived98 &, Base98>::value>();
  ttfix::static_check<cxx14::is_convertible<Derived98 *, Base98 *>::value>();
  ttfix::static_check<cxx14::is_convertible<Derived98 &, Base98 &>::value>();
  ttfix::static_check<!cxx14::is_convertible<Base98 *, Derived98 *>::value>();
  ttfix::static_check<!cxx14::is_convertible<Base98 &, Derived98 &>::value>();

  // 蕴含关系：可隐式转换到类类型 ⇒ 可由该源构造。
  ttfix::static_check<
      convertible_implies_constructible<int, ImplicitCtor>::value>();
  ttfix::static_check<
      convertible_implies_constructible<const Copyable &, Copyable>::value>();
  ttfix::static_check<
      convertible_implies_constructible<Derived98 &, Base98>::value>();

  EXPECT_TRUE((cxx14::is_convertible<int, ImplicitCtor>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, ExplicitCtor>::value));
  EXPECT_FALSE((cxx14::is_assignable<ExplicitCtor &, int>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<ExplicitCopy>::value));
  EXPECT_TRUE((cxx14::is_convertible<Derived98 *, Base98 *>::value));
  EXPECT_FALSE((cxx14::is_convertible<Base98 *, Derived98 *>::value));
}
