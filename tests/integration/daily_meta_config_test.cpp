// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

struct config
{
  config(int width, int height, int depth)
    : width(width), height(height), depth(depth) { }

  int volume() const { return width * height * depth; }

  int width;
  int height;
  int depth;
};

typedef CXX14_TYPELIST_3(int, int, int) config_arg_types;
typedef cxx14::variadic::construct<config, config_arg_types> config_builder;

CXX14_STATIC_ASSERT(cxx14::tuple_size<config_arg_types>::value == 3u,
                    config_typelist_arity);
CXX14_STATIC_ASSERT((cxx14::is_same<
                     int, cxx14::tuple_element<0, config_arg_types>::type>::
                     value), config_typelist_element0);
CXX14_STATIC_ASSERT((cxx14::is_same<config,
                     config_builder::value_type>::value),
                    config_builder_value_type);
CXX14_STATIC_ASSERT((cxx14::is_same<config_arg_types,
                     config_builder::typelist_type>::value),
                    config_builder_typelist_type);
CXX14_STATIC_ASSERT(config_builder::arity == 3, config_builder_arity);
typedef CXX14_TYPELIST(int, int, int) config_alt_types;
CXX14_STATIC_ASSERT(cxx14::tuple_size<config_alt_types>::value == 3u,
                    config_alt_typelist);
CXX14_STATIC_ASSERT((cxx14::is_same<
                     cxx14::enable_if<config_builder::arity == 3, int>::type,
                     int>::value), config_enable_if);

int weighted_sum(int first, int second, int third)
{
  return first * 1 + second * 10 + third * 100;
}

typedef cxx14::pair<int, long>::first_type coordinate_safe_type;

template <typename T>
typename cxx14::enable_if<cxx14::is_integral<T>::value, int>::type
classify_meta(T)
{
  return 1;
}

template <typename T>
typename cxx14::enable_if<cxx14::is_floating_point<T>::value, int>::type
classify_meta(T)
{
  return 2;
}

}

TEST(DailyMetaConfig, TypelistDrivenConfigAndTupleUnpack)
{
  config *built = config_builder::apply(3, 4, 5);
  ASSERT_TRUE(built != 0);
  EXPECT_EQ(3, built->width);
  EXPECT_EQ(4, built->height);
  EXPECT_EQ(5, built->depth);
  EXPECT_EQ(60, built->volume());
  delete built;

  typedef cxx14::aligned_storage<
    sizeof(config), cxx14::alignment_of<config>::value>::type storage_type;
  storage_type storage;
  CXX14_STATIC_ASSERT(sizeof(storage_type) >= sizeof(config), config_storage);
  config *inplace = config_builder::in_place(&storage, 6, 7, 8);
  ASSERT_TRUE(inplace != 0);
  EXPECT_EQ(6, inplace->width);
  EXPECT_EQ(8, inplace->depth);
  EXPECT_EQ(336, inplace->volume());
  inplace->~config();

  cxx14::tuple<int, int, int> arguments = cxx14::make_tuple(2, 3, 4);
  EXPECT_EQ(3u, (cxx14::tuple_size<cxx14::tuple<int, int, int> >::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::tuple_element<1, cxx14::tuple<int, int, int> >::type>::value));

  config unpacked(cxx14::get<0>(arguments), cxx14::get<1>(arguments),
                  cxx14::get<2>(arguments));
  EXPECT_EQ(2, unpacked.width);
  EXPECT_EQ(3, unpacked.height);
  EXPECT_EQ(4, unpacked.depth);
  EXPECT_EQ(24, unpacked.volume());

  int first = 0;
  int second = 0;
  int third = 0;
  cxx14::tie(first, second, third) = arguments;
  EXPECT_EQ(2, first);
  EXPECT_EQ(3, second);
  EXPECT_EQ(4, third);
  EXPECT_EQ(weighted_sum(cxx14::get<0>(arguments), cxx14::get<1>(arguments),
                         cxx14::get<2>(arguments)),
            weighted_sum(first, second, third));
  EXPECT_EQ(432, weighted_sum(first, second, third));
}

