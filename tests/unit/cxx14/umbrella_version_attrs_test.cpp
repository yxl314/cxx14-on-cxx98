// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <cstring>
#include <string>

namespace
{

typedef const char* (*version_fn_type)();
typedef cxx14::array<int, 3> Array3;
typedef cxx14::bitset<65> Bits65;
typedef cxx14::pair<int, long> PairIL;
typedef cxx14::error_code ErrorCode;
typedef cxx14::chrono::duration<int> DurationInt;
typedef cxx14::shared_ptr<int> SharedInt;
typedef cxx14::unique_ptr<int> UniqueInt;
typedef cxx14::function<int(int)> FunctionInt;
typedef cxx14::vector<int> VectorInt;
typedef cxx14::map<int, int> MapII;
typedef cxx14::mutex Mutex;
typedef cxx14::atomic<int> AtomicInt;
typedef cxx14::allocator<int> AllocInt;
typedef cxx14::exception_ptr ExceptionPtr;

struct Twice
{
  int operator()(int x) const { return x * 2; }
};

}

TEST(UmbrellaVersionAttrs, VersionFunctionTypeAndMacrosInCxx98)
{
  version_fn_type fn = &cxx14::smart_ptr_module_version;
  ASSERT_TRUE(fn != 0);
  const char* version = fn();
  ASSERT_TRUE(version != 0);
  EXPECT_NE(std::string::npos, std::string(version).find(CXX14_VERSION_STRING));
  EXPECT_TRUE(version == cxx14::smart_ptr_module_version());

  EXPECT_EQ(sizeof(CXX14_VERSION_STRING), sizeof("1" "." "1" "." "12"));

  enum
  {
    encoded = CXX14_VERSION_ENCODE(1, 2, 3),
    encoded_self = CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR,
                                        CXX14_VERSION_MINOR,
                                        CXX14_VERSION_PATCH),
    current = CXX14_VERSION,
    at_least_self = CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR,
                                          CXX14_VERSION_MINOR,
                                          CXX14_VERSION_PATCH)
                        ? 1
                        : 0
  };
  EXPECT_EQ(10203, static_cast<int>(encoded));
  EXPECT_EQ(static_cast<int>(CXX14_VERSION), static_cast<int>(encoded_self));
  EXPECT_EQ(1, static_cast<int>(at_least_self));
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 1, 12));
  EXPECT_FALSE(CXX14_VERSION_ATLEAST(1, 1, 13));
  EXPECT_FALSE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0));
  EXPECT_TRUE(current >= 10112);

  EXPECT_EQ('1', CXX14_VERSION_STRING[0]);
  EXPECT_EQ('.', CXX14_VERSION_STRING[1]);
  EXPECT_EQ('1', CXX14_VERSION_STRING[2]);
  EXPECT_EQ('.', CXX14_VERSION_STRING[3]);
  EXPECT_EQ('1', CXX14_VERSION_STRING[4]);
  EXPECT_EQ('2', CXX14_VERSION_STRING[5]);
  EXPECT_EQ('\0', CXX14_VERSION_STRING[6]);
  EXPECT_TRUE(std::string(CXX14_VERSION_STRING) == "1" "." "1" "." "12");
}

TEST(UmbrellaVersionAttrs, UmbrellaExposedTypesKeepTypeTraitsInCxx98)
{
  EXPECT_TRUE(cxx14::is_standard_layout<Array3>::value);
  EXPECT_TRUE(cxx14::is_trivially_copyable<Array3>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<Array3>::value);
  EXPECT_TRUE(!cxx14::is_empty<Array3>::value);

  EXPECT_TRUE(cxx14::is_trivially_copyable<Bits65>::value);
  EXPECT_TRUE(!cxx14::is_polymorphic<Bits65>::value);
  EXPECT_TRUE(!cxx14::is_empty<Bits65>::value);

  EXPECT_TRUE(cxx14::is_trivially_copyable<ErrorCode>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<ErrorCode>::value);

  EXPECT_TRUE(cxx14::is_trivially_destructible<PairIL>::value);
  EXPECT_TRUE(!cxx14::is_trivially_copyable<PairIL>::value);

  EXPECT_TRUE(cxx14::is_trivially_copyable<DurationInt>::value);

  EXPECT_TRUE(cxx14::is_copy_constructible<SharedInt>::value);
  EXPECT_TRUE(!cxx14::is_empty<SharedInt>::value);

  EXPECT_TRUE(cxx14::is_copy_constructible<FunctionInt>::value);

  EXPECT_TRUE(cxx14::is_copy_constructible<VectorInt>::value);
  EXPECT_TRUE(!cxx14::is_polymorphic<MapII>::value);

  EXPECT_TRUE(cxx14::is_empty<AllocInt>::value);
  EXPECT_TRUE(cxx14::is_copy_constructible<ExceptionPtr>::value);
}

TEST(UmbrellaVersionAttrs, TemplateDefaultsAndExplicitArgumentsInCxx98)
{
  Array3 arr = {{4, 5, 6}};
  EXPECT_EQ(3u, arr.size());
  EXPECT_EQ(5, arr[1]);
  EXPECT_EQ(6, arr.back());

  PairIL pr(2, 3L);
  EXPECT_EQ(2, pr.first);
  EXPECT_EQ(3L, pr.second);
  typedef cxx14::tuple<int, char> TupleIC;
  TupleIC tp(1, 'a');
  EXPECT_EQ(1, cxx14::get<0>(tp));
  EXPECT_EQ('a', cxx14::get<1>(tp));

  Bits65 bs;
  bs.set(64);
  EXPECT_TRUE(bs.test(64));
  EXPECT_EQ(1u, bs.count());

  EXPECT_TRUE((cxx14::is_same<DurationInt::period, cxx14::ratio<1, 1> >::value));
  DurationInt dur(7);
  EXPECT_EQ(7, dur.count());

  VectorInt v;
  v.push_back(1);
  v.push_back(2);
  EXPECT_EQ(2u, v.size());
  EXPECT_EQ(2, v[1]);
  MapII m;
  m[3] = 4;
  EXPECT_EQ(4, m[3]);
  cxx14::stack<int> st;
  st.push(9);
  EXPECT_EQ(9, st.top());
  cxx14::queue<int> q;
  q.push(8);
  EXPECT_EQ(8, q.front());
  cxx14::priority_queue<int> pq;
  pq.push(1);
  pq.push(3);
  EXPECT_EQ(3, pq.top());

  SharedInt sp(new int(10));
  EXPECT_EQ(10, *sp);
  UniqueInt up(new int(11));
  EXPECT_EQ(11, *up);
  FunctionInt fn = Twice();
  EXPECT_EQ(14, fn(7));

  cxx14::less<int> less;
  EXPECT_TRUE(less(1, 2));
  cxx14::hash<int> hasher;
  EXPECT_EQ(hasher(5), hasher(5));
  cxx14::reverse_iterator<int*> ri(arr.end());
  EXPECT_EQ(6, *ri);
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<int*>::value_type,
                              int>::value));
  EXPECT_EQ(3, (cxx14::integral_constant<int, 3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const int>::type,
                              int>::value));
}
