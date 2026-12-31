// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstring>
#include <string>
#include <type_traits>

extern template struct cxx14::array<int, 3>;
extern template class cxx14::bitset<65>;
extern template struct cxx14::pair<int, long>;
extern template class cxx14::tuple<int, char>;
extern template struct cxx14::chrono::duration<int>;
extern template class cxx14::shared_ptr<int>;
extern template class cxx14::unique_ptr<int>;
extern template class cxx14::function<int(int)>;

#define UMBRELLA_ATTR_STR_IMPL_(x) #x
#define UMBRELLA_ATTR_STR_(x) UMBRELLA_ATTR_STR_IMPL_(x)
#define UMBRELLA_ATTR_VERSION_TEXT_                       \
  UMBRELLA_ATTR_STR_(CXX14_VERSION_MAJOR) "."            \
  UMBRELLA_ATTR_STR_(CXX14_VERSION_MINOR) "."            \
  UMBRELLA_ATTR_STR_(CXX14_VERSION_PATCH)

namespace
{

typedef cxx14::array<int, 3> Arr;
typedef cxx14::bitset<65> Bits;
typedef cxx14::pair<int, long> Pair;
typedef cxx14::tuple<int, char> Tup;
typedef cxx14::error_code ErrorCode;
typedef cxx14::chrono::duration<int> Dur;
typedef cxx14::shared_ptr<int> SPtr;
typedef cxx14::unique_ptr<int> UPtr;
typedef cxx14::function<int(int)> Fn;
typedef cxx14::vector<int> Vec;
typedef cxx14::map<int, int> Map;
typedef cxx14::mutex Mutex;
typedef cxx14::atomic<int> Atomic;
typedef cxx14::allocator<int> Alloc;
typedef cxx14::exception_ptr EPtr;

}

TEST(UmbrellaCxx14TypeMemberTemplate, VersionMacroTypesAndFunctionAttributes)
{
const char* version = ::cxx14::cxx14_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_EQ(std::string(UMBRELLA_ATTR_VERSION_TEXT_),
            std::string(CXX14_VERSION_STRING));
  EXPECT_NE(std::string::npos, std::string(version).find(CXX14_VERSION_STRING));
  EXPECT_EQ(version, ::cxx14::cxx14_module_version());
  EXPECT_EQ(10203, CXX14_VERSION_ENCODE(1, 2, 3));
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 1, 9));
  EXPECT_TRUE(CXX14_VERSION == CXX14_VERSION_ENCODE(
                                  CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                  CXX14_VERSION_PATCH));
  (void)std::strlen(CXX14_VERSION_STRING);
}

TEST(UmbrellaCxx14TypeMemberTemplate, UmbrellaExposedTypesKeepModuleTypeTraits)
{
Arr arr = {1, 2, 3};
  Bits bits;
  bits.set(64);
  ErrorCode ec;
  Pair p(2, 3L);
  Tup tup(1, 'a');
  Dur dur(5);
  SPtr sp(new int(4));
  UPtr up(new int(5));
  Fn fn = [](int x) { return x + 1; };
  Vec v;
  v.push_back(7);
  Map m;
  m[1] = 9;
  Mutex mx;
  Atomic at;
  at.store(11);
  Alloc al;
  EPtr ep;
  EXPECT_EQ(2, arr[1]);
  EXPECT_TRUE(bits.test(64));
  EXPECT_EQ(0, ec.value());
  EXPECT_EQ(2, p.first);
  EXPECT_EQ(1, cxx14::get<0>(tup));
  EXPECT_EQ(5, dur.count());
  EXPECT_EQ(4, *sp);
  EXPECT_EQ(5, *up);
  EXPECT_EQ(6, fn(5));
  EXPECT_EQ(7, v[0]);
  EXPECT_EQ(9, m[1]);
  EXPECT_EQ(11, at.load());
  EXPECT_TRUE(!ep);
  (void)mx;
  (void)al;
}

TEST(UmbrellaCxx14TypeMemberTemplate, TemplateDefaultsAndAggregateInitThroughUmbrella)
{
  Arr arr = {4, 5, 6};
  EXPECT_EQ(3u, arr.size());
  EXPECT_EQ(5, arr[1]);
  EXPECT_EQ(6, arr.back());

  Pair pr(2, 3L);
  EXPECT_EQ(2, pr.first);
  EXPECT_EQ(3L, pr.second);
  Tup tp(1, 'a');
  EXPECT_EQ(1, cxx14::get<0>(tp));
  EXPECT_EQ('a', cxx14::get<1>(tp));

  Bits bs;
  bs.set(64);
  EXPECT_TRUE(bs.test(64));
  EXPECT_EQ(1u, bs.count());

Dur dur(7);
  EXPECT_EQ(7, dur.count());

  Vec v;
  v.push_back(1);
  v.push_back(2);
  EXPECT_EQ(2u, v.size());
  Map m;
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

  SPtr sp(new int(10));
  EXPECT_EQ(10, *sp);
  UPtr up(new int(11));
  EXPECT_EQ(11, *up);
  Fn fn = [](int x) { return x * 2; };
  EXPECT_EQ(14, fn(7));

  cxx14::less<int> less;
  EXPECT_TRUE(less(1, 2));
  cxx14::hash<int> hasher;
  EXPECT_EQ(cxx14::hash<int>()(5), hasher(5));
  cxx14::reverse_iterator<int*> ri(arr.end());
  EXPECT_EQ(6, *ri);
}

TEST(UmbrellaCxx14TypeMemberTemplate, ExplicitInstantiationDefinitionsShareAcrossTUs)
{
  Arr arr = {1, 2, 3};
  Bits bs;
  bs.set(64);
  Pair pr(2, 3L);
  Tup tp(3, 'x');
  Dur dur(4);
  SPtr sp(new int(5));
  UPtr up(new int(6));
  Fn fn = [](int x) { return x + 1; };

  EXPECT_EQ(2, arr[1]);
  EXPECT_TRUE(bs.test(64));
  EXPECT_EQ(2, pr.first);
  EXPECT_EQ(3L, pr.second);
  EXPECT_EQ(3, cxx14::get<0>(tp));
  EXPECT_EQ('x', cxx14::get<1>(tp));
  EXPECT_EQ(4, dur.count());
  EXPECT_EQ(5, *sp);
  EXPECT_EQ(6, *up);
  EXPECT_EQ(8, fn(7));
}
