// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 1.1.9 声明与链接跨 TU 用例共享声明（本地 helper，仅被
// container_cxx14_linkage_test.cpp 与 container_cxx14_linkage_test_tu2.cpp 包含）。
//
// 契约 container-associative:44（命名空间/可见性/链接/ODR 与默认比较器同实体）、
// container-associative:45（适配器 swap/ADL）与 container-sequences:135/#136
// （序列容器公开自由函数与成员模板跨 TU 同一实体、默认实参与构造签名）的跨 TU
// 调用点在此声明。

#ifndef CXX14_TEST_CONTAINER_LINKAGE_SHARED_HPP
#define CXX14_TEST_CONTAINER_LINKAGE_SHARED_HPP 1

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace container_linkage_test
{

// emplace 0 元 / 8 元实参调用点用的聚合类型（C++98 可编译）。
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

// 公开 inline 函数模板特化、非成员运算符/swap 与成员函数实体的地址表。
// 每个字段都是对应公开实体的精确指针类型，跨 TU 直接比较。
struct AddressTable
{
  // 非成员比较运算符（namespace 作用域 inline 模板）。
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
  // 非成员 swap（各容器在 cxx14 命名空间的特化重载）。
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
  // array get<I>（inline 函数模板）。
  int& (*array_get0)(cxx14::array<int, 3>&);
  // 默认比较器 cxx14::less<int> 的成员函数（类内定义 → inline）。
  bool (cxx14::less<int>::*less_call)(const int&, const int&) const;
  // 容器成员函数（类内定义 → inline；跨 TU 同一实体）。
  void (cxx14::vector<int>::*vector_push_back)(const int&);
  cxx14::vector<int>::size_type (cxx14::vector<int>::*vector_size)() const;
  void (cxx14::priority_queue<int>::*pq_push)(const int&);
  const int& (cxx14::priority_queue<int>::*pq_top)() const;
  void (cxx14::priority_queue<int>::*pq_swap_member)(cxx14::priority_queue<int>&);
};

// 辅助 TU 侧取地址表（同一批特化，定义在 tu2）。
const AddressTable& tu2_addresses();

// 辅助 TU 侧默认比较器 / 默认实参 / 成员模板调用点（跨 TU 可见且一致）。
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

} // namespace container_linkage_test

#endif // CXX14_TEST_CONTAINER_LINKAGE_SHARED_HPP
