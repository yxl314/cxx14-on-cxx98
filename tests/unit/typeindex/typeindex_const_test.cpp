// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>
#include <typeinfo>

namespace
{

struct ConstAlpha
{
};

struct ConstBeta
{
};

typedef cxx14::type_index cxx_type_index;
typedef cxx14::hash<cxx14::type_index> cxx_type_index_hash;

struct ConstKeyHolder
{
  explicit ConstKeyHolder(const std::type_info &info) : key(info) {}

  bool same(const ConstKeyHolder &other) const { return key == other.key; }

  std::size_t hash() const { return key.hash_code(); }

  const cxx_type_index key;
};

}

TEST(TypeIndexConst, ConstObjectComparisonsAndObservers)
{
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index alpha_again(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));
  const cxx_type_index &alpha_ref = alpha;

  EXPECT_TRUE(alpha == alpha_again);
  EXPECT_TRUE(alpha_ref == alpha_again);
  EXPECT_FALSE(alpha == beta);
  EXPECT_TRUE(alpha != beta);
  EXPECT_FALSE(alpha != alpha_again);
  EXPECT_FALSE(alpha < alpha_again);
  EXPECT_TRUE(alpha <= alpha_again);
  EXPECT_TRUE(alpha >= alpha_again);
  EXPECT_FALSE(alpha > alpha_again);

  EXPECT_EQ(typeid(ConstAlpha).before(typeid(ConstBeta)), alpha < beta);
  EXPECT_EQ(typeid(ConstBeta).before(typeid(ConstAlpha)), alpha > beta);
  EXPECT_EQ(!typeid(ConstBeta).before(typeid(ConstAlpha)), alpha <= beta);
  EXPECT_EQ(!typeid(ConstAlpha).before(typeid(ConstBeta)), alpha >= beta);

  EXPECT_EQ(alpha.hash_code(), alpha_ref.hash_code());
  EXPECT_EQ(alpha.hash_code(), alpha_again.hash_code());
  EXPECT_TRUE(alpha.name() != 0);
  EXPECT_STREQ(typeid(ConstAlpha).name(), alpha.name());
  EXPECT_TRUE(std::string(alpha.name()) == std::string(alpha_ref.name()));
}

TEST(TypeIndexConst, ConstMemberFunctionPointers)
{
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));

  typedef bool (cxx_type_index::*CompareMember)(
      const cxx_type_index &) const;
  typedef std::size_t (cxx_type_index::*HashCodeMember)() const;
  typedef const char *(cxx_type_index::*NameMember)() const;

  CompareMember equal = &cxx_type_index::operator==;
  CompareMember not_equal = &cxx_type_index::operator!=;
  CompareMember less = &cxx_type_index::operator<;
  CompareMember less_equal = &cxx_type_index::operator<=;
  CompareMember greater = &cxx_type_index::operator>;
  CompareMember greater_equal = &cxx_type_index::operator>=;
  HashCodeMember hash_code = &cxx_type_index::hash_code;
  NameMember name = &cxx_type_index::name;

  EXPECT_TRUE((alpha.*equal)(alpha));
  EXPECT_TRUE((alpha.*not_equal)(beta));
  EXPECT_EQ((alpha.*less)(beta), alpha < beta);
  EXPECT_EQ((alpha.*less_equal)(beta), alpha <= beta);
  EXPECT_EQ((alpha.*greater)(beta), alpha > beta);
  EXPECT_EQ((alpha.*greater_equal)(beta), alpha >= beta);
  EXPECT_EQ((alpha.*hash_code)(), alpha.hash_code());
  EXPECT_STREQ((alpha.*name)(), alpha.name());

}

