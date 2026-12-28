// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr decltype(auto) selfcheck_ref(int& value)
{
  return (value);
}
constexpr bool selfcheck()
{
  int local = 0;
  return &selfcheck_ref(local) == &local;
}
static_assert(selfcheck(),
              "必须以 C++14 标准模式编译（decltype(auto) 保留引用类别）");
}

template <typename A, typename B>
struct same_type : ::std::false_type
{
};

template <typename A>
struct same_type<A, A> : ::std::true_type
{
};

template <typename T, typename = void>
struct has_type : ::std::false_type
{
};

template <typename T>
struct has_type<T, decltype(void(sizeof(typename T::type)))>
    : ::std::true_type
{
};

template <typename T, typename = void>
struct has_result_type : ::std::false_type
{
};

template <typename T>
struct has_result_type<T, decltype(void(sizeof(typename T::result_type)))>
    : ::std::true_type
{
};

struct IntUnary
{
  typedef int result_type;
  int operator()(int value) const { return value + 1; }
};

struct RefUnary
{
  typedef int& result_type;
  mutable int value;
  RefUnary() : value(0) {}
  int& operator()(int delta) const
  {
    value += delta;
    return value;
  }
};

struct Nullary
{
  typedef int result_type;
  int operator()() const { return 7; }
};

struct Binary
{
  typedef int result_type;
  int operator()(int a, int b) const { return a * 10 + b; }
};

struct EightF
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  {
    return a + b + c + d + e + f + g + h;
  }
};

struct NoResultType
{
  int* calls;
  explicit NoResultType(int* c) : calls(c) {}
  int operator()(int value) const
  {
    ++*calls;
    return value * 2;
  }
};

struct C
{
  int value;
  C() : value(0) {}
  explicit C(int v) : value(v) {}
  int f(int x) { return x + value; }
  int f7(int a, int b, int c, int d, int e, int f, int g)
  {
    return a + b + c + d + e + f + g + value;
  }
  int& rf() { return value; }
  const int& crf() const { return value; }
  void vf() { value += 1; }
};

int free_fn(int value) { return value + 10; }

struct Proxy
{
  bool value;
  operator bool() const { return value; }
};

Proxy operator<(const Proxy& lhs, const Proxy& rhs)
{
  return Proxy{!lhs.value && rhs.value};
}

Proxy operator==(const Proxy& lhs, const Proxy& rhs)
{
  return Proxy{lhs.value == rhs.value};
}

Proxy operator!(const Proxy& operand) { return Proxy{!operand.value}; }

static_assert(
    same_type<decltype(cxx14::ref(std::declval<RefUnary&>()).get()),
              RefUnary&>::value,
    "ref(T&).get() -> T&");
static_assert(
    same_type<decltype(cxx14::cref(std::declval<RefUnary&>()).get()),
              const RefUnary&>::value,
    "cref(T&).get() -> const T&");
static_assert(
    same_type<decltype(cxx14::ref(std::declval<int&>()).get()), int&>::value,
    "ref(int&).get() -> int&");
static_assert(
    same_type<decltype(cxx14::cref(std::declval<int&>()).get()),
              const int&>::value,
    "cref(int&).get() -> const int&");
static_assert(
    same_type<decltype(static_cast<RefUnary&>(
                    cxx14::ref(std::declval<RefUnary&>()))),
              RefUnary&>::value,
    "ref(T&) -> operator T&");
static_assert(
    same_type<decltype(static_cast<const RefUnary&>(
                    cxx14::cref(std::declval<RefUnary&>()))),
              const RefUnary&>::value,
    "cref(T&) -> operator const T&");
static_assert(
    same_type<decltype(cxx14::ref(std::declval<RefUnary&>())(
                    std::declval<int&>())),
              int&>::value,
    "ref(T&)(arg) -> result_type (int&)");
static_assert(
    same_type<decltype(cxx14::cref(std::declval<RefUnary&>())(
                    std::declval<int&>())),
              int&>::value,
    "cref(T&)(arg) -> result_type (int&)");
static_assert(
    same_type<decltype(cxx14::ref(std::declval<IntUnary&>())(
                    std::declval<int&>())),
              int>::value,
    "ref(T&)(arg) -> int");
