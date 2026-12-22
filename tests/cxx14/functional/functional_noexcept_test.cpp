// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 模块 1.1.5（noexcept / throw() 异常规范）C++14 标准模式测试。
//
// 基准：C++14 标准与 vendored C++14 参考实现 std 实现（functional / bits/
// functional_hash.h / bits/stl_function.h）。本文件以 C++14 `noexcept(...)`
// 与 `std::is_nothrow_*` 断言公开 API 的无条件 noexcept 申报，同时以负向对照
// 锁定「C++14 参考实现 未标 noexcept 的实体不得伪标 throw()」（含 C++98 载体边界与
// 高版本实现 参考漂移项，见 docs/验证/1.1.5/functional.md）。
//
// 只经公开聚合头：<cxx14/functional/functional.hpp> / <cxx14/container/container.hpp>
// / <cxx14/type_traits/type_traits.hpp>；仅 tests/cxx14 允许 `noexcept` 运算符。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>

namespace
{

struct C
{
  int v;
  int data;

  explicit C(int __v = 0) : v(__v), data(__v) {}
  int f() const { return this->v; }
  int boom() const { throw 42; }
};

struct Nullary
{
  typedef int result_type;
  int operator()() const { return 7; }
};

struct ValueNullary
{
  typedef int result_type;
  int value;

  explicit ValueNullary(int __v) : value(__v) {}
  int operator()() const { return this->value; }
};

struct MutNullary
{
  typedef int result_type;
  int calls;

  MutNullary() : calls(0) {}
  int operator()() { return ++this->calls; }
};

struct Thrower
{
  typedef int result_type;
  int operator()() const { throw 7; }
};

struct Boom
{
  bool operator<(const Boom&) const { throw 7; }
};

int gfun() { return 11; }

enum E
{
  E0 = 3
};

typedef cxx14::function<int()> nullary_function;

} // namespace

// ---------------------------------------------------------------------------
// function：C++14 参考实现 functional:1861/1888/1947/2014/2042/2068/2079/2082/2231
// 与 1999 的专用 reference_wrapper 赋值均为无条件 noexcept。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexcept, FunctionUnconditionalNoexcept)
{
  nullary_function f;
  nullary_function g;
  const nullary_function& cf = f;

  // 默认构造 / tag 移动构造 / tag 移动赋值 / swap / 非成员 swap。
  EXPECT_TRUE(noexcept(nullary_function()));
  // 1.1.5 move 模块已为 tag<T>(T&) 与转换 tag 构造补 throw()（跨模块 X-1 采纳），
  // 故 `cxx14::move(f)` 载体链本身 noexcept，`function(tag)` 移动构造/赋值亦 noexcept。
  EXPECT_TRUE(noexcept(nullary_function(std::declval<cxx14::tag<nullary_function> >())));
  EXPECT_TRUE(noexcept(f = std::declval<cxx14::tag<nullary_function> >()));
  EXPECT_TRUE(noexcept(nullary_function(cxx14::move(f))));
  EXPECT_TRUE(noexcept(f = cxx14::move(g)));
  EXPECT_TRUE(noexcept(f.swap(g)));
  EXPECT_TRUE(noexcept(cxx14::swap(f, g)));

  // 安全 bool 与空指针比较（经安全 bool 转换的内建比较，不调用户代码）。
  EXPECT_TRUE(noexcept(static_cast<bool>(f)));
  EXPECT_TRUE(noexcept(f == 0));
  EXPECT_TRUE(noexcept(0 == f));
  EXPECT_TRUE(noexcept(f != 0));
  EXPECT_TRUE(noexcept(f == nullptr));
  EXPECT_TRUE(noexcept(nullptr == f));
  EXPECT_TRUE(noexcept(f != nullptr));

  // RTTI 目标查询（内部 manager 函数指针调用，不触用户代码）。
  EXPECT_TRUE(noexcept(f.target_type()));
  EXPECT_TRUE(noexcept(f.target<int (*)()>()));
  EXPECT_TRUE(noexcept(cf.target_type()));
  EXPECT_TRUE(noexcept(cf.target<int (*)()>()));

  // trait 层与代码面一致。
  EXPECT_TRUE(std::is_nothrow_default_constructible<nullary_function>::value);
  EXPECT_TRUE((std::is_nothrow_constructible<
               nullary_function, cxx14::tag<nullary_function> >::value));
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::tag<nullary_function> >::value));
  EXPECT_TRUE(std::is_nothrow_destructible<nullary_function>::value);
  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::bad_function_call>::value);
}

