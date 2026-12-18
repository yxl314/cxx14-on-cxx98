// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// type_traits 单元测试 · const / volatile / mutable 属性族（1.1.1 属性轮）
//
// 契约行：A21/A22（is_const / is_volatile 顶层 cv 判定）、A32–A37
// （remove_const / remove_volatile / remove_cv / add_const / add_volatile /
// add_cv）、A29–A31（integral_constant 的 const 对象/const 引用可用性与
// const 成员函数）。
//
// 覆盖维度（接口属性审查范围 §2.1 / §2.11 / §3）：
//   1. is_const / is_volatile 的**顶层 cv** 语义：指针自身 vs 指向对象、
//      引用（cv 对引用无意义）、数组（cv 作用于元素）、函数类型 / 成员指针；
//   2. remove_* / add_* cv 变换：引用与函数类型不变、数组按元素、指针顶层；
//   3. const / volatile 数据成员与 mutable 数据成员对类型属性/可赋值性的影响；
//   4. **const 对象 / const 引用**上的 trait 载体调用（integral_constant 的
//      转换运算符与 operator() 均为 const 成员，const 成员函数指针可取证）。
//
// 只使用公开聚合头；类型同一性用 cxx14::is_same 断言。跨编译器/能力档差异
// （无 __is_assignable 内建的老编译器）以「关系断言」覆盖，不硬编码单档取值。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

struct CvPod
{
  int x;
};

struct CvPoly
{
  virtual ~CvPoly() {}
};

// mutable 数据成员：const 成员函数内可修改，不改变类类型的 cv 属性。
struct MutableBox
{
  mutable int cached;
  int plain;
};

typedef int CvArray3[3];
typedef const int ConstCvArray3[3];
typedef volatile int VolatileCvArray3[3];
typedef const volatile int ConstVolatileCvArray3[3];

typedef void CvFunction();

struct CvMemberHolder
{
  int data;
  void method() {}
  int const_method() const { return 0; }
};

typedef int (CvMemberHolder::*MemberDataPtr);
typedef int (CvMemberHolder::* const ConstMemberDataPtr);
typedef int (CvMemberHolder::*MemberFunctionPtr)();
typedef int (CvMemberHolder::* const ConstMemberFunctionPtr)();
typedef int (CvMemberHolder::*ConstQualifiedMemberFunctionPtr)() const;
typedef int (CvMemberHolder::* const ConstQualifiedConstMemberFunctionPtr)() const;

} // namespace

// CONTRACT: type_traits:A21
// CONTRACT: type_traits:A22
TEST(TypeTraitsCv, IsConstAndIsVolatileTopLevel)
{
  // 标量：cv 是顶层属性。
  ttfix::static_check<cxx14::is_const<const int>::value>();
  ttfix::static_check<!cxx14::is_const<int>::value>();
  ttfix::static_check<!cxx14::is_const<volatile int>::value>();
  ttfix::static_check<cxx14::is_const<const volatile int>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile int>::value>();
  ttfix::static_check<!cxx14::is_volatile<int>::value>();
  ttfix::static_check<!cxx14::is_volatile<const int>::value>();
  ttfix::static_check<cxx14::is_volatile<const volatile int>::value>();

  // void 的 cv 形态。
  ttfix::static_check<cxx14::is_const<const void>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile void>::value>();
  ttfix::static_check<cxx14::is_const<const volatile void>::value>();
  ttfix::static_check<cxx14::is_volatile<const volatile void>::value>();

  // 类 / 枚举：cv 作用于类型本身。
  ttfix::static_check<cxx14::is_const<const CvPod>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile CvPod>::value>();
  ttfix::static_check<cxx14::is_const<const ttfix::Color>::value>();
  ttfix::static_check<!cxx14::is_volatile<ttfix::Color>::value>();

  EXPECT_TRUE(cxx14::is_const<const int>::value);
  EXPECT_FALSE(cxx14::is_const<volatile int>::value);
  EXPECT_TRUE(cxx14::is_volatile<const volatile int>::value);
  EXPECT_FALSE(cxx14::is_volatile<const int>::value);
}

