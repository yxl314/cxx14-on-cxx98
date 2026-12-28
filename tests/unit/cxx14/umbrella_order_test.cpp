// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <string>

#include "unit/cxx14/support_order.hpp"

namespace
{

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

}

TEST(UmbrellaOrder, SameObservablesAcrossFourIncludeOrders)
{
  const int expected = 11;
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

TEST(UmbrellaOrder, PairTagPathAvailableUnderUmbrellaFirstOrder)
{
  token first_token(1);
  cxx14::tag<token> first_tag(first_token);
  token second_token(2);
  cxx14::tag<token> second_tag(second_token);

  cxx14::pair<token, int> source(first_tag, 10);
  cxx14::pair<token, int> replacement(second_tag, 20);
  EXPECT_EQ(1, source.first.value);
  EXPECT_EQ(10, source.second);
  EXPECT_EQ(2, replacement.first.value);
  EXPECT_EQ(20, replacement.second);

  cxx14::rvalue<cxx14::pair<token, int> > old =
    cxx14::exchange(source, cxx14::move(replacement));
  EXPECT_EQ(1, old.get().first.value);
  EXPECT_EQ(10, old.get().second);
  EXPECT_EQ(2, source.first.value);
  EXPECT_EQ(20, source.second);
  EXPECT_EQ(-1, replacement.first.value);

  cxx14::pair<token, int> assigned;
  assigned = cxx14::move(source);
  EXPECT_EQ(2, assigned.first.value);
  EXPECT_EQ(20, assigned.second);
  EXPECT_EQ(-1, source.first.value);
}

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

  EXPECT_TRUE(forward == reverse);
  EXPECT_TRUE(forward == middle);
  EXPECT_TRUE(forward == aggregate_only);
  EXPECT_TRUE(*forward == typeid(cxx14::vector<int>));
  EXPECT_STREQ(forward->name(), reverse->name());
  EXPECT_STREQ(forward->name(), typeid(cxx14::vector<int>).name());

  const cxx14::type_index forward_index(*forward);
  const cxx14::type_index local_index(typeid(cxx14::vector<int>));
  EXPECT_TRUE(forward_index == local_index);
  EXPECT_TRUE(forward_index == cxx14::type_index(*reverse));
  EXPECT_TRUE(forward_index == cxx14::type_index(*middle));
  EXPECT_TRUE(forward_index == cxx14::type_index(*aggregate_only));
  EXPECT_EQ(forward_index.hash_code(), local_index.hash_code());
  EXPECT_EQ(cxx14::hash<cxx14::type_index>()(forward_index),
            cxx14::hash<cxx14::type_index>()(local_index));

  const char *version = cxx14_test_order::forward_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);
}
