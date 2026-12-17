// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// typeindex 单元测试：从 docs/test-contract/typeindex.md 的 A/B 契约行出发。
//
// 契约行：A1–A16（类成员 / hash 特化 / 容器键 / 宿主互操作）、B2（hash 数值只测关系）。
// 只使用公开接口：<cxx14/typeindex/typeindex.hpp> 与 <cxx14/container/container.hpp>。
// 无平台/编译器分支：跨 TU 边界的判定一律与宿主 std::type_info 动态对拍。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <algorithm>
#include <string>
#include <typeinfo>

#include "unit/typeindex/typeindex_cross_tu_shared.hpp"

namespace
{
  struct Alpha { };
  struct Beta { };
  struct Gamma { };

  // 重载一元 operator& 的类型（type_index 不应触碰它，保持与本测试无关的独立性）。
  struct OddAddress
  {
    OddAddress* operator&() { return 0; }
  };
}

// CONTRACT: typeindex:A1 —— 由 std::type_info 构造；同一 type_info 的包装相等
TEST(TypeIndex, ConstructFromTypeInfoAndValueSemantics)
{
  const cxx14::type_index a(typeid(Alpha));
  const cxx14::type_index b(typeid(Alpha));
  const cxx14::type_index c(typeid(Beta));

  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a == c);
  EXPECT_STREQ(typeid(Alpha).name(), a.name());
}

// CONTRACT: typeindex:A2 —— 拷贝构造：值语义不变
TEST(TypeIndex, CopyConstructionPreservesIdentity)
{
  const cxx14::type_index src(typeid(Beta));
  const cxx14::type_index copy(src);

  EXPECT_TRUE(copy == src);
  EXPECT_EQ(src.hash_code(), copy.hash_code());
  EXPECT_STREQ(src.name(), copy.name());
}

// CONTRACT: typeindex:A3 —— 拷贝赋值：赋值后语义跟随右值
TEST(TypeIndex, CopyAssignmentFollowsRightHandSide)
{
  cxx14::type_index lhs(typeid(Alpha));
  const cxx14::type_index rhs(typeid(Gamma));

  lhs = rhs;
  EXPECT_TRUE(lhs == rhs);
  EXPECT_EQ(rhs.hash_code(), lhs.hash_code());
}

// CONTRACT: typeindex:A4
// CONTRACT: typeindex:A5
// == / != 与宿主 type_info 一致，且为等价关系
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

// CONTRACT: typeindex:A6
// CONTRACT: typeindex:A7
// CONTRACT: typeindex:A8
// CONTRACT: typeindex:A9
// 序运算符：委托 before + 严格弱序公理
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

  EXPECT_FALSE(a < a);            // 非自反
  EXPECT_TRUE(a <= a);
  EXPECT_TRUE(a >= a);
  EXPECT_FALSE(a > a);
  EXPECT_EQ(a < b, b > a);        // 互补
  EXPECT_EQ(a <= b, b >= a);
  EXPECT_EQ(a < b, !(b <= a));    // 三歧
  // 传递性：按宿主 before 的三元组合逐一核对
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

// CONTRACT: typeindex:A10
// CONTRACT: typeindex:B2
// hash_code 关系不变量（数值跨实现不承诺）
TEST(TypeIndex, HashCodeRelationsWithoutNumericAssumptions)
{
  const cxx14::type_index alpha(typeid(Alpha));
  const cxx14::type_index alpha2(typeid(Alpha));
  const cxx14::type_index beta(typeid(Beta));

  EXPECT_EQ(alpha.hash_code(), alpha2.hash_code()); // 相等类型同值
  EXPECT_EQ(alpha.hash_code(), alpha.hash_code());  // 稳定
  // 不同类型不强制不同 hash（标准不要求），但若相等则必须同值（已由上一行保证）
  (void)beta;
}

// CONTRACT: typeindex:A11
// CONTRACT: typeindex:A16
// name()：非空、稳定、与宿主 typeid 一致
TEST(TypeIndex, NameIsNonEmptyStableAndMatchesHostTypeId)
{
  const cxx14::type_index alpha(typeid(Alpha));
  const std::string name(alpha.name());

  EXPECT_FALSE(name.empty());
  EXPECT_STREQ(typeid(Alpha).name(), alpha.name());
  EXPECT_STREQ(alpha.name(), cxx14::type_index(typeid(Alpha)).name());
  EXPECT_NE(std::string(typeid(Beta).name()), name);
}

// CONTRACT: typeindex:A12 —— hash<type_index> 特化：类型成员与 operator()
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

// CONTRACT: typeindex:A13 —— 有序容器键：set / map / multiset
TEST(TypeIndex, UsableAsOrderedContainerKey)
{
  cxx14::set<cxx14::type_index> s;
  s.insert(cxx14::type_index(typeid(Alpha)));
  s.insert(cxx14::type_index(typeid(Beta)));
  s.insert(cxx14::type_index(typeid(Alpha)));   // 去重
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

// CONTRACT: typeindex:A14
// CONTRACT: typeindex:A15
// 无序容器键 + swap（成员/ADL/宿主 std::swap）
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

  other.swap(us);                 // 再换回：us=2 / other=1
  cxx14::swap(us, other);         // 非成员 swap（ADL）：us=1 / other=2
  EXPECT_EQ(1u, us.size());
  EXPECT_EQ(2u, other.size());
  std::swap(us, other);           // 宿主 std::swap 也必须在公开面上可用
  EXPECT_EQ(2u, us.size());
  EXPECT_EQ(1u, other.size());
}

// CONTRACT: typeindex:B1 —— 内部链接类型的跨 TU 身份：与宿主 type_info 动态对拍
TEST(TypeIndex, InternalLinkageBoundaryMatchesHostABI)
{
  // 本 TU 的匿名命名空间类型 vs 另一 TU 的同名/不同内链类型
  namespace_helper_hidden_type();   // 仅触达，确保符号被链接
  const std::type_info& local = typeid(Alpha);
  const std::type_info& other_tu = *cross_tu_hidden_type_tu1();

  const bool host_eq = (local == other_tu);
  const cxx14::type_index lhs(local);
  const cxx14::type_index rhs(other_tu);
  EXPECT_EQ(host_eq, lhs == rhs);                 // 身份判定与宿主一致
  EXPECT_EQ(host_eq, lhs.hash_code() == rhs.hash_code());
  EXPECT_EQ(host_eq, std::string(rhs.name()) == std::string(lhs.name()));
}

// CONTRACT: typeindex:B1 —— 函数局部类的跨 TU 边界同样交给宿主 ABI 判定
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

// CONTRACT: typeindex:B1 —— 外部链接类型跨 TU 身份必须一致（正常路径）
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

// CONTRACT: typeindex:B2 —— hash_code 只承诺"相等同值 + 进程内稳定"，不比数值
TEST(TypeIndex, HashCodeAgreesAcrossTUsForSameType)
{
  const cxx14::type_index here(typeid(cross_tu_shared_type));
  EXPECT_EQ(here.hash_code(), cross_tu_shared_type_hash_tu1());
  EXPECT_EQ(here.hash_code(), cross_tu_shared_type_hash_tu2());
}