// CONTRACT: type_traits:A21
// CONTRACT: type_traits:A22
TEST(TypeTraitsCv, CvOnPointersDistinguishesPointee)
{
  // 指针的顶层 cv（int* const）才是 is_const；指向 const 对象的指针不是
  // const 指针 —— 这是 C++14 [meta.unary.prop] 的顶层 cv 口径。
  ttfix::static_check<cxx14::is_const<int* const>::value>();
  ttfix::static_check<!cxx14::is_const<const int*>::value>();
  ttfix::static_check<cxx14::is_const<const int* const>::value>();
  ttfix::static_check<cxx14::is_volatile<int* volatile>::value>();
  ttfix::static_check<!cxx14::is_volatile<volatile int*>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile int* volatile>::value>();
  ttfix::static_check<cxx14::is_const<const volatile int* const volatile>::value>();

  // 成员指针的顶层 cv。
  ttfix::static_check<cxx14::is_const<ConstMemberDataPtr>::value>();
  ttfix::static_check<!cxx14::is_const<MemberDataPtr>::value>();
  ttfix::static_check<cxx14::is_const<ConstMemberFunctionPtr>::value>();
  ttfix::static_check<cxx14::is_const<ConstQualifiedConstMemberFunctionPtr>::value>();

  EXPECT_TRUE(cxx14::is_const<int* const>::value);
  EXPECT_FALSE(cxx14::is_const<const int*>::value);
  EXPECT_TRUE(cxx14::is_volatile<int* volatile>::value);
  EXPECT_FALSE(cxx14::is_volatile<volatile int*>::value);
}

// CONTRACT: type_traits:A21
// CONTRACT: type_traits:A22
TEST(TypeTraitsCv, CvOnReferencesIsIgnored)
{
  // 引用类型没有顶层 cv（cv 修饰的引用类型是语言层面的忽略写法）。
  ttfix::static_check<!cxx14::is_const<const int&>::value>();
  ttfix::static_check<!cxx14::is_const<const int&>::value>();
  ttfix::static_check<!cxx14::is_volatile<volatile int&>::value>();
  ttfix::static_check<!cxx14::is_volatile<const volatile int&>::value>();

  EXPECT_FALSE(cxx14::is_const<const int&>::value);
  EXPECT_FALSE(cxx14::is_volatile<volatile int&>::value);
}

// CONTRACT: type_traits:A21
// CONTRACT: type_traits:A22
TEST(TypeTraitsCv, CvOnArraysAppliesToElement)
{
  // 数组的 cv 作用于元素：`const int[3]` 是「元素为 const int 的数组」，
  // 顶层 cv 判定为真；无界数组同口径。
  ttfix::static_check<cxx14::is_const<ConstCvArray3>::value>();
  ttfix::static_check<!cxx14::is_const<CvArray3>::value>();
  ttfix::static_check<cxx14::is_volatile<VolatileCvArray3>::value>();
  ttfix::static_check<!cxx14::is_volatile<CvArray3>::value>();
  ttfix::static_check<cxx14::is_const<ConstVolatileCvArray3>::value>();
  ttfix::static_check<cxx14::is_volatile<ConstVolatileCvArray3>::value>();
  ttfix::static_check<cxx14::is_const<const int[]>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile int[]>::value>();

  EXPECT_TRUE(cxx14::is_const<ConstCvArray3>::value);
  EXPECT_TRUE(cxx14::is_volatile<VolatileCvArray3>::value);
}

// CONTRACT: type_traits:A21
// CONTRACT: type_traits:A22
TEST(TypeTraitsCv, CvOnFunctionTypesIsNotTopLevelCv)
{
  // cv 限定函数类型（abominable function）的 cv 不是 is_const/is_volatile
  // 的顶层 cv（[meta.unary.prop]：函数类型不是 const/volatile 限定的）。
  ttfix::static_check<!cxx14::is_const<CvFunction>::value>();
  ttfix::static_check<!cxx14::is_volatile<CvFunction>::value>();
  ttfix::static_check<!cxx14::is_const<int() const>::value>();
  ttfix::static_check<!cxx14::is_volatile<int() volatile>::value>();

  // 但 cv 限定成员函数指针的 pointee 是函数类型，指针本身仍可带顶层 const。
  ttfix::static_check<cxx14::is_member_function_pointer<
      ConstQualifiedMemberFunctionPtr>::value>();
  ttfix::static_check<
      !cxx14::is_member_function_pointer<MemberDataPtr>::value>();

  EXPECT_FALSE(cxx14::is_const<CvFunction>::value);
  EXPECT_FALSE(cxx14::is_volatile<CvFunction>::value);
}

