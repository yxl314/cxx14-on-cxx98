// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic · C++14 标准模式 constexpr / auto / 返回类型对拍（1.1.6 属性族审计）
//
// 对拍口径（建议先读 docs/验证/1.1.6/variadic.md）：
//   * 本模块为纯扩展模块（docs/API分析/api-comparison/variadic.md：A=0/B=0/C=0/D=159），
//     std 无 variadic/construct 同名头，<tuple> 的 tuple_size/tuple_element 只作
//     语义参照；C++14 属性族基准 = C++14 语言规则 + 上述参考面：
//       - 类型表常量（tuple_size/contains/index_of 的 value 与 npos）是整型常量
//         成员，必须能直接用于 C++14 常量表达式（static_assert / constexpr 变量 /
//         非类型模板实参），其声明类型与 std::tuple_size / std::integral_constant
//         的 value 同形（const std::size_t / const bool）；cv 表转发后常量语义不变；
//       - tuple_element 的类型结果保持既有 cv 并集语义（A5/A6，类型层无运行期返回）；
//       - construct 的 apply/in_place 0~8 元（右值族与左值族重载）返回类型必须
//         精确为 T*（数组/函数/引用元素不改变返回类型）；左值族是函数模板，显式
//         指定模板实参后其函数指针类型也必须是 T*(...)；
//       - apply/in_place 体内含动态分配 `new` / placement `new`：C++14 [expr.const]
//         不允许把 new 调用放进常量表达式，且 g++/clang++ 均拒绝在 constexpr 函数
//         体内调用 `operator new`（-Winvalid-constexpr），因此二者不可标注 constexpr，
//         属 B 类边界（见报告 §3），调用侧只能观察到运行时返回 T*。
//   * 只经公开聚合头 <cxx14/variadic/variadic.hpp> + 标准头 + gtest；CXX14_TYPELIST*
//     是本模块公开宏（固定元数 1..8 与统一入口），不是测试侧注入宏。

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::typelist<int, cxx14::typelist<const char*, cxx14::null_type> >
  list_ic;
typedef cxx14::typelist<int, cxx14::typelist<const double,
                                             cxx14::typelist<volatile char> > >
  cv_list;

// ---------------------------------------------------------------------------
// 1. 类型表常量的常量表达式可用性与声明类型（A3~A6 相关常量面）
// ---------------------------------------------------------------------------

// tuple_size：空表 0；N 元 = N；cv 表转发不改变长度。
static_assert(cxx14::tuple_size<cxx14::null_type>::value == 0,
              "tuple_size<null_type> 是常量表达式 0");
static_assert(cxx14::tuple_size<const cxx14::null_type>::value == 0,
              "tuple_size<const null_type> 转发为常量 0");
static_assert(cxx14::tuple_size<list_ic>::value == 2,
              "tuple_size<list_ic> 是常量表达式 2");
static_assert(cxx14::tuple_size<const list_ic>::value == 2,
              "tuple_size<const TL> 转发常量 2");
static_assert(cxx14::tuple_size<volatile list_ic>::value == 2,
              "tuple_size<volatile TL> 转发常量 2");
static_assert(cxx14::tuple_size<const volatile list_ic>::value == 2,
              "tuple_size<const volatile TL> 转发常量 2");

// contains：空表假；命中真；未命中假；表级 cv 不改结果。
static_assert(!cxx14::contains<cxx14::null_type, int>::value,
              "contains<null_type, T> 是常量表达式 false");
static_assert(cxx14::contains<list_ic, int>::value,
              "contains 命中是常量表达式 true");
static_assert(!cxx14::contains<list_ic, double>::value,
              "contains 未命中是常量表达式 false");
static_assert(cxx14::contains<const list_ic, const char*>::value,
              "contains 对 const 表转发命中为 true");

// index_of：首次出现下标；未命中 = 表长（哨兵）；空表 0；npos 恒等于表长。
static_assert(cxx14::index_of<list_ic, int>::value == 0,
              "index_of 首元命中是常量 0");
static_assert(cxx14::index_of<list_ic, const char*>::value == 1,
              "index_of 第二元命中是常量 1");
static_assert(cxx14::index_of<list_ic, double>::value == 2,
              "index_of 未命中哨兵等于表长 2");
