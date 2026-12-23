// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 1.1.9 声明与链接跨 TU 用例共享声明（本地 helper，仅被
// iterator_cxx14_linkage_test.cpp 与 iterator_cxx14_linkage_test_tu2.cpp 包含）。
//
// 契约 #41（inline/链接与 ODR）：公开命名空间作用域自由函数均为 inline 模板，
// 在多个 TU 中取同一特化的地址必须得到同一实体（不重复生成强符号、不各自
// 持有一份内部链接副本）。#42（默认实参/模板默认实参）与 #43（using 声明与
// 无隐藏友元依赖）的跨 TU 调用点也在此声明。

#ifndef CXX14_TEST_ITERATOR_LINKAGE_SHARED_HPP
#define CXX14_TEST_ITERATOR_LINKAGE_SHARED_HPP 1

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <string>
#include <valarray>
#include <vector>

namespace iterator_linkage_test
{

// 公开 inline 函数模板特化与运算符模板的地址表。
// 每个字段都是对应公开实体的精确函数指针类型，跨 TU 直接比较。
struct AddressTable
{
  // [iterator.operations] distance/advance/next/prev。
  int* (*next_int)(int*, std::ptrdiff_t);
  int* (*prev_int)(int*, std::ptrdiff_t);
  void (*advance_int)(int*&, std::ptrdiff_t);
  std::ptrdiff_t (*distance_int)(int*, int*);
  // [reverse.iterator]/[move.iterator] 适配器工厂。
  cxx14::reverse_iterator<int*> (*make_reverse_int)(int*);
  cxx14::move_iterator<int*> (*make_move_int)(int*);
  // [iterator.range] 数组重载（begin/end/cbegin/cend/rbegin/rend/crbegin/crend）。
  int* (*begin_arr)(int (&)[5]);
  int* (*end_arr)(int (&)[5]);
  const int* (*cbegin_arr)(const int (&)[5]);
  const int* (*cend_arr)(const int (&)[5]);
  cxx14::reverse_iterator<int*> (*rbegin_arr)(int (&)[5]);
  cxx14::reverse_iterator<int*> (*rend_arr)(int (&)[5]);
  cxx14::reverse_iterator<const int*> (*crbegin_arr)(const int (&)[5]);
  cxx14::reverse_iterator<const int*> (*crend_arr)(const int (&)[5]);
  // [iterator.range] 容器泛型重载（宿主 std::vector 提供嵌套 typedef）。
  std::vector<int>::iterator (*begin_vec)(std::vector<int>&);
  std::vector<int>::iterator (*end_vec)(std::vector<int>&);
  std::vector<int>::const_iterator (*cbegin_vec)(const std::vector<int>&);
  std::vector<int>::const_iterator (*cend_vec)(const std::vector<int>&);
  std::vector<int>::reverse_iterator (*rbegin_vec)(std::vector<int>&);
  std::vector<int>::reverse_iterator (*rend_vec)(std::vector<int>&);
  std::vector<int>::const_reverse_iterator (*crbegin_vec)(
      const std::vector<int>&);
  std::vector<int>::const_reverse_iterator (*crend_vec)(
      const std::vector<int>&);
  // [iterator.range] 宿主 std::valarray 互操作重载。
  int* (*begin_va)(std::valarray<int>&);
  int* (*end_va)(std::valarray<int>&);
  const int* (*cbegin_va)(const std::valarray<int>&);
  const int* (*cend_va)(const std::valarray<int>&);
  // [back.insert.iterator]/[front.insert.iterator]/[insert.iterator] 工厂。
  cxx14::back_insert_iterator<std::vector<int> > (*back_inserter_vec)(
      std::vector<int>&);
  cxx14::front_insert_iterator<std::vector<int> > (*front_inserter_vec)(
      std::vector<int>&);
  cxx14::insert_iterator<std::vector<int> > (*inserter_vec)(
      std::vector<int>&, std::vector<int>::iterator);
  // 非成员比较运算符模板（namespace 作用域 inline 模板，非成员/无隐藏友元）。
  bool (*reverse_eq)(const cxx14::reverse_iterator<int*>&,
                     const cxx14::reverse_iterator<int*>&);
  bool (*move_eq)(const cxx14::move_iterator<int*>&,
                  const cxx14::move_iterator<int*>&);
  bool (*istream_eq)(const cxx14::istream_iterator<int>&,
                     const cxx14::istream_iterator<int>&);
  bool (*istreambuf_eq)(const cxx14::istreambuf_iterator<char>&,
                        const cxx14::istreambuf_iterator<char>&);
};

// 辅助 TU 侧取地址表（同一批特化，定义在 tu2）。
const AddressTable& tu2_addresses();

// 辅助 TU 侧默认实参/模板默认实参调用点（跨 TU 可见且一致）。
int* tu2_next_default(int* __p);
int* tu2_prev_default(int* __p);
std::ptrdiff_t tu2_distance(int* __first, int* __last);
int tu2_read_istream_default();
std::string tu2_copy_streambuf_default(const char* __text);
bool tu2_find_streambuf_default(const char* __text, char __target);

} // namespace iterator_linkage_test

#endif // CXX14_TEST_ITERATOR_LINKAGE_SHARED_HPP
