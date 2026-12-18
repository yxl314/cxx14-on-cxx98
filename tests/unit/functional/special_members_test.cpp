// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 模块特殊成员 / default / 访问控制 1.1.3 回归测试。
//
// 对照 C++14：
//   * reference_wrapper：拷贝构造/拷贝赋值 `= default` → 平凡拷贝（trivially
//     copyable）；本库改由隐式特殊成员承担（1.1.3 修复）；
//   * _Bind / _Bind_result：C++14 数据成员私有；move 构造使拷贝赋值被隐式删除。
//     本库 1.1.3 起成员私有、拷贝赋值 private 未定义（访问错误近似 =delete）；
//   * function / bad_function_call / _Mem_fn：特殊成员齐备性核对。
//
// 契约行：docs/test-contract/functional.md #17 / #20 / #28 / #29 / #30 / #35。
// 只包含模块聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <exception>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

struct C
{
  int value;
  int f() { return value; }
};

// 有状态 0 元可调用体：用于观察 _Bind 拷贝构造是否独立复制可调用体。
struct StatefulNullary
{
  typedef int result_type;
  int calls;
  StatefulNullary() : calls(0) {}
  int operator()() { return ++calls; }
};

typedef cxx14::_Bind<StatefulNullary()> bind_nullary_type;
typedef cxx14::_Bind<functional_test::MutableUnary(int)> bind_unary_type;
typedef cxx14::_Bind_result<long, StatefulNullary()> bind_result_type;

} // namespace

// CONTRACT: functional:17
// reference_wrapper 的拷贝构造/赋值是 `= default` 语义：本库由隐式特殊成员承担，
// 恢复 C++14 的平凡拷贝属性（1.1.3 P0），且引用语义不变（拷贝仍指向同一对象）。
TEST(FunctionalSpecialMembers, ReferenceWrapperTrivialCopy)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_constructible<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_assignable<
               cxx14::reference_wrapper<int> >::value));

  // 拷贝/赋值仍保持引用语义（浅拷贝：指向同一被引用对象，不重绑定）。
  int first = 1;
  int second = 2;
  cxx14::reference_wrapper<int> original(first);
  cxx14::reference_wrapper<int> copied(original);
  EXPECT_TRUE(&copied.get() == &first);

  cxx14::reference_wrapper<int> assigned(second);
  assigned = original; // 拷贝赋值：改为指向 first（C++14 = default 语义）
  EXPECT_TRUE(&assigned.get() == &first);
  assigned.get() = 5;
  EXPECT_EQ(5, first);
  EXPECT_EQ(2, second);

  // C++14 无默认构造。
  EXPECT_FALSE((cxx14::is_default_constructible<
                cxx14::reference_wrapper<int> >::value));
}

// CONTRACT: functional:28
// CONTRACT: functional:29
// _Bind：可拷贝构造、不可默认构造、不可拷贝赋值（C++14 move 构造致拷贝赋值
// 隐式删除；1.1.3 用 private 未定义声明近似）。
TEST(FunctionalSpecialMembers, BindSpecialMembers)
{
  EXPECT_TRUE(cxx14::is_copy_constructible<bind_unary_type>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<bind_unary_type>::value);
  CXX14_EXPECT_TRAIT_FALSE(cxx14::is_copy_assignable<bind_unary_type>::value);

  EXPECT_TRUE(cxx14::is_copy_constructible<bind_result_type>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<bind_result_type>::value);
  CXX14_EXPECT_TRAIT_FALSE(cxx14::is_copy_assignable<bind_result_type>::value);

  // 拷贝构造语义：有状态可调用体被独立复制（两份 binder 状态互不影响）。
  bind_nullary_type original((StatefulNullary()));
  bind_nullary_type copy(original);
  EXPECT_EQ(1, original());
  EXPECT_EQ(2, original());
  EXPECT_EQ(1, copy()); // 副本独立：可调用体状态互不影响
}

// CONTRACT: functional:20
// CONTRACT: functional:23
// _Mem_fn：拷贝构造/赋值可用（隐式特殊成员），拷贝后调用语义一致；
// 无默认构造（C++14 _Mem_fn 由成员指针构造）。
TEST(FunctionalSpecialMembers, MemFnSpecialMembers)
{
  typedef cxx14::_Mem_fn<int (C::*)()> mem_fn_type;
  EXPECT_TRUE(cxx14::is_copy_constructible<mem_fn_type>::value);
  EXPECT_TRUE(cxx14::is_copy_assignable<mem_fn_type>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<mem_fn_type>::value);

  C object;
  object.value = 7;
  mem_fn_type original(cxx14::mem_fn(&C::f));
  mem_fn_type copy(original);
  EXPECT_EQ(7, copy(object));
}

// CONTRACT: functional:35
// function 的特殊成员：默认构造、拷贝构造、拷贝赋值齐备（C++14 语义）；
// 不可平凡拷贝（类型擦除）。
TEST(FunctionalSpecialMembers, FunctionSpecialMembers)
{
  typedef cxx14::function<int(int)> function_type;
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<function_type>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<function_type>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<function_type>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<function_type>::value));

  // 拷贝构造/赋值都是深拷贝（既有语义回归）。
  function_type original = functional_test::Unary();
  function_type copy(original);
  function_type assigned;
  assigned = original;
  EXPECT_EQ(2, copy(1));
  EXPECT_EQ(2, assigned(1));
}

// CONTRACT: functional:32
// bad_function_call：默认构造/拷贝构造可用，多态（可被 std::exception 捕获）。
TEST(FunctionalSpecialMembers, BadFunctionCallSpecialMembers)
{
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<
               cxx14::bad_function_call>::value));
  EXPECT_TRUE(
      (cxx14::is_copy_constructible<cxx14::bad_function_call>::value));

  cxx14::bad_function_call error;
  const std::exception &base = error;
  EXPECT_TRUE(base.what() != 0);
}