static_assert(cxx14::index_of<const list_ic, const char*>::value == 1,
              "index_of 对 const 表转发命中为常量 1");
static_assert(cxx14::index_of<const list_ic, double>::value == 2,
              "index_of 对 const 表转发未命中为哨兵 2");
static_assert(cxx14::index_of<cxx14::null_type, int>::npos == 0,
              "空表 index_of::npos 是常量 0");
static_assert(cxx14::index_of<list_ic, int>::npos == 2,
              "命中分支 index_of::npos 恒等于表长 2");
static_assert(cxx14::index_of<list_ic, double>::npos == 2,
              "未命中分支 index_of::npos 恒等于表长 2");
static_assert(cxx14::index_of<const list_ic, double>::npos == 2,
              "cv 表转发 index_of::npos 为常量 2");

// 声明类型与 std 对拍：std::tuple_size / std::integral_constant 的 value 是
// const 整型常量；cxx14 的常量成员必须同形（可用于 constexpr 变量/非类型实参）。
static_assert(
  std::is_same<decltype(cxx14::tuple_size<list_ic>::value),
               decltype(std::tuple_size<std::tuple<int, const char*> >::value)>::value,
  "tuple_size::value 声明类型与 std::tuple_size 同形（const std::size_t）");
static_assert(
  std::is_same<decltype(cxx14::contains<list_ic, int>::value),
               decltype(std::integral_constant<bool, true>::value)>::value,
  "contains::value 声明类型与 std::integral_constant<bool,..> 同形（const bool）");
static_assert(
  std::is_same<decltype(cxx14::index_of<list_ic, const char*>::value),
               decltype(std::integral_constant<std::size_t, 1>::value)>::value,
  "index_of::value 声明类型为 const std::size_t");
static_assert(
  std::is_same<decltype(cxx14::index_of<list_ic, double>::npos),
               decltype(std::integral_constant<std::size_t, 2>::value)>::value,
  "index_of::npos 声明类型为 const std::size_t");

// 显式 constexpr 变量初始化：证明常量成员可用于 C++14 常量求值上下文。
constexpr std::size_t k_size = cxx14::tuple_size<list_ic>::value;
constexpr bool k_has_int = cxx14::contains<list_ic, int>::value;
constexpr std::size_t k_hit = cxx14::index_of<list_ic, const char*>::value;
constexpr std::size_t k_miss = cxx14::index_of<list_ic, double>::value;
constexpr std::size_t k_npos = cxx14::index_of<list_ic, double>::npos;
constexpr std::size_t k_empty_size = cxx14::tuple_size<cxx14::null_type>::value;
static_assert(k_size == 2, "constexpr 变量读取 tuple_size 为 2");
static_assert(k_has_int, "constexpr 变量读取 contains 为 true");
static_assert(k_hit == 1, "constexpr 变量读取 index_of 命中为 1");
static_assert(k_miss == 2, "constexpr 变量读取 index_of 未命中为 2");
static_assert(k_npos == 2, "constexpr 变量读取 index_of::npos 为 2");
static_assert(k_empty_size == 0, "constexpr 变量读取空表 tuple_size 为 0");

// tuple_element 类型转发（A5/A6）：cv 表按元素顶层 cv 并集，幂等。
static_assert(std::is_same<cxx14::tuple_element<0, list_ic>::type, int>::value,
              "tuple_element<0, list_ic> 为 int");
static_assert(
  std::is_same<cxx14::tuple_element<1, list_ic>::type, const char*>::value,
  "tuple_element<1, list_ic> 为 const char*");
static_assert(
  std::is_same<cxx14::tuple_element<0, const cv_list>::type, const int>::value,
  "const 表第 0 元加顶层 const");
static_assert(
  std::is_same<cxx14::tuple_element<1, const cv_list>::type,
               const double>::value,
  "const 表第 1 元 const 幂等");
static_assert(
  std::is_same<cxx14::tuple_element<2, const cv_list>::type,
               const volatile char>::value,
  "const 表第 2 元与元素 volatile 取并集");

// ---------------------------------------------------------------------------
// 2. construct 返回类型矩阵：apply/in_place 0~8 元（右值族 + 左值族）均返回 T*
// ---------------------------------------------------------------------------

