// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
#include <cxx14/cxx14.hpp>
#include <cxx14/version.hpp>

#include <sstream>
#include <string>
#include <typeinfo>

namespace
{

typedef char version_is_encoded
  [(CXX14_VERSION == CXX14_VERSION_MAJOR * 10000 + CXX14_VERSION_MINOR * 100
                  + CXX14_VERSION_PATCH)
       ? 1
       : -1];
typedef char version_atleast_guard_is_constant_expression
  [(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                          CXX14_VERSION_PATCH)
    && !CXX14_VERSION_ATLEAST(100, 0, 0))
       ? 1
       : -1];

enum { version_enum_value = CXX14_VERSION };
const int version_namespace_const = CXX14_VERSION;
char version_array_bound[(CXX14_VERSION > 0) ? 1 : -1];

struct version_static_holder
{
  static const int value = CXX14_VERSION;
};
const int version_static_holder::value;

struct move_const_probe
{
  int value;
  explicit move_const_probe(int v) : value(v) { }
  move_const_probe(const cxx14::tag<move_const_probe> &other)
    : value(other.get().value) { }
};

}

TEST(UmbrellaConst, VersionMacrosUsableInConstContexts)
{
  EXPECT_EQ(1u, sizeof(version_array_bound));
  EXPECT_EQ(0, static_cast<int>(version_array_bound[0]));
  EXPECT_EQ(CXX14_VERSION, static_cast<int>(version_enum_value));
  EXPECT_EQ(CXX14_VERSION, version_namespace_const);
  EXPECT_EQ(CXX14_VERSION, version_static_holder::value);

  EXPECT_EQ(CXX14_VERSION_MAJOR * 10000 + CXX14_VERSION_MINOR * 100
              + CXX14_VERSION_PATCH,
            CXX14_VERSION);
  EXPECT_TRUE((bool)(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR,
                                           CXX14_VERSION_MINOR,
                                           CXX14_VERSION_PATCH)));
  EXPECT_FALSE((bool)(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0)));

  std::ostringstream expected;
  expected << CXX14_VERSION_MAJOR << '.' << CXX14_VERSION_MINOR << '.'
           << CXX14_VERSION_PATCH;
  const std::string version_string(CXX14_VERSION_STRING);
  EXPECT_EQ(expected.str(), version_string);
}

TEST(UmbrellaConst, VersionFunctionReturnsConstCString)
{
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_TRUE(version[0] != '\0');
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

  const char *const const_version = version;
  EXPECT_STREQ(const_version, cxx14::smart_ptr_module_version());
  EXPECT_TRUE(std::string(const_version).find(CXX14_VERSION_STRING)
              != std::string::npos);
}

TEST(UmbrellaConst, ConstQualifiedStaticsReadableThroughUmbrella)
{
  EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>::value));
  const int &integral_constant_reference = cxx14::integral_constant<int, 3>::value;
  EXPECT_EQ(3, integral_constant_reference);

  EXPECT_TRUE((bool)(cxx14::is_same<int, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_same<int, long>::value));
  EXPECT_TRUE((bool)(cxx14::true_type::value));
  EXPECT_FALSE((bool)(cxx14::false_type::value));
  EXPECT_TRUE((bool)(cxx14::is_const<const int>::value));
  EXPECT_FALSE((bool)(cxx14::is_const<int>::value));

  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<cxx14::tuple<int, char> >::value));
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio<1, 1000>::num));
  EXPECT_EQ(1000, static_cast<int>(cxx14::ratio<1, 1000>::den));
  const cxx14::intmax_t &ratio_num_reference = cxx14::ratio<3, 1000>::num;
  EXPECT_EQ(3, static_cast<int>(ratio_num_reference));
}

