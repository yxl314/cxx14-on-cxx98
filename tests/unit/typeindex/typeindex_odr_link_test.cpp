// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>

#include <cstddef>
#include <typeinfo>

#include "unit/typeindex/typeindex_odr_link_shared.hpp"

TEST(TypeIndexOdrLink, MemberFunctionAddressesHaveSingleEntityAcrossTUs)
{
  const typeindex_odr::hash_code_member hash_code_tu1 =
    &cxx14::type_index::hash_code;
  const typeindex_odr::name_member name_tu1 = &cxx14::type_index::name;
  const typeindex_odr::equality_member eq_tu1 =
    &cxx14::type_index::operator==;

  EXPECT_TRUE(hash_code_tu1 == typeindex_odr::hash_code_address_tu2());
  EXPECT_TRUE(name_tu1 == typeindex_odr::name_address_tu2());
  EXPECT_TRUE(eq_tu1 == typeindex_odr::equality_address_tu2());
}

TEST(TypeIndexOdrLink, HashFunctorMemberHasSingleEntityAcrossTUs)
{
  const typeindex_odr::hash_fun_member hash_fun_tu1 =
    &cxx14::hash<cxx14::type_index>::operator();
  const typeindex_odr::hash_fun_member hash_fun_tu2 =
    typeindex_odr::hash_fun_address_tu2();

  EXPECT_TRUE(hash_fun_tu1 == hash_fun_tu2);

  const cxx14::type_index value(typeid(typeindex_odr_shared_type));
  const cxx14::hash<cxx14::type_index> hasher = cxx14::hash<cxx14::type_index>();
  EXPECT_EQ((hasher.*hash_fun_tu1)(value), (hasher.*hash_fun_tu2)(value));
  EXPECT_EQ(value.hash_code(), (hasher.*hash_fun_tu2)(value));
}

TEST(TypeIndexOdrLink, ExternalLinkageTypeInfoIsUniqueAcrossTUs)
{
  const ::std::type_info* info_tu1 = &typeid(typeindex_odr_shared_type);
  const ::std::type_info* info_tu2 = typeindex_odr::shared_type_info_tu2();

  EXPECT_EQ(info_tu1, info_tu2);

  const cxx14::type_index value_tu1(*info_tu1);
  const cxx14::type_index value_tu2 = typeindex_odr::shared_type_index_tu2();
  EXPECT_TRUE(value_tu1 == value_tu2);
  EXPECT_FALSE(value_tu1 != value_tu2);
  EXPECT_STREQ(value_tu1.name(), value_tu2.name());
  EXPECT_EQ(value_tu1.hash_code(), value_tu2.hash_code());
}

TEST(TypeIndexOdrLink, ValuesAndHashesAreInterchangeableAcrossTUs)
{
  const cxx14::type_index shared_tu1(typeid(typeindex_odr_shared_type));
  const cxx14::type_index shared_tu2 = typeindex_odr::shared_type_index_tu2();
  const cxx14::type_index other_tu2(*typeindex_odr::other_type_info_tu2());
  const cxx14::type_index other_tu1(typeid(long));

  EXPECT_TRUE(shared_tu1 == shared_tu2);
  EXPECT_TRUE(other_tu1 == other_tu2);
  EXPECT_FALSE(shared_tu1 == other_tu2);
  EXPECT_EQ(shared_tu1 < other_tu2, other_tu2 > shared_tu1);
  EXPECT_EQ(shared_tu1 <= other_tu2, !(other_tu2 < shared_tu1));

  const cxx14::hash<cxx14::type_index> hasher = cxx14::hash<cxx14::type_index>();
  EXPECT_EQ(hasher(shared_tu1), hasher(shared_tu2));
  EXPECT_EQ(shared_tu1.hash_code(), shared_tu2.hash_code());
  EXPECT_EQ(hasher(shared_tu1), shared_tu1.hash_code());
  EXPECT_STREQ(shared_tu1.name(), shared_tu2.name());
  EXPECT_STREQ(other_tu1.name(), other_tu2.name());
}