// 0~8 元整数构造目标；value 记录实参和供运行期验证。
struct MatrixTarget
{
  int value;
  MatrixTarget() : value(0) {}
  MatrixTarget(int a) : value(a) {}
  MatrixTarget(int a, int b) : value(a + b) {}
  MatrixTarget(int a, int b, int c) : value(a + b + c) {}
  MatrixTarget(int a, int b, int c, int d) : value(a + b + c + d) {}
  MatrixTarget(int a, int b, int c, int d, int e) : value(a + b + c + d + e) {}
  MatrixTarget(int a, int b, int c, int d, int e, int f)
    : value(a + b + c + d + e + f)
  {
  }
  MatrixTarget(int a, int b, int c, int d, int e, int f, int g)
    : value(a + b + c + d + e + f + g)
  {
  }
  MatrixTarget(int a, int b, int c, int d, int e, int f, int g, int h)
    : value(a + b + c + d + e + f + g + h)
  {
  }
};

// 左值族隐式转换目标：构造形参是 Base&，实参是 Derived 左值（仅左值族模板
// 可精确绑定 Derived&；非模板 const Base& 族也可绑定但需限定转换）。
struct Base
{
  Base() {}
};
struct Derived : Base
{
};
struct BaseRefTarget
{
  explicit BaseRefTarget(Base&) : bound(true) {}
  bool bound;
};

// 断言助手：展开为静态断言（调用点不再写分号）。
#define VARIADIC_RET_ASSERT_APPLY(MSG, CTOR, ...)                              \
  static_assert(                                                               \
    ::std::is_same<decltype(CTOR::apply(__VA_ARGS__)), MatrixTarget*>::value,  \
    MSG);

#define VARIADIC_RET_ASSERT_INPLACE(MSG, CTOR, ...)                            \
  static_assert(                                                               \
    ::std::is_same<decltype(CTOR::in_place(__VA_ARGS__)),                      \
                   MatrixTarget*>::value,                                      \
    MSG);

// 0 元：apply() / in_place(storage)
typedef cxx14::variadic::construct<MatrixTarget, cxx14::null_type> vrt_ctor_0;
static_assert(
  std::is_same<decltype(vrt_ctor_0::apply()), MatrixTarget*>::value,
  "apply() 0 元返回 T*");
static_assert(
  std::is_same<decltype(vrt_ctor_0::in_place(::std::declval<void*>())),
               MatrixTarget*>::value,
  "in_place() 0 元返回 T*");

// 1 元
typedef cxx14::variadic::construct<MatrixTarget, CXX14_TYPELIST_1(int)>
  vrt_ctor_1;
VARIADIC_RET_ASSERT_APPLY("apply(1) 右值返回 T*", vrt_ctor_1,
                          ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(1) 左值族返回 T*", vrt_ctor_1,
                          ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(1) 右值返回 T*", vrt_ctor_1,
                            ::std::declval<void*>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(1) 左值族返回 T*", vrt_ctor_1,
                            ::std::declval<void*>(), ::std::declval<int&>())

// 2 元
typedef cxx14::variadic::construct<MatrixTarget, CXX14_TYPELIST_2(int, int)>
  vrt_ctor_2;
VARIADIC_RET_ASSERT_APPLY("apply(2) 右值返回 T*", vrt_ctor_2,
                          ::std::declval<int>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(2) 左值族返回 T*", vrt_ctor_2,
                          ::std::declval<int&>(), ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(2) 右值返回 T*", vrt_ctor_2,
                            ::std::declval<void*>(), ::std::declval<int>(),
                            ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(2) 左值族返回 T*", vrt_ctor_2,
                            ::std::declval<void*>(), ::std::declval<int&>(),
                            ::std::declval<int&>())

// 3 元
typedef cxx14::variadic::construct<MatrixTarget,
                                   CXX14_TYPELIST_3(int, int, int)>
  vrt_ctor_3;
VARIADIC_RET_ASSERT_APPLY("apply(3) 右值返回 T*", vrt_ctor_3,
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(3) 左值族返回 T*", vrt_ctor_3,
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(3) 右值返回 T*", vrt_ctor_3,
                            ::std::declval<void*>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(3) 左值族返回 T*", vrt_ctor_3,
                            ::std::declval<void*>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>())

// 4 元
typedef cxx14::variadic::construct<MatrixTarget,
                                   CXX14_TYPELIST_4(int, int, int, int)>
  vrt_ctor_4;
