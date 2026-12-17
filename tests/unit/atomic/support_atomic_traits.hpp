// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试共享辅助头：签名级成员探针（C++98 SFINAE）。
//
// 用途：契约 A25「atomic<bool> 无 fetch/算术成员（标准如此）」需要把「真的没有」
// 变成可断言的可观察量；同时给 A5/A6 的「整型特化有 fetch_*」提供正向对照。
// 探针只做编译期重载决议，不实例化被探测成员的行为，跨平台/编译器语义一致。
//
// 只包含公开聚合头；无平台或编译器分支（不用任何编译器内建/探测宏）。

#ifndef CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_TRAITS_HPP
#define CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_TRAITS_HPP 1

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace atomic_test_support
{

// `&T::fetch_add` 在成员不存在时落在函数模板参数的即时上下文里 → 推导失败，
// 走 long 重载；存在时参数类型合法 → char 重载。C++98 SFINAE。
template <typename T>
struct has_fetch_add
{
  template <typename U>
  static char probe(char (*)[sizeof(&U::fetch_add)]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_sub
{
  template <typename U>
  static char probe(char (*)[sizeof(&U::fetch_sub)]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_and
{
  template <typename U>
  static char probe(char (*)[sizeof(&U::fetch_and)]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_or
{
  template <typename U>
  static char probe(char (*)[sizeof(&U::fetch_or)]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_xor
{
  template <typename U>
  static char probe(char (*)[sizeof(&U::fetch_xor)]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

// 复合赋值 operator+=：整型特化/指针特化有；bool 特化没有。
template <typename T>
struct has_plus_assign
{
  template <typename U>
  static char probe(char (*)[sizeof(&U::operator+=)]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

// 标准成员集存在性（A1/A13 的正向签名证据）：store/load/exchange/CAS 成对。
template <typename T>
struct has_standard_members
{
  template <typename U>
  static char probe(char (*)[sizeof(&U::store)]);
  template <typename U>
  static long probe(...);
  enum result_store { store = sizeof(probe<T>(0)) == 1 };

  template <typename U>
  static char probe_load(char (*)[sizeof(&U::load)]);
  template <typename U>
  static long probe_load(...);
  enum result_load { load = sizeof(probe_load<T>(0)) == 1 };

  template <typename U>
  static char probe_exchange(char (*)[sizeof(&U::exchange)]);
  template <typename U>
  static long probe_exchange(...);
  enum result_exchange { exchange = sizeof(probe_exchange<T>(0)) == 1 };

  template <typename U>
  static char probe_weak(char (*)[sizeof(&U::compare_exchange_weak)]);
  template <typename U>
  static long probe_weak(...);
  enum result_weak { compare_exchange_weak = sizeof(probe_weak<T>(0)) == 1 };

  template <typename U>
  static char probe_strong(char (*)[sizeof(&U::compare_exchange_strong)]);
  template <typename U>
  static long probe_strong(...);
  enum result_strong { compare_exchange_strong = sizeof(probe_strong<T>(0)) == 1 };

  template <typename U>
  static char probe_lock_free(char (*)[sizeof(&U::is_lock_free)]);
  template <typename U>
  static long probe_lock_free(...);
  enum result_lock_free { is_lock_free = sizeof(probe_lock_free<T>(0)) == 1 };
};

} // namespace atomic_test_support

#endif // CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_TRAITS_HPP
