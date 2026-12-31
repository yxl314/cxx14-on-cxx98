// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

#endif
