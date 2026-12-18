// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// type_traits 单元测试 · 特殊成员 / 访问控制 / 析构判定的蕴含关系（1.1.3 修复）
//
// 契约行：A3–A4（构造族）、A5–A6（赋值族）、B13–B27（赋值/析构/属性族）、
// B22–B24（is_destructible / is_trivially_destructible / is_nothrow_destructible）、
// B28–B29（多态/抽象/虚析构）。
//
// 1.1.3 修复的三类「属性与可构造性矛盾」（std 定义：trivial/nothrow ⇒ 可行）：
//   1. is_trivially_destructible 未与 is_destructible 取交：GCC legacy
//      __has_trivial_destructor 对「析构 = delete / 不可访问的默认化析构」返回真，
//      导致不可析构类型被判平凡析构（C++14 标准模式实测 6 项失配；C++98 档可
//      表达的私有析构形态由本测试的蕴含关系锁定）；
//   2. is_nothrow/ is_trivially_{default,copy,move}_constructible 未与对应
//      is_*_constructible 取交：老编译器 legacy __has_nothrow_*/__has_trivial_*
//      对抽象类、私有析构类等不可构造类型假阳性（GCC 5–9 回退档实测）；
//   3. 同族赋值判定的一致性（C++98 档 is_assignable 的 const/引用成员假阳性为
//      契约 §2.1 已登记的方言边界——本测试用「同档」关系覆盖，不硬编码档位）。
//
// 纯 C++98，无平台/编译器/标准分支。C++11 的 =delete/=default 形态（deleted
// 析构、私有默认化析构）无法在 C++98 夹具中拼写，其回归证据见
// docs/验证/1.1.3/type_traits.md 的 C++14 标准模式探针（1617 项 0 失配）。
// 跨编译器稳定性约定：不硬编码依赖编译器能力档的非平凡类可析构值
// （GCC 保守 / Clang 精确，契约 §2.1 #3），只断言对各档均成立的关系式与
// 私有析构/私有构造的稳定形态。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

// ── 1.1.3 新增夹具：私有/受保护/默认化/抽象特殊成员（C++98 可表达形态）──
struct PrivDefault
{
private:
  PrivDefault();
public:
  int pad;
};

struct PrivCtorArg
{
private:
  PrivCtorArg(int);
public:
  int pad;
};

struct PrivTwoArg
{
private:
  PrivTwoArg(int, int);
public:
  int pad;
};

struct PrivDtor
{
  PrivDtor() {}
private:
  ~PrivDtor();
public:
  int pad;
};

struct ProtDtor
{
  ProtDtor() {}
protected:
  ~ProtDtor();
public:
  int pad;
};

struct PrivCopy
{
  PrivCopy() {}
private:
  PrivCopy(const PrivCopy&);
public:
  int pad;
};

struct ProtCopy
{
  ProtCopy() {}
protected:
  ProtCopy(const ProtCopy&);
public:
  int pad;
};

struct PrivCopyAssign
{
  PrivCopyAssign() {}
private:
  PrivCopyAssign& operator=(const PrivCopyAssign&);
public:
  int pad;
};

struct PrivConvOp
{
private:
  operator int() const;
public:
  int pad;
};

struct AbstractProtCtor
{
protected:
  AbstractProtCtor() {}
public:
  virtual void run() = 0;
  virtual ~AbstractProtCtor() {}
};

struct ImplicitIntCtor
{
  ImplicitIntCtor(int) {}
};

struct ExplicitIntCtor
{
  explicit ExplicitIntCtor(int) {}
};

struct NonTrivialDtor
{
  NonTrivialDtor() {}
  ~NonTrivialDtor() { pad = 0; }
  int pad;
};

/* 特殊成员蕴含关系：std 定义中 trivial/nothrow 属性是「可行」的加强，
 * 必须蕴含对应的可构造/可赋值/可析构判定（反之不成立）。
 * 1.1.3 前：老编译器回退档上 is_nothrow_copy_constructible<PrivDtor> 可为真
 * 而 is_copy_constructible<PrivDtor> 为假——本结构逐项锁定该矛盾不再出现。 */
template <typename T>
struct special_member_invariants
{
  static const bool trivially_dtor_implies_dtor =
      !cxx14::is_trivially_destructible<T>::value
      || cxx14::is_destructible<T>::value;
  static const bool nothrow_dtor_implies_dtor =
      !cxx14::is_nothrow_destructible<T>::value
      || cxx14::is_destructible<T>::value;

