// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 1.1.9 跨 TU 链接/ODR、默认比较器与默认实参用例。
// 第二翻译单元 container_cxx14_linkage_test_tu2.cpp 与本文件链接为同一测试
// 可执行文件（tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动收拢）。
//
// 契约：container-associative:44（命名空间/可见性/链接/ODR 与默认比较器同实体）、
// container-associative:45（适配器 swap/ADL）、container-sequences:135（序列容器
// 公开自由函数与成员模板跨 TU 同一实体）、container-sequences:136（默认实参与
// 构造签名）。

#include "container_cxx14_linkage_shared.hpp"

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

// ---- 静态断言：默认比较器/默认分配器/公开别名与 cxx14 顶层同实体 ----

static_assert(
    cxx14::is_same<cxx14::map<int, int>::key_compare, cxx14::less<int> >::value,
    "map 默认 key_compare 必须是公开 cxx14::less<int>（同一实体）");
static_assert(cxx14::is_same<cxx14::multimap<int, int>::key_compare,
                             cxx14::less<int> >::value,
              "multimap 默认 key_compare 必须是公开 cxx14::less<int>");
static_assert(
    cxx14::is_same<cxx14::set<int>::key_compare, cxx14::less<int> >::value,
    "set 默认 key_compare 必须是公开 cxx14::less<int>");
static_assert(cxx14::is_same<cxx14::multiset<int>::key_compare,
                             cxx14::less<int> >::value,
              "multiset 默认 key_compare 必须是公开 cxx14::less<int>");
static_assert(cxx14::is_same<cxx14::priority_queue<int>::value_compare,
                             cxx14::less<int> >::value,
              "priority_queue 默认 value_compare 必须是公开 cxx14::less<int>");
static_assert(cxx14::is_same<cxx14::vector<int>::allocator_type,
                             cxx14::container::allocator<int> >::value,
              "vector 默认 allocator_type 必须是 cxx14::container::allocator");
static_assert(cxx14::is_same<cxx14::list<int>::allocator_type,
                             cxx14::container::allocator<int> >::value,
              "list 默认 allocator_type 必须是 cxx14::container::allocator");
static_assert(cxx14::is_same<cxx14::deque<int>::allocator_type,
                             cxx14::container::allocator<int> >::value,
              "deque 默认 allocator_type 必须是 cxx14::container::allocator");
static_assert(cxx14::is_same<cxx14::container::less<int>, cxx14::less<int> >::value,
              "cxx14::container::less 与 cxx14::less 必须是同一实体");
static_assert(cxx14::is_same<cxx14::unordered_map<int, int>::hasher,
                             cxx14::hash<int> >::value,
              "unordered_map 默认 hasher 必须是公开 cxx14::hash");
static_assert(cxx14::is_same<cxx14::unordered_map<int, int>::key_equal,
                             cxx14::equal_to<int> >::value,
              "unordered_map 默认 key_equal 必须是公开 cxx14::equal_to");
static_assert(cxx14::is_same<cxx14::unordered_set<int>::hasher,
                             cxx14::hash<int> >::value,
              "unordered_set 默认 hasher 必须是公开 cxx14::hash");
static_assert(cxx14::is_same<cxx14::unordered_set<int>::key_equal,
                             cxx14::equal_to<int> >::value,
              "unordered_set 默认 key_equal 必须是公开 cxx14::equal_to");

