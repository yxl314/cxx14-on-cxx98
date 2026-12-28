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
  static_assert(std::is_same<decltype(CXX14_VERSION), int>::value,
                "CXX14_VERSION 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_MAJOR), int>::value,
                "CXX14_VERSION_MAJOR 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_MINOR), int>::value,
                "CXX14_VERSION_MINOR 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_PATCH), int>::value,
                "CXX14_VERSION_PATCH 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_ENCODE(1, 2, 3)), int>::value,
                "CXX14_VERSION_ENCODE 结果为 int");
  static_assert(std::is_same<decltype(CXX14_VERSION_ATLEAST(1, 1, 9)), bool>::value,
                "CXX14_VERSION_ATLEAST 结果为 bool");

  static_assert(
      std::is_same<decltype(CXX14_VERSION_STRING),
                   const char (&)[sizeof(UMBRELLA_ATTR_VERSION_TEXT_)]>::value,
      "CXX14_VERSION_STRING 为 const char[N] 字面量");
  static_assert(sizeof(CXX14_VERSION_STRING) ==
                    sizeof(UMBRELLA_ATTR_VERSION_TEXT_),
                "版本串长度与三元组拼接一致");

  static_assert(CXX14_VERSION_ENCODE(1, 2, 3) == 10203,
                "ENCODE 公式 (major*10000 + minor*100 + patch)");
  static_assert(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR,
                                      CXX14_VERSION_MINOR,
                                      CXX14_VERSION_PATCH),
                "版本至少等于自身");
  static_assert(!CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0),
                "未来主版本不满足 ATLEAST");
  static_assert(CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                     CXX14_VERSION_PATCH) == CXX14_VERSION,
                "三元组与 CXX14_VERSION 编码一致");

  static_assert(CXX14_VERSION_ATLEAST(1, 1, 10),
                "1.1.10 baseline must satisfy CXX14_VERSION_ATLEAST(1, 1, 10)");

  static_assert(std::is_same<decltype(&::cxx14::smart_ptr_module_version),
                             const char* (*)()>::value,
                "smart_ptr_module_version 函数型为 const char* ()");
  static_assert(std::is_same<decltype(::cxx14::smart_ptr_module_version()),
                             const char*>::value,
                "smart_ptr_module_version 返回 const char*");
  static_assert(!std::is_member_function_pointer<
                    decltype(&::cxx14::smart_ptr_module_version)>::value,
                "smart_ptr_module_version 是自由函数");
  static_assert(!noexcept(::cxx14::smart_ptr_module_version()),
                "smart_ptr_module_version 未声明 noexcept");

  const char* version = ::cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_EQ(std::string(UMBRELLA_ATTR_VERSION_TEXT_),
            std::string(CXX14_VERSION_STRING));
  EXPECT_NE(std::string::npos, std::string(version).find(CXX14_VERSION_STRING));
  EXPECT_EQ(version, ::cxx14::smart_ptr_module_version());
  EXPECT_EQ(10203, CXX14_VERSION_ENCODE(1, 2, 3));
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 1, 9));
  EXPECT_TRUE(CXX14_VERSION == CXX14_VERSION_ENCODE(
                                  CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                  CXX14_VERSION_PATCH));
  (void)std::strlen(CXX14_VERSION_STRING);
}

