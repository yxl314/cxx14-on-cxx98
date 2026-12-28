// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_CONTAINER_LINKAGE_SHARED_HPP
#define CXX14_TEST_CONTAINER_LINKAGE_SHARED_HPP 1

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace container_linkage_test
{

struct Eight
{
  int sum;

  Eight() : sum(0) { }

  Eight(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6, int __a7,
        int __a8)
      : sum(__a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8)
  {
  }
};

struct AddressTable
{
  bool (*array_eq)(const cxx14::array<int, 3>&, const cxx14::array<int, 3>&);
  bool (*array_lt)(const cxx14::array<int, 3>&, const cxx14::array<int, 3>&);
  bool (*vector_eq)(const cxx14::vector<int>&, const cxx14::vector<int>&);
  bool (*vector_lt)(const cxx14::vector<int>&, const cxx14::vector<int>&);
  bool (*deque_eq)(const cxx14::deque<int>&, const cxx14::deque<int>&);
  bool (*list_eq)(const cxx14::list<int>&, const cxx14::list<int>&);
  bool (*flist_eq)(const cxx14::forward_list<int>&,
                   const cxx14::forward_list<int>&);
  bool (*map_eq)(const cxx14::map<int, int>&, const cxx14::map<int, int>&);
  bool (*map_lt)(const cxx14::map<int, int>&, const cxx14::map<int, int>&);
  bool (*set_lt)(const cxx14::set<int>&, const cxx14::set<int>&);
  bool (*umap_eq)(const cxx14::unordered_map<int, int>&,
                  const cxx14::unordered_map<int, int>&);
  bool (*uset_eq)(const cxx14::unordered_set<int>&,
                  const cxx14::unordered_set<int>&);
  void (*array_swap)(cxx14::array<int, 3>&, cxx14::array<int, 3>&);
  void (*vector_swap)(cxx14::vector<int>&, cxx14::vector<int>&);
  void (*deque_swap)(cxx14::deque<int>&, cxx14::deque<int>&);
  void (*list_swap)(cxx14::list<int>&, cxx14::list<int>&);
  void (*flist_swap)(cxx14::forward_list<int>&, cxx14::forward_list<int>&);
  void (*map_swap)(cxx14::map<int, int>&, cxx14::map<int, int>&);
  void (*set_swap)(cxx14::set<int>&, cxx14::set<int>&);
  void (*umap_swap)(cxx14::unordered_map<int, int>&,
                    cxx14::unordered_map<int, int>&);
  void (*uset_swap)(cxx14::unordered_set<int>&, cxx14::unordered_set<int>&);
  void (*queue_swap)(cxx14::queue<int>&, cxx14::queue<int>&);
  void (*stack_swap)(cxx14::stack<int>&, cxx14::stack<int>&);
  void (*pq_swap)(cxx14::priority_queue<int>&, cxx14::priority_queue<int>&);
  int& (*array_get0)(cxx14::array<int, 3>&);
  bool (cxx14::less<int>::*less_call)(const int&, const int&) const;
  void (cxx14::vector<int>::*vector_push_back)(const int&);
  cxx14::vector<int>::size_type (cxx14::vector<int>::*vector_size)() const;
  void (cxx14::priority_queue<int>::*pq_push)(const int&);
  const int& (cxx14::priority_queue<int>::*pq_top)() const;
  void (cxx14::priority_queue<int>::*pq_swap_member)(cxx14::priority_queue<int>&);
};

const AddressTable& tu2_addresses();

bool tu2_less_orders(int __a, int __b);
bool tu2_map_with_public_less_orders_keys();
bool tu2_set_with_public_less_orders_keys();
cxx14::map<int, int> tu2_make_map_with_public_less();

void tu2_swap_vectors(cxx14::vector<int>& __a, cxx14::vector<int>& __b);
void tu2_swap_maps(cxx14::map<int, int>& __a, cxx14::map<int, int>& __b);
void tu2_swap_pqs(cxx14::priority_queue<int>& __a,
                  cxx14::priority_queue<int>& __b);
void tu2_swap_queues(cxx14::queue<int>& __a, cxx14::queue<int>& __b);

std::size_t tu2_unordered_bucket_count(
    const cxx14::unordered_map<int, int>& __m);
bool tu2_unordered_lookup(const cxx14::unordered_map<int, int>& __m, int __key,
                          int* __output);
bool tu2_unordered_set_contains(int __count, int __probe);

int tu2_default_arg_vector_value();
int tu2_default_arg_deque_value();
bool tu2_emplace_arities();

}

#endif