// 主 TU 侧取地址表：与 tu2 的 tu2_addresses() 字段逐项比较。
container_linkage_test::AddressTable main_addresses()
{
  container_linkage_test::AddressTable __t = {
      static_cast<bool (*)(const cxx14::array<int, 3>&,
                           const cxx14::array<int, 3>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::array<int, 3>&,
                           const cxx14::array<int, 3>&)>(&cxx14::operator<),
      static_cast<bool (*)(const cxx14::vector<int>&,
                           const cxx14::vector<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::vector<int>&,
                           const cxx14::vector<int>&)>(&cxx14::operator<),
      static_cast<bool (*)(const cxx14::deque<int>&,
                           const cxx14::deque<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::list<int>&,
                           const cxx14::list<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::forward_list<int>&,
                           const cxx14::forward_list<int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::map<int, int>&,
                           const cxx14::map<int, int>&)>(&cxx14::operator==),
      static_cast<bool (*)(const cxx14::map<int, int>&,
                           const cxx14::map<int, int>&)>(&cxx14::operator<),
      static_cast<bool (*)(const cxx14::set<int>&, const cxx14::set<int>&)>(
          &cxx14::operator<),
      static_cast<bool (*)(const cxx14::unordered_map<int, int>&,
                           const cxx14::unordered_map<int, int>&)>(
          &cxx14::operator==),
      static_cast<bool (*)(const cxx14::unordered_set<int>&,
                           const cxx14::unordered_set<int>&)>(
          &cxx14::operator==),
      static_cast<void (*)(cxx14::array<int, 3>&, cxx14::array<int, 3>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::vector<int>&, cxx14::vector<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::deque<int>&, cxx14::deque<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::list<int>&, cxx14::list<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::forward_list<int>&,
                           cxx14::forward_list<int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::map<int, int>&, cxx14::map<int, int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::set<int>&, cxx14::set<int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::unordered_map<int, int>&,
                           cxx14::unordered_map<int, int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::unordered_set<int>&,
                           cxx14::unordered_set<int>&)>(&cxx14::swap),
      static_cast<void (*)(cxx14::queue<int>&, cxx14::queue<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::stack<int>&, cxx14::stack<int>&)>(
          &cxx14::swap),
      static_cast<void (*)(cxx14::priority_queue<int>&,
                           cxx14::priority_queue<int>&)>(&cxx14::swap),
      static_cast<int& (*)(cxx14::array<int, 3>&)>(&cxx14::get<0, int, 3>),
      &cxx14::less<int>::operator(),
      static_cast<void (cxx14::vector<int>::*)(const int&)>(
          &cxx14::vector<int>::push_back),
      static_cast<cxx14::vector<int>::size_type (cxx14::vector<int>::*)()
                      const>(&cxx14::vector<int>::size),
      static_cast<void (cxx14::priority_queue<int>::*)(const int&)>(
          &cxx14::priority_queue<int>::push),
      static_cast<const int& (cxx14::priority_queue<int>::*)() const>(
          &cxx14::priority_queue<int>::top),
      static_cast<void (cxx14::priority_queue<int>::*)(
          cxx14::priority_queue<int>&)>(&cxx14::priority_queue<int>::swap),
  };
  return __t;
}

} // namespace

// CONTRACT: container-associative:44
// CONTRACT: container-sequences:135
TEST(ContainerLinkage, InlineFunctionTemplatesShareOneAddressAcrossTUs)
{
  const container_linkage_test::AddressTable __a = main_addresses();
  const container_linkage_test::AddressTable& __b =
      container_linkage_test::tu2_addresses();

  EXPECT_TRUE(__a.array_eq == __b.array_eq);
  EXPECT_TRUE(__a.array_lt == __b.array_lt);
  EXPECT_TRUE(__a.vector_eq == __b.vector_eq);
  EXPECT_TRUE(__a.vector_lt == __b.vector_lt);
  EXPECT_TRUE(__a.deque_eq == __b.deque_eq);
  EXPECT_TRUE(__a.list_eq == __b.list_eq);
  EXPECT_TRUE(__a.flist_eq == __b.flist_eq);
  EXPECT_TRUE(__a.map_eq == __b.map_eq);
  EXPECT_TRUE(__a.map_lt == __b.map_lt);
  EXPECT_TRUE(__a.set_lt == __b.set_lt);
  EXPECT_TRUE(__a.umap_eq == __b.umap_eq);
  EXPECT_TRUE(__a.uset_eq == __b.uset_eq);
  EXPECT_TRUE(__a.array_swap == __b.array_swap);
  EXPECT_TRUE(__a.vector_swap == __b.vector_swap);
  EXPECT_TRUE(__a.deque_swap == __b.deque_swap);
  EXPECT_TRUE(__a.list_swap == __b.list_swap);
  EXPECT_TRUE(__a.flist_swap == __b.flist_swap);
  EXPECT_TRUE(__a.map_swap == __b.map_swap);
  EXPECT_TRUE(__a.set_swap == __b.set_swap);
  EXPECT_TRUE(__a.umap_swap == __b.umap_swap);
  EXPECT_TRUE(__a.uset_swap == __b.uset_swap);
  EXPECT_TRUE(__a.queue_swap == __b.queue_swap);
  EXPECT_TRUE(__a.stack_swap == __b.stack_swap);
  EXPECT_TRUE(__a.pq_swap == __b.pq_swap);
  EXPECT_TRUE(__a.array_get0 == __b.array_get0);
  EXPECT_TRUE(__a.less_call == __b.less_call);
  EXPECT_TRUE(__a.vector_push_back == __b.vector_push_back);
  EXPECT_TRUE(__a.vector_size == __b.vector_size);
  EXPECT_TRUE(__a.pq_push == __b.pq_push);
  EXPECT_TRUE(__a.pq_top == __b.pq_top);
  EXPECT_TRUE(__a.pq_swap_member == __b.pq_swap_member);
}