  static const bool trivially_default_implies_default =
      !cxx14::is_trivially_default_constructible<T>::value
      || cxx14::is_default_constructible<T>::value;
  static const bool nothrow_default_implies_default =
      !cxx14::is_nothrow_default_constructible<T>::value
      || cxx14::is_default_constructible<T>::value;

  static const bool trivially_copy_implies_copy =
      !cxx14::is_trivially_copy_constructible<T>::value
      || cxx14::is_copy_constructible<T>::value;
  static const bool nothrow_copy_implies_copy =
      !cxx14::is_nothrow_copy_constructible<T>::value
      || cxx14::is_copy_constructible<T>::value;

  static const bool trivially_move_implies_move =
      !cxx14::is_trivially_move_constructible<T>::value
      || cxx14::is_move_constructible<T>::value;
  static const bool nothrow_move_implies_move =
      !cxx14::is_nothrow_move_constructible<T>::value
      || cxx14::is_move_constructible<T>::value;

  static const bool trivially_copy_assign_implies_assign =
      !cxx14::is_trivially_copy_assignable<T>::value
      || cxx14::is_copy_assignable<T>::value;
  static const bool nothrow_copy_assign_implies_assign =
      !cxx14::is_nothrow_copy_assignable<T>::value
      || cxx14::is_copy_assignable<T>::value;

  static const bool trivially_move_assign_implies_assign =
      !cxx14::is_trivially_move_assignable<T>::value
      || cxx14::is_move_assignable<T>::value;
  static const bool nothrow_move_assign_implies_assign =
      !cxx14::is_nothrow_move_assignable<T>::value
      || cxx14::is_move_assignable<T>::value;
};

template <typename T>
void check_special_member_invariants()
{
  ttfix::static_check<special_member_invariants<T>::trivially_dtor_implies_dtor>();
  ttfix::static_check<special_member_invariants<T>::nothrow_dtor_implies_dtor>();
  ttfix::static_check<
      special_member_invariants<T>::trivially_default_implies_default>();
  ttfix::static_check<
      special_member_invariants<T>::nothrow_default_implies_default>();
  ttfix::static_check<
      special_member_invariants<T>::trivially_copy_implies_copy>();
  ttfix::static_check<
      special_member_invariants<T>::nothrow_copy_implies_copy>();
  ttfix::static_check<
      special_member_invariants<T>::trivially_move_implies_move>();
  ttfix::static_check<
      special_member_invariants<T>::nothrow_move_implies_move>();
  ttfix::static_check<
      special_member_invariants<T>::trivially_copy_assign_implies_assign>();
  ttfix::static_check<
      special_member_invariants<T>::nothrow_copy_assign_implies_assign>();
  ttfix::static_check<
      special_member_invariants<T>::trivially_move_assign_implies_assign>();
  ttfix::static_check<
      special_member_invariants<T>::nothrow_move_assign_implies_assign>();
}

} // namespace