// 负向对照：C++14 参考实现 未标 noexcept（或 C++98 载体不可表达）的入口保持不标，
// 避免 throw() 包裹会调用用户代码/分配的实现而导致误 terminate。
TEST(FunctionalNoexcept, FunctionNonNoexceptControls)
{
  nullary_function f;
  nullary_function g;
  Nullary n;

  // 函数指针构造的真实运行期调用（同时使 gfun 被使用）。
  nullary_function from_function_pointer(gfun);
  EXPECT_EQ(11, from_function_pointer());

  // 需调用用户可调用体：复制/模板构造/模板赋值/operator()。
  EXPECT_FALSE(noexcept(nullary_function(g)));
  EXPECT_FALSE(noexcept(f = g));
  EXPECT_FALSE(noexcept(nullary_function(Nullary())));
  EXPECT_FALSE(noexcept(nullary_function(cxx14::ref(n))));
  EXPECT_FALSE(noexcept(f()));
  EXPECT_FALSE(noexcept(nullary_function()()));

  // C++14 参考实现 的指针构造/函数指针构造未标 noexcept（宿主 高版本实现 起为条件
  // noexcept，属参考漂移，按 C++14 参考实现 基准保持不标）。
  EXPECT_FALSE(noexcept(nullary_function(gfun)));
  // 成员函数指针模板构造（C++14 参考实现 同样无 noexcept）。
  EXPECT_FALSE(noexcept(cxx14::function<int (C&)> (&C::f)));

  // C++98 载体边界（B）：无 function(function&&)/operator=(function&&) 重载，
  // 右值走拷贝构造/拷贝赋值（非 noexcept）；显式 tag 载体才是 noexcept 路径。
  EXPECT_FALSE(noexcept(nullary_function(std::move(f))));
  EXPECT_FALSE(noexcept(f = std::move(g)));
}

// ---------------------------------------------------------------------------
// 1.1.5 新增：专用 operator=(reference_wrapper<F>)（C++14 参考实现 functional:1999
// 无条件 noexcept；C++14 [func.wrap.func.con]）。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexcept, FunctionRefWrapperAssignment)
{
  ValueNullary a(3);
  ValueNullary b(9);
  MutNullary m;
  Thrower t;

  EXPECT_TRUE(noexcept(std::declval<nullary_function&>() =
                       cxx14::ref(a)));
  EXPECT_TRUE(noexcept(std::declval<nullary_function&>() =
                       cxx14::cref(a)));
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::reference_wrapper<ValueNullary> >::value));
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::reference_wrapper<const ValueNullary> >::value));
  // 即使引用对象调用会抛，赋值本身也只存指针（noexcept 合法且不调用对象）。
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::reference_wrapper<Thrower> >::value));

  nullary_function f;
  f = cxx14::ref(a);
  EXPECT_EQ(3, f());
  EXPECT_TRUE(&(f = cxx14::ref(a)) == &f);

  // 重新绑定到另一对象（替换目标旧引用）。
  f = cxx14::ref(b);
  EXPECT_EQ(9, f());

  // const 左值经 cref/转换成 reference_wrapper<const T>。
  f = cxx14::cref(a);
  EXPECT_EQ(3, f());

  // 引用语义：通过 function 调用的是原对象（无拷贝）。
  f = cxx14::ref(m);
  EXPECT_EQ(1, f());
  EXPECT_EQ(2, f());
  EXPECT_EQ(2, m.calls);

  // 异常传播：引用包装的调用抛异常时穿透 function::operator()，不 terminate。
  f = cxx14::ref(t);
  EXPECT_THROW(f(), int);
}