VARIADIC_RET_ASSERT_APPLY("apply(4) 右值返回 T*", vrt_ctor_4,
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(4) 左值族返回 T*", vrt_ctor_4,
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(4) 右值返回 T*", vrt_ctor_4,
                            ::std::declval<void*>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(4) 左值族返回 T*", vrt_ctor_4,
                            ::std::declval<void*>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>())

// 5 元
typedef cxx14::variadic::construct<MatrixTarget,
                                   CXX14_TYPELIST_5(int, int, int, int, int)>
  vrt_ctor_5;
VARIADIC_RET_ASSERT_APPLY("apply(5) 右值返回 T*", vrt_ctor_5,
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(5) 左值族返回 T*", vrt_ctor_5,
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(5) 右值返回 T*", vrt_ctor_5,
                            ::std::declval<void*>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(5) 左值族返回 T*", vrt_ctor_5,
                            ::std::declval<void*>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>())

// 6 元
typedef cxx14::variadic::construct<
  MatrixTarget, CXX14_TYPELIST_6(int, int, int, int, int, int)>
  vrt_ctor_6;
VARIADIC_RET_ASSERT_APPLY("apply(6) 右值返回 T*", vrt_ctor_6,
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(6) 左值族返回 T*", vrt_ctor_6,
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(6) 右值返回 T*", vrt_ctor_6,
                            ::std::declval<void*>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(6) 左值族返回 T*", vrt_ctor_6,
                            ::std::declval<void*>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>())

// 7 元
typedef cxx14::variadic::construct<
  MatrixTarget, CXX14_TYPELIST_7(int, int, int, int, int, int, int)>
  vrt_ctor_7;
VARIADIC_RET_ASSERT_APPLY("apply(7) 右值返回 T*", vrt_ctor_7,
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(7) 左值族返回 T*", vrt_ctor_7,
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(7) 右值返回 T*", vrt_ctor_7,
                            ::std::declval<void*>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(7) 左值族返回 T*", vrt_ctor_7,
                            ::std::declval<void*>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>())

// 8 元
typedef cxx14::variadic::construct<
  MatrixTarget,
  CXX14_TYPELIST_8(int, int, int, int, int, int, int, int)>
  vrt_ctor_8;
VARIADIC_RET_ASSERT_APPLY("apply(8) 右值返回 T*", vrt_ctor_8,
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>(),
                          ::std::declval<int>(), ::std::declval<int>())
VARIADIC_RET_ASSERT_APPLY("apply(8) 左值族返回 T*", vrt_ctor_8,
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>(),
                          ::std::declval<int&>(), ::std::declval<int&>())
VARIADIC_RET_ASSERT_INPLACE("in_place(8) 右值返回 T*", vrt_ctor_8,
                            ::std::declval<void*>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>(), ::std::declval<int>(),
                            ::std::declval<int>())
VARIADIC_RET_ASSERT_INPLACE("in_place(8) 左值族返回 T*", vrt_ctor_8,
                            ::std::declval<void*>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>(), ::std::declval<int&>(),
                            ::std::declval<int&>())

// 左值族函数模板的声明返回类型：显式指定模板实参后取地址，函数指针类型必须是
// T*(...)；若返回类型或形参类型偏离，此处静态断言/取地址即失败。
static_assert(
  std::is_same<decltype(&vrt_ctor_1::apply<int>),
               MatrixTarget* (*)(int&)>::value,
  "左值族 apply<int> 的函数指针类型为 T*(int&)");
static_assert(
  std::is_same<decltype(&vrt_ctor_1::in_place<int>),
               MatrixTarget* (*)(void*, int&)>::value,
  "左值族 in_place<int> 的函数指针类型为 T*(void*, int&)");
static_assert(
  std::is_same<decltype(&vrt_ctor_8::apply<int, int, int, int, int, int, int, int>),
               MatrixTarget* (*)(int&, int&, int&, int&, int&, int&, int&,
                                 int&)>::value,
  "8 元左值族 apply 的函数指针类型为 T*(int& x8)");