TEST(UmbrellaCxx14TypeMemberTemplate, UmbrellaExposedTypesKeepModuleTypeTraits)
{
  static_assert(std::is_standard_layout<Arr>::value, "array 标准布局");
  static_assert(std::is_trivially_copyable<Arr>::value, "array 平凡可拷贝");
  static_assert(std::is_default_constructible<Arr>::value, "array 可默认构造");
  static_assert(!std::is_empty<Arr>::value, "array 非空");
  static_assert(!std::is_final<Arr>::value, "array 非 final");

  static_assert(std::is_standard_layout<Bits>::value, "bitset 标准布局");
  static_assert(std::is_trivially_copyable<Bits>::value, "bitset 平凡可拷贝");
  static_assert(std::is_default_constructible<Bits>::value, "bitset 可默认构造");
  static_assert(!std::is_final<Bits>::value, "bitset 非 final");
  static_assert(!std::is_empty<Bits>::value, "bitset 非空");

  static_assert(std::is_standard_layout<ErrorCode>::value, "error_code 标准布局");
  static_assert(std::is_trivially_copyable<ErrorCode>::value, "error_code 平凡可拷贝");
  static_assert(std::is_default_constructible<ErrorCode>::value, "error_code 可默认构造");

  static_assert(std::is_standard_layout<Pair>::value, "pair 标准布局");
  static_assert(std::is_trivially_destructible<Pair>::value, "pair 平凡析构");
  static_assert(std::is_default_constructible<Pair>::value, "pair 可默认构造");
  static_assert(!std::is_empty<Pair>::value, "pair 非空");

  static_assert(std::is_trivially_destructible<Tup>::value, "tuple 平凡析构");
  static_assert(std::is_default_constructible<Tup>::value, "tuple 可默认构造");
  static_assert(!std::is_empty<Tup>::value, "tuple 非空");

  static_assert(std::is_standard_layout<Dur>::value, "duration 标准布局");
  static_assert(std::is_trivially_copyable<Dur>::value, "duration 平凡可拷贝");
  static_assert(std::is_default_constructible<Dur>::value, "duration 可默认构造");
  static_assert(!std::is_final<Dur>::value, "duration 非 final");

  static_assert(std::is_standard_layout<SPtr>::value, "shared_ptr 标准布局");
  static_assert(std::is_default_constructible<SPtr>::value, "shared_ptr 可默认构造");
  static_assert(std::is_copy_constructible<SPtr>::value, "shared_ptr 可拷贝");
  static_assert(!std::is_empty<SPtr>::value, "shared_ptr 非空");

  static_assert(!std::is_copy_constructible<UPtr>::value, "unique_ptr 不可拷贝");
  static_assert(!std::is_copy_assignable<UPtr>::value, "unique_ptr 不可拷贝赋值");
  static_assert(std::is_default_constructible<UPtr>::value, "unique_ptr 可默认构造");
  static_assert(!std::is_final<UPtr>::value, "unique_ptr 非 final");

  static_assert(std::is_default_constructible<Fn>::value, "function 可默认构造");
  static_assert(std::is_copy_constructible<Fn>::value, "function 可拷贝");
  static_assert(!std::is_final<Fn>::value, "function 非 final");
  static_assert(std::is_standard_layout<Vec>::value, "vector 标准布局");
  static_assert(std::is_copy_constructible<Vec>::value, "vector 可拷贝");
  static_assert(std::is_default_constructible<Map>::value, "map 可默认构造");
  static_assert(std::is_copy_constructible<Map>::value, "map 可拷贝");
  static_assert(!std::is_final<Map>::value, "map 非 final");

  static_assert(std::is_default_constructible<Mutex>::value, "mutex 可默认构造");
  static_assert(!std::is_copy_constructible<Mutex>::value, "mutex 不可拷贝");
  static_assert(!std::is_copy_assignable<Mutex>::value, "mutex 不可拷贝赋值");
  static_assert(!std::is_final<Mutex>::value, "mutex 非 final");
  static_assert(!std::is_copy_constructible<Atomic>::value, "atomic 不可拷贝");
  static_assert(!std::is_copy_assignable<Atomic>::value, "atomic 不可拷贝赋值");
  static_assert(std::is_standard_layout<Atomic>::value, "atomic 标准布局");
  static_assert(std::is_empty<Alloc>::value, "allocator 空类");
  static_assert(std::is_standard_layout<Alloc>::value, "allocator 标准布局");
  static_assert(std::is_default_constructible<EPtr>::value, "exception_ptr 可默认构造");
  static_assert(std::is_copy_constructible<EPtr>::value, "exception_ptr 可拷贝");
  static_assert(!std::is_empty<EPtr>::value, "exception_ptr 非空");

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

  static_assert(std::is_same<Dur::period, cxx14::ratio<1, 1> >::value,
                "duration 默认 period 为 ratio<1,1>");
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
  EXPECT_EQ(hasher(5), hasher(5));
  cxx14::reverse_iterator<int*> ri(arr.end());
  EXPECT_EQ(6, *ri);
  static_assert(std::is_same<cxx14::iterator_traits<int*>::value_type, int>::value,
                "iterator_traits 经伞头可用");
  static_assert(cxx14::integral_constant<int, 3>::value == 3,
                "integral_constant 非类型参数");
  static_assert(cxx14::is_same<cxx14::remove_const<const int>::type, int>::value,
                "type_traits 经伞头可用");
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
