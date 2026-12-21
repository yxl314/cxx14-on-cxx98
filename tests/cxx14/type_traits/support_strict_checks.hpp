// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/type_traits/support_strict_checks.hpp
// C++14 标准模式下的无条件严格 std 对拍助手：编译期断言本库 trait 与 std
// 逐值/逐类型一致，不设任何能力分档、平台/编译器/标准版本分支或配置宏。
//
// 仅 tests/cxx14/type_traits/ 的 C++14 标准模式 TU 使用（-std=c++14）。
#ifndef CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_STRICT_CHECKS_HPP
#define CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_STRICT_CHECKS_HPP 1

#include <cxx14/type_traits/type_traits.hpp>

#include <type_traits>

namespace cxx14_test_strict
{

template <typename A, typename B>
struct same_type : ::std::false_type
{
};

template <typename A>
struct same_type<A, A> : ::std::true_type
{
};

} // namespace cxx14_test_strict

// 变换类：`TRAIT<...>::type` 必须与 std 的类型身份一致。
#define STRICT_TYPE_EQ(TRAIT, ...)                                       \
  static_assert(                                                         \
      ::cxx14_test_strict::same_type<                                    \
          ::cxx14::TRAIT<__VA_ARGS__>::type,                             \
          ::std::TRAIT<__VA_ARGS__>::type>::value,                       \
      #TRAIT "::type 与 std 不一致")

// 判定类：`TRAIT<...>::value` 必须与 std 逐值一致。
#define STRICT_VALUE_EQ(TRAIT, ...)                                      \
  static_assert(                                                         \
      ::cxx14::TRAIT<__VA_ARGS__>::value                                 \
          == ::std::TRAIT<__VA_ARGS__>::value,                           \
      #TRAIT " 的值与 std 不一致")

#endif // CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_STRICT_CHECKS_HPP
