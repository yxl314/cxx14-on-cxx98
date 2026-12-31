// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <string>
#include <typeinfo>

#include "unit/typeindex/typeindex_cross_tu_shared.hpp"

namespace
{
  struct Alpha { };
  struct Beta { };
  struct Gamma { };

  struct OddAddress
  {
    OddAddress* operator&() { return 0; }
  };
}

TEST(TypeIndex, ConstructFromTypeInfoAndValueSemantics)
{
  const cxx14::type_index a(typeid(Alpha));
  const cxx14::type_index b(typeid(Alpha));
  const cxx14::type_index c(typeid(Beta));

  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a == c);
  EXPECT_STREQ(typeid(Alpha).name(), a.name());
}

TEST(TypeIndex, CopyConstructionPreservesIdentity)
{
  const cxx14::type_index src(typeid(Beta));
  const cxx14::type_index copy(src);

  EXPECT_TRUE(copy == src);
  EXPECT_EQ(src.hash_code(), copy.hash_code());
  EXPECT_STREQ(src.name(), copy.name());
}

TEST(TypeIndex, CopyAssignmentFollowsRightHandSide)
{
  cxx14::type_index lhs(typeid(Alpha));
  const cxx14::type_index rhs(typeid(Gamma));

  lhs = rhs;
  EXPECT_TRUE(lhs == rhs);
  EXPECT_EQ(rhs.hash_code(), lhs.hash_code());
}

TEST(TypeIndex, EqualityMatchesHostTypeInfo)
{
  const std::type_info* const types[3] = {
    &typeid(Alpha), &typeid(Beta), &typeid(Gamma)
  };

  for (int i = 0; i < 3; ++i)
    {
      for (int j = 0; j < 3; ++j)
        {
          const cxx14::type_index lhs(*types[i]);
          const cxx14::type_index rhs(*types[j]);
          const bool host_eq = (*types[i] == *types[j]);
          EXPECT_EQ(host_eq, lhs == rhs);
          EXPECT_EQ(!host_eq, lhs != rhs);
        }
    }
}

TEST(TypeIndex, OrderingDelegatesToHostBefore)
{
  const std::type_info* const types[3] = {
    &typeid(Alpha), &typeid(Beta), &typeid(Gamma)
  };

  for (int i = 0; i < 3; ++i)
    {
      for (int j = 0; j < 3; ++j)
        {
          const cxx14::type_index lhs(*types[i]);
          const cxx14::type_index rhs(*types[j]);
          EXPECT_EQ(types[i]->before(*types[j]), lhs < rhs);
          EXPECT_EQ(!(types[j]->before(*types[i])), lhs <= rhs);
          EXPECT_EQ(types[j]->before(*types[i]), lhs > rhs);
          EXPECT_EQ(!(types[i]->before(*types[j])), lhs >= rhs);
        }
    }
}

TEST(TypeIndex, StrictWeakOrderingAxioms)
{
  const cxx14::type_index a(typeid(Alpha));
  const cxx14::type_index b(typeid(Beta));
  const cxx14::type_index c(typeid(Gamma));
  const cxx14::type_index a2(typeid(Alpha));

  EXPECT_FALSE(a < a);
  EXPECT_TRUE(a <= a);
  EXPECT_TRUE(a >= a);
  EXPECT_FALSE(a > a);
  EXPECT_EQ(a < b, b > a);
  EXPECT_EQ(a <= b, b >= a);
  EXPECT_EQ(a < b, !(b <= a));
  const cxx14::type_index all[3] = { a, b, c };
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      for (int k = 0; k < 3; ++k)
        if (all[i] < all[j] && all[j] < all[k])
          {
            EXPECT_TRUE(all[i] < all[k]);
          }
  EXPECT_TRUE(a == a2);
  EXPECT_FALSE(a < a2);
}

TEST(TypeIndex, HashCodeRelationsWithoutNumericAssumptions)
{
  const cxx14::type_index alpha(typeid(Alpha));
  const cxx14::type_index alpha2(typeid(Alpha));
  const cxx14::type_index beta(typeid(Beta));

  EXPECT_EQ(alpha.hash_code(), alpha2.hash_code());
  EXPECT_EQ(alpha.hash_code(), cxx14::type_index(typeid(Alpha)).hash_code());
  (void)beta;
}

TEST(TypeIndex, NameIsNonEmptyStableAndMatchesHostTypeId)
{
  const cxx14::type_index alpha(typeid(Alpha));
  const std::string name(alpha.name());

  EXPECT_FALSE(name.empty());
  EXPECT_STREQ(typeid(Alpha).name(), alpha.name());
  EXPECT_STREQ(alpha.name(), cxx14::type_index(typeid(Alpha)).name());
  EXPECT_NE(std::string(typeid(Beta).name()), name);
}

TEST(TypeIndex, HashFunctorMatchesHashCode)
{
  cxx14::hash<cxx14::type_index> hasher;
  const cxx14::type_index alpha(typeid(Alpha));

  const cxx14::hash<cxx14::type_index>::result_type h1 = hasher(alpha);
  const cxx14::hash<cxx14::type_index>::argument_type& arg = alpha;
  EXPECT_EQ(alpha.hash_code(), h1);
  EXPECT_EQ(h1, hasher(arg));

  cxx14::hash<cxx14::type_index> hasher_copy(hasher);
  EXPECT_EQ(h1, hasher_copy(alpha));
  cxx14::hash<cxx14::type_index> hasher_assigned;
  hasher_assigned = hasher;
  EXPECT_EQ(h1, hasher_assigned(alpha));
}

