// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 模块 1.1.5（noexcept / throw() 异常规范）运行时行为回归测试。
//
// C++98 模式不能书写 `noexcept` 运算符；无条件 noexcept 的申报由
// tests/cxx14/functional/functional_noexcept_test.cpp 断言。本文件在纯 C++98
// 档验证：被补 `throw()` 的入口（function 默认构造/tag 移动/swap/safe-bool/
// 空指针比较/target 查询、引用包装赋值、reference_wrapper get/ref/cref、
// mem_fn/_Mem_fn 构造、hash 函子）运行行为不改，且 throw() 体内确实不抛；
// 未标 throw() 的用户调用入口仍按原语义传播异常（不 terminate）。
//
// 只经公开聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <typeinfo>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

typedef cxx14::function<int()> nullary_function;

struct RuntimeValueNullary
{
  typedef int result_type;
  int value;

  explicit RuntimeValueNullary(int __value) : value(__value) {}
  int operator()() const { return this->value; }
};

struct RuntimeMutNullary
{
  typedef int result_type;
  int calls;

  RuntimeMutNullary() : calls(0) {}
  int operator()() { return ++this->calls; }
};

struct RuntimeThrower
{
  typedef int result_type;
  int operator()() const { throw 7; }
};

struct RuntimeLessable
{
  bool operator<(const RuntimeLessable&) const { throw 9; }
};

struct RuntimeThrowerMember
{
  int boom() const { throw 7; }
};

enum RuntimeEnum
{
  RuntimeE0 = 3
};

} // namespace

// ---------------------------------------------------------------------------
// function：默认构造 / tag 移动 / swap / safe-bool / 空指针比较 / target 查询
// 补 throw() 后语义不变，且用户调用异常仍穿透。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexceptRuntime, FunctionOpsAndInvariants)
{
  nullary_function empty;

  // 安全 bool 与空指针比较（经内建指针比较路径，不触用户代码）。
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  if (empty)
    {
      ADD_FAILURE() << "空 function 不应为真";
    }

  // 默认构造目标查询（RTTI；manager 函数指针不触用户代码）。
  EXPECT_TRUE(empty.target_type() == typeid(void));
  EXPECT_TRUE(empty.target<functional_test::Nullary>() == 0);

  // 非空 function 的真值、target 与调用。
  nullary_function full = functional_test::Nullary();
  EXPECT_TRUE(static_cast<bool>(full));
  EXPECT_FALSE(full == 0);
  EXPECT_TRUE(full != 0);
  EXPECT_TRUE(full.target_type() == typeid(functional_test::Nullary));
  EXPECT_TRUE(full.target<functional_test::Nullary>() != 0);
  EXPECT_TRUE(full.target<functional_test::Unary>() == 0);
  EXPECT_EQ(7, full());

  // tag 移动构造：源清空、目标接管（throw() 路径）。
  nullary_function moved(cxx14::move(full));
  EXPECT_FALSE(full);
  EXPECT_TRUE(moved);
  EXPECT_TRUE(full.target_type() == typeid(void));
  EXPECT_EQ(7, moved());

  // tag 移动赋值：源清空。
  nullary_function assigned;
  assigned = cxx14::move(moved);
  EXPECT_FALSE(moved);
  EXPECT_TRUE(assigned);
  EXPECT_EQ(7, assigned());

  // 成员 swap / 非成员 swap（仅指针交换，不调用户可调用体）。
  nullary_function a = RuntimeValueNullary(3);
  nullary_function b = RuntimeValueNullary(9);
  a.swap(b);
  EXPECT_EQ(9, a());
  EXPECT_EQ(3, b());
  cxx14::swap(a, b);
  EXPECT_EQ(3, a());
  EXPECT_EQ(9, b());
  nullary_function empty2;
  a.swap(empty2);
  EXPECT_FALSE(a);
  EXPECT_TRUE(empty2);
  EXPECT_EQ(3, empty2());
}

