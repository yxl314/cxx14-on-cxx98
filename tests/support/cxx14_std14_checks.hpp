// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/type_traits/support_cxx14_std14_checks.hpp
// C++14 标准模式（标准版本分支）与 std 精确对拍的共享断言工具（A1–A4/B5 共用）。
//
// 口径：
//   * tests/cxx14/ 的 TU 只以 C++14 标准模式注册（源文件级 -std=c++14；
//     MSVC /std:c++14 或默认 C++14 模式）。平台层唯一标准版本守卫
//     `detail/platform/compiler/type_traits_language.hpp` 归一化出
//     `CXX14_TT_CXX11`：C++14 标准模式恒为 1（精确路径启用），C++98 档恒为 0
//     （近似路径，由 `tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 在
//     `-std=c++98` 锁定）。本头直接断言该平台宏值——测试源码不写 #if 标准版本分支。
//   * `CXX14_TEST_TT_A3_EXACT` / `_A4_MOVE_EXACT` / `_A4_NOTHROW_EXACT` 由
//     `tests/CMakeLists.txt` 在 configure 期 include 公开聚合头真编译探测后注入
//     （0/1）：
//       1 = 该档具备平台层登记的精确路径（内建或 C++11 表达式探针），断言必须与
//           std 逐值一致；
//       0 = 该档按契约 `docs/test-contract/type_traits.md` §7 #13/#14 降级为近似，
//           对应断言退化为恒过（**不硬编码近似值**，避免把已登记的 B 类边界判成
//           缺陷；近似语义由 C++98 档回归用例锁定）。
#ifndef CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_CXX14_STD14_CHECKS_HPP
#define CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_CXX14_STD14_CHECKS_HPP 1

#include <cxx14/type_traits/type_traits.hpp>

#include <type_traits>

namespace cxx14_test_std14
{

template <typename A, typename B>
struct same_type : ::std::false_type
{
};

template <typename A>
struct same_type<A, A> : ::std::true_type
{
};

} // namespace cxx14_test_std14

/* 标准版本分支自检：C++14 标准模式下精确路径必须启用（C++98 档为 0，本目录不注册）。 */
static_assert(CXX14_TT_CXX11 == 1,
              "tests/cxx14/ 的 TU 必须以 C++14 标准模式编译（CXX14_TT_CXX11 == 1）");

/* 变换类：`::type` 与 std 的类型身份一致（A1/A2 的 remove/add/decay/make_*）。 */
#define CXX14_STD14_TYPE_EQ(TRAIT, ...)                                  \
  static_assert(                                                         \
      ::cxx14_test_std14::same_type<                                     \
          ::cxx14::TRAIT<__VA_ARGS__>::type,                             \
          ::std::TRAIT<__VA_ARGS__>::type>::value,                       \
      #TRAIT "::type 在 C++14 标准模式下与 std 不一致")

/* 判定类：`value` 与 std 逐值一致（A1/A2 的 is_*）。 */
#define CXX14_STD14_VALUE_EQ(TRAIT, ...)                                 \
  static_assert(                                                         \
      ::cxx14::TRAIT<__VA_ARGS__>::value                                 \
          == ::std::TRAIT<__VA_ARGS__>::value,                           \
      #TRAIT " 在 C++14 标准模式下与 std 不一致")

/* 能力分档断言（A3/A4）：CAP=1 时要求与 std 逐值一致；CAP=0 时该档按契约边界降级。 */
#define CXX14_STD14_VALUE_EQ_IF(CAP, TRAIT, ...)                         \
  static_assert(                                                         \
      !(CAP)                                                             \
          || (::cxx14::TRAIT<__VA_ARGS__>::value                         \
              == ::std::TRAIT<__VA_ARGS__>::value),                      \
      #TRAIT " 在本档登记的精确路径下与 std 不一致")

#endif // CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_CXX14_STD14_CHECKS_HPP