static_assert(
    same_type<decltype(cxx14::ref(std::declval<Nullary&>())()), int>::value,
    "ref(T&)() -> int");
static_assert(
    same_type<decltype(cxx14::ref(std::declval<EightF&>())(
                    std::declval<int&>(), std::declval<int&>(),
                    std::declval<int&>(), std::declval<int&>(),
                    std::declval<int&>(), std::declval<int&>(),
                    std::declval<int&>(), std::declval<int&>())),
              int>::value,
    "ref(T&) 8-ary -> int");

static_assert(
    same_type<decltype(cxx14::mem_fn(&C::f)(std::declval<C&>(),
                                            std::declval<int&>())),
              int>::value,
    "mem_fn(pmf)(C&, int&) -> int");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::f)(std::declval<C*>(),
                                            std::declval<int&>())),
              int>::value,
    "mem_fn(pmf)(C*, int&) -> int");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::f)(
                    cxx14::ref(std::declval<C&>()), std::declval<int&>())),
              int>::value,
    "mem_fn(pmf)(ref(C&), int&) -> int");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::rf)(std::declval<C&>())), int&>::value,
    "mem_fn(&C::rf)(C&) -> int&");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::crf)(std::declval<const C&>())),
              const int&>::value,
    "mem_fn(&C::crf)(const C&) -> const int&");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::vf)(std::declval<C&>())), void>::value,
    "mem_fn(&C::vf)(C&) -> void");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::f7)(
                    std::declval<C&>(), std::declval<int&>(),
                    std::declval<int&>(), std::declval<int&>(),
                    std::declval<int&>(), std::declval<int&>(),
                    std::declval<int&>(), std::declval<int&>())),
              int>::value,
    "mem_fn(pmf7) object+7 args -> int");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(std::declval<C&>())),
              int&>::value,
    "mem_fn(pmd)(C&) -> int&");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(std::declval<const C&>())),
              const int&>::value,
    "mem_fn(pmd)(const C&) -> const int&");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(std::declval<C*>())),
              int&>::value,
    "mem_fn(pmd)(C*) -> int&");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(std::declval<const C*>())),
              const int&>::value,
    "mem_fn(pmd)(const C*) -> const int&");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(
                    cxx14::ref(std::declval<C&>()))),
              int&>::value,
    "mem_fn(pmd)(ref(C&)) -> int&");
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(
                    cxx14::cref(std::declval<C&>()))),
              const int&>::value,
    "mem_fn(pmd)(cref(C&)) -> const int&");

static_assert(
    same_type<decltype(cxx14::invoke(&C::f, std::declval<C&>(),
                                     std::declval<int&>())),
              int>::value,
    "invoke(pmf, C&, int&) -> int");
static_assert(
    same_type<decltype(cxx14::invoke(&C::f, std::declval<C*>(),
                                     std::declval<int&>())),
              int>::value,
    "invoke(pmf, C*, int&) -> int");
static_assert(
    same_type<decltype(cxx14::invoke(&C::rf, std::declval<C&>())), int&>::value,
    "invoke(&C::rf, C&) -> int&");
static_assert(
    same_type<decltype(cxx14::invoke(&C::crf, std::declval<const C&>())),
              const int&>::value,
    "invoke(&C::crf, const C&) -> const int&");
static_assert(
    same_type<decltype(cxx14::invoke(&C::vf, std::declval<C&>())), void>::value,
    "invoke(&C::vf, C&) -> void");
static_assert(
    same_type<decltype(cxx14::invoke(&C::value, std::declval<C&>())),
              int&>::value,
    "invoke(pmd, C&) -> int&");
static_assert(
    same_type<decltype(cxx14::invoke(&C::value, std::declval<const C&>())),
              const int&>::value,
    "invoke(pmd, const C&) -> const int&");
static_assert(
    same_type<decltype(cxx14::invoke(&C::value, std::declval<C*>())),
              int&>::value,
    "invoke(pmd, C*) -> int&");
static_assert(
    same_type<decltype(cxx14::invoke(&C::value, std::declval<const C*>())),
              const int&>::value,
    "invoke(pmd, const C*) -> const int&");
static_assert(
    same_type<decltype(cxx14::invoke(&C::value,
                                     cxx14::ref(std::declval<C&>()))),
              int&>::value,
    "invoke(pmd, ref(C&)) -> int&");
