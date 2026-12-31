// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace tt_odr
{

const bool* true_value_address_tu2()
{
  return &cxx14::true_type::value;
}

const bool* false_value_address_tu2()
{
  return &cxx14::false_type::value;
}

const int* integral_value_address_tu2()
{
  return &cxx14::integral_constant<int, 7>::value;
}

const ::std::size_t* alignment_of_double_address_tu2()
{
  return &cxx14::alignment_of<double>::value;
}

const ::std::size_t* aligned_union_alignment_address_tu2()
{
  return &cxx14::aligned_union<0, char, long double>::alignment_value;
}

const bool* is_same_address_tu2()
{
  return &cxx14::is_same<int, int>::value;
}

const bool* is_pointer_address_tu2()
{
  return &cxx14::is_pointer<int*>::value;
}

const bool* is_convertible_address_tu2()
{
  return &cxx14::is_convertible<int, long>::value;
}

const ::std::size_t* rank_address_tu2()
{
  return &cxx14::rank<int[2][3]>::value;
}

const ::std::size_t* extent_address_tu2()
{
  return &cxx14::extent<int[2][3], 1>::value;
}

const bool& true_value_ref_tu2()
{
  return cxx14::true_type::value;
}

const bool& is_convertible_ref_tu2()
{
  return cxx14::is_convertible<int, long>::value;
}

const int& integral_value_ref_tu2()
{
  return cxx14::integral_constant<int, 7>::value;
}

const ::std::size_t& alignment_of_double_ref_tu2()
{
  return cxx14::alignment_of<double>::value;
}

const ::std::size_t& aligned_union_alignment_ref_tu2()
{
  return cxx14::aligned_union<0, char, long double>::alignment_value;
}

bool tu2_is_same_int_int()
{
  return cxx14::is_same<int, int>::value;
}

bool tu2_is_same_int_long()
{
  return cxx14::is_same<int, long>::value;
}

bool tu2_is_pointer_int_ptr()
{
  return cxx14::is_pointer<int*>::value;
}

bool tu2_is_convertible_int_long()
{
  return cxx14::is_convertible<int, long>::value;
}

::std::size_t tu2_rank_int2_3()
{
  return cxx14::rank<int[2][3]>::value;
}

::std::size_t tu2_extent_int2_3_1()
{
  return cxx14::extent<int[2][3], 1>::value;
}

}
