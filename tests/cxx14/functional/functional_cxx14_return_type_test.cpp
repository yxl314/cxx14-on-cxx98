// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional · C++14 标准模式测试（1.1.6 auto / 返回类型审计）。
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/functional.md）：
//   * 公开聚合头（function_objects/result_of/invoke/reference_wrapper/mem_fn/
//     bind/function/functional_hash）无 auto / decltype(auto) / 尾置返回类型；
//     全部返回类型由公开 typedef（first/second_argument_type、result_type、
//     _Arg_types、_Mem_fn_traits）显式给出，C++98 可表达，未发现 auto 静默
//     清空或返回类型可观察错误类 P0。
//   * 本 TU 锁定返回类型与 B 类边界：
//     - 精确返回类型与 C++14 标准 / std 对拍：reference_wrapper::get()/
//       operator T&/operator()（0/1/2/8 元、result_type 引用/值/void）；
//       mem_fn 成员函数（值/引用/const 引用/void/8 元）与成员数据
//       （对象/指针/const/ref/cref）；invoke 各形态；bind 成员函数/数据；
//       result_of 的弱结果类型（A 行）。
//     - 1.0.8 / 1.1.5 已登记 B 边界：弱结果类型可调用体（无 result_type）
//       经 refwrap/invoke 调用返回 void（std 返回真实结果）；透明比较/逻辑
//       对代理返回 bool（std 返回代理）；成员数据 mem_fn 临时对象返回
//       const int&（std 返回 int&&）；`_Mem_fn` 成员数据分支暴露 result_type
//       （BUG-FUNCTIONAL-009 扩展，std 无）；result_of 对无 result_type 的
//       可调用体无 ::type。
//     - `bind` 与 `invoke` 的调用实参须为左值（§8-4）、成员指针引用限定
//       （`&`/`&&`）不支持（需 C++14 平台能力宏）——编译失败边界只在报告中
//       以编译失败证据登记，本 TU 只做可编译的正向锁定。
//
// 对拍口径：同一表达式/同一实参下 cxx14 与 std 的返回类型（same_type）与
// 运行期值/引用身份一致；B 边界同时锁定 cxx14 与 std 两侧差异，防回归。
// 分类行来源：docs/test-contract/functional.md §1 行 2-4、6-13、15-17、
// 20-23、28-31、48、53。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；旧编译器
// 不注册本目录（tests/cxx14/README.md）。只经公开聚合头。

#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace
{

// 标准档自检：本 TU 必须以 C++14 标准模式编译（tests/cxx14/README.md）。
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
} // namespace cxx14_std_mode_selfcheck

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

// 可调用体：带 result_type 的各类别（值 / 引用 / void / 0 元 / 8 元 / 无 result_type）。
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

// 代理类型：比较/逻辑操作返回代理而非 bool，用于锁定透明 <void> 特化在
// cxx14 返回 bool、std 返回代理的 B 类差异。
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

// ---- reference_wrapper 返回类型（行 15-17） ----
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

// ---- mem_fn 返回类型（行 20-22） ----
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

// ---- invoke 返回类型（行 6-13） ----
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

// ---- bind 返回类型（行 28-31） ----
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

// ---- result_of 返回类型（行 53；无 result_type 为 B 边界） ----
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
// B6：result_of 对 PMD 走 TR1 弱结果类型 `_Res&`（实参类型不参与推导），
// cxx14 对 const C&/C&& 仍给 int&；std 按 INVOKE 给 const int&/int&&。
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

// ---- B 类边界锁定（cxx14 与 std 的已登记差异） ----
// B1：透明比较/逻辑 <void> 特化对代理返回 bool（std 返回代理）。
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

// B2：弱结果类型（无 result_type）经 refwrap / invoke 调用返回 void
// （std::ref 返回真实结果；invoke 在 C++14 std 无对应入口，直接调用为 int）。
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

// B3：成员数据 mem_fn 临时对象返回 const int&（std 返回 int&&）。
static_assert(
    same_type<decltype(cxx14::mem_fn(&C::value)(std::declval<C&&>())),
              const int&>::value,
    "cxx14 mem_fn(pmd)(C&&) -> const int&");
static_assert(
    same_type<decltype(std::mem_fn(&C::value)(std::declval<C&&>())),
              int&&>::value,
    "std mem_fn(pmd)(C&&) -> int&&");

// B4：_Mem_fn 成员数据分支暴露 result_type（扩展 BUG-FUNCTIONAL-009）。
static_assert(
    has_result_type<decltype(cxx14::mem_fn(&C::value))>::value,
    "cxx14 _Mem_fn(pmd) exposes result_type (extension)");
static_assert(
    !has_result_type<decltype(std::mem_fn(&C::value))>::value,
    "std _Mem_fn(pmd) has no result_type");

// B5：result_of 对无 result_type 的可调用体无 ::type（std 有真实结果类型）。
static_assert(
    !has_type<cxx14::result_of<NoResultType(int)>>::value,
    "cxx14 result_of<NoRT(int)> has no type");
static_assert(
    has_type<std::result_of<NoResultType(int)>>::value,
    "std result_of<NoRT(int)> has type int");

} // namespace

// CONTRACT: functional:15
// CONTRACT: functional:16
// CONTRACT: functional:17
// reference_wrapper：get()/operator T&/operator()（0/1/2/8 元）返回类型与引用
// 身份；ref 与 cref 的常性差异。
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

// CONTRACT: functional:20
// CONTRACT: functional:21
// CONTRACT: functional:22
// mem_fn：成员函数（值/引用/const 引用/void/8 元）与成员数据（对象/指针/
// const/ref/cref/临时对象）返回类型与引用身份。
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

  // 临时对象：cxx14 返回 const int&，std 返回 int&&；值一致（B3）。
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

// CONTRACT: functional:6
// CONTRACT: functional:7
// CONTRACT: functional:9
// CONTRACT: functional:10
// invoke：成员函数/成员数据/普通可调用体/函数指针/8 元/void 的返回类型与
// 引用身份（std::invoke 为 C++17 设施，C++14 侧以直接调用/refwrap 为对照）。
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

  // invoke 的调用实参为左值（§8-4：invoke 族形参为左值引用）。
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

// CONTRACT: functional:28
// CONTRACT: functional:31
// bind：自由可调用体/成员函数/成员数据（ref/cref/指针）返回类型与引用身份；
// 占位符绑定与 std::bind 对拍。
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

// CONTRACT: functional:13
// CONTRACT: functional:23
// CONTRACT: functional:48
// CONTRACT: functional:53
// B 类边界（弱结果类型 / 成员数据 mem_fn 临时对象 / _Mem_fn result_type
// 扩展 / result_of 无 ::type）：运行期行为与编译期类型锁定互证。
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

// CONTRACT: functional:2
// CONTRACT: functional:3
// CONTRACT: functional:4
// B 类边界：透明比较/逻辑 <void> 特化对代理返回 bool（std 返回代理）；
// 值语义（按 bool 解释）与 std 一致。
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
