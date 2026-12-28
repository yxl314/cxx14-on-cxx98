// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_TRAITS_HPP
#define CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_TRAITS_HPP

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace atomic_test_support
{

template <typename T>
T& probe_declval();

template <typename T>
struct has_fetch_add
{
  template <typename U>
  static char probe(char (*)[sizeof((probe_declval<U>().fetch_add(0), 0))]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_sub
{
  template <typename U>
  static char probe(char (*)[sizeof((probe_declval<U>().fetch_sub(0), 0))]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_and
{
  template <typename U>
  static char probe(char (*)[sizeof((probe_declval<U>().fetch_and(0), 0))]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_or
{
  template <typename U>
  static char probe(char (*)[sizeof((probe_declval<U>().fetch_or(0), 0))]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_fetch_xor
{
  template <typename U>
  static char probe(char (*)[sizeof((probe_declval<U>().fetch_xor(0), 0))]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_plus_assign
{
  template <typename U>
  static char probe(char (*)[sizeof((probe_declval<U>() += 1, 0))]);
  template <typename U>
  static long probe(...);
  enum result { value = sizeof(probe<T>(0)) == 1 };
};

template <typename T>
struct has_standard_members
{
  template <typename U>
  static char probe_store(char (*)[sizeof((probe_declval<U>().store(
      probe_declval<typename U::value_type>()), 0))]);
  template <typename U>
  static long probe_store(...);
  enum result_store { store = sizeof(probe_store<T>(0)) == 1 };

  template <typename U>
  static char probe_load(char (*)[sizeof((probe_declval<U>().load(), 0))]);
  template <typename U>
  static long probe_load(...);
  enum result_load { load = sizeof(probe_load<T>(0)) == 1 };

  template <typename U>
  static char probe_exchange(char (*)[sizeof((probe_declval<U>().exchange(
      probe_declval<typename U::value_type>()), 0))]);
  template <typename U>
  static long probe_exchange(...);
  enum result_exchange { exchange = sizeof(probe_exchange<T>(0)) == 1 };

  template <typename U>
  static char probe_weak(char (*)[sizeof((
      probe_declval<U>().compare_exchange_weak(
          probe_declval<typename U::value_type>(),
          probe_declval<typename U::value_type>()), 0))]);
  template <typename U>
  static long probe_weak(...);
  enum result_weak { compare_exchange_weak = sizeof(probe_weak<T>(0)) == 1 };

  template <typename U>
  static char probe_strong(char (*)[sizeof((
      probe_declval<U>().compare_exchange_strong(
          probe_declval<typename U::value_type>(),
          probe_declval<typename U::value_type>()), 0))]);
  template <typename U>
  static long probe_strong(...);
  enum result_strong { compare_exchange_strong = sizeof(probe_strong<T>(0)) == 1 };

  template <typename U>
  static char probe_lock_free(char (*)[sizeof((
      probe_declval<U>().is_lock_free(), 0))]);
  template <typename U>
  static long probe_lock_free(...);
  enum result_lock_free { is_lock_free = sizeof(probe_lock_free<T>(0)) == 1 };
};

}

#endif
