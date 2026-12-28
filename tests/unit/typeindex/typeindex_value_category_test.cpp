// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <typeinfo>
#include <vector>

namespace
{

struct ValueCategoryAlpha
{
};

struct ValueCategoryBeta
{
};

template <typename T>
struct type_index_binding_probe
{
  template <typename U>
  static char nonconst_lref(U &);

  template <typename U>
  static char (&nonconst_lref(...))[2];

  template <typename U>
  static char const_lref(U const &);

  template <typename U>
  static char (&const_lref(...))[2];

  enum
  {
    lvalue_to_nonconst_ref = (sizeof(nonconst_lref<T>(*(T *)0)) == 1 ? 1 : 0),
    rvalue_to_nonconst_ref =
        (sizeof(nonconst_lref<T>(T(typeid(int)))) == 1 ? 1 : 0),
    rvalue_to_const_ref =
        (sizeof(const_lref<T>(T(typeid(int)))) == 1 ? 1 : 0)
  };
};

typedef cxx14::type_index value_category_index;
typedef cxx14::hash<cxx14::type_index> value_category_hash;
typedef type_index_binding_probe<value_category_index> type_index_binding;

}

TEST(TypeIndexValueCategory, RvalueComparisonDelegatesToHostBefore)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);
  const std::type_info &beta = typeid(ValueCategoryBeta);

  EXPECT_EQ(alpha == beta,
            value_category_index(alpha) == value_category_index(beta));
  EXPECT_EQ(alpha != beta,
            value_category_index(alpha) != value_category_index(beta));
  EXPECT_EQ(alpha.before(beta),
            value_category_index(alpha) < value_category_index(beta));
  EXPECT_EQ(!beta.before(alpha),
            value_category_index(alpha) <= value_category_index(beta));
  EXPECT_EQ(beta.before(alpha),
            value_category_index(alpha) > value_category_index(beta));
  EXPECT_EQ(!alpha.before(beta),
            value_category_index(alpha) >= value_category_index(beta));

  value_category_index lvalue(alpha);
  EXPECT_TRUE(lvalue == value_category_index(alpha));
  EXPECT_TRUE(value_category_index(alpha) == lvalue);
  EXPECT_FALSE(lvalue < value_category_index(alpha));
  EXPECT_TRUE(lvalue <= value_category_index(alpha));
  EXPECT_TRUE(lvalue >= value_category_index(alpha));
  EXPECT_FALSE(lvalue > value_category_index(alpha));

  EXPECT_TRUE(value_category_index(alpha) == value_category_index(alpha));
  EXPECT_FALSE(value_category_index(alpha) != value_category_index(alpha));
}

TEST(TypeIndexValueCategory, RvalueNameAndHashCode)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);

  const char *rvalue_name = value_category_index(alpha).name();
  EXPECT_TRUE(rvalue_name != 0);
  EXPECT_STREQ(alpha.name(), rvalue_name);
  EXPECT_EQ(value_category_index(alpha).hash_code(),
            value_category_index(alpha).hash_code());
  EXPECT_EQ(value_category_index(alpha).hash_code(),
            value_category_index(alpha).hash_code());
  EXPECT_STREQ(value_category_index(alpha).name(),
               value_category_index(alpha).name());

  const char *kept = value_category_index(alpha).name();
  EXPECT_STREQ(alpha.name(), kept);
  EXPECT_STREQ(typeid(ValueCategoryBeta).name(),
               value_category_index(typeid(ValueCategoryBeta)).name());
}

TEST(TypeIndexValueCategory, HashFunctorConstRefArgumentBoundary)
{
  const value_category_index value(typeid(ValueCategoryAlpha));
  const value_category_hash hasher = value_category_hash();

  EXPECT_EQ(value.hash_code(), hasher(value));
  EXPECT_EQ(value.hash_code(),
            hasher(value_category_index(typeid(ValueCategoryAlpha))));
  EXPECT_EQ(value.hash_code(),
            value_category_hash()(value_category_index(typeid(ValueCategoryAlpha))));
  EXPECT_EQ(value.hash_code(), value_category_hash()(value));

  std::size_t (value_category_hash::*call)(const value_category_index &) const =
      &value_category_hash::operator();
  EXPECT_EQ(value.hash_code(), (hasher.*call)(value));
  EXPECT_EQ(value.hash_code(), (value_category_hash().*call)(value));

  EXPECT_TRUE((cxx14::is_same<value_category_hash::result_type,
                              std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<value_category_hash::argument_type,
                              value_category_index>::value));
}

TEST(TypeIndexValueCategory, RefBindingBoundaries)
{
  EXPECT_TRUE((bool)(type_index_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(type_index_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(type_index_binding::rvalue_to_const_ref));

  const value_category_index &bound =
      value_category_index(typeid(ValueCategoryAlpha));
  EXPECT_TRUE(bound == value_category_index(typeid(ValueCategoryAlpha)));
  EXPECT_EQ(bound.hash_code(),
            value_category_index(typeid(ValueCategoryAlpha)).hash_code());
  EXPECT_STREQ(typeid(ValueCategoryAlpha).name(), bound.name());
}

TEST(TypeIndexValueCategory, CopyAndAssignmentFromRvalue)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);

  value_category_index copied((value_category_index(alpha)));
  EXPECT_TRUE(copied == value_category_index(alpha));
  EXPECT_EQ(copied.hash_code(), value_category_index(alpha).hash_code());

  value_category_index assigned(typeid(ValueCategoryBeta));
  assigned = value_category_index(alpha);
  EXPECT_TRUE(assigned == value_category_index(alpha));

  value_category_index from_type_info = alpha;
  EXPECT_TRUE(from_type_info == value_category_index(alpha));
}

TEST(TypeIndexValueCategory, RvalueKeysInContainers)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);
  const std::type_info &beta = typeid(ValueCategoryBeta);

  cxx14::set<value_category_index> ordered;
  ordered.insert(value_category_index(alpha));
  ordered.insert(value_category_index(beta));
  EXPECT_EQ(2u, ordered.size());
  EXPECT_EQ(1u, ordered.count(value_category_index(alpha)));
  EXPECT_TRUE(ordered.find(value_category_index(beta)) != ordered.end());

  cxx14::map<value_category_index, int> mapped;
  mapped[value_category_index(alpha)] = 1;
  mapped[value_category_index(beta)] = 2;
  EXPECT_EQ(1, mapped[value_category_index(alpha)]);

  cxx14::unordered_set<value_category_index> hashed;
  hashed.insert(value_category_index(alpha));
  hashed.insert(value_category_index(beta));
  hashed.insert(value_category_index(alpha));
  EXPECT_EQ(2u, hashed.size());
  EXPECT_TRUE(hashed.find(value_category_index(alpha)) != hashed.end());

  std::set<value_category_index> host_ordered;
  host_ordered.insert(value_category_index(alpha));
  host_ordered.insert(value_category_index(beta));
  EXPECT_EQ(2u, host_ordered.size());
  EXPECT_TRUE(host_ordered.find(value_category_index(alpha))
              != host_ordered.end());

  std::map<value_category_index, int> host_mapped;
  host_mapped[value_category_index(alpha)] = 3;
  EXPECT_EQ(3, host_mapped[value_category_index(alpha)]);

  std::vector<value_category_index> host_vector;
  host_vector.push_back(value_category_index(alpha));
  host_vector.push_back(value_category_index(beta));
  EXPECT_EQ(2u, host_vector.size());
  EXPECT_TRUE(host_vector[0] == value_category_index(alpha));
}
