// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 1.1.10 类型 / 成员 / 模板属性 2-TU 测试（第二 TU：显式实例化定义）
//
// 本 TU 为以下类模板特化提供唯一的显式实例化定义并导出成员地址：
//   * tuple_size<tl4> 与 const/volatile/const volatile 转发特化、tuple_size<tl8>；
//   * contains<tl4, int> / <tl4, long> / <const tl4, char>；
//   * index_of<tl4, double> / <tl4, long> / <const tl4, double> / <dup_tl3, int>
//     （同时实例化 value 与 npos；npos 定义依赖 tuple_size 表长）；
//   * construct<target4, tl4>（4 元特化：apply / in_place 非模板静态成员函数）。
// 主 TU（variadic_cxx14_type_member_template_test.cpp）以 extern template 声明
// 同一组特化后取址，地址必须与本 TU 相同（模板静态成员/函数唯一实体）。
// 覆盖契约行：variadic:3/4/7/8/9/10/11/17/18/19/20。

#include "variadic_cxx14_type_member_template_shared.hpp"

// 显式实例化定义（类模板：实例化非模板成员及静态数据成员定义）。
template struct cxx14::tuple_size<variadic_type_member::tl4>;
template struct cxx14::tuple_size<const variadic_type_member::tl4>;
template struct cxx14::tuple_size<volatile variadic_type_member::tl4>;
template struct cxx14::tuple_size<const volatile variadic_type_member::tl4>;
template struct cxx14::tuple_size<variadic_type_member::tl8>;

template struct cxx14::contains<variadic_type_member::tl4, int>;
template struct cxx14::contains<variadic_type_member::tl4, long>;
template struct cxx14::contains<const variadic_type_member::tl4, char>;

template struct cxx14::index_of<variadic_type_member::tl4, double>;
template struct cxx14::index_of<variadic_type_member::tl4, long>;
template struct cxx14::index_of<const variadic_type_member::tl4, double>;
template struct cxx14::index_of<variadic_type_member::dup_tl3, int>;

template struct cxx14::variadic::construct<variadic_type_member::target4,
                                           variadic_type_member::tl4>;

namespace variadic_type_member
{

const ::std::size_t* tuple_size_tl4_address_tu2()
{
  return &cxx14::tuple_size<tl4>::value;
}

const ::std::size_t* tuple_size_const_tl4_address_tu2()
{
  return &cxx14::tuple_size<const tl4>::value;
}

const ::std::size_t* tuple_size_volatile_tl4_address_tu2()
{
  return &cxx14::tuple_size<volatile tl4>::value;
}

const ::std::size_t* tuple_size_cv_tl4_address_tu2()
{
  return &cxx14::tuple_size<const volatile tl4>::value;
}

const ::std::size_t* tuple_size_tl8_address_tu2()
{
  return &cxx14::tuple_size<tl8>::value;
}

const bool* contains_int_tl4_address_tu2()
{
  return &cxx14::contains<tl4, int>::value;
}

const bool* contains_absent_tl4_address_tu2()
{
  return &cxx14::contains<tl4, long>::value;
}

const bool* contains_char_cv_tl4_address_tu2()
{
  return &cxx14::contains<const tl4, char>::value;
}

const ::std::size_t* index_double_value_tl4_address_tu2()
{
  return &cxx14::index_of<tl4, double>::value;
}

const ::std::size_t* index_double_npos_tl4_address_tu2()
{
  return &cxx14::index_of<tl4, double>::npos;
}

const ::std::size_t* index_absent_npos_tl4_address_tu2()
{
  return &cxx14::index_of<tl4, long>::npos;
}

const ::std::size_t* index_cv_double_value_tl4_address_tu2()
{
  return &cxx14::index_of<const tl4, double>::value;
}

const ::std::size_t* index_int_dup_tl3_value_address_tu2()
{
  return &cxx14::index_of<dup_tl3, int>::value;
}

const ::std::size_t* index_int_dup_tl3_npos_address_tu2()
{
  return &cxx14::index_of<dup_tl3, int>::npos;
}

construct_apply4_sig construct_apply4_address_tu2()
{
  return &cxx14::variadic::construct<target4, tl4>::apply;
}

construct_in_place4_sig construct_in_place4_address_tu2()
{
  return &cxx14::variadic::construct<target4, tl4>::in_place;
}

} // namespace variadic_type_member