// CONTRACT: type_traits:A32
// CONTRACT: type_traits:A33
// CONTRACT: type_traits:A34
TEST(TypeTraitsCv, RemoveCvTopLevelOnly)
{
  // 引用类型无顶层 cv：remove_const<const int&> 保持引用不变。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<const int&>::type, const int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_volatile<volatile int&>::type, volatile int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const volatile int&>::type, const volatile int&>::value>();

  // 数组：cv 作用于元素，remove_* 剥元素 cv 后得到无 cv 数组。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<ConstCvArray3>::type, CvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_volatile<VolatileCvArray3>::type, CvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<ConstVolatileCvArray3>::type, CvArray3>::value>();

  // 指针：只剥指针自身的顶层 cv，指向对象的 const 保留。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<const int* const>::type, const int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const int* const>::type, const int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const int*>::type, const int*>::value>();

  // 成员指针同理。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<ConstMemberDataPtr>::type, MemberDataPtr>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<ConstQualifiedConstMemberFunctionPtr>::type,
      ConstQualifiedMemberFunctionPtr>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const volatile int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<ConstVolatileCvArray3>::type,
                              CvArray3>::value));
}

// CONTRACT: type_traits:A35
// CONTRACT: type_traits:A36
// CONTRACT: type_traits:A37
TEST(TypeTraitsCv, AddCvOnReferenceFunctionAndArray)
{
  // 引用：加 cv 被语言忽略（const int& 仍是 int& 的引用语义）。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<int&>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<int&>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<int&>::type, int&>::value>();

  // 函数类型：add_const/add_volatile 返回类型本身（函数类型无法带顶层 cv）。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<CvFunction>::type, CvFunction>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<CvFunction>::type, CvFunction>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<CvFunction>::type, CvFunction>::value>();

  // 数组：cv 作用于元素。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<CvArray3>::type, ConstCvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<CvArray3>::type, VolatileCvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<CvArray3>::type, ConstVolatileCvArray3>::value>();

  // void 与成员指针。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<void>::type, const void>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<CvPod>::type, const CvPod>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<MemberDataPtr>::type, ConstMemberDataPtr>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<int>::type, const volatile int>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<const int>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_volatile<volatile int>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<CvFunction>::type,
                              CvFunction>::value));
}

// CONTRACT: type_traits:A21
// CONTRACT: type_traits:A22
TEST(TypeTraitsCv, CvDataMembersAndMutableMember)
{
  // const/引用数据成员：类型本身的 cv 属性不受成员影响；含 const 成员的类
  // 仍是可拷贝构造的（const 成员只影响隐式赋值，1.0.8 契约 B13 已登记
  // 「C++98 无 deleted 函数」的赋值判定边界，这里只做跨档稳定的关系断言）。
  ttfix::static_check<!cxx14::is_const<ttfix::ConstMember>::value>();
  ttfix::static_check<cxx14::is_const<const ttfix::ConstMember>::value>();
  ttfix::static_check<cxx14::is_copy_constructible<
      ttfix::ConstMember>::value>();
  ttfix::static_check<
      static_cast<bool>(
          cxx14::is_copy_assignable<ttfix::ConstMember>::value)
      == static_cast<bool>(
             cxx14::is_assignable<ttfix::ConstMember&,
                                  ttfix::ConstMember>::value)>();

  // mutable 数据成员：不影响类类型 cv 属性；const 对象上不可赋值。
  ttfix::static_check<!cxx14::is_const<MutableBox>::value>();
  ttfix::static_check<cxx14::is_const<const MutableBox>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile MutableBox>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const MutableBox>::type, MutableBox>::value>();
  ttfix::static_check<!cxx14::is_assignable<
      const MutableBox&, MutableBox&>::value>();
  ttfix::static_check<cxx14::is_assignable<
      MutableBox&, const MutableBox&>::value>();
  ttfix::static_check<cxx14::is_convertible<
      MutableBox&, const MutableBox&>::value>();

  EXPECT_FALSE(cxx14::is_const<MutableBox>::value);
  EXPECT_TRUE(cxx14::is_const<const MutableBox>::value);
  EXPECT_FALSE((cxx14::is_assignable<const MutableBox&,
                                     MutableBox&>::value));
  EXPECT_TRUE((cxx14::is_assignable<MutableBox&,
                                    const MutableBox&>::value));
}