static_assert(
    same_type<decltype(cxx14::invoke(&C::value,
                                     cxx14::cref(std::declval<C&>()))),
              const int&>::value,
    "invoke(pmd, cref(C&)) -> const int&");
static_assert(
    same_type<decltype(cxx14::invoke(std::declval<IntUnary&>(),
                                     std::declval<int&>())),
              int>::value,
    "invoke(functor, int&) -> int");
static_assert(
    same_type<decltype(cxx14::invoke(&free_fn, std::declval<int&>())),
              int>::value,
    "invoke(function pointer, int&) -> int");
static_assert(
    same_type<decltype(cxx14::invoke(std::declval<EightF&>(),
                                     std::declval<int&>(), std::declval<int&>(),
                                     std::declval<int&>(), std::declval<int&>(),
                                     std::declval<int&>(), std::declval<int&>(),
                                     std::declval<int&>(), std::declval<int&>())),
              int>::value,
    "invoke(8-ary functor) -> int");
static_assert(
    same_type<decltype(cxx14::invoke(&C::f7, std::declval<C&>(),
                                     std::declval<int&>(), std::declval<int&>(),
                                     std::declval<int&>(), std::declval<int&>(),
                                     std::declval<int&>(), std::declval<int&>(),
                                     std::declval<int&>())),
              int>::value,
    "invoke(pmf7, C&, 7 args) -> int");

static_assert(
    same_type<decltype(cxx14::bind(IntUnary(), cxx14::placeholders::_1)(
                    std::declval<int&>())),
              int>::value,
    "bind(functor, _1)(int&) -> int");
static_assert(
    same_type<decltype(cxx14::bind(&C::f, std::declval<C&>(),
                                   std::declval<int&>())()),
              int>::value,
    "bind(pmf, C&, int&)() -> int");
static_assert(
    same_type<decltype(cxx14::bind(&C::value,
                                   cxx14::ref(std::declval<C&>()))()),
              int&>::value,
    "bind(pmd, ref(C&))() -> int&");
static_assert(
    same_type<decltype(cxx14::bind(&C::value, std::declval<C*>())()),
              int&>::value,
    "bind(pmd, C*)() -> int&");
static_assert(
    same_type<decltype(cxx14::bind(&C::value,
                                   cxx14::cref(std::declval<C&>()))()),
              const int&>::value,
    "bind(pmd, cref(C&))() -> const int&");
static_assert(
    same_type<decltype(cxx14::bind(&C::rf,
                                   cxx14::ref(std::declval<C&>()))()),
              int&>::value,
    "bind(&C::rf, ref(C&))() -> int&");

static_assert(
    same_type<cxx14::result_of<IntUnary(int)>::type, int>::value,
    "result_of<IntUnary(int)> -> int");
static_assert(
    same_type<std::result_of<IntUnary(int)>::type, int>::value,
    "std result_of<IntUnary(int)> -> int");
typedef int (C::*c_pmf_t)(int);
static_assert(
    same_type<cxx14::result_of<c_pmf_t(C&, int)>::type, int>::value,
    "result_of<pmf(C&, int)> -> int");
typedef int C::*c_pmd_t;
static_assert(
    same_type<cxx14::result_of<c_pmd_t(C&)>::type, int&>::value,
    "result_of<pmd(C&)> -> int&");
static_assert(
    same_type<cxx14::result_of<c_pmd_t(const C&)>::type, int&>::value,
    "cxx14 result_of<pmd(const C&)> -> int& (weak result type)");
static_assert(
    same_type<std::result_of<c_pmd_t(const C&)>::type, const int&>::value,
    "std result_of<pmd(const C&)> -> const int&");
static_assert(
    same_type<cxx14::result_of<c_pmd_t(C&&)>::type, int&>::value,
    "cxx14 result_of<pmd(C&&)> -> int& (weak result type)");
static_assert(
    same_type<std::result_of<c_pmd_t(C&&)>::type, int&&>::value,
    "std result_of<pmd(C&&)> -> int&&");
typedef int (*fp_t)(int);
static_assert(
    same_type<cxx14::result_of<fp_t(int)>::type, int>::value,
    "result_of<function pointer> -> int");

