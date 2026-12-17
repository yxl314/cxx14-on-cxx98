// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/container/hunt_r1_c1_03_test.cpp
//
// HUNT-R1-C1-03（中）：`forward_list::sort()` / `sort(comp)` 非稳定排序
//（等值元素相对顺序整体反转）。
//
// 缺陷：GCC 6.4 基线归并的比较方向写成 `comp(*p, *q)`：等值时走 else 取 q，
// 取走了后段元素 → 等值组反转。C++14 [forwardlist.ops] 与契约
// container-sequences §1.5 #111 都要求 sort 稳定。GCC 15 的判据是
// `!comp(*q, *p)`（等值时优先取 p 侧 → 稳定）。
//
// 修复：归并分支改为 `!comp(*q, *p)`。
//
// 回归判据：等键元素（默认 operator< 与自定义比较器两个入口）排序后必须
// 保持原相对次序；list::sort 作为对照必须仍然稳定。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

// key 决定次序，seq 记录原始位置；比较器只看 key → 等键即稳定性测试素材。
struct Item
{
  int key;
  int seq;
};

// 默认入口只依赖 operator<（只比 key，等值视为等价）。
bool operator<(const Item& lhs, const Item& rhs)
{
  return lhs.key < rhs.key;
}

struct ByKey
{
  bool operator()(const Item& lhs, const Item& rhs) const
  {
    return lhs.key < rhs.key;
  }
};

typedef cxx14::forward_list<Item> ItemForwardList;
typedef cxx14::list<Item> ItemList;

Item make_item(int key, int seq)
{
  Item item;
  item.key = key;
  item.seq = seq;
  return item;
}

// 按 seq 递增的顺序 push_front，使链表原顺序为 seq 0,1,2,...。
void fill_forward(ItemForwardList& values, const int* keys, const int* seqs,
                  std::size_t n)
{
  for (std::size_t i = n; i > 0; --i)
    values.push_front(make_item(keys[i - 1], seqs[i - 1]));
}

void fill_list(ItemList& values, const int* keys, const int* seqs,
               std::size_t n)
{
  for (std::size_t i = 0; i < n; ++i)
    values.push_back(make_item(keys[i], seqs[i]));
}

template <typename List>
void expect_sequence(const List& values, const int* keys, const int* seqs,
                     std::size_t n)
{
  std::size_t i = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it, ++i)
  {
    ASSERT_LT(i, n);
    EXPECT_EQ(keys[i], it->key);
    EXPECT_EQ(seqs[i], it->seq);
  }
  EXPECT_EQ(n, i);
}

}  // namespace

// 全部等键：稳定排序后 seq 必须保持 0,1,2,3,4（修复前为 4,3,2,1,0）。
// REGRESSION: HUNT-R1-C1-03
TEST(ContainerRegression, HuntR1C103ForwardListSortCompIsStableForEqualKeys)
{
  const int keys[5] = {7, 7, 7, 7, 7};
  const int seqs[5] = {0, 1, 2, 3, 4};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 5);

  values.sort(ByKey());

  const int expected_keys[5] = {7, 7, 7, 7, 7};
  const int expected_seqs[5] = {0, 1, 2, 3, 4};
  expect_sequence(values, expected_keys, expected_seqs, 5);
}

// 默认入口（operator<）同样要求稳定。
// REGRESSION: HUNT-R1-C1-03
TEST(ContainerRegression, HuntR1C103ForwardListSortDefaultIsStableForEqualKeys)
{
  const int keys[5] = {9, 9, 9, 9, 9};
  const int seqs[5] = {0, 1, 2, 3, 4};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 5);

  values.sort();

  const int expected_keys[5] = {9, 9, 9, 9, 9};
  const int expected_seqs[5] = {0, 1, 2, 3, 4};
  expect_sequence(values, expected_keys, expected_seqs, 5);
}

// 混合键：等键组内原相对次序保持（修复前每组整体反转）。
// REGRESSION: HUNT-R1-C1-03
TEST(ContainerRegression, HuntR1C103ForwardListSortMixedKeysKeepsEqualGroupOrder)
{
  const int keys[6] = {1, 1, 1, 2, 2, 2};
  const int seqs[6] = {0, 1, 2, 3, 4, 5};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 6);

  values.sort(ByKey());

  const int expected_seqs[6] = {0, 1, 2, 3, 4, 5};
  expect_sequence(values, keys, expected_seqs, 6);
}

// 无序输入 + 交替键：排序正确且稳定性保持。
// REGRESSION: HUNT-R1-C1-03
TEST(ContainerRegression, HuntR1C103ForwardListSortAlternatingKeysIsStable)
{
  const int keys[6] = {2, 1, 2, 1, 2, 1};
  const int seqs[6] = {0, 1, 2, 3, 4, 5};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 6);

  values.sort(ByKey());

  const int expected_keys[6] = {1, 1, 1, 2, 2, 2};
  const int expected_seqs[6] = {1, 3, 5, 0, 2, 4};
  expect_sequence(values, expected_keys, expected_seqs, 6);
}

// 对照：list::sort 稳定性未受影响（同一素材必须保持原序）。
// REGRESSION: HUNT-R1-C1-03
TEST(ContainerRegression, HuntR1C103ListSortRemainsStable)
{
  const int keys[6] = {1, 1, 1, 2, 2, 2};
  const int seqs[6] = {0, 1, 2, 3, 4, 5};
  ItemList values;
  fill_list(values, keys, seqs, 6);

  values.sort(ByKey());

  const int expected_seqs[6] = {0, 1, 2, 3, 4, 5};
  expect_sequence(values, keys, expected_seqs, 6);
}
