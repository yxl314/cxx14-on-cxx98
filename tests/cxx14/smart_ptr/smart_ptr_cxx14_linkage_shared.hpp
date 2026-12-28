// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_SMART_PTR_CXX14_LINKAGE_SHARED_HPP
#define CXX14_TEST_SMART_PTR_CXX14_LINKAGE_SHARED_HPP 1

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <functional>

namespace smart_ptr_linkage_test
{

struct AddressTable
{
  cxx14::shared_ptr<int> (*make_shared_int)();
  cxx14::shared_ptr<int> (*make_shared_int_arg)(const int&);
  cxx14::rvalue<cxx14::unique_ptr<int> > (*make_unique_int)();
  cxx14::rvalue<cxx14::unique_ptr<int> > (*make_unique_int_arg)(const int&);
  cxx14::rvalue<cxx14::unique_ptr<int[]> > (*make_unique_array)(std::size_t);
  cxx14::shared_ptr<int> (*static_pointer_cast_int)(
      const cxx14::shared_ptr<void>&);
  cxx14::shared_ptr<const int> (*const_pointer_cast_const)(
      const cxx14::shared_ptr<int>&);
  bool (*atomic_is_lock_free_int)(const cxx14::shared_ptr<int>*);
  void (*swap_shared_int)(cxx14::shared_ptr<int>&, cxx14::shared_ptr<int>&);
  void (*swap_weak_int)(cxx14::weak_ptr<int>&, cxx14::weak_ptr<int>&);
  void (*swap_unique_int)(cxx14::unique_ptr<int>&, cxx14::unique_ptr<int>&);
  bool (*eq_shared_int)(const cxx14::shared_ptr<int>&,
                        const cxx14::shared_ptr<int>&);
  bool (*lt_shared_int)(const cxx14::shared_ptr<int>&,
                        const cxx14::shared_ptr<int>&);
  bool (*eq_unique_int)(const cxx14::unique_ptr<int>&,
                        const cxx14::unique_ptr<int>&);
  bool (*lt_unique_int)(const cxx14::unique_ptr<int>&,
                        const cxx14::unique_ptr<int>&);
  bool (cxx14::__shared_ptr<int>::*owner_before_shared_base)(
      const cxx14::__shared_ptr<int>&) const;
  bool (cxx14::__shared_ptr<int>::*owner_before_weak_base)(
      const cxx14::__weak_ptr<int>&) const;
  decltype(&cxx14::hash<cxx14::shared_ptr<int> >::operator()) hash_shared_int;
  decltype(&cxx14::hash<cxx14::unique_ptr<int> >::operator()) hash_unique_int;
  decltype(&cxx14::less<cxx14::shared_ptr<int> >::operator()) less_shared_int;
  decltype(&cxx14::shared_ptr<int>::get) shared_get;
  decltype(&cxx14::shared_ptr<int>::use_count) shared_use_count;
  decltype(&cxx14::unique_ptr<int>::get) unique_get;
  decltype(&cxx14::unique_ptr<int>::release) unique_release;
};

AddressTable main_addresses();

const AddressTable& tu2_addresses();

void tu2_transfer_unique(cxx14::unique_ptr<int>& __dst,
                         cxx14::unique_ptr<int>& __src);
cxx14::shared_ptr<int> tu2_make_shared_int(int __v);
cxx14::shared_ptr<int> tu2_share_from_unique(int __v);
cxx14::shared_ptr<int[]> tu2_share_array_from_unique(int __n);
void tu2_swap_shared(cxx14::shared_ptr<int>& __a, cxx14::shared_ptr<int>& __b);
bool tu2_owner_before(const cxx14::shared_ptr<int>& __a,
                      const cxx14::shared_ptr<int>& __b);

}

#endif