static_assert(
    same_type<decltype(cxx14::less<void>()(std::declval<Proxy>(),
                                           std::declval<Proxy>())),
              bool>::value,
    "cxx14 transparent less<void> returns bool for proxy");
static_assert(
    same_type<decltype(std::less<void>()(std::declval<Proxy>(),
                                         std::declval<Proxy>())),
              Proxy>::value,
    "std transparent less<void> returns proxy");
static_assert(
    same_type<decltype(cxx14::logical_not<void>()(std::declval<Proxy>())),
              bool>::value,
    "cxx14 transparent logical_not<void> returns bool for proxy");
static_assert(
    same_type<decltype(std::logical_not<void>()(std::declval<Proxy>())),
              Proxy>::value,
    "std transparent logical_not<void> returns proxy");

static_assert(
    same_type<decltype(cxx14::ref(std::declval<NoResultType&>())(
                    std::declval<int&>())),
              void>::value,
    "cxx14 ref(NoRT&)(int&) -> void");
static_assert(
    same_type<decltype(std::ref(std::declval<NoResultType&>())(
                    std::declval<int&>())),
              int>::value,
    "std ref(NoRT&)(int&) -> int");
static_assert(
    same_type<decltype(cxx14::invoke(std::declval<NoResultType&>(),
                                     std::declval<int&>())),
              void>::value,
    "cxx14 invoke(NoRT&, int&) -> void");

static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(std::declval<C&&>())),
              const int&>::value,
    "cxx14 mem_fn(pmd)(C&&) -> const int&");
static_assert(
    same_type<decltype(std::mem_fn(&C::value)(std::declval<C&&>())),
              int&&>::value,
    "std mem_fn(pmd)(C&&) -> int&&");

static_assert(
    has_result_type<decltype(cxx14::mem_fn(&C::value))>::value,
    "cxx14 _Mem_fn(pmd) exposes result_type (extension)");
static_assert(
    !has_result_type<decltype(std::mem_fn(&C::value))>::value,
    "std _Mem_fn(pmd) has no result_type");

static_assert(
    !has_type<cxx14::result_of<NoResultType(int)>>::value,
    "cxx14 result_of<NoRT(int)> has no type");
static_assert(
    has_type<std::result_of<NoResultType(int)>>::value,
    "std result_of<NoRT(int)> has type int");

}

TEST(FunctionalCxx14ReturnType, ReferenceWrapperReturnTypes)
{
  int x = 5;
  cxx14::reference_wrapper<int> r = cxx14::ref(x);
  EXPECT_EQ(&x, &r.get());
  r.get() = 7;
  EXPECT_EQ(7, x);
  EXPECT_EQ(&x, &static_cast<int&>(r));

  const int cx = 9;
  EXPECT_EQ(&cx, &cxx14::cref(cx).get());
  EXPECT_EQ(&cx, &static_cast<const int&>(cxx14::cref(cx)));

  RefUnary ru;
  cxx14::reference_wrapper<RefUnary> rr = cxx14::ref(ru);
  EXPECT_EQ(&ru.value, &rr(3));
  EXPECT_EQ(3, ru.value);
  EXPECT_EQ(&ru.value, &rr(4));
  EXPECT_EQ(7, ru.value);
  EXPECT_EQ(&ru.value, &cxx14::cref(ru)(4));
  EXPECT_EQ(11, ru.value);

  IntUnary iu;
  EXPECT_EQ(iu(4), cxx14::ref(iu)(4));
  EXPECT_EQ(iu(5), cxx14::cref(iu)(5));

  Nullary nu;
  EXPECT_EQ(7, cxx14::ref(nu)());
  EXPECT_EQ(7, cxx14::cref(nu)());

  EightF eight;
  EXPECT_EQ(36, cxx14::ref(eight)(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_EQ(36, cxx14::cref(eight)(1, 2, 3, 4, 5, 6, 7, 8));

  EXPECT_EQ(&x, &cxx14::ref(x).get());
  const int cy = 11;
  EXPECT_EQ(&cy, &cxx14::cref(cy).get());
}

TEST(FunctionalCxx14ReturnType, MemFnReturnTypesMatchStd)
{
  C c(10);
  int arg = 5;
  EXPECT_EQ(c.f(arg), cxx14::mem_fn(&C::f)(c, arg));
  EXPECT_EQ(c.f(arg), cxx14::mem_fn(&C::f)(&c, arg));
  EXPECT_EQ(c.f(arg), cxx14::mem_fn(&C::f)(cxx14::ref(c), arg));
  EXPECT_EQ(c.f(arg), std::mem_fn(&C::f)(c, arg));
  EXPECT_EQ(c.f(arg), std::mem_fn(&C::f)(&c, arg));
  EXPECT_EQ(c.f(arg), std::mem_fn(&C::f)(std::ref(c), arg));

  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::value)(c));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::value)(&c));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::value)(cxx14::ref(c)));
  EXPECT_EQ(&c.value, &std::mem_fn(&C::value)(c));
  EXPECT_EQ(&c.value, &std::mem_fn(&C::value)(&c));

  const C& cc = c;
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::value)(cc));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::value)(&cc));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::value)(cxx14::cref(c)));
  EXPECT_EQ(&c.value, &std::mem_fn(&C::value)(cc));

  EXPECT_EQ(c.value, cxx14::mem_fn(&C::value)(C(10)));
  EXPECT_EQ(c.value, std::mem_fn(&C::value)(C(10)));

  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::rf)(c));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::crf)(cc));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::crf)(c));
  c.value = 10;
  cxx14::mem_fn(&C::vf)(c);
  EXPECT_EQ(11, c.value);
  EXPECT_EQ(c.f7(1, 2, 3, 4, 5, 6, 7),
            cxx14::mem_fn(&C::f7)(c, 1, 2, 3, 4, 5, 6, 7));
}