// ---------------------------------------------------------------------------
// reference_wrapper：C++14 参考实现 functional:443/449-454/458/473/479/491/497。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexcept, ReferenceWrapperNoexcept)
{
  int x = 1;
  int y = 2;
  cxx14::reference_wrapper<int> rw(x);
  cxx14::reference_wrapper<int> rwy(y);
  const cxx14::reference_wrapper<int>& crw = rw;
  Nullary n;
  cxx14::reference_wrapper<Nullary> rwn(n);
  Thrower t;
  cxx14::reference_wrapper<Thrower> rwt(t);

  EXPECT_TRUE(noexcept(cxx14::ref(x)));
  EXPECT_TRUE(noexcept(cxx14::cref(x)));
  EXPECT_TRUE(noexcept(cxx14::ref(rw)));
  EXPECT_TRUE(noexcept(cxx14::cref(rw)));
  EXPECT_TRUE(noexcept(cxx14::ref(crw)));
  EXPECT_TRUE(noexcept(cxx14::cref(crw)));
  EXPECT_TRUE(noexcept(cxx14::reference_wrapper<int>(x)));
  EXPECT_TRUE(noexcept(cxx14::reference_wrapper<const int>(x)));
  EXPECT_TRUE(noexcept(cxx14::reference_wrapper<const int>(rw)));
  EXPECT_TRUE(noexcept(rw.get()));
  EXPECT_TRUE(noexcept(crw.get()));
  EXPECT_TRUE(noexcept(static_cast<int&>(rw)));
  EXPECT_TRUE(noexcept(static_cast<int&>(crw)));

  EXPECT_TRUE((std::is_nothrow_constructible<cxx14::reference_wrapper<int>,
                                             int&>::value));
  EXPECT_TRUE((std::is_nothrow_constructible<
               cxx14::reference_wrapper<const int>,
               cxx14::reference_wrapper<int>&>::value));
  EXPECT_TRUE(std::is_nothrow_copy_constructible<
              cxx14::reference_wrapper<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_assignable<
              cxx14::reference_wrapper<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<
              cxx14::reference_wrapper<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<
              cxx14::reference_wrapper<int> >::value);

  // 负向对照：operator() 会调用用户可调用体，C++14 参考实现 无 noexcept，保持不标。
  EXPECT_FALSE(noexcept(rwn()));
  EXPECT_FALSE(noexcept(rwt()));
  EXPECT_FALSE(noexcept(cxx14::ref(t)()));

  // 运行行为：绑定与转换语义不变。
  EXPECT_TRUE(&rw.get() == &x);
  EXPECT_TRUE(static_cast<int&>(rw) == x);
  rwy = rw;
  EXPECT_TRUE(&rwy.get() == &x);
  EXPECT_EQ(7, rwn());
  EXPECT_THROW(rwt(), int);
}

// ---------------------------------------------------------------------------
// mem_fn / _Mem_fn：C++14 参考实现 functional:596/601/621/626/647（构造无条件
// noexcept；operator() 为条件 noexcept，因 __invoke 无 noexcept 而恒 false）。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexcept, MemFnNoexcept)
{
  C c(5);

  EXPECT_TRUE(noexcept(cxx14::mem_fn(&C::f)));
  EXPECT_TRUE(noexcept(cxx14::mem_fn(&C::data)));
  EXPECT_TRUE(noexcept(cxx14::mem_fn(&C::boom)));

  typedef decltype(cxx14::mem_fn(&C::f)) mem_fn_const;
  typedef decltype(cxx14::mem_fn(&C::data)) mem_fn_data;
  typedef cxx14::_Mem_fn<int (C::*)()> mem_fn_mut;
  EXPECT_TRUE((std::is_nothrow_constructible<
               mem_fn_const, int (C::*)() const>::value));
  EXPECT_TRUE((std::is_nothrow_constructible<mem_fn_data, int C::*>::value));
  EXPECT_TRUE((std::is_nothrow_constructible<
               mem_fn_mut, int (C::*)()>::value));
  EXPECT_TRUE(std::is_nothrow_copy_constructible<mem_fn_const>::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<mem_fn_const>::value);

  // 负向对照：C++14 参考实现 __invoke 本身无 noexcept，条件 noexcept 求值为 false；
  // 对成员数据调用在 C++14 参考实现 同样 false（高版本实现 起才 true，参考漂移）。
  mem_fn_const mf = cxx14::mem_fn(&C::f);
  EXPECT_FALSE(noexcept(mf(c)));
  EXPECT_FALSE(noexcept(cxx14::mem_fn(&C::f)(c)));
  EXPECT_FALSE(noexcept(cxx14::mem_fn(&C::data)(c)));
  EXPECT_FALSE(noexcept(cxx14::mem_fn(&C::boom)(c)));

  // 运行行为：调用与数据成员访问不变；抛异常穿透。
  EXPECT_EQ(5, mf(c));
  EXPECT_EQ(5, cxx14::mem_fn(&C::data)(c));
  EXPECT_THROW(cxx14::mem_fn(&C::boom)(c), int);
}

