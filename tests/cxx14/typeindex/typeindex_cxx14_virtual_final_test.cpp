// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/typeindex/typeindex.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}

}

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

class derived_index : public cxx14_ti
{
public:
  explicit derived_index(const ::std::type_info &info) : cxx14_ti(info) {}
  int tag() const { return 7; }
};

struct derived_hash : cxx14_ti_hash
{
};

struct poly_base
{
  virtual ~poly_base() {}
  virtual int tag() const { return 1; }
};

struct poly_leaf final : poly_base
{
  int tag() const override { return 2; }
};

struct plain_final final
{
  int value;
};

inline const ::std::type_info &final_type_info(const poly_base &base)
{
  return typeid(base);
}

TEST(TypeIndexCxx14VirtualFinal, PublicClassesAreNonPolymorphicAndNonFinal)
{
cxx14_ti int_index(typeid(int));
  cxx14_ti int_index_again(typeid(int));
  EXPECT_EQ(std::string(int_index.name()), std::string(typeid(int).name()));
  EXPECT_TRUE(int_index == int_index_again);
  EXPECT_TRUE(int_index <= int_index_again);
  EXPECT_TRUE(int_index >= int_index_again);
  EXPECT_FALSE(int_index != int_index_again);
  EXPECT_FALSE(int_index < int_index_again);
  EXPECT_FALSE(int_index > int_index_again);
  EXPECT_EQ(int_index.hash_code(), int_index_again.hash_code());

  derived_index derived(typeid(int));
  EXPECT_EQ(7, derived.tag());
  cxx14_ti sliced = derived;
  EXPECT_TRUE(sliced == int_index);
  EXPECT_FALSE(sliced != int_index);

  derived_hash hash_fn;
  EXPECT_EQ(int_index.hash_code(), hash_fn(int_index));
  cxx14_ti_hash base_hash;
  EXPECT_EQ(base_hash(int_index), hash_fn(sliced));
}

TEST(TypeIndexCxx14VirtualFinal, RttiWorksForFinalAndPolymorphicUserTypes)
{
  poly_leaf leaf;
  poly_base &base_ref = leaf;
  const ::std::type_info &dynamic_info = final_type_info(base_ref);

  cxx14_ti dynamic_index(dynamic_info);
  cxx14_ti leaf_index(typeid(poly_leaf));
  cxx14_ti base_index(typeid(poly_base));
  EXPECT_TRUE(dynamic_index == leaf_index);
  EXPECT_FALSE(dynamic_index == base_index);
  EXPECT_EQ(std::string(typeid(poly_leaf).name()),
            std::string(dynamic_index.name()));
  EXPECT_EQ(2, base_ref.tag());
}

TEST(TypeIndexCxx14VirtualFinal, OrderingNameAndHashMatchHostForFinalTypes)
{
  const cxx14_ti indexes[] = {
      cxx14_ti(typeid(int)), cxx14_ti(typeid(long)),
      cxx14_ti(typeid(poly_base)), cxx14_ti(typeid(poly_leaf)),
      cxx14_ti(typeid(plain_final)), cxx14_ti(typeid(void *))};
  const std_ti std_indexes[] = {
      std_ti(typeid(int)), std_ti(typeid(long)),
      std_ti(typeid(poly_base)), std_ti(typeid(poly_leaf)),
      std_ti(typeid(plain_final)), std_ti(typeid(void *))};
  const std::size_t count = sizeof(indexes) / sizeof(indexes[0]);

  cxx14_ti_hash cxx14_hash;
  for (std::size_t i = 0; i < count; ++i)
  {
    EXPECT_STREQ(std::string(std_indexes[i].name()).c_str(),
                 std::string(indexes[i].name()).c_str());
    EXPECT_EQ(cxx14_hash(indexes[i]), indexes[i].hash_code());
    EXPECT_EQ(indexes[i].hash_code(), cxx14_ti(indexes[i]).hash_code());
    EXPECT_EQ(indexes[i] == indexes[i], std_indexes[i] == std_indexes[i]);
  }

  for (std::size_t i = 0; i < count; ++i)
  {
    for (std::size_t j = 0; j < count; ++j)
    {
      const bool same = indexes[i] == indexes[j];
      const bool less = indexes[i] < indexes[j];
      const bool greater = indexes[i] > indexes[j];
      const bool less_equal = indexes[i] <= indexes[j];
      const bool greater_equal = indexes[i] >= indexes[j];
      const bool different = indexes[i] != indexes[j];

      EXPECT_EQ(same, std_indexes[i] == std_indexes[j]);
      EXPECT_EQ(less, std_indexes[i] < std_indexes[j]);
      EXPECT_EQ(greater, std_indexes[i] > std_indexes[j]);
      EXPECT_EQ(less_equal, std_indexes[i] <= std_indexes[j]);
      EXPECT_EQ(greater_equal, std_indexes[i] >= std_indexes[j]);
      EXPECT_EQ(different, std_indexes[i] != std_indexes[j]);

      EXPECT_EQ(same, !different);
      EXPECT_EQ(less, !greater && !same);
      EXPECT_EQ(less_equal, !greater);
      EXPECT_EQ(greater_equal, !less);
      EXPECT_FALSE(less && same);
      EXPECT_FALSE(less && greater);
    }
  }
}

TEST(TypeIndexCxx14VirtualFinal, HashAndAccessControlStayUsableForDerivedTypes)
{
  derived_index derived(typeid(double));
  cxx14_ti direct(typeid(double));
  cxx14_ti copied(derived);
  EXPECT_TRUE(copied == direct);
  EXPECT_EQ(direct.hash_code(), copied.hash_code());
  EXPECT_FALSE(copied.hash_code() == cxx14_ti(typeid(int)).hash_code());

  derived_hash derived_fn;
  cxx14_ti_hash base_fn;
  EXPECT_EQ(base_fn(direct), derived_fn(direct));
  EXPECT_EQ(base_fn(direct), direct.hash_code());

  EXPECT_STREQ(typeid(double).name(), direct.name());
  EXPECT_STREQ(std_ti(typeid(double)).name(), direct.name());
}

}
