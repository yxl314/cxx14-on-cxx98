// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include <cstddef>

namespace tuple_odr
{

typedef cxx14::tuple<int, char> t2;

const ::std::size_t* tuple_size2_address_tu2()
{
  return &cxx14::tuple_size<t2>::value;
}

const ::std::size_t* tuple_size0_address_tu2()
{
  return &cxx14::tuple_size<cxx14::tuple<> >::value;
}

const ::std::size_t* tuple_size_const_address_tu2()
{
  return &cxx14::tuple_size<const t2>::value;
}

const ::std::size_t* tuple_size_volatile_address_tu2()
{
  return &cxx14::tuple_size<volatile t2>::value;
}

const ::std::size_t& tuple_size2_ref_tu2()
{
  return cxx14::tuple_size<t2>::value;
}

::std::size_t tuple_size2_value_tu2()
{
  return cxx14::tuple_size<t2>::value;
}

const cxx14::_Swallow_assign* ignore_address_tu2()
{
  return &cxx14::ignore;
}

const cxx14::piecewise_construct_t* piecewise_address_tu2()
{
  return &cxx14::piecewise_construct;
}

cxx14::tuple<int, char> (*make_tuple_address_tu2())(int, char)
{
  return &cxx14::make_tuple<int, char>;
}

cxx14::tuple<int&, char&> (*tie_address_tu2())(int&, char&)
{
  return &cxx14::tie<int, char>;
}

t2 make_tuple_tu2(int i, char c)
{
  return cxx14::make_tuple(i, c);
}

int get0_tu2(const t2& t)
{
  return cxx14::get<0>(t);
}

char get1_tu2(const t2& t)
{
  return cxx14::get<1>(t);
}

void set0_tu2(t2& t, int v)
{
  cxx14::get<0>(t) = v;
}

bool eq_tu2(const t2& a, const t2& b)
{
  return a == b;
}

bool lt_tu2(const t2& a, const t2& b)
{
  return a < b;
}

void swap_tu2(t2& a, t2& b)
{
  cxx14::swap(a, b);
}

void tie_write_tu2(int& i, char& c, int vi, char vc)
{
  cxx14::tie(i, c) = cxx14::make_tuple(vi, vc);
}

cxx14::tuple<int, char, long> cat_tu2(const t2& first, const cxx14::tuple<long>& rest)
{
  return cxx14::tuple_cat(first, rest);
}

}