// CONTRACT: type_traits:B01
// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B03
// CONTRACT: type_traits:B04
// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B06
// CONTRACT: type_traits:B07
// CONTRACT: type_traits:B08
// CONTRACT: type_traits:B09
// CONTRACT: type_traits:B10
// CONTRACT: type_traits:B11
// CONTRACT: type_traits:B12
// CONTRACT: type_traits:B22
// CONTRACT: type_traits:B23
// CONTRACT: type_traits:B24
TEST(TypeTraitsSpecialMember, SpecialMemberInvariantsAcrossFixtures)
{
  // 1.1.3 回归面：老编译器回退档上「不可构造却判不抛/平凡构造」的矛盾
  // （PrivDtor 的 is_nothrow_copy_constructible、Abstract 的 nothrow_default /
  // nothrow_copy）在下列夹具上必须消失；非平凡/抽象/私有析构类优先排列。
  check_special_member_invariants<PrivDtor>();
  check_special_member_invariants<ProtDtor>();
  check_special_member_invariants<ttfix::Abstract>();
  check_special_member_invariants<AbstractProtCtor>();
  check_special_member_invariants<ttfix::VirtualDtor>();
  check_special_member_invariants<NonTrivialDtor>();
  check_special_member_invariants<ttfix::UserDtor>();
  check_special_member_invariants<ttfix::Poly>();
  check_special_member_invariants<PrivDefault>();
  check_special_member_invariants<PrivCtorArg>();
  check_special_member_invariants<PrivCopy>();
  check_special_member_invariants<ProtCopy>();
  check_special_member_invariants<ttfix::NoCopy>();
  check_special_member_invariants<PrivCopyAssign>();
  check_special_member_invariants<PrivConvOp>();
  check_special_member_invariants<ttfix::ConstMember>();
  check_special_member_invariants<ttfix::RefMember>();
  check_special_member_invariants<ttfix::InaccessibleDerived>();
  check_special_member_invariants<int[3]>();
  check_special_member_invariants<int *>();
  check_special_member_invariants<int>();
  check_special_member_invariants<double>();
  check_special_member_invariants<ttfix::Empty>();
  check_special_member_invariants<ttfix::NonEmpty>();

  // 私有/受保护析构：不可析构且不平凡（GCC 5–9 回退档旧实现判平凡真——
  // 1.1.3 修复后各档一致为假）。
  ttfix::static_check<!cxx14::is_destructible<PrivDtor>::value>();
  ttfix::static_check<!cxx14::is_destructible<ProtDtor>::value>();
  ttfix::static_check<!cxx14::is_trivially_destructible<PrivDtor>::value>();
  ttfix::static_check<!cxx14::is_trivially_destructible<ProtDtor>::value>();
  ttfix::static_check<!cxx14::is_nothrow_destructible<PrivDtor>::value>();
  ttfix::static_check<!cxx14::is_nothrow_destructible<ProtDtor>::value>();
  EXPECT_FALSE((cxx14::is_destructible<PrivDtor>::value));
  EXPECT_FALSE((cxx14::is_destructible<ProtDtor>::value));
  EXPECT_FALSE((cxx14::is_trivially_destructible<PrivDtor>::value));
  EXPECT_FALSE((cxx14::is_trivially_destructible<ProtDtor>::value));

  // 平凡析构（含隐式公共平凡析构的私有构造类）仍判真。
  ttfix::static_check<cxx14::is_destructible<PrivCtorArg>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<PrivCtorArg>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<int>::value>();
}

// CONTRACT: type_traits:B01
// CONTRACT: type_traits:B02
// CONTRACT: type_traits:B03
// CONTRACT: type_traits:B04
// CONTRACT: type_traits:B05
// CONTRACT: type_traits:B06
// CONTRACT: type_traits:B07
// CONTRACT: type_traits:B08
// CONTRACT: type_traits:B09
// CONTRACT: type_traits:B10
// CONTRACT: type_traits:B11
// CONTRACT: type_traits:B12
TEST(TypeTraitsSpecialMember, ConstructibleInvariantsAcrossFixtures)
{
  check_special_member_invariants<ImplicitIntCtor>();
  check_special_member_invariants<ExplicitIntCtor>();
  check_special_member_invariants<ttfix::WithDefaultCtor>();
  check_special_member_invariants<ttfix::WithIntCtor>();
  check_special_member_invariants<ttfix::NoDefaultCtor>();
  check_special_member_invariants<ttfix::UserCopyCtor>();
  check_special_member_invariants<ttfix::UserCopyAssign>();
  check_special_member_invariants<ttfix::ImplicitIntCtor>();
  check_special_member_invariants<ttfix::ExplicitIntCtorForConv>();
  check_special_member_invariants<ttfix::MemberHolder>();
  check_special_member_invariants<ttfix::PrivateBase>();
  check_special_member_invariants<ttfix::PrivateDerived>();
  check_special_member_invariants<ttfix::InaccessibleBase>();
  check_special_member_invariants<ttfix::InaccessibleDerived>();

  // 私有构造/抽象/多实参私有构造：不可默认构造，但析构平凡可访问。
  ttfix::static_check<!cxx14::is_default_constructible<PrivDefault>::value>();
  ttfix::static_check<!cxx14::is_default_constructible<PrivCtorArg>::value>();
  ttfix::static_check<!cxx14::is_default_constructible<ttfix::Abstract>::value>();
  ttfix::static_check<!
      cxx14::is_default_constructible<AbstractProtCtor>::value>();
  ttfix::static_check<!cxx14::is_constructible<PrivTwoArg, int, int>::value>();
  ttfix::static_check<!cxx14::is_constructible<PrivDefault>::value>();
  EXPECT_FALSE((cxx14::is_default_constructible<PrivDefault>::value));
  EXPECT_FALSE((cxx14::is_default_constructible<PrivCtorArg>::value));
  EXPECT_FALSE((cxx14::is_constructible<PrivTwoArg, int, int>::value));

  // 显式/隐式单参构造的隐式转换边界（跨档稳定）。
  ttfix::static_check<cxx14::is_constructible<ImplicitIntCtor, int>::value>();
  ttfix::static_check<cxx14::is_convertible<int, ImplicitIntCtor>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, ExplicitIntCtor>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, PrivDefault>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, AbstractProtCtor>::value>();
}