static_assert(
  std::is_same<decltype(&vrt_ctor_8::in_place<int, int, int, int, int, int,
                                              int, int>),
               MatrixTarget* (*)(void*, int&, int&, int&, int&, int&, int&,
                                 int&, int&)>::value,
  "8 元左值族 in_place 的函数指针类型为 T*(void*, int& x8)");

// 派生到基类左值绑定：左值族模板以 Derived& 精确绑定，返回类型仍为 T*。
typedef cxx14::variadic::construct<BaseRefTarget, CXX14_TYPELIST_1(Base)>
  vrt_base_ctor;
static_assert(
  std::is_same<decltype(&vrt_base_ctor::apply<Derived>),
               BaseRefTarget* (*)(Derived&)>::value,
  "派生到基类左值绑定的 apply<Derived> 返回 T*");
static_assert(
  std::is_same<decltype(&vrt_base_ctor::in_place<Derived>),
               BaseRefTarget* (*)(void*, Derived&)>::value,
  "派生到基类左值绑定的 in_place<Derived> 返回 T*");
static_assert(
  std::is_same<decltype(vrt_base_ctor::apply(::std::declval<Derived&>())),
               BaseRefTarget*>::value,
  "decltype(BaseRefTarget::apply(Derived&)) 为 T*");

#undef VARIADIC_RET_ASSERT_APPLY
#undef VARIADIC_RET_ASSERT_INPLACE

} // namespace

// CONTRACT: variadic:3
// CONTRACT: variadic:4
// CONTRACT: variadic:5
// CONTRACT: variadic:6
// 类型表常量在 C++14 常量表达式与运行期均可读；cv 表转发语义不变。
TEST(VariadicCxx14ConstexprAuto, MetaConstantsAreUsableInConstantExpressions)
{
  constexpr std::size_t size = cxx14::tuple_size<list_ic>::value;
  constexpr bool has_int = cxx14::contains<list_ic, int>::value;
  constexpr std::size_t hit = cxx14::index_of<list_ic, const char*>::value;
  constexpr std::size_t miss = cxx14::index_of<list_ic, double>::value;
  constexpr std::size_t npos = cxx14::index_of<list_ic, double>::npos;

  // tuple_size<null_type>::value 按既有 B 边界不可 odr-use（无类外定义）；
  // 用一元 + 强制立即左值到右值转换，只做运行期读取，不绑定引用。
  EXPECT_EQ(0u, +cxx14::tuple_size<cxx14::null_type>::value);
  EXPECT_EQ(0u, +cxx14::tuple_size<const cxx14::null_type>::value);
  EXPECT_EQ(2u, size);
  EXPECT_EQ(2u, cxx14::tuple_size<const list_ic>::value);
  EXPECT_EQ(2u, cxx14::tuple_size<volatile list_ic>::value);
  EXPECT_EQ(2u, cxx14::tuple_size<const volatile list_ic>::value);

  EXPECT_TRUE(has_int);
  EXPECT_FALSE((cxx14::contains<list_ic, double>::value));
  EXPECT_TRUE((cxx14::contains<const list_ic, const char*>::value));
  EXPECT_EQ(0u, (cxx14::index_of<list_ic, int>::value));
  EXPECT_EQ(1u, hit);
  EXPECT_EQ(2u, miss);
  EXPECT_EQ(2u, npos);
  EXPECT_EQ(0u, (cxx14::index_of<cxx14::null_type, int>::npos));
  EXPECT_EQ(2u, (cxx14::index_of<list_ic, int>::npos));
  EXPECT_EQ(2u, (cxx14::index_of<const list_ic, double>::npos));

  EXPECT_TRUE((std::is_same<cxx14::tuple_element<0, list_ic>::type,
                            int>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<1, list_ic>::type,
                            const char*>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<2, const cv_list>::type,
                            const volatile char>::value));
}