// CONTRACT: type_traits:A29
// CONTRACT: type_traits:A30
TEST(TypeTraitsCv, ConstObjectAndConstReferenceCarrierUsable)
{
  // const 对象上的 integral_constant 成员（转换运算符与 operator() 均为
  // const 成员）必须可用；const 引用绑定同源对象再调用一次。
  const cxx14::integral_constant<int, 7> constant_value =
      cxx14::integral_constant<int, 7>();
  const cxx14::true_type constant_true = cxx14::true_type();
  const cxx14::false_type constant_false = cxx14::false_type();

  const cxx14::integral_constant<int, 7>& constant_value_ref = constant_value;

  EXPECT_EQ(7, static_cast<int>(constant_value));
  EXPECT_EQ(7, static_cast<int>(constant_value()));
  EXPECT_EQ(7, static_cast<int>(constant_value_ref));
  EXPECT_EQ(7, static_cast<int>(constant_value_ref()));
  EXPECT_TRUE(static_cast<bool>(constant_true));
  EXPECT_TRUE(static_cast<bool>(constant_true()));
  EXPECT_FALSE(static_cast<bool>(constant_false));
  EXPECT_FALSE(static_cast<bool>(constant_false()));

  // const 成员函数指针：取址成功即证明两个成员都是 const 成员函数；
  // 经 const 对象调用成员指针必须合法（const 对象调用 const 成员）。
  typedef bool (cxx14::true_type::*CallOperatorPtr)() const;
  typedef bool (cxx14::true_type::*ConversionPtr)() const;

  CallOperatorPtr call_operator = &cxx14::true_type::operator();
  ConversionPtr conversion_operator = &cxx14::true_type::operator bool;

  EXPECT_TRUE((constant_true.*call_operator)());
  EXPECT_TRUE((constant_true.*conversion_operator)());

  // const 的 trait 类型对象本身可用：value 为静态成员，读取与 const 对象无关。
  const cxx14::is_const<const int> const_trait_object = cxx14::is_const<const int>();
  const cxx14::is_same<int, int> same_trait_object = cxx14::is_same<int, int>();
  EXPECT_TRUE(const_trait_object.value);
  EXPECT_TRUE(same_trait_object.value);

  // const 引用参数只绑定不修改：trait 载体无运行期状态，按值/引用语义一致。
  const cxx14::is_same<int, int>& same_trait_ref = same_trait_object;
  EXPECT_TRUE(same_trait_ref.value);
}

// CONTRACT: type_traits:A34
TEST(TypeTraitsCv, CvQualifiedTraitArgumentsInConstContext)
{
  // trait 结果本身可作为 const 对象/const 引用参与常量与运行期断言。
  const cxx14::is_const<const volatile int> is_const_object =
      cxx14::is_const<const volatile int>();
  const cxx14::is_volatile<const volatile int> is_volatile_object =
      cxx14::is_volatile<const volatile int>();

  ttfix::static_check<cxx14::is_const<const volatile int>::value>();
  ttfix::static_check<cxx14::is_volatile<const volatile int>::value>();
  EXPECT_TRUE(is_const_object.value);
  EXPECT_TRUE(is_volatile_object.value);

  // remove_cv 对 const volatile 的变换结果再经 is_const/is_volatile 判定为假。
  ttfix::static_check<!cxx14::is_const<
      cxx14::remove_cv<const volatile int>::type>::value>();
  ttfix::static_check<!cxx14::is_volatile<
      cxx14::remove_cv<const volatile int>::type>::value>();
  EXPECT_FALSE((cxx14::is_const<
                cxx14::remove_cv<const volatile int>::type>::value));
}