TEST(FunctionalCxx14ReturnType, InvokeReturnTypesMatchStdSemantics)
{
  C c(10);
  int arg = 5;
  EXPECT_EQ(c.f(arg), cxx14::invoke(&C::f, c, arg));
  EXPECT_EQ(c.f(arg), cxx14::invoke(&C::f, &c, arg));
  EXPECT_EQ(c.f(arg), cxx14::invoke(&C::f, cxx14::ref(c), arg));

  EXPECT_EQ(&c.value, &cxx14::invoke(&C::rf, c));
  const C& cc = c;
  EXPECT_EQ(&c.value, &cxx14::invoke(&C::crf, cc));
  c.value = 10;
  cxx14::invoke(&C::vf, c);
  EXPECT_EQ(11, c.value);

  EXPECT_EQ(&c.value, &cxx14::invoke(&C::value, c));
  EXPECT_EQ(&c.value, &cxx14::invoke(&C::value, cc));
  EXPECT_EQ(&c.value, &cxx14::invoke(&C::value, &c));
  EXPECT_EQ(&c.value, &cxx14::invoke(&C::value, &cc));
  EXPECT_EQ(&c.value, &cxx14::invoke(&C::value, cxx14::ref(c)));
  EXPECT_EQ(&c.value, &cxx14::invoke(&C::value, cxx14::cref(c)));

  IntUnary iu;
  EXPECT_EQ(iu(arg), cxx14::invoke(iu, arg));
  EXPECT_EQ(iu(arg), cxx14::invoke(IntUnary(), arg));
  EXPECT_EQ(arg + 10, cxx14::invoke(&free_fn, arg));

  int l1 = 1;
  int l2 = 2;
  int l3 = 3;
  int l4 = 4;
  int l5 = 5;
  int l6 = 6;
  int l7 = 7;
  int l8 = 8;
  EightF eight;
  EXPECT_EQ(36, cxx14::invoke(eight, l1, l2, l3, l4, l5, l6, l7, l8));

  int calls = 0;
  NoResultType nrt(&calls);
  cxx14::invoke(nrt, arg);
  EXPECT_EQ(1, calls);
  nrt(arg);
  EXPECT_EQ(2, calls);

  EXPECT_EQ(c.f7(l1, l2, l3, l4, l5, l6, l7),
            cxx14::invoke(&C::f7, c, l1, l2, l3, l4, l5, l6, l7));
}