// CONTRACT: type_traits:B13
// CONTRACT: type_traits:B14
// CONTRACT: type_traits:B15
// CONTRACT: type_traits:B16
// CONTRACT: type_traits:B17
// CONTRACT: type_traits:B18
// CONTRACT: type_traits:B19
// CONTRACT: type_traits:B20
// CONTRACT: type_traits:B21
TEST(TypeTraitsSpecialMember, AssignableInvariantsAcrossFixtures)
{
  check_special_member_invariants<ttfix::Empty>();
  check_special_member_invariants<ttfix::WithDefaultCtor>();
  check_special_member_invariants<ttfix::UserCopyAssign>();
  check_special_member_invariants<ttfix::Base>();
  check_special_member_invariants<ttfix::Derived>();
  check_special_member_invariants<ttfix::PrivateDerived>();
  check_special_member_invariants<ttfix::InaccessibleDerived>();
  check_special_member_invariants<NonTrivialDtor>();
  check_special_member_invariants<AbstractProtCtor>();

  // 私有赋值运算符：表达式 SFINAE 档（GCC 5+ / 内建档）判假；GCC 4.4–4.9 非表达式
  // 档沿用「同型赋值乐观判真」旧近似（B 类，见 docs/验证/1.1.4/type_traits.md）。
  // 这里锁「is_assignable 与 is_copy_assignable 同档」的跨编译器稳定关系，不硬编码
  // 绝对档位（GCC 4.4/4.8 实测为真、GCC 5–15 为假，两者相等均成立）。
  ttfix::static_check<
      static_cast<bool>(
          cxx14::is_assignable<PrivCopyAssign &, const PrivCopyAssign &>::value)
      == static_cast<bool>(cxx14::is_copy_assignable<PrivCopyAssign>::value)>();
  ttfix::static_check<
      static_cast<bool>(
          cxx14::is_assignable<PrivCopyAssign &, PrivCopyAssign &>::value)
      == static_cast<bool>(cxx14::is_copy_assignable<PrivCopyAssign>::value)>();
  EXPECT_EQ(
      static_cast<bool>(
          cxx14::is_assignable<PrivCopyAssign &, const PrivCopyAssign &>::value),
      static_cast<bool>(cxx14::is_copy_assignable<PrivCopyAssign>::value));

  // 私有拷贝类：拷贝/赋值关系按「同档」约束（契约 §2.1 方言边界，不锁档位）。
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_constructible<PrivCopy>::value)
      == static_cast<bool>(
             cxx14::is_constructible<PrivCopy, const PrivCopy &>::value)>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_constructible<ProtCopy>::value)
      == static_cast<bool>(
             cxx14::is_constructible<ProtCopy, const ProtCopy &>::value)>();
  ttfix::static_check<
      static_cast<bool>(cxx14::is_copy_assignable<ttfix::NoCopy>::value)
      == static_cast<bool>(
             cxx14::is_assignable<ttfix::NoCopy &, const ttfix::NoCopy &>::value)>();
}

// CONTRACT: type_traits:B23
// CONTRACT: type_traits:B24
TEST(TypeTraitsSpecialMember, BoundedArrayTrivialDestructibleRecurses)
{
  // 已知界数组按元素递归（元素不可析构/非平凡 → 数组对应判假）。
  ttfix::static_check<cxx14::is_trivially_destructible<int[2][3]>::value>();
  ttfix::static_check<cxx14::is_destructible<int[2][3]>::value>();
  ttfix::static_check<!cxx14::is_trivially_destructible<PrivDtor[2]>::value>();
  ttfix::static_check<!cxx14::is_destructible<PrivDtor[2]>::value>();
  ttfix::static_check<!cxx14::is_trivially_destructible<ProtDtor[2]>::value>();
  ttfix::static_check<!cxx14::is_trivially_destructible<NonTrivialDtor[2]>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_destructible<ttfix::UserDtor[2]>::value>();
  EXPECT_FALSE((cxx14::is_trivially_destructible<PrivDtor[2]>::value));
  EXPECT_FALSE((cxx14::is_trivially_destructible<NonTrivialDtor[2]>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<int[2][3]>::value));
}