// ---------------------------------------------------------------------------
// function：1.1.5 新增 operator=(reference_wrapper<F>) 的引用语义与异常传播。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexceptRuntime, FunctionRefWrapperAssignment)
{
  RuntimeValueNullary a(3);
  RuntimeValueNullary b(9);
  RuntimeMutNullary m;

  nullary_function f;
  f = cxx14::ref(a);
  EXPECT_TRUE(&(f = cxx14::ref(a)) == &f);
  EXPECT_EQ(3, f());

  // 重新绑定到另一对象（替换旧引用目标）。
  f = cxx14::ref(b);
  EXPECT_EQ(9, f());

  // const 左值（cref 产生 reference_wrapper<const T>）。
  f = cxx14::cref(a);
  EXPECT_EQ(3, f());

  // 引用语义：经 function 调用的是原对象（无拷贝）。
  f = cxx14::ref(m);
  EXPECT_EQ(1, f());
  EXPECT_EQ(2, f());
  EXPECT_EQ(2, m.calls);

  // 引用对象调用抛异常：穿透 function::operator()，不 terminate。
  RuntimeThrower t;
  f = cxx14::ref(t);
  EXPECT_THROW(f(), int);

  // 赋值本身在可抛对象上仍成功（只保存包装指针，不调用）。
  RuntimeThrower t2;
  f = cxx14::ref(t2);
  EXPECT_TRUE(f.target_type() != typeid(void));
  EXPECT_THROW(f(), int);

  // 复制赋值（非引用路径）保持深拷贝与异常传播。
  nullary_function g = RuntimeValueNullary(5);
  nullary_function h(g);
  g = RuntimeValueNullary(6);
  EXPECT_EQ(5, h());
  EXPECT_EQ(6, g());
}

// ---------------------------------------------------------------------------
// reference_wrapper：ref/cref/get/转换/包装到包装转换；operator() 传播异常。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexceptRuntime, ReferenceWrapperOps)
{
  int x = 1;
  int y = 2;

  cxx14::reference_wrapper<int> rw = cxx14::ref(x);
  EXPECT_TRUE(&rw.get() == &x);
  EXPECT_TRUE(static_cast<int&>(rw) == x);

  cxx14::reference_wrapper<int> rwy = cxx14::ref(y);
  rwy = rw;
  EXPECT_TRUE(&rwy.get() == &x);
  rwy.get() = 20;
  EXPECT_EQ(20, x);

  // 包装到包装隐式转换（1.1.4 转换构造，1.1.5 补 throw()）。
  cxx14::reference_wrapper<const int> rc = cxx14::ref(x);
  EXPECT_TRUE(&rc.get() == &x);
  EXPECT_EQ(20, rc.get());
  rc = cxx14::cref(y);
  EXPECT_TRUE(&rc.get() == &y);
  EXPECT_EQ(2, rc.get());

  // ref(rw)/cref(rw) 委托同一对象。
  EXPECT_TRUE(&cxx14::ref(rw).get() == &x);
  EXPECT_TRUE(&cxx14::cref(rw).get() == &x);

  // 可调用对象包装：调用结果与副作用不变。
  RuntimeValueNullary v(11);
  cxx14::reference_wrapper<RuntimeValueNullary> rv = cxx14::ref(v);
  EXPECT_EQ(11, rv());
  RuntimeMutNullary m;
  cxx14::reference_wrapper<RuntimeMutNullary> rm = cxx14::ref(m);
  EXPECT_EQ(1, rm());
  EXPECT_EQ(2, rm());
  EXPECT_EQ(2, m.calls);

  // 异常传播：包装的调用抛异常不得 terminate。
  RuntimeThrower t;
  cxx14::reference_wrapper<RuntimeThrower> rt = cxx14::ref(t);
  EXPECT_THROW(rt(), int);
}

