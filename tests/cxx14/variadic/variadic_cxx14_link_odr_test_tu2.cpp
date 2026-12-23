// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic_cxx14_link_odr_test 的跨 TU 辅助 TU（链接进同目标，不单独注册）。
// 1.1.9 task-235 声明与链接审查 2-TU 测试：在辅助 TU 内取 typelist 静态常量
// （tuple_size/contains/index_of 的 value 与 npos）与 construct 0/2/8 元入口
// 及 tag 透传入口的地址、调用头内隐式 inline 的模板成员；主测试 TU 同时做
// 相同操作并比较地址与结果，共同例化类外定义与 inline 模板，验证 -O0 多 TU
// 链接无缺失/重复强符号且指向同一实体。
// 只经公开头 <cxx14/variadic/variadic.hpp> 与 <cxx14/move/move.hpp>
// （包含顺序经共享头固定为 variadic.hpp 先、move.hpp 后）。
#include "variadic_cxx14_link_shared.hpp"

namespace variadic_odr
{

const ::std::size_t* tuple_size_tl2_address_tu2()
{
  return &cxx14::tuple_size<tl2>::value;
}

const ::std::size_t* tuple_size_const_tl2_address_tu2()
{
  return &cxx14::tuple_size<const tl2>::value;
}

const ::std::size_t* tuple_size_volatile_tl2_address_tu2()
{
  return &cxx14::tuple_size<volatile tl2>::value;
}

const ::std::size_t* tuple_size_cv_tl2_address_tu2()
{
  return &cxx14::tuple_size<const volatile tl2>::value;
}

const bool* contains_int_address_tu2()
{
  return &cxx14::contains<tl2, int>::value;
}

const bool* contains_char_address_tu2()
{
  return &cxx14::contains<tl2, char>::value;
}

const bool* contains_cv_int_address_tu2()
{
  return &cxx14::contains<const tl2, int>::value;
}

const ::std::size_t* index_char_address_tu2()
{
  return &cxx14::index_of<tl2, char>::value;
}

const ::std::size_t* index_cv_char_address_tu2()
{
  return &cxx14::index_of<const tl2, char>::value;
}

const ::std::size_t* index_absent_npos_address_tu2()
{
  return &cxx14::index_of<tl2, long>::npos;
}

target* (*apply0_address_tu2())()
{
  return &cxx14::variadic::construct<target, cxx14::null_type>::apply;
}

target* (*in_place0_address_tu2())(void*)
{
  return &cxx14::variadic::construct<target, cxx14::null_type>::in_place;
}

target* (*apply2_address_tu2())(const int&, const char* const&)
{
  return &cxx14::variadic::construct<target, tl_ctor2>::apply;
}

target* (*in_place2_address_tu2())(void*, const int&, const char* const&)
{
  return &cxx14::variadic::construct<target, tl_ctor2>::in_place;
}

target* (*apply1_lvalue_address_tu2())(int&)
{
  return &cxx14::variadic::construct<target, tl1>::apply;
}

target* (*in_place1_lvalue_address_tu2())(void*, int&)
{
  return &cxx14::variadic::construct<target, tl1>::in_place;
}

eight* (*apply8_address_tu2())(
  const int&, const int&, const int&, const int&, const int&, const int&,
  const int&, const int&)
{
  return &cxx14::variadic::construct<eight, macro8>::apply;
}

tag_consumer* (*apply_tag_address_tu2())(const cxx14::tag<payload>&)
{
  return &cxx14::variadic::construct<tag_consumer, payload_tag_list>::apply;
}

} // namespace variadic_odr