// ---------------------------------------------------------------------------
// hash：C++14 参考实现 bits/functional_hash.h（主模板枚举、整型/浮点/指针特化
// operator() 均为无条件 noexcept）。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexcept, HashNoexcept)
{
  int x = 1;
  int* p = &x;
  const void* cp = &x;

  EXPECT_TRUE(noexcept(cxx14::hash<bool>()(true)));
  EXPECT_TRUE(noexcept(cxx14::hash<char>()('a')));
  EXPECT_TRUE(noexcept(cxx14::hash<signed char>()('a')));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned char>()('a')));
  EXPECT_TRUE(noexcept(cxx14::hash<wchar_t>()(L'a')));
  EXPECT_TRUE(noexcept(cxx14::hash<short>()(1)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned short>()(1)));
  EXPECT_TRUE(noexcept(cxx14::hash<int>()(1)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned int>()(1U)));
  EXPECT_TRUE(noexcept(cxx14::hash<long>()(1L)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned long>()(1UL)));
  EXPECT_TRUE(noexcept(cxx14::hash<long long>()(1LL)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned long long>()(1ULL)));
  EXPECT_TRUE(noexcept(cxx14::hash<int*>()(p)));
  EXPECT_TRUE(noexcept(cxx14::hash<const void*>()(cp)));
  EXPECT_TRUE(noexcept(cxx14::hash<float>()(1.0f)));
  EXPECT_TRUE(noexcept(cxx14::hash<double>()(1.0)));
  EXPECT_TRUE(noexcept(cxx14::hash<long double>()(1.0L)));
  EXPECT_TRUE(noexcept(cxx14::hash<E>()(E0)));
  // C++14 参考实现 bits/basic_string.h:5657-5662, 5672-5678：string/wstring 特化
  // operator() 亦为无条件 noexcept（functional 报告 X-2，汇总轮补齐 throw()）。
  const ::std::string s("hello");
  const ::std::wstring ws(L"hello");
  EXPECT_TRUE(noexcept(cxx14::hash< ::std::string>()(s)));
  EXPECT_TRUE(noexcept(cxx14::hash< ::std::wstring>()(ws)));
  EXPECT_EQ(cxx14::hash< ::std::string>()(s), cxx14::hash< ::std::string>()(s));

  EXPECT_TRUE(std::is_nothrow_default_constructible<cxx14::hash<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_constructible<cxx14::hash<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<cxx14::hash<int> >::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<cxx14::hash<double> >::value);

  // 运行行为：同值同散列，且不因 throw() 改变返回值。
  EXPECT_EQ(cxx14::hash<int>()(42), cxx14::hash<int>()(42));
  EXPECT_EQ(cxx14::hash<long long>()(42LL), cxx14::hash<long long>()(42LL));
  EXPECT_EQ(cxx14::hash<unsigned long long>()(42ULL),
            cxx14::hash<unsigned long long>()(42ULL));
  EXPECT_EQ(cxx14::hash<E>()(E0), cxx14::hash<E>()(E0));
  EXPECT_EQ(cxx14::hash<float>()(1.0f), cxx14::hash<float>()(1.0f));
  EXPECT_EQ(cxx14::hash<int*>()(p), cxx14::hash<int*>()(p));
}

// ---------------------------------------------------------------------------
// function_objects：C++14 参考实现 bits/stl_function.h 仅透明 <void> 特化为条件
// noexcept（体内 operator op(x, y) 无 noexcept → 恒 false）；非透明
// less<T>/greater<T>/plus<T> 等无 noexcept。C++98 无 decltype，本库透明
// 比较也不标 throw()（如实登记 B，不得伪标）。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexcept, FunctionObjectsNoexceptControls)
{
  EXPECT_FALSE(noexcept(cxx14::less<int>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::greater<int>()(2, 1)));
  EXPECT_FALSE(noexcept(cxx14::plus<int>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::minus<int>()(2, 1)));
  EXPECT_FALSE(noexcept(cxx14::equal_to<int>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::less<void>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::greater<void>()(2, 1)));
  EXPECT_FALSE(noexcept(cxx14::less_equal<void>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::equal_to<void>()(1, 2)));

  Boom b1;
  Boom b2;
  EXPECT_FALSE(noexcept(cxx14::less<void>()(b1, b2)));
  EXPECT_THROW(cxx14::less<void>()(b1, b2), int);
}

// ---------------------------------------------------------------------------
// 行为：非 noexcept 入口上的用户异常必须原样传播，不得 terminate。
// ---------------------------------------------------------------------------
TEST(FunctionalNoexcept, ThrowingCallablesPropagate)
{
  Thrower t;
  C c(5);

  // function：operator() 非 noexcept，调用用户可调用体抛出的异常穿透。
  nullary_function f = t;
  EXPECT_THROW(f(), int);

  // invoke。
  EXPECT_THROW(cxx14::invoke(t), int);

  // reference_wrapper。
  cxx14::reference_wrapper<Thrower> rw(t);
  EXPECT_THROW(rw(), int);

  // mem_fn 调用成员函数抛异常。
  EXPECT_THROW(cxx14::mem_fn(&C::boom)(c), int);

  // bind 包装的可调用体抛异常。
  EXPECT_THROW(cxx14::bind(&Thrower::operator(), Thrower())(), int);

  // 透明函数对象体内 operator< 抛异常（条件 noexcept 恒 false → 传播）。
  Boom b1;
  Boom b2;
  EXPECT_THROW(cxx14::less<void>()(b1, b2), int);
}
