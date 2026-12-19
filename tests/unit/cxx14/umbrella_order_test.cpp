// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（三）：18 入口 include 顺序无关 + 多 TU 一致性。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #3 任意 include 顺序（含重复包含、伞头在中间、memory↔smart_ptr 互含）：
//      18 个入口两两有序、全序正反、重复 include 均编译且跨模块不变量一致；
//   #16 多 TU 一致性：不同 TU 各自不同 include 顺序链接后，sizeof / typeid 身份 /
//      hash / 版本一致（跨 TU ODR 不变量）。
//
// 机制：同目录 4 个 umbrella_order_test_<order>.cpp 辅助 TU 用四种不同的 18 入口
// 顺序各自建立同一批公开面并导出可观察量；本 TU 链接它们后逐项对拍。顺序错误
// 会表现为对应辅助 TU 编译失败，或跨 TU 对拍不一致。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
// 重复包含幂等（契约 #3 的一部分）：第二次 include 不得改变包含面。
#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <string>

#include "unit/cxx14/support_order.hpp"

namespace
{

// tag 载体可移动类型：同时提供 Token(const tag<Token>&) 与
// operator=(const tag<Token>&)，用于 pair 的 tag 构造/赋值 + exchange 链。
struct token
{
  token() : value(-1) { }
  explicit token(int value) : value(value) { }
  token(const cxx14::tag<token> &other)
    : value(other.get().value)
  {
    other.get().value = -1;
  }
  token &operator=(const cxx14::tag<token> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
  int value;
};

} // namespace

// CONTRACT: cxx14:3 —— 四种 include 顺序（伞头最前/最后/中间、无伞头只聚合头）
// 产出的跨模块可观察量必须一致
TEST(UmbrellaOrder, SameObservablesAcrossFourIncludeOrders)
{
  const int expected = 11; // min(3,1,2)=1 + owner 7 + size 3
  EXPECT_EQ(expected, cxx14_test_order::forward_checksum());
  EXPECT_EQ(expected, cxx14_test_order::reverse_checksum());
  EXPECT_EQ(expected, cxx14_test_order::umbrella_middle_checksum());
  EXPECT_EQ(expected, cxx14_test_order::aggregate_only_checksum());

  EXPECT_EQ(cxx14_test_order::forward_vector_sizeof(),
            cxx14_test_order::reverse_vector_sizeof());
  EXPECT_EQ(cxx14_test_order::forward_vector_sizeof(),
            cxx14_test_order::umbrella_middle_vector_sizeof());
  EXPECT_EQ(cxx14_test_order::forward_vector_sizeof(),
            cxx14_test_order::aggregate_only_vector_sizeof());

  const char *version = cxx14_test_order::forward_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ(version, cxx14_test_order::reverse_version());
  EXPECT_STREQ(version, cxx14_test_order::umbrella_middle_version());
  EXPECT_STREQ(version, cxx14::smart_ptr_module_version());
}

// CONTRACT: cxx14:1
// CONTRACT: cxx14:3 —— 伞头在最前的 include 顺序下，pair 的 tag 构造/赋值路径
// 必须可用（曾经被其它模块 detail 名非依赖查找污染而失败；本用例锁定该交叉契约）
// CONTRACT: utility:25 —— pair(const tag<pair>&) / operator=(tag<pair>) /
// exchange(T&, tag<T>) 的 tag 移动链
// CONTRACT: move:11 —— move(T&) 载体（非平凡资源左值 -> tag<T>）
TEST(UmbrellaOrder, PairTagPathAvailableUnderUmbrellaFirstOrder)
{
  token first_token(1);
  cxx14::tag<token> first_tag(first_token);
  token second_token(2);
  cxx14::tag<token> second_tag(second_token);

  // pair 的 tag 转发构造（逐元素 tag 移动）。
  cxx14::pair<token, int> source(first_tag, 10);
  cxx14::pair<token, int> replacement(second_tag, 20);
  EXPECT_EQ(1, source.first.value);
  EXPECT_EQ(10, source.second);
  EXPECT_EQ(2, replacement.first.value);
  EXPECT_EQ(20, replacement.second);

  // exchange 的 tag 入口：旧值经 rvalue 载体交付，新值 tag 移动赋值。
  cxx14::rvalue<cxx14::pair<token, int> > old =
    cxx14::exchange(source, cxx14::move(replacement));
  EXPECT_EQ(1, old.get().first.value);
  EXPECT_EQ(10, old.get().second);
  EXPECT_EQ(2, source.first.value);
  EXPECT_EQ(20, source.second);
  EXPECT_EQ(-1, replacement.first.value); // 新值源被搬空

  // pair 的 tag 移动赋值（不变量：伞头顺序下同样可用）。
  cxx14::pair<token, int> assigned;
  assigned = cxx14::move(source);
  EXPECT_EQ(2, assigned.first.value);
  EXPECT_EQ(20, assigned.second);
  EXPECT_EQ(-1, source.first.value);
}

// CONTRACT: cxx14:16 —— 不同 include 顺序的多 TU 链接后：类型身份、
// sizeof、hash 与版本一致（ODR 不变量）
TEST(UmbrellaOrder, CrossTranslationUnitTypeIdentityAndHash)
{
  const std::type_info *forward = cxx14_test_order::forward_vector_type();
  const std::type_info *reverse = cxx14_test_order::reverse_vector_type();
  const std::type_info *middle = cxx14_test_order::umbrella_middle_vector_type();
  const std::type_info *aggregate_only =
    cxx14_test_order::aggregate_only_vector_type();
  ASSERT_TRUE(forward != 0);
  ASSERT_TRUE(reverse != 0);
  ASSERT_TRUE(middle != 0);
  ASSERT_TRUE(aggregate_only != 0);

  // typeid 身份：四个 TU 的同一类型必须指向同一 type_info（同一 ODR 实体）。
  EXPECT_TRUE(forward == reverse);
  EXPECT_TRUE(forward == middle);
  EXPECT_TRUE(forward == aggregate_only);
  EXPECT_TRUE(*forward == typeid(cxx14::vector<int>));
  EXPECT_STREQ(forward->name(), reverse->name());
  EXPECT_STREQ(forward->name(), typeid(cxx14::vector<int>).name());

  // 经 typeindex 模块的跨模块身份判定：四个 TU 的类型身份一致。
  const cxx14::type_index forward_index(*forward);
  const cxx14::type_index local_index(typeid(cxx14::vector<int>));
  EXPECT_TRUE(forward_index == local_index);
  EXPECT_TRUE(forward_index == cxx14::type_index(*reverse));
  EXPECT_TRUE(forward_index == cxx14::type_index(*middle));
  EXPECT_TRUE(forward_index == cxx14::type_index(*aggregate_only));
  EXPECT_EQ(forward_index.hash_code(), local_index.hash_code());
  EXPECT_EQ(cxx14::hash<cxx14::type_index>()(forward_index),
            cxx14::hash<cxx14::type_index>()(local_index));

  // 版本串跨 TU 一致且与编译期宏一致（编译期/运行期不漂移）。
  const char *version = cxx14_test_order::forward_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);
}