TEST(TypeIndexConst, ConstHashFunctorAndHasherCopy)
{
  const cxx_type_index_hash hasher = cxx_type_index_hash();
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));

  const cxx_type_index_hash::result_type alpha_hash = hasher(alpha);
  EXPECT_EQ(alpha.hash_code(), alpha_hash);
  EXPECT_EQ(hasher(alpha), hasher(alpha));
  const cxx_type_index_hash::argument_type &argument = alpha;
  EXPECT_EQ(alpha_hash, hasher(argument));

  EXPECT_EQ(alpha.hash_code(), hasher(cxx_type_index(typeid(ConstAlpha))));

  const cxx_type_index_hash hasher_copy(hasher);
  EXPECT_EQ(alpha_hash, hasher_copy(alpha));
  cxx_type_index_hash hasher_assigned;
  hasher_assigned = hasher;
  const cxx_type_index_hash &hasher_assigned_ref = hasher_assigned;
  EXPECT_EQ(alpha_hash, hasher_assigned_ref(alpha));

  EXPECT_EQ(hasher(alpha), hasher(cxx_type_index(typeid(ConstAlpha))));
  (void)beta;
}

TEST(TypeIndexConst, ConstTypeIndexAsContainerKey)
{
  cxx14::set<cxx_type_index> ordered;
  ordered.insert(cxx_type_index(typeid(ConstAlpha)));
  ordered.insert(cxx_type_index(typeid(ConstBeta)));
  const cxx14::set<cxx_type_index> &const_ordered = ordered;
  EXPECT_EQ(1u, const_ordered.count(cxx_type_index(typeid(ConstAlpha))));
  EXPECT_TRUE(const_ordered.find(cxx_type_index(typeid(ConstAlpha)))
              != const_ordered.end());

  cxx14::unordered_set<cxx_type_index> hashed;
  hashed.insert(cxx_type_index(typeid(ConstAlpha)));
  hashed.insert(cxx_type_index(typeid(ConstBeta)));
  hashed.insert(cxx_type_index(typeid(ConstAlpha)));
  const cxx14::unordered_set<cxx_type_index> &const_hashed = hashed;
  EXPECT_EQ(2u, const_hashed.size());
  EXPECT_TRUE(const_hashed.find(cxx_type_index(typeid(ConstBeta)))
              != const_hashed.end());

  const ConstKeyHolder holder_alpha(typeid(ConstAlpha));
  const ConstKeyHolder holder_alpha_again(typeid(ConstAlpha));
  const ConstKeyHolder holder_beta(typeid(ConstBeta));
  EXPECT_TRUE(holder_alpha.same(holder_alpha_again));
  EXPECT_FALSE(holder_alpha.same(holder_beta));
  EXPECT_EQ(holder_alpha.hash(), holder_alpha_again.hash());
}

TEST(TypeIndexConst, ConstValueSemanticsAndCvIdentity)
{
  const cxx_type_index source(typeid(ConstAlpha));
  const cxx_type_index copy(source);
  EXPECT_TRUE(copy == source);
  EXPECT_EQ(copy.hash_code(), source.hash_code());

  cxx_type_index assigned(typeid(ConstBeta));
  assigned = source;
  EXPECT_TRUE(assigned == source);

  EXPECT_TRUE((cxx14::is_const<const cxx_type_index>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx_type_index>::type,
               cxx_type_index>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const volatile cxx_type_index>::type,
               cxx_type_index>::value));
}

TEST(TypeIndexConst, PlatformInvariantsOnly)
{
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index alpha_again(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));

  EXPECT_TRUE(alpha.name() != 0);
  EXPECT_STREQ(alpha.name(), alpha_again.name());
  EXPECT_STREQ(typeid(ConstAlpha).name(), alpha.name());

  EXPECT_EQ(alpha.hash_code(), alpha_again.hash_code());
  EXPECT_EQ(alpha.hash_code(), cxx_type_index(typeid(ConstAlpha)).hash_code());
  EXPECT_EQ(alpha.hash_code(), alpha.hash_code());

  EXPECT_EQ(typeid(ConstAlpha).before(typeid(ConstBeta)), alpha < beta);
  EXPECT_EQ(beta < alpha, typeid(ConstBeta).before(typeid(ConstAlpha)));
}
