// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/utility/utility.hpp>

#include <cxx14/cxx14.hpp>
#include <cxx14/cxx14.hpp>

#include <string>

namespace
{

void reference_function() {}

struct exchange_value
{
  int value;

  explicit exchange_value(int v) : value(v) { }
  exchange_value(const cxx14::tag<exchange_value> &other)
    : value(other.get().value) { }
  exchange_value &operator=(const cxx14::tag<exchange_value> &other)
  {
    value = other.get().value;
    return *this;
  }
};

}

TEST(UmbrellaRef, VersionMacrosInRefAndConstContexts)
{
  const int &version_reference = CXX14_VERSION;
  EXPECT_EQ(CXX14_VERSION, version_reference);
  const int &encoded_reference = CXX14_VERSION_ENCODE(
      CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, CXX14_VERSION_PATCH);
  EXPECT_EQ(CXX14_VERSION, encoded_reference);
  const bool &atleast_reference = CXX14_VERSION_ATLEAST(
      CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, CXX14_VERSION_PATCH);
  EXPECT_TRUE(atleast_reference);
  const char *const &string_reference = CXX14_VERSION_STRING;
  EXPECT_STREQ(CXX14_VERSION_STRING, string_reference);
}

TEST(UmbrellaRef, VersionFunctionPointerConstAndRefBinding)
{
  const char *text = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(text != 0);
  const char *const const_pointer = text;
  const char *const &pointer_reference = cxx14::smart_ptr_module_version();
  EXPECT_STREQ(const_pointer, pointer_reference);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               pointer_reference);
  EXPECT_TRUE(cxx14::smart_ptr_module_version()
              == cxx14::smart_ptr_module_version());
}

TEST(UmbrellaRef, UmbrellaMoveLvalueRefBoundaries)
{
  int value = 1;
  int copied = cxx14::move(value);
  EXPECT_EQ(1, copied);

  const int constant = 2;
  const int &constant_reference = cxx14::move(constant);
  EXPECT_TRUE(&constant_reference == &constant);

  volatile int volatile_value = 3;
  volatile int &volatile_reference = cxx14::move(volatile_value);
  EXPECT_TRUE(&volatile_reference == &volatile_value);

  int mutable_array[2] = { 4, 5 };
  int (&mutable_array_reference)[2] = cxx14::move(mutable_array);
  mutable_array_reference[0] = 40;
  EXPECT_EQ(40, mutable_array[0]);

  const int constant_array[2] = { 6, 7 };
  const int (&constant_array_reference)[2] = cxx14::move(constant_array);
  EXPECT_TRUE(&constant_array_reference[1] == &constant_array[1]);

  volatile int volatile_array[2] = { 8, 9 };
  volatile int (&volatile_array_reference)[2] = cxx14::move(volatile_array);
  EXPECT_TRUE(&volatile_array_reference[0] == &volatile_array[0]);

  void (&function_reference)() = cxx14::move(reference_function);
  EXPECT_TRUE(&function_reference == &reference_function);
}

TEST(UmbrellaRef, UmbrellaForwardAndMoveIfNoexceptRefBoundaries)
{
  const int constant = 1;
  const int &forwarded = cxx14::fwd(constant);
  const int &forwarded_explicit = cxx14::forward(constant);
  EXPECT_TRUE(&forwarded == &constant);
  EXPECT_TRUE(&forwarded_explicit == &constant);

  const int constant_array[2] = { 2, 3 };
  const int (&forwarded_array)[2] = cxx14::fwd(constant_array);
  EXPECT_TRUE(&forwarded_array[1] == &constant_array[1]);

  void (&forwarded_function)() = cxx14::forward(reference_function);
  EXPECT_TRUE(&forwarded_function == &reference_function);

  const exchange_value source(4);
  const exchange_value &fallback = cxx14::move_if_noexcept(source);
  EXPECT_TRUE(&fallback == &source);
  const int (&noexcept_array)[2] = cxx14::move_if_noexcept(constant_array);
  EXPECT_TRUE(&noexcept_array[0] == &constant_array[0]);
}