TEST(TypeIndex, UsableAsOrderedContainerKey)
{
  cxx14::set<cxx14::type_index> s;
  s.insert(cxx14::type_index(typeid(Alpha)));
  s.insert(cxx14::type_index(typeid(Beta)));
  s.insert(cxx14::type_index(typeid(Alpha)));
  EXPECT_EQ(2u, s.size());
  EXPECT_EQ(1u, s.count(cxx14::type_index(typeid(Beta))));
  EXPECT_TRUE(s.find(cxx14::type_index(typeid(Gamma))) == s.end());

  cxx14::map<cxx14::type_index, int> m;
  m[cxx14::type_index(typeid(Alpha))] = 1;
  m[cxx14::type_index(typeid(Beta))] = 2;
  EXPECT_EQ(1, m[cxx14::type_index(typeid(Alpha))]);
  EXPECT_EQ(2u, m.size());

  cxx14::multiset<cxx14::type_index> ms;
  ms.insert(cxx14::type_index(typeid(Alpha)));
  ms.insert(cxx14::type_index(typeid(Alpha)));
  EXPECT_EQ(2u, ms.size());
  EXPECT_EQ(2u, ms.erase(cxx14::type_index(typeid(Alpha))));
}

TEST(TypeIndex, UsableAsUnorderedContainerKeyAndSwappable)
{
  cxx14::unordered_set<cxx14::type_index> us;
  us.insert(cxx14::type_index(typeid(Alpha)));
  us.insert(cxx14::type_index(typeid(Beta)));
  us.insert(cxx14::type_index(typeid(Alpha)));
  EXPECT_EQ(2u, us.size());
  EXPECT_TRUE(us.find(cxx14::type_index(typeid(Alpha))) != us.end());
  EXPECT_TRUE(us.find(cxx14::type_index(typeid(Gamma))) == us.end());

  cxx14::unordered_map<cxx14::type_index, int> um;
  um[cxx14::type_index(typeid(Alpha))] = 7;
  um[cxx14::type_index(typeid(Gamma))] = 9;
  EXPECT_EQ(2u, um.size());
  EXPECT_EQ(7, um.find(cxx14::type_index(typeid(Alpha)))->second);

  cxx14::unordered_set<cxx14::type_index> other;
  other.insert(cxx14::type_index(typeid(Gamma)));
  us.swap(other);
  EXPECT_EQ(1u, us.size());
  EXPECT_EQ(2u, other.size());

  other.swap(us);
  cxx14::swap(us, other);
  EXPECT_EQ(1u, us.size());
  EXPECT_EQ(2u, other.size());
  std::swap(us, other);
  EXPECT_EQ(2u, us.size());
  EXPECT_EQ(1u, other.size());
}

TEST(TypeIndex, InternalLinkageBoundaryMatchesHostABI)
{
  namespace_helper_hidden_type();
  const std::type_info& local = typeid(Alpha);
  const std::type_info& other_tu = *cross_tu_hidden_type_tu1();

  const bool host_eq = (local == other_tu);
  const cxx14::type_index lhs(local);
  const cxx14::type_index rhs(other_tu);
  EXPECT_EQ(host_eq, lhs == rhs);
  EXPECT_EQ(host_eq, lhs.hash_code() == rhs.hash_code());
  EXPECT_EQ(host_eq, std::string(rhs.name()) == std::string(lhs.name()));
}

TEST(TypeIndex, FunctionLocalClassBoundaryMatchesHostABI)
{
  struct Local { };
  const std::type_info& local = typeid(Local);
  const std::type_info& other_tu = *cross_tu_local_class_type_tu2();

  const bool host_eq = (local == other_tu);
  const cxx14::type_index lhs(local);
  const cxx14::type_index rhs(other_tu);
  EXPECT_EQ(host_eq, lhs == rhs);
  EXPECT_EQ(host_eq, lhs.hash_code() == rhs.hash_code());
}

TEST(TypeIndex, ExternalLinkageIdentityEqualToOtherTU)
{
  const cxx14::type_index here(typeid(cross_tu_shared_type));
  const cxx14::type_index there(*cross_tu_shared_type_tu1());

  EXPECT_TRUE(here == there);
  EXPECT_FALSE(here < there);
  EXPECT_FALSE(there < here);
  EXPECT_EQ(here.hash_code(), there.hash_code());
  EXPECT_STREQ(here.name(), there.name());
  EXPECT_EQ(here.name(), cross_tu_shared_type_name_tu1());
}

TEST(TypeIndex, HashCodeAgreesAcrossTUsForSameType)
{
  const cxx14::type_index here(typeid(cross_tu_shared_type));
  EXPECT_EQ(here.hash_code(), cross_tu_shared_type_hash_tu1());
  EXPECT_EQ(here.hash_code(), cross_tu_shared_type_hash_tu2());
}