TEST(UmbrellaConst, ConstObjectsAcrossAggregatedModules)
{
  const cxx14::size_t size_value = 0;
  const cxx14::ptrdiff_t difference_value = 0;
  const cxx14::int32_t int32_value = 0;
  const cxx14::uint64_t uint64_value = 0;
  EXPECT_EQ(0u, static_cast<unsigned>(size_value));
  EXPECT_EQ(0, static_cast<int>(difference_value));
  EXPECT_EQ(0, static_cast<int>(int32_value));
  EXPECT_EQ(0u, static_cast<unsigned>(uint64_value));

  const move_const_probe move_source(4);
  const move_const_probe &move_reference = cxx14::move(move_source);
  EXPECT_TRUE(&move_reference == &move_source);
  move_const_probe move_copy(cxx14::move(move_source));
  EXPECT_EQ(4, move_copy.value);

  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, char>::value));

  const cxx14::atomic<int> atomic_value(3);
  EXPECT_EQ(3, atomic_value.load());

  const cxx14::error_code error;
  EXPECT_EQ(0, error.value());
  EXPECT_FALSE(error ? true : false);
  const cxx14::exception_ptr exception;
  EXPECT_FALSE(exception ? true : false);

  const cxx14::chrono::milliseconds span(1500);
  EXPECT_EQ(1500, static_cast<int>(span.count()));
  EXPECT_EQ(1, static_cast<int>(
                   cxx14::chrono::duration_cast<cxx14::chrono::seconds>(span)
                       .count()));

  const cxx14::tuple<int, char> tuple_value(1, 'a');
  EXPECT_EQ(1, cxx14::get<0>(tuple_value));
  EXPECT_EQ('a', cxx14::get<1>(tuple_value));
  const cxx14::pair<int, long> pair_value(3, 4L);
  EXPECT_EQ(3, pair_value.first);
  EXPECT_EQ(4L, cxx14::get<1>(pair_value));

  const cxx14::less<int> less_function = cxx14::less<int>();
  EXPECT_TRUE(less_function(1, 2));
  const cxx14::plus<int> plus_function = cxx14::plus<int>();
  EXPECT_EQ(5, plus_function(2, 3));
  const cxx14::hash<int *> hash_function = cxx14::hash<int *>();
  int hash_target = 0;
  EXPECT_EQ(hash_function(&hash_target), hash_function(&hash_target));

  const cxx14::bitset<8> bits(3);
  EXPECT_EQ(2, static_cast<int>(bits.count()));
  EXPECT_TRUE(bits.test(0));
  EXPECT_TRUE((bool)(bits[0]));

  const cxx14::type_index integer_type(typeid(int));
  const cxx14::type_index integer_type_again(typeid(int));
  EXPECT_TRUE(integer_type == integer_type_again);
  EXPECT_TRUE(integer_type.name() != 0);
  EXPECT_EQ(integer_type.hash_code(), integer_type_again.hash_code());

  const cxx14::thread::id no_thread_id;
  EXPECT_TRUE(no_thread_id == cxx14::thread::id());

  int numbers[3] = { 1, 2, 3 };
  const cxx14::reverse_iterator<int *> reverse_position(numbers + 3);
  EXPECT_EQ(3, *reverse_position);

  const cxx14::vector<int> const_vector(2, 7);
  EXPECT_EQ(2u, (unsigned)(const_vector.size()));
  EXPECT_FALSE(const_vector.empty());
  EXPECT_EQ(7, const_vector[0]);
  cxx14::vector<int>::const_iterator const_begin = const_vector.begin();
  EXPECT_EQ(7, *const_begin);
  const cxx14::map<int, int> const_map;
  EXPECT_TRUE(const_map.empty());

  const cxx14::shared_ptr<int> const_shared(new int(2));
  EXPECT_EQ(2, *const_shared);
  EXPECT_EQ(1L, const_shared.use_count());
  const cxx14::unique_ptr<int> const_unique(new int(3));
  EXPECT_EQ(3, *const_unique);

  const cxx14::allocator<int> const_allocator;
  EXPECT_TRUE(cxx14::allocator_traits<cxx14::allocator<int> >::max_size(
                  const_allocator)
              > 0);

  cxx14::vector<int> search_values;
  search_values.push_back(1);
  search_values.push_back(2);
  const cxx14::vector<int> &const_search = search_values;
  EXPECT_TRUE(cxx14::find(const_search.begin(), const_search.end(), 2)
              != const_search.end());
  const cxx14::less<int> algorithm_less = cxx14::less<int>();
  EXPECT_TRUE(algorithm_less(const_search[0], const_search[1]));
}

TEST(UmbrellaConst, RepeatedUmbrellaIncludeKeepsConstSemantics)
{
  EXPECT_EQ(CXX14_VERSION, version_namespace_const);
  EXPECT_EQ(CXX14_VERSION, version_static_holder::value);
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);
  const cxx14::shared_ptr<const int> const_shared(new int(4));
  EXPECT_EQ(4, *const_shared);
}