// CONTRACT: container-associative:44
// CONTRACT: container-sequences:135
TEST(ContainerLinkage, AddressTableEntriesAreCallableAcrossTus)
{
  const container_linkage_test::AddressTable __a = main_addresses();
  const container_linkage_test::AddressTable& __b =
      container_linkage_test::tu2_addresses();

  cxx14::array<int, 3> __arr = {{1, 2, 3}};
  EXPECT_EQ(1, __a.array_get0(__arr));
  EXPECT_TRUE(__a.array_eq(__arr, __arr));
  EXPECT_FALSE(__a.array_lt(__arr, __arr));

  cxx14::less<int> __less;
  EXPECT_TRUE((__less.*__a.less_call)(1, 2));
  EXPECT_TRUE((__less.*__b.less_call)(1, 2));
  EXPECT_FALSE((__less.*__b.less_call)(2, 1));

  cxx14::vector<int> __v;
  (__v.*__a.vector_push_back)(7);
  (__v.*__b.vector_push_back)(9);
  EXPECT_EQ(2u, (__v.*__a.vector_size)());
  EXPECT_EQ(2u, (__v.*__b.vector_size)());

  cxx14::priority_queue<int> __pq;
  (__pq.*__a.pq_push)(4);
  (__pq.*__b.pq_push)(6);
  EXPECT_EQ(6, (__pq.*__a.pq_top)());
  EXPECT_EQ(6, (__pq.*__b.pq_top)());

  cxx14::priority_queue<int> __pq2;
  __pq2.push(11);
  (__pq.*__b.pq_swap_member)(__pq2);
  EXPECT_EQ(11, __pq.top());
  EXPECT_EQ(6, __pq2.top());

  cxx14::vector<int> __other;
  __other.push_back(100);
  __b.vector_swap(__v, __other);
  EXPECT_EQ(1u, __v.size());
  EXPECT_EQ(100, __v[0]);
  EXPECT_EQ(2u, __other.size());
  EXPECT_EQ(7, __other[0]);
  EXPECT_EQ(9, __other[1]);
}

// CONTRACT: container-associative:44
TEST(ContainerLinkage, DefaultComparatorIsPublicLessAcrossTus)
{
  EXPECT_TRUE(container_linkage_test::tu2_less_orders(1, 2));
  EXPECT_FALSE(container_linkage_test::tu2_less_orders(2, 1));
  EXPECT_FALSE(container_linkage_test::tu2_less_orders(2, 2));
  EXPECT_TRUE(container_linkage_test::tu2_map_with_public_less_orders_keys());
  EXPECT_TRUE(container_linkage_test::tu2_set_with_public_less_orders_keys());

  cxx14::map<int, int> __m =
      container_linkage_test::tu2_make_map_with_public_less();
  EXPECT_EQ(2u, __m.size());
  EXPECT_EQ(2, __m.begin()->first);
  EXPECT_EQ(20, __m.begin()->second);
  cxx14::map<int, int>::key_compare __cmp = __m.key_comp();
  EXPECT_TRUE(__cmp(1, 2));
  EXPECT_FALSE(__cmp(2, 1));

  cxx14::map<int, int> __default;
  __default[9] = 90;
  __default[1] = 10;
  EXPECT_EQ(1, __default.begin()->first);
  cxx14::less<int> __less;
  cxx14::map<int, int> __explicit(__less);
  __explicit[3] = 30;
  __explicit[1] = 10;
  EXPECT_EQ(1, __explicit.begin()->first);
}