TEST(DailyMetaConfig, PairValuesInsideOrderedAndUnorderedMaps)
{
  typedef cxx14::pair<int, int> coordinate;

  coordinate origin = cxx14::make_pair(0, 0);
  EXPECT_EQ(0, origin.first);
  EXPECT_EQ(0, origin.second);
  EXPECT_EQ(2u, (cxx14::tuple_size<coordinate>::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::tuple_element<0, coordinate>::type>::value));
  EXPECT_EQ(0, (cxx14::get<0>(origin)));
  EXPECT_EQ(0, (cxx14::get<1>(origin)));

  coordinate moved = cxx14::make_pair(3, 4);
  EXPECT_TRUE(origin < moved);
  EXPECT_TRUE(origin != moved);
  EXPECT_TRUE(moved == cxx14::make_pair(3, 4));

  cxx14::map<int, coordinate> ordered;
  ordered.insert(cxx14::make_pair(1, cxx14::make_pair(10, 20)));
  ordered.insert(cxx14::make_pair(2, cxx14::make_pair(30, 40)));
  ASSERT_EQ(2u, ordered.size());
  cxx14::map<int, coordinate>::iterator found = ordered.find(2);
  ASSERT_TRUE(found != ordered.end());
  EXPECT_EQ(2, found->first);
  EXPECT_EQ(30, cxx14::get<0>(found->second));
  EXPECT_EQ(40, cxx14::get<1>(found->second));

  ordered[3] = cxx14::make_pair(50, 60);
  EXPECT_EQ(3u, ordered.size());
  EXPECT_EQ(cxx14::make_pair(50, 60), ordered.at(3));

  cxx14::unordered_map<int, coordinate> hashed;
  hashed.insert(cxx14::make_pair(7, cxx14::make_pair(70, 80)));
  cxx14::unordered_map<int, coordinate>::const_iterator hashed_found =
    hashed.find(7);
  ASSERT_TRUE(hashed_found != hashed.end());
  EXPECT_EQ(7, (cxx14::get<0>(hashed_found->second)) / 10);
  EXPECT_EQ(8, (cxx14::get<1>(hashed_found->second)) / 10);

  cxx14::tuple<int, int> defaulted;
  EXPECT_EQ(0, (cxx14::get<0>(defaulted)));
  EXPECT_EQ(0, (cxx14::get<1>(defaulted)));
  cxx14::tuple<int, int> explicit_tuple(7, 8);
  EXPECT_EQ(7, (cxx14::get<0>(explicit_tuple)));
  EXPECT_EQ(8, (cxx14::get<1>(explicit_tuple)));
  cxx14::tuple<int, int> swapped_left = cxx14::make_tuple(5, 6);
  cxx14::tuple<int, int> swapped_right = cxx14::make_tuple(1, 2);
  swapped_left.swap(swapped_right);
  EXPECT_EQ(1, (cxx14::get<0>(swapped_left)));
  EXPECT_EQ(5, (cxx14::get<0>(swapped_right)));

  cxx14::tuple<int, int> tuple_a = cxx14::make_tuple(1, 2);
  cxx14::tuple<int, int> tuple_b = cxx14::make_tuple(1, 3);
  EXPECT_TRUE(tuple_a < tuple_b);
  EXPECT_TRUE(tuple_a == cxx14::make_tuple(1, 2));
  EXPECT_FALSE(tuple_a > tuple_b);
}

TEST(DailyMetaConfig, BindCompositionAndCompileTimeRelationChecks)
{
  cxx14::function<int(int, int, int)> reordered = cxx14::bind(
    &weighted_sum, cxx14::placeholders::_2, cxx14::placeholders::_1,
    cxx14::placeholders::_3);
  EXPECT_EQ(344, reordered(1, 34, 3));

  cxx14::function<int(int, int, int)> direct = cxx14::bind(
    &weighted_sum, cxx14::placeholders::_1, cxx14::placeholders::_2,
    cxx14::placeholders::_3);
  EXPECT_EQ(321, direct(1, 2, 3));

  config unpacked(2, 3, 4);
  cxx14::function<int()> volume = cxx14::bind(&config::volume, &unpacked);
  EXPECT_EQ(24, volume());

  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::decay<const int &>::type>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_FALSE((cxx14::is_convertible<int *, long>::value));
  EXPECT_TRUE((cxx14::is_same<coordinate_safe_type, int>::value));

  typedef cxx14::make_index_sequence<3>::type indices;
  EXPECT_EQ(3u, (cxx14::tuple_size<indices>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::integral_constant<std::size_t, 2u>,
               cxx14::tuple_element<2, indices>::type>::value));

  EXPECT_EQ(1, classify_meta(7));
  EXPECT_EQ(2, classify_meta(2.5));
}