// ---------------------------------------------------------------------------
// mem_fn / _Mem_fn：构造补 throw()；调用语义与异常传播不变。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexceptRuntime, MemFnOps)
{
  functional_test::Widget w(5);

  cxx14::_Mem_fn<int (functional_test::Widget::*)() const> read =
      cxx14::mem_fn(&functional_test::Widget::read_const);
  EXPECT_EQ(5, read(w));

  // 成员数据指针：返回引用（可读可写）。
  cxx14::_Mem_fn<int functional_test::Widget::*> data =
      cxx14::mem_fn(&functional_test::Widget::value);
  EXPECT_EQ(5, data(w));
  data(w) = 8;
  EXPECT_EQ(8, w.value);

  // 带实参的非 const 成员函数。
  cxx14::_Mem_fn<int (functional_test::Widget::*)(int)> add =
      cxx14::mem_fn(&functional_test::Widget::add);
  EXPECT_EQ(13, add(w, 5));

  // invoke 路径（成员指针）同步可用。
  EXPECT_EQ(13, cxx14::invoke(&functional_test::Widget::read_const, w));

  // 调用抛异常：mem_fn 对象不吞异常、不 terminate。
  RuntimeThrowerMember lt;
  cxx14::_Mem_fn<int (RuntimeThrowerMember::*)() const> boom =
      cxx14::mem_fn(&RuntimeThrowerMember::boom);
  EXPECT_THROW(boom(lt), int);
}

// ---------------------------------------------------------------------------
// hash：整数/浮点/指针/枚举散列补 throw() 后返回值语义不变。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexceptRuntime, HashOps)
{
  int x = 1;
  int* p = &x;
  const void* cp = &x;

  EXPECT_EQ(cxx14::hash<int>()(42), cxx14::hash<int>()(42));
  EXPECT_EQ(cxx14::hash<long long>()(42LL),
            cxx14::hash<long long>()(42LL));
  EXPECT_EQ(cxx14::hash<unsigned long>()(42UL),
            cxx14::hash<unsigned long>()(42UL));
  EXPECT_EQ(cxx14::hash<bool>()(true), cxx14::hash<bool>()(true));
  EXPECT_EQ(cxx14::hash<char>()('a'), cxx14::hash<char>()('a'));
  EXPECT_EQ(cxx14::hash<wchar_t>()(L'a'), cxx14::hash<wchar_t>()(L'a'));
  EXPECT_EQ(cxx14::hash<float>()(1.5f), cxx14::hash<float>()(1.5f));
  EXPECT_EQ(cxx14::hash<double>()(1.5), cxx14::hash<double>()(1.5));
  EXPECT_EQ(cxx14::hash<long double>()(1.5L),
            cxx14::hash<long double>()(1.5L));
  EXPECT_EQ(cxx14::hash<int*>()(p), cxx14::hash<int*>()(p));
  EXPECT_EQ(cxx14::hash<const void*>()(cp),
            cxx14::hash<const void*>()(cp));
  EXPECT_EQ(cxx14::hash<RuntimeEnum>()(RuntimeE0),
            cxx14::hash<RuntimeEnum>()(RuntimeE0));
}

// ---------------------------------------------------------------------------
// 未补 throw() 的用户调用入口（operator()/比较器）：异常仍原样传播。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexceptRuntime, UserCallExceptionPropagation)
{
  // function::operator()：存储的可调用体抛出的异常穿透，不 terminate。
  nullary_function f = RuntimeThrower();
  EXPECT_THROW(f(), int);

  // invoke：用户可调用体异常穿透。
  EXPECT_THROW(cxx14::invoke(RuntimeThrower()), int);

  // bind：包装的可调用体异常穿透。
  EXPECT_THROW(cxx14::bind(RuntimeThrower())(), int);

  // 函数对象：非透明比较器体内调用用户 operator<，异常穿透。
  RuntimeLessable a;
  RuntimeLessable b;
  EXPECT_THROW(cxx14::less<RuntimeLessable>()(a, b), int);
  EXPECT_TRUE(cxx14::less<int>()(1, 2));
  EXPECT_FALSE(cxx14::less<int>()(2, 1));
  EXPECT_EQ(3, cxx14::plus<int>()(1, 2));
}
