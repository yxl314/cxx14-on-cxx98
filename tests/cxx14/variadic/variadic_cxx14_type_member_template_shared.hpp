// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 1.1.10 类型 / 成员 / 模板属性跨 TU 共享声明（不是 *_test.cpp，不单独注册 CTest）。
//
// 契约依据（docs/test-contract/variadic.md §1.6 B8–B10 与 §12）：
//   * tuple_size / contains / index_of 为 value-only 静态常量载体：类内
//     `static const` 初始化 + 类外定义（#3/#4/#7~#11，B8 只承诺 value 语义）；
//     本头与 _tu2.cpp 显式实例化后取址比对，验证模板静态成员跨 TU 同一实体。
//   * 4 元类型表 tl4 与 8 元表 tl8 覆盖成员面：typelist head/tail、tuple_element
//     type、contains/index_of value/npos、变换 type、construct 的 value_type /
//     typelist_type / arity / paramN / lparamN。
//   * construct<target4, tl4> 以非模板成员函数（apply/in_place）与左值族重载
//     模板并存；取址须以目标函数指针类型消歧（与 §1.5 B7 同源）。
#ifndef CXX14_TESTS_CXX14_VARIADIC_TYPE_MEMBER_SHARED_HPP
#define CXX14_TESTS_CXX14_VARIADIC_TYPE_MEMBER_SHARED_HPP 1

#include <cxx14/variadic/variadic.hpp>

#include <cstddef>

namespace variadic_type_member
{

typedef cxx14::null_type tl0;
typedef cxx14::typelist<int> tl1;
typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::null_type> > tl2;
typedef cxx14::typelist<int,
                        cxx14::typelist<char,
                                         cxx14::typelist<double,
                                                         cxx14::typelist<short, cxx14::null_type> > > > tl4;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<char, cxx14::null_type> > > dup_tl3;
typedef cxx14::typelist<int,
                        cxx14::typelist<char,
                                         cxx14::typelist<double,
                                                         cxx14::typelist<short,
                                                                         cxx14::typelist<long,
                                                                                         cxx14::typelist<float,
                                                                                                         cxx14::typelist<unsigned,
                                                                                                                         cxx14::typelist<bool, cxx14::null_type> > > > > > > > tl8;

// 4 参构造目标：供 construct<target4, tl4> 的成员函数显式实例化与跨 TU 取址。
struct target4
{
  target4(int a, char b, double c, short d) : a_(a), b_(b), c_(c), d_(d) {}
  int a_;
  char b_;
  double c_;
  short d_;
};

typedef target4* (*construct_apply4_sig)(const int&, const char&,
                                         const double&, const short&);
typedef target4* (*construct_in_place4_sig)(void*, const int&, const char&,
                                            const double&, const short&);

// 同目录辅助 TU（variadic_cxx14_type_member_template_test_tu2.cpp）导出：
const ::std::size_t* tuple_size_tl4_address_tu2();
const ::std::size_t* tuple_size_const_tl4_address_tu2();
const ::std::size_t* tuple_size_volatile_tl4_address_tu2();
const ::std::size_t* tuple_size_cv_tl4_address_tu2();
const ::std::size_t* tuple_size_tl8_address_tu2();

const bool* contains_int_tl4_address_tu2();
const bool* contains_absent_tl4_address_tu2();
const bool* contains_char_cv_tl4_address_tu2();

const ::std::size_t* index_double_value_tl4_address_tu2();
const ::std::size_t* index_double_npos_tl4_address_tu2();
const ::std::size_t* index_absent_npos_tl4_address_tu2();
const ::std::size_t* index_cv_double_value_tl4_address_tu2();
const ::std::size_t* index_int_dup_tl3_value_address_tu2();
const ::std::size_t* index_int_dup_tl3_npos_address_tu2();

construct_apply4_sig construct_apply4_address_tu2();
construct_in_place4_sig construct_in_place4_address_tu2();

} // namespace variadic_type_member

#endif // CXX14_TESTS_CXX14_VARIADIC_TYPE_MEMBER_SHARED_HPP