TEST(FunctionalCxx14ReturnType, BindReturnTypesMatchStd)
{
  int arg = 5;
  EXPECT_EQ(6, cxx14::bind(IntUnary(), cxx14::placeholders::_1)(arg));
  EXPECT_EQ(6, std::bind(IntUnary(), std::placeholders::_1)(arg));

  int a = 3;
  int b = 4;
  EXPECT_EQ(34, cxx14::bind(Binary(), cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(a, b));
  EXPECT_EQ(34, std::bind(Binary(), std::placeholders::_1,
                         std::placeholders::_2)(a, b));

  C c(10);
  EXPECT_EQ(c.f(arg),
            cxx14::bind(&C::f, cxx14::ref(c), cxx14::placeholders::_1)(arg));
  EXPECT_EQ(c.f(arg),
            std::bind(&C::f, std::ref(c), std::placeholders::_1)(arg));
  EXPECT_EQ(&c.value, &cxx14::bind(&C::value, cxx14::ref(c))());
  EXPECT_EQ(&c.value, &cxx14::bind(&C::value, &c)());
  EXPECT_EQ(&c.value, &cxx14::bind(&C::value, cxx14::cref(c))());
  EXPECT_EQ(&c.value, &cxx14::bind(&C::rf, cxx14::ref(c))());
  EXPECT_EQ(&c.value, &cxx14::bind(&C::crf, cxx14::cref(c))());
  EXPECT_EQ(&c.value, &std::bind(&C::value, std::ref(c))());
  EXPECT_EQ(&c.value, &std::bind(&C::value, &c)());
}

TEST(FunctionalCxx14ReturnType, WeakResultAndExtensionBoundaries)
{
  int calls = 0;
  NoResultType nrt(&calls);
  cxx14::reference_wrapper<NoResultType> cxx_rw = cxx14::ref(nrt);
  cxx_rw(3);
  EXPECT_EQ(1, calls);
  EXPECT_EQ(6, std::ref(nrt)(3));
  EXPECT_EQ(2, calls);

  int arg = 4;
  cxx14::invoke(nrt, arg);
  EXPECT_EQ(3, calls);
  EXPECT_EQ(8, nrt(4));
  EXPECT_EQ(4, calls);

  EXPECT_EQ(10, cxx14::mem_fn(&C::value)(C(10)));
  EXPECT_EQ(10, std::mem_fn(&C::value)(C(10)));

  EXPECT_TRUE(
      (has_result_type<decltype(cxx14::mem_fn(&C::value))>::value));
  EXPECT_FALSE(
      (has_result_type<decltype(std::mem_fn(&C::value))>::value));

  EXPECT_FALSE((has_type<cxx14::result_of<NoResultType(int)>>::value));
  EXPECT_TRUE((has_type<std::result_of<NoResultType(int)>>::value));
  EXPECT_TRUE((same_type<cxx14::result_of<IntUnary(int)>::type, int>::value));
  EXPECT_TRUE((same_type<cxx14::result_of<fp_t(int)>::type, int>::value));
}

TEST(FunctionalCxx14ReturnType, TransparentProxyReturnBoundary)
{
  Proxy p{true};
  Proxy q{false};
  EXPECT_FALSE(cxx14::less<void>()(p, q));
  EXPECT_FALSE(static_cast<bool>(std::less<void>()(p, q)));
  EXPECT_TRUE(cxx14::less<void>()(q, p));
  EXPECT_TRUE(static_cast<bool>(std::less<void>()(q, p)));

  EXPECT_TRUE(cxx14::equal_to<void>()(p, Proxy{true}));
  EXPECT_TRUE(static_cast<bool>(std::equal_to<void>()(p, Proxy{true})));
  EXPECT_FALSE(cxx14::equal_to<void>()(p, q));
  EXPECT_FALSE(static_cast<bool>(std::equal_to<void>()(p, q)));

  EXPECT_FALSE(cxx14::logical_not<void>()(p));
  EXPECT_FALSE(static_cast<bool>(std::logical_not<void>()(p)));
  EXPECT_TRUE(cxx14::logical_not<void>()(q));
  EXPECT_TRUE(static_cast<bool>(std::logical_not<void>()(q)));

  EXPECT_TRUE((same_type<decltype(cxx14::less<void>()(p, q)), bool>::value));
  EXPECT_TRUE((same_type<decltype(std::less<void>()(p, q)), Proxy>::value));
  EXPECT_TRUE((same_type<decltype(cxx14::logical_not<void>()(p)), bool>::value));
  EXPECT_TRUE(
      (same_type<decltype(std::logical_not<void>()(p)), Proxy>::value));
}
