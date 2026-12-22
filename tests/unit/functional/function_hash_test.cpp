// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 单元测试：hash 主模板与特化（1.0.7 A 复审补测）。
//
// 契约锚点：分类 CSV meta-extensions.csv 数据行 1/15/103-121/147-164（A 类：
// std::hash 主模板、整型/浮点/指针特化）的 1.0.7 A 复审证据。std 语义依据
// C++14 [unord.hash]（相等对象同值、程序期内稳定；具体数值不规定）与
// C++14 参考实现 bits/functional_hash.h 的主模板形态（非枚举类型无 operator()）。
//
// 只经公开聚合头：<cxx14/functional/functional.hpp> / <cxx14/container/container.hpp>
// / <cxx14/type_traits/type_traits.hpp>；纯 C++98，无环境分支。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <string>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

// C++98 表达式 SFINAE：H 能否以 T 调用（不在重载决议时实例化 operator() 体）。
template <typename H, typename T>
struct hash_is_callable
{
  template <typename U>
  static char probe(char (*)[sizeof(::cxx14::declval<U>()(::cxx14::declval<T>()))]);
  template <typename U>
  static long probe(...);
  static const bool value = sizeof(probe<H>(0)) == 1;
};

template <typename H, typename T>
const bool hash_is_callable<H, T>::value;

// 非枚举且非整型、但可转换到 size_t 的类：std::hash 主模板无 operator()
// （C++14 参考实现 用 __hash_enum 私有成员 SFINAE 毒化），本库必须同样不可调用。
struct ConvertibleToSizeT
{
  operator cxx14::size_t() const { return 7; }
};

struct PlainClass
{
  int value;
};

enum ScopedLikeEnum
{
  enum_value_a = 0,
  enum_value_b = 3
};

} // namespace

// A 复审（meta-extensions.csv 行 15）：主模板对非枚举/非整型类类型不提供
// operator()（std 同语义）；对枚举/整型提供与 std 显式特化同值的转型哈希。
TEST(FunctionalHash, PrimaryTemplateUsabilityDomainMatchesStd)
{
  EXPECT_FALSE((hash_is_callable<cxx14::hash<ConvertibleToSizeT>,
                                 ConvertibleToSizeT>::value));
  EXPECT_FALSE((hash_is_callable<cxx14::hash<PlainClass>, PlainClass>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<ScopedLikeEnum>,
                                ScopedLikeEnum>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<int>, int>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<long>, long>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<wchar_t>, wchar_t>::value));

  // 枚举哈希 == 底层整型静态转型（与 C++14 参考实现 __hash_enum 的底层整型哈希一致）。
  const cxx14::hash<ScopedLikeEnum> enum_hash = cxx14::hash<ScopedLikeEnum>();
  EXPECT_EQ(static_cast<cxx14::size_t>(enum_value_b),
            enum_hash(enum_value_b));
}

// A 复审（行 1/103-121/147-164）：整型/浮点/指针特化的可移植语义——
// 相等 → 同值、返回 size_t、哈希函数对象可拷贝/赋值/C++14 公开别名。
TEST(FunctionalHash, IntegralFloatPointerSpecializations)
{
  // 整型特化：static_cast<size_t>(值)，同值同哈希。
  const cxx14::hash<int> int_hash = cxx14::hash<int>();
  EXPECT_EQ(static_cast<cxx14::size_t>(42), int_hash(42));
  EXPECT_EQ(int_hash(42), int_hash(42));
  EXPECT_EQ(static_cast<cxx14::size_t>(0), int_hash(0));

  const cxx14::hash<unsigned long> ulong_hash = cxx14::hash<unsigned long>();
  EXPECT_EQ(static_cast<cxx14::size_t>(123UL), ulong_hash(123UL));

  const cxx14::hash<bool> bool_hash = cxx14::hash<bool>();
  EXPECT_EQ(static_cast<cxx14::size_t>(1), bool_hash(true));
  EXPECT_EQ(static_cast<cxx14::size_t>(0), bool_hash(false));

  const cxx14::hash<char> char_hash = cxx14::hash<char>();
  EXPECT_EQ(static_cast<cxx14::size_t>('a'), char_hash('a'));

  // C++14 公开别名（C++14 参考实现 经 __hash_base 提供）。
  EXPECT_TRUE((functional_test::same_type<cxx14::size_t,
               cxx14::hash<int>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::hash<int>::argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<cxx14::size_t,
               cxx14::hash<float>::result_type>::value));

  // 浮点特化：0 与 -0 同值（[unord.hash] 相等对象同值）。
  const cxx14::hash<float> float_hash = cxx14::hash<float>();
  const cxx14::hash<double> double_hash = cxx14::hash<double>();
  const cxx14::hash<long double> long_double_hash = cxx14::hash<long double>();
  EXPECT_EQ(float_hash(0.0f), float_hash(-0.0f));
  EXPECT_EQ(double_hash(0.0), double_hash(-0.0));
  EXPECT_EQ(long_double_hash(0.0L), long_double_hash(-0.0L));

  // 指针偏特化：同一指针稳定同值；不同对象允许碰撞但不要求。
  int target = 0;
  int other = 0;
  const cxx14::hash<int*> pointer_hash = cxx14::hash<int*>();
  EXPECT_EQ(pointer_hash(&target), pointer_hash(&target));
  const cxx14::hash<const int*> const_pointer_hash = cxx14::hash<const int*>();
  EXPECT_EQ(const_pointer_hash(&target), const_pointer_hash(&target));
  (void)other;

  // 哈希函数对象可拷贝/赋值（std Hash 要求 CopyConstructible）。
  cxx14::hash<int> copy(int_hash);
  cxx14::hash<int> assigned;
  assigned = int_hash;
  EXPECT_EQ(copy(9), int_hash(9));
  EXPECT_EQ(assigned(9), int_hash(9));
}

// A 复审（行 15 + 特化交互）：string/自定义特化仍可与主模板共存。
// hash<std::string> 由容器支撑层 string_hash.hpp 提供（此处只验证可调用）。
TEST(FunctionalHash, StringSpecializationReachable)
{
  const cxx14::hash< ::std::string> string_hash = cxx14::hash< ::std::string>();
  const ::std::string a("abc");
  const ::std::string b("abc");
  EXPECT_EQ(string_hash(a), string_hash(b));
}
