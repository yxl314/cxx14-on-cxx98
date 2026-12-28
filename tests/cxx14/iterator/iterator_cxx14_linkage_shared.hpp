// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_ITERATOR_LINKAGE_SHARED_HPP
#define CXX14_TEST_ITERATOR_LINKAGE_SHARED_HPP 1

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <string>
#include <valarray>
#include <vector>

namespace iterator_linkage_test
{

struct AddressTable
{
  int* (*next_int)(int*, std::ptrdiff_t);
  int* (*prev_int)(int*, std::ptrdiff_t);
  void (*advance_int)(int*&, std::ptrdiff_t);
  std::ptrdiff_t (*distance_int)(int*, int*);
  cxx14::reverse_iterator<int*> (*make_reverse_int)(int*);
  cxx14::move_iterator<int*> (*make_move_int)(int*);
  int* (*begin_arr)(int (&)[5]);
  int* (*end_arr)(int (&)[5]);
  const int* (*cbegin_arr)(const int (&)[5]);
  const int* (*cend_arr)(const int (&)[5]);
  cxx14::reverse_iterator<int*> (*rbegin_arr)(int (&)[5]);
  cxx14::reverse_iterator<int*> (*rend_arr)(int (&)[5]);
  cxx14::reverse_iterator<const int*> (*crbegin_arr)(const int (&)[5]);
  cxx14::reverse_iterator<const int*> (*crend_arr)(const int (&)[5]);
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
  int* (*begin_va)(std::valarray<int>&);
  int* (*end_va)(std::valarray<int>&);
  const int* (*cbegin_va)(const std::valarray<int>&);
  const int* (*cend_va)(const std::valarray<int>&);
  cxx14::back_insert_iterator<std::vector<int> > (*back_inserter_vec)(
      std::vector<int>&);
  cxx14::front_insert_iterator<std::vector<int> > (*front_inserter_vec)(
      std::vector<int>&);
  cxx14::insert_iterator<std::vector<int> > (*inserter_vec)(
      std::vector<int>&, std::vector<int>::iterator);
  bool (*reverse_eq)(const cxx14::reverse_iterator<int*>&,
                     const cxx14::reverse_iterator<int*>&);
  bool (*move_eq)(const cxx14::move_iterator<int*>&,
                  const cxx14::move_iterator<int*>&);
  bool (*istream_eq)(const cxx14::istream_iterator<int>&,
                     const cxx14::istream_iterator<int>&);
  bool (*istreambuf_eq)(const cxx14::istreambuf_iterator<char>&,
                        const cxx14::istreambuf_iterator<char>&);
};

const AddressTable& tu2_addresses();

int* tu2_next_default(int* __p);
int* tu2_prev_default(int* __p);
std::ptrdiff_t tu2_distance(int* __first, int* __last);
int tu2_read_istream_default();
std::string tu2_copy_streambuf_default(const char* __text);
bool tu2_find_streambuf_default(const char* __text, char __target);

}

#endif