TEST(UmbrellaRef, UmbrellaSwapLvalueBoundary)
{
  cxx14::vector<int> left_vector(2, 1);
  cxx14::vector<int> right_vector(2, 2);
  cxx14::swap(left_vector, right_vector);
  EXPECT_EQ(2, left_vector[0]);
  cxx14::swap(left_vector, left_vector);
  EXPECT_EQ(2, left_vector[0]);

  int left_array[2] = { 1, 2 };
  int right_array[2] = { 3, 4 };
  cxx14::swap(left_array, right_array);
  EXPECT_EQ(3, left_array[0]);
  EXPECT_EQ(1, right_array[0]);

  cxx14::pair<int, int> left_pair(1, 2);
  cxx14::pair<int, int> right_pair(3, 4);
  cxx14::swap(left_pair, right_pair);
  EXPECT_EQ(3, left_pair.first);

  cxx14::unique_ptr<int> left_pointer(new int(5));
  cxx14::unique_ptr<int> right_pointer(new int(6));
  cxx14::swap(left_pointer, right_pointer);
  ASSERT_TRUE(left_pointer.get() != 0);
  EXPECT_EQ(6, *left_pointer);
}

TEST(UmbrellaRef, UmbrellaExchangeLvalueAndTagEntry)
{
  int value = 1;
  const int const_new_value = 2;
  int previous = cxx14::exchange(value, const_new_value);
  EXPECT_EQ(1, previous);
  EXPECT_EQ(2, value);

  exchange_value destination(3);
  exchange_value source(4);
  cxx14::rvalue<exchange_value> old_value =
      cxx14::exchange(destination, cxx14::move(source));
  EXPECT_EQ(3, old_value.get().value);
  EXPECT_EQ(4, destination.value);
}

TEST(UmbrellaRef, UmbrellaReferenceWrapperLvalueBoundary)
{
  int value = 5;
  cxx14::reference_wrapper<int> mutable_wrapper = cxx14::ref(value);
  mutable_wrapper.get() = 6;
  EXPECT_EQ(6, value);
  cxx14::reference_wrapper<int> copied_wrapper = mutable_wrapper;
  copied_wrapper.get() = 7;
  EXPECT_EQ(7, value);

  const int constant = 8;
  cxx14::reference_wrapper<const int> const_wrapper = cxx14::cref(constant);
  EXPECT_EQ(8, const_wrapper.get());
}

TEST(UmbrellaRef, UmbrellaPairGetLvalueRvalueBoundary)
{
  cxx14::pair<int, int> pair_value(1, 2);
  int &mutable_first = cxx14::get<0>(pair_value);
  mutable_first = 10;
  EXPECT_EQ(10, pair_value.first);

  const cxx14::pair<int, int> const_pair(3, 4);
  const int &read_only_first = cxx14::get<0>(const_pair);
  EXPECT_TRUE(&read_only_first == &const_pair.first);

  cxx14::tag<int> moved_first = cxx14::get<0>(cxx14::move(pair_value));
  EXPECT_EQ(10, moved_first.get());
}

TEST(UmbrellaRef, RefSemanticsAfterModuleFirstAndRepeatedInclude)
{
  EXPECT_EQ(CXX14_VERSION, CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR,
                                                CXX14_VERSION_MINOR,
                                                CXX14_VERSION_PATCH));
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

  int value = 9;
  cxx14::vector<int> vector_value;
  vector_value.push_back(value);
  int &element = vector_value[0];
  element = 10;
  EXPECT_EQ(10, vector_value[0]);

  cxx14::pair<int, int> pair_value(1, 2);
  cxx14::swap(pair_value, pair_value);
  EXPECT_EQ(1, pair_value.first);
}

TEST(UmbrellaRef, Cxx14SwapOnLvalueContainersAndUniquePtr)
{
  cxx14::vector<int> left_vector(2, 1);
  cxx14::vector<int> right_vector(2, 2);
  cxx14::swap(left_vector, right_vector);
  EXPECT_EQ(2, left_vector[0]);
  EXPECT_EQ(1, right_vector[0]);

  cxx14::unique_ptr<int> left_pointer(new int(3));
  cxx14::unique_ptr<int> right_pointer(new int(4));
  cxx14::swap(left_pointer, right_pointer);
  ASSERT_TRUE(left_pointer.get() != 0);
  EXPECT_EQ(4, *left_pointer);
  EXPECT_EQ(3, *right_pointer);
}