// CONTRACT: container-sequences:136
TEST(ContainerLinkage, DefaultArgumentsAreConsistentAcrossTus)
{
  EXPECT_EQ(4, container_linkage_test::tu2_default_arg_vector_value());
  EXPECT_EQ(3, container_linkage_test::tu2_default_arg_deque_value());

  cxx14::vector<int> __v(3);
  EXPECT_EQ(3u, __v.size());
  EXPECT_EQ(0, __v[0]);
  EXPECT_EQ(0, __v[2]);
  cxx14::deque<int> __d(3);
  EXPECT_EQ(3u, __d.size());
  EXPECT_EQ(0, __d[0]);
  EXPECT_EQ(0, __d[2]);
  cxx14::list<int> __l(2);
  EXPECT_EQ(2u, __l.size());
  EXPECT_EQ(0, __l.front());
  cxx14::list<int> __l2(2, 5);
  EXPECT_EQ(2u, __l2.size());
  EXPECT_EQ(5, __l2.front());
  EXPECT_TRUE(container_linkage_test::tu2_emplace_arities());
}

// CONTRACT: container-associative:45
TEST(ContainerLinkage, CrossTuSwapBehavesConsistently)
{
  cxx14::vector<int> __va;
  __va.push_back(1);
  __va.push_back(2);
  cxx14::vector<int> __vb;
  __vb.push_back(9);
  container_linkage_test::tu2_swap_vectors(__va, __vb);
  EXPECT_EQ(1u, __va.size());
  EXPECT_EQ(9, __va[0]);
  EXPECT_EQ(2u, __vb.size());
  EXPECT_EQ(1, __vb[0]);
  EXPECT_EQ(2, __vb[1]);

  cxx14::map<int, int> __ma;
  __ma[1] = 10;
  cxx14::map<int, int> __mb;
  __mb[2] = 20;
  __mb[3] = 30;
  container_linkage_test::tu2_swap_maps(__ma, __mb);
  EXPECT_EQ(2u, __ma.size());
  EXPECT_EQ(20, __ma[2]);
  EXPECT_EQ(1u, __mb.size());
  EXPECT_EQ(10, __mb[1]);

  cxx14::priority_queue<int> __pa;
  __pa.push(1);
  __pa.push(5);
  cxx14::priority_queue<int> __pb;
  __pb.push(2);
  __pb.push(7);
  container_linkage_test::tu2_swap_pqs(__pa, __pb);
  EXPECT_EQ(7, __pa.top());
  EXPECT_EQ(2u, __pa.size());
  EXPECT_EQ(5, __pb.top());
  EXPECT_EQ(2u, __pb.size());

  cxx14::queue<int> __qa;
  __qa.push(4);
  cxx14::queue<int> __qb;
  __qb.push(8);
  __qb.push(9);
  container_linkage_test::tu2_swap_queues(__qa, __qb);
  EXPECT_EQ(2u, __qa.size());
  EXPECT_EQ(8, __qa.front());
  EXPECT_EQ(9, __qa.back());
  EXPECT_EQ(1u, __qb.size());
  EXPECT_EQ(4, __qb.front());
}

// CONTRACT: container-associative:44
TEST(ContainerLinkage, UnorderedInternalLinkageConsistent)
{
  cxx14::unordered_map<int, int> __m;
  for (int __i = 0; __i < 400; ++__i)
    __m[__i] = __i * 3 + 1;
  EXPECT_EQ(400u, __m.size());
  EXPECT_EQ(__m.bucket_count(),
            container_linkage_test::tu2_unordered_bucket_count(__m));

  int __output = 0;
  EXPECT_TRUE(container_linkage_test::tu2_unordered_lookup(__m, 250, &__output));
  EXPECT_EQ(751, __output);
  EXPECT_FALSE(container_linkage_test::tu2_unordered_lookup(__m, 1000, &__output));
  EXPECT_TRUE(container_linkage_test::tu2_unordered_set_contains(300,
                                                                7 * 123 + 1));
  EXPECT_FALSE(container_linkage_test::tu2_unordered_set_contains(300,
                                                                 7 * 123 + 2));
}
