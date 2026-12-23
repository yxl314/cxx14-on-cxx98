// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 1.1.9 声明与链接 ODR 跨 TU 共享声明（不是 *_test.cpp，不单独注册 CTest）。
//
// 契约依据（docs/test-contract/variadic.md）：
//   * 静态常量 ODR：tuple_size<...>::value、contains<...>::value、
//     index_of<...>::value/npos 为类内 static const + 类外定义（#3/#4/#7~#11）；
//     tuple_size<null_type>::value 为全特化类成员、无类外定义，只可作常量表达式
//     （§1.5 B4），因此本头不取它的地址。
//   * construct 入口：0~8 元 apply/in_place 为类模板静态成员函数（隐式 inline）；
//     左值族为重载函数模板，取址须以目标函数指针类型消歧（#17~#19）。
//   * 默认实参：typelist<H, T = null_type> 的默认实参属声明的一部分（§1.5 B5）。
//   * tag<X>：variadic.hpp 仅前向声明、定义在 move.hpp（§1.5 B6）；本头固定
//     先包含 variadic.hpp 再包含 move.hpp，与既有 unit/variadic 的 tag 测试
//     包含顺序相反，两顺序均须可用。
#ifndef CXX14_TESTS_CXX14_VARIADIC_LINK_SHARED_HPP
#define CXX14_TESTS_CXX14_VARIADIC_LINK_SHARED_HPP 1

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

namespace variadic_odr
{

typedef cxx14::typelist<int, cxx14::typelist<char> > tl2;
typedef cxx14::typelist<int, cxx14::typelist<const char*> > tl_ctor2;
typedef cxx14::typelist<int> tl1;
typedef CXX14_TYPELIST_8(int, int, int, int, int, int, int, int) macro8;

// 构造目标：默认 / 单实参 explicit / 两实参 / 8 实参。
struct target
{
  target() : a(0), b(0) {}
  explicit target(int x) : a(x), b(0) {}
  target(int x, const char* s) : a(x), b(s) {}
  int a;
  const char* b;
};

struct eight
{
  eight(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
  int sum;
};

// tag 透传载荷与目标（目标自己消费 tag 并置 moved；库只透传）。
struct payload
{
  payload() : value(0), moved(false) {}
  int value;
  bool moved;
};

struct tag_consumer
{
  explicit tag_consumer(const cxx14::tag<payload>& t) : pointer(&t.get())
  {
    t.get().moved = true;
  }
  payload* pointer;
};

typedef cxx14::typelist<cxx14::tag<payload> > payload_tag_list;

// 同目录辅助 TU（variadic_cxx14_link_odr_test_tu2.cpp）导出：
const ::std::size_t* tuple_size_tl2_address_tu2();
const ::std::size_t* tuple_size_const_tl2_address_tu2();
const ::std::size_t* tuple_size_volatile_tl2_address_tu2();
const ::std::size_t* tuple_size_cv_tl2_address_tu2();

const bool* contains_int_address_tu2();
const bool* contains_char_address_tu2();
const bool* contains_cv_int_address_tu2();

const ::std::size_t* index_char_address_tu2();
const ::std::size_t* index_cv_char_address_tu2();
const ::std::size_t* index_absent_npos_address_tu2();

target* (*apply0_address_tu2())();
target* (*in_place0_address_tu2())(void*);
target* (*apply2_address_tu2())(const int&, const char* const&);
target* (*in_place2_address_tu2())(void*, const int&, const char* const&);
target* (*apply1_lvalue_address_tu2())(int&);
target* (*in_place1_lvalue_address_tu2())(void*, int&);
eight* (*apply8_address_tu2())(
  const int&, const int&, const int&, const int&, const int&, const int&,
  const int&, const int&);
tag_consumer* (*apply_tag_address_tu2())(const cxx14::tag<payload>&);

} // namespace variadic_odr

#endif // CXX14_TESTS_CXX14_VARIADIC_LINK_SHARED_HPP