// CONTRACT: variadic:17
// CONTRACT: variadic:18
// CONTRACT: variadic:19
// apply/in_place 返回 T*，0~8 元与左值族均指向新建/就地对象。
TEST(VariadicCxx14ConstexprAuto, ConstructReturnTypesAreTargetPointer)
{
  MatrixTarget* p0 = vrt_ctor_0::apply();
  ASSERT_TRUE(p0 != 0);
  EXPECT_EQ(0, p0->value);
  delete p0;

  int a = 7;
  MatrixTarget* p1 = vrt_ctor_1::apply(a);
  ASSERT_TRUE(p1 != 0);
  EXPECT_EQ(7, p1->value);
  delete p1;

  MatrixTarget* p3 = vrt_ctor_3::apply(1, 2, 3);
  ASSERT_TRUE(p3 != 0);
  EXPECT_EQ(6, p3->value);
  delete p3;

  MatrixTarget* p8 = vrt_ctor_8::apply(1, 2, 3, 4, 5, 6, 7, 8);
  ASSERT_TRUE(p8 != 0);
  EXPECT_EQ(36, p8->value);
  delete p8;

  alignas(MatrixTarget) unsigned char storage[sizeof(MatrixTarget)];
  MatrixTarget* q0 = vrt_ctor_0::in_place(storage);
  EXPECT_EQ(static_cast<void*>(q0), static_cast<void*>(storage));
  EXPECT_EQ(0, q0->value);
  q0->~MatrixTarget();

  MatrixTarget* q8 = vrt_ctor_8::in_place(storage, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<void*>(q8), static_cast<void*>(storage));
  EXPECT_EQ(36, q8->value);
  q8->~MatrixTarget();

  Derived d;
  BaseRefTarget* pb = vrt_base_ctor::apply(d);
  ASSERT_TRUE(pb != 0);
  EXPECT_TRUE(pb->bound);
  delete pb;
}

// auto / decltype(auto) 在调用侧必须把返回类型推导为 T*（含左值族与 in_place）。
TEST(VariadicCxx14ConstexprAuto, AutoAndDecltypeAutoDeduceTargetPointer)
{
  auto p0 = vrt_ctor_0::apply();
  static_assert(std::is_same<decltype(p0), MatrixTarget*>::value,
                "auto 推导 apply() 为 T*");
  decltype(auto) p0d = vrt_ctor_0::apply();
  static_assert(std::is_same<decltype(p0d), MatrixTarget*>::value,
                "decltype(auto) 推导 apply() 为 T*");
  ASSERT_TRUE(p0 != 0);
  ASSERT_TRUE(p0d != 0);
  EXPECT_EQ(0, p0->value);
  EXPECT_EQ(0, p0d->value);
  delete p0;
  delete p0d;

  int x = 21;
  auto p1 = vrt_ctor_1::apply(x);
  static_assert(std::is_same<decltype(p1), MatrixTarget*>::value,
                "auto 推导左值族 apply 为 T*");
  decltype(auto) p1d = vrt_ctor_1::apply(x);
  static_assert(std::is_same<decltype(p1d), MatrixTarget*>::value,
                "decltype(auto) 推导左值族 apply 为 T*");
  ASSERT_TRUE(p1 != 0);
  ASSERT_TRUE(p1d != 0);
  EXPECT_EQ(21, p1->value);
  EXPECT_EQ(21, p1d->value);
  delete p1;
  delete p1d;

  alignas(MatrixTarget) unsigned char storage[sizeof(MatrixTarget)];
  auto q1 = vrt_ctor_1::in_place(storage, 21);
  static_assert(std::is_same<decltype(q1), MatrixTarget*>::value,
                "auto 推导 in_place 为 T*");
  decltype(auto) q1d = vrt_ctor_1::in_place(storage, 21);
  static_assert(std::is_same<decltype(q1d), MatrixTarget*>::value,
                "decltype(auto) 推导 in_place 为 T*");
  EXPECT_EQ(static_cast<void*>(q1), static_cast<void*>(storage));
  EXPECT_EQ(21, q1->value);
  q1->~MatrixTarget();

  auto q8 = vrt_ctor_8::in_place(storage, 1, 2, 3, 4, 5, 6, 7, 8);
  static_assert(std::is_same<decltype(q8), MatrixTarget*>::value,
                "auto 推导 8 元 in_place 为 T*");
  EXPECT_EQ(static_cast<void*>(q8), static_cast<void*>(storage));
  EXPECT_EQ(36, q8->value);
  q8->~MatrixTarget();

  Derived d;
  auto pb = vrt_base_ctor::apply(d);
  static_assert(std::is_same<decltype(pb), BaseRefTarget*>::value,
                "auto 推导派生到基类左值族 apply 为 T*");
  ASSERT_TRUE(pb != 0);
  EXPECT_TRUE(pb->bound);
  delete pb;
}
