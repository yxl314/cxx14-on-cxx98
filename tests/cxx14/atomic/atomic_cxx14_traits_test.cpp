// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <type_traits>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::atomic<int> cxx_int;
typedef cxx14::atomic<bool> cxx_bool;
typedef cxx14::atomic<int *> cxx_ptr;
typedef cxx14::atomic_flag cxx_flag;
typedef std::atomic<int> std_int;
typedef std::atomic<bool> std_bool;
typedef std::atomic<int *> std_ptr;
typedef std::atomic_flag std_flag;
typedef cxx14::CXX14_ATOMIC_BASE<int> cxx_base_int;
typedef cxx14::CXX14_ATOMIC_BASE<int *> cxx_base_ptr;

}

TEST(AtomicCxx14Traits, NothrowTraitsMatchStd)
{
  static_assert(std::is_nothrow_default_constructible<std_int>::value ==
                std::is_nothrow_default_constructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_default_constructible<std_bool>::value ==
                std::is_nothrow_default_constructible<cxx_bool>::value, "std");
  static_assert(std::is_nothrow_default_constructible<std_ptr>::value ==
                std::is_nothrow_default_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_nothrow_default_constructible<std_flag>::value ==
                std::is_nothrow_default_constructible<cxx_flag>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int>::value ==
                std::is_nothrow_constructible<cxx_int>::value, "std");
  EXPECT_TRUE((std::is_nothrow_default_constructible<cxx_int>::value));
}

TEST(AtomicCxx14Traits, NothrowConstructibleAssignableAndDestructibleMatchStd)
{
  static_assert(std::is_nothrow_constructible<std_int, int>::value ==
                std::is_nothrow_constructible<cxx_int, int>::value, "std");
  static_assert(std::is_nothrow_constructible<std_bool, bool>::value ==
                std::is_nothrow_constructible<cxx_bool, bool>::value, "std");
  static_assert(std::is_nothrow_constructible<std_ptr, int *>::value ==
                std::is_nothrow_constructible<cxx_ptr, int *>::value, "std");

  static_assert(std::is_nothrow_constructible<std_int, const std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, const cxx_int &>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int, volatile std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, volatile cxx_int &>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int, const volatile std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, const volatile cxx_int &>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int, std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, cxx_int &>::value, "std");

  static_assert(std::is_nothrow_destructible<std_int>::value ==
                std::is_nothrow_destructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_destructible<std_bool>::value ==
                std::is_nothrow_destructible<cxx_bool>::value, "std");
  static_assert(std::is_nothrow_destructible<std_ptr>::value ==
                std::is_nothrow_destructible<cxx_ptr>::value, "std");
  static_assert(std::is_nothrow_destructible<std_flag>::value ==
                std::is_nothrow_destructible<cxx_flag>::value, "std");

  static_assert(std::is_nothrow_assignable<std_int &, int>::value ==
                std::is_nothrow_assignable<cxx_int &, int>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, int>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, int>::value, "std");
  static_assert(std::is_nothrow_assignable<std_bool &, bool>::value ==
                std::is_nothrow_assignable<cxx_bool &, bool>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_bool &, bool>::value ==
                std::is_nothrow_assignable<volatile cxx_bool &, bool>::value, "std");
  static_assert(std::is_nothrow_assignable<std_ptr &, int *>::value ==
                std::is_nothrow_assignable<cxx_ptr &, int *>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_ptr &, int *>::value ==
                std::is_nothrow_assignable<volatile cxx_ptr &, int *>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, volatile std_int &>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, volatile cxx_int &>::value, "std");

  static_assert(std::is_nothrow_assignable<std_int &, const std_int &>::value ==
                std::is_nothrow_assignable<cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, const std_int &>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, std_int &>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, cxx_int &>::value, "std");
  static_assert(std::is_nothrow_assignable<std_flag &, std_flag>::value ==
                std::is_nothrow_assignable<cxx_flag &, cxx_flag>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_flag &, std_flag>::value ==
                std::is_nothrow_assignable<volatile cxx_flag &, cxx_flag>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_flag &, int>::value ==
                std::is_nothrow_assignable<volatile cxx_flag &, int>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_int>::value ==
                std::is_nothrow_copy_constructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_move_constructible<std_int>::value ==
                std::is_nothrow_move_constructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_bool>::value ==
                std::is_nothrow_copy_constructible<cxx_bool>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_ptr>::value ==
                std::is_nothrow_copy_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_flag>::value ==
                std::is_nothrow_copy_constructible<cxx_flag>::value, "std");
  static_assert(std::is_nothrow_move_constructible<std_flag>::value ==
                std::is_nothrow_move_constructible<cxx_flag>::value, "std");
  static_assert(std::is_nothrow_constructible<std_flag, volatile std_flag &>::value ==
                std::is_nothrow_constructible<cxx_flag, volatile cxx_flag &>::value, "std");
  EXPECT_TRUE((std::is_nothrow_constructible<cxx_int, int>::value));
}

TEST(AtomicCxx14Traits, CopyMoveCvAndConversionTraitsMatchStd)
{
  static_assert(std::is_copy_constructible<std_int>::value ==
                std::is_copy_constructible<cxx_int>::value, "std");
  static_assert(std::is_copy_assignable<std_int>::value ==
                std::is_copy_assignable<cxx_int>::value, "std");
  static_assert(std::is_move_constructible<std_int>::value ==
                std::is_move_constructible<cxx_int>::value, "std");
  static_assert(std::is_move_assignable<std_int>::value ==
                std::is_move_assignable<cxx_int>::value, "std");
  static_assert(std::is_copy_constructible<std_bool>::value ==
                std::is_copy_constructible<cxx_bool>::value, "std");
  static_assert(std::is_copy_assignable<std_bool>::value ==
                std::is_copy_assignable<cxx_bool>::value, "std");
  static_assert(std::is_move_constructible<std_bool>::value ==
                std::is_move_constructible<cxx_bool>::value, "std");
  static_assert(std::is_move_assignable<std_bool>::value ==
                std::is_move_assignable<cxx_bool>::value, "std");
  static_assert(std::is_copy_constructible<std_ptr>::value ==
                std::is_copy_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_copy_assignable<std_ptr>::value ==
                std::is_copy_assignable<cxx_ptr>::value, "std");
  static_assert(std::is_move_constructible<std_ptr>::value ==
                std::is_move_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_move_assignable<std_ptr>::value ==
                std::is_move_assignable<cxx_ptr>::value, "std");
  static_assert(std::is_copy_constructible<std_flag>::value ==
                std::is_copy_constructible<cxx_flag>::value, "std");
  static_assert(std::is_copy_assignable<std_flag>::value ==
                std::is_copy_assignable<cxx_flag>::value, "std");
  static_assert(std::is_move_constructible<std_flag>::value ==
                std::is_move_constructible<cxx_flag>::value, "std");
  static_assert(std::is_move_assignable<std_flag>::value ==
                std::is_move_assignable<cxx_flag>::value, "std");

  static_assert(std::is_constructible<std_int, const std_int &>::value ==
                std::is_constructible<cxx_int, const cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_int, volatile std_int &>::value ==
                std::is_constructible<cxx_int, volatile cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_int, const volatile std_int &>::value ==
                std::is_constructible<cxx_int, const volatile cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_int, std_int &>::value ==
                std::is_constructible<cxx_int, cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_flag, const std_flag &>::value ==
                std::is_constructible<cxx_flag, const cxx_flag &>::value, "std");
  static_assert(std::is_constructible<std_flag, volatile std_flag &>::value ==
                std::is_constructible<cxx_flag, volatile cxx_flag &>::value, "std");
  static_assert(std::is_constructible<std_int, int>::value ==
                std::is_constructible<cxx_int, int>::value, "std");
  static_assert(std::is_constructible<std_int, double>::value ==
                std::is_constructible<cxx_int, double>::value, "std");
  static_assert(std::is_constructible<std_bool, int>::value ==
                std::is_constructible<cxx_bool, int>::value, "std");
  static_assert(std::is_constructible<std_ptr, int>::value ==
                std::is_constructible<cxx_ptr, int>::value, "std");
  static_assert(std::is_constructible<std_ptr, int *>::value ==
                std::is_constructible<cxx_ptr, int *>::value, "std");
  static_assert(std::is_constructible<std_int, void *>::value ==
                std::is_constructible<cxx_int, void *>::value, "std");

  static_assert(std::is_assignable<std_int &, const std_int &>::value ==
                std::is_assignable<cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, const std_int &>::value ==
                std::is_assignable<volatile cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, std_int &>::value ==
                std::is_assignable<volatile cxx_int &, cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, std_int>::value ==
                std::is_assignable<volatile cxx_int &, cxx_int>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, volatile std_int &>::value ==
                std::is_assignable<volatile cxx_int &, volatile cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, int>::value ==
                std::is_assignable<volatile cxx_int &, int>::value, "std");
  static_assert(std::is_assignable<const std_int &, int>::value ==
                std::is_assignable<const cxx_int &, int>::value, "std");
  static_assert(std::is_assignable<const volatile std_int &, std_int &>::value ==
                std::is_assignable<const volatile cxx_int &, cxx_int &>::value, "std");
  static_assert(std::is_assignable<std_int &, int>::value ==
                std::is_assignable<cxx_int &, int>::value, "std");
  static_assert(std::is_assignable<std_int &, std_int>::value ==
                std::is_assignable<cxx_int &, cxx_int>::value, "std");

  static_assert(std::is_convertible<int, std_int>::value ==
                std::is_convertible<int, cxx_int>::value, "std");
  static_assert(std::is_convertible<std_int, int &>::value ==
                std::is_convertible<cxx_int, int &>::value, "std");
  static_assert(std::is_convertible<std_int, const int &>::value ==
                std::is_convertible<cxx_int, const int &>::value, "std");
  static_assert(std::is_convertible<std_int, bool>::value ==
                std::is_convertible<cxx_int, bool>::value, "std");
  static_assert(std::is_convertible<std_bool, bool>::value ==
                std::is_convertible<cxx_bool, bool>::value, "std");
  static_assert(std::is_convertible<std_ptr, bool>::value ==
                std::is_convertible<cxx_ptr, bool>::value, "std");
  static_assert(std::is_convertible<std_int, void *>::value ==
                std::is_convertible<cxx_int, void *>::value, "std");
  static_assert(std::is_convertible<std_ptr, long>::value ==
                std::is_convertible<cxx_ptr, long>::value, "std");
  static_assert(std::is_convertible<std_flag, bool>::value ==
                std::is_convertible<cxx_flag, bool>::value, "std");
  static_assert(std::is_convertible<bool, std_flag>::value ==
                std::is_convertible<bool, cxx_flag>::value, "std");
  static_assert(std::is_convertible<int, std_flag>::value ==
                std::is_convertible<int, cxx_flag>::value, "std");
  static_assert(std::is_convertible<std_int &, std_int>::value ==
                std::is_convertible<cxx_int &, cxx_int>::value, "std");
  static_assert(std::is_convertible<const std_int &, std_int>::value ==
                std::is_convertible<const cxx_int &, cxx_int>::value, "std");

  static_assert(std::is_default_constructible<std_int>::value ==
                std::is_default_constructible<cxx_int>::value, "std");
  static_assert(std::is_destructible<std_int>::value ==
                std::is_destructible<cxx_int>::value, "std");
  static_assert(std::is_default_constructible<std_flag>::value ==
                std::is_default_constructible<cxx_flag>::value, "std");
  static_assert(std::is_destructible<std_flag>::value ==
                std::is_destructible<cxx_flag>::value, "std");

  static_assert(std::is_nothrow_default_constructible<cxx_int>::value, "cxx_int");
  static_assert(std::is_nothrow_default_constructible<cxx_bool>::value, "cxx_bool");
  static_assert(std::is_nothrow_default_constructible<cxx_ptr>::value, "cxx_ptr");
  static_assert(std::is_nothrow_default_constructible<cxx_flag>::value, "cxx_flag");
  static_assert(std::is_nothrow_constructible<cxx_int, int>::value, "cxx_int");
  static_assert(std::is_nothrow_constructible<cxx_bool, bool>::value, "cxx_bool");
  static_assert(std::is_nothrow_constructible<cxx_ptr, int *>::value, "cxx_ptr");
  static_assert(std::is_nothrow_assignable<cxx_int &, int>::value, "cxx_int");
  static_assert(std::is_nothrow_assignable<volatile cxx_int &, int>::value, "cxx_int");
  static_assert(!std::is_copy_constructible<cxx_int>::value, "cxx_int");
  static_assert(!std::is_copy_constructible<cxx_bool>::value, "cxx_bool");
  static_assert(!std::is_copy_constructible<cxx_ptr>::value, "cxx_ptr");
  static_assert(!std::is_copy_constructible<cxx_flag>::value, "cxx_flag");
  EXPECT_FALSE((std::is_copy_constructible<cxx_int>::value));
}

TEST(AtomicCxx14Traits, DocumentedBranchBoundaries)
{
  static_assert(!std::is_constructible<cxx_flag, bool>::value, "B2: no atomic_flag(bool)");
  static_assert(!std::is_constructible<cxx_flag, int>::value, "B2: no atomic_flag(int)");
  static_assert(!std::is_convertible<bool, cxx_flag>::value, "B2");
  static_assert(!std::is_convertible<int, cxx_flag>::value, "B2");
  static_assert(!std::is_assignable<cxx_flag &, cxx_flag>::value, "flag copy assign sealed");
  static_assert(!std::is_assignable<cxx_flag &, bool>::value, "no flag value assign");
  EXPECT_FALSE((std::is_constructible<cxx_flag, bool>::value));
}

TEST(AtomicCxx14Traits, CompatBaseContract)
{
  static_assert(std::is_nothrow_default_constructible<cxx_base_int>::value, "base int");
  static_assert(std::is_nothrow_constructible<cxx_base_int, int>::value, "base int");
  static_assert(std::is_nothrow_destructible<cxx_base_int>::value, "base int");
  static_assert(std::is_nothrow_assignable<cxx_base_int &, int>::value, "base int");
  static_assert(std::is_nothrow_assignable<volatile cxx_base_int &, int>::value, "base int");
  static_assert(std::is_nothrow_default_constructible<cxx_base_ptr>::value, "base ptr");
  static_assert(std::is_nothrow_constructible<cxx_base_ptr, int *>::value, "base ptr");
  static_assert(std::is_nothrow_destructible<cxx_base_ptr>::value, "base ptr");
  static_assert(std::is_nothrow_assignable<cxx_base_ptr &, int *>::value, "base ptr");
  static_assert(std::is_nothrow_assignable<volatile cxx_base_ptr &, int *>::value, "base ptr");
  EXPECT_TRUE((std::is_nothrow_default_constructible<cxx_base_int>::value));

  static_assert(!std::is_copy_constructible<cxx_base_int>::value, "base int");
  static_assert(!std::is_copy_assignable<cxx_base_int>::value, "base int");
  static_assert(!std::is_constructible<cxx_base_int, cxx_base_int &>::value, "base int");
  static_assert(!std::is_constructible<cxx_base_int, const cxx_base_int &>::value, "base int");
  static_assert(!std::is_assignable<cxx_base_int &, const cxx_base_int &>::value, "base int");
  static_assert(!std::is_assignable<cxx_base_int &, cxx_base_int &>::value, "base int");
  static_assert(!std::is_convertible<cxx_base_int &, cxx_base_int>::value, "base int");
  static_assert(!std::is_copy_constructible<cxx_base_ptr>::value, "base ptr");
  static_assert(!std::is_copy_assignable<cxx_base_ptr>::value, "base ptr");
  static_assert(!std::is_constructible<cxx_base_ptr, const cxx_base_ptr &>::value, "base ptr");

  static_assert(!std::is_assignable<volatile cxx_base_int &, const cxx_base_int &>::value, "base int");
  static_assert(!std::is_assignable<volatile cxx_base_int &, cxx_base_int &>::value, "base int");
  static_assert(std::is_assignable<volatile cxx_base_int &, volatile cxx_base_int &>::value, "base int");
  static_assert(std::is_assignable<volatile cxx_base_int &, int>::value, "base int");
  static_assert(std::is_assignable<cxx_base_int &, int>::value, "base int");
  static_assert(!std::is_assignable<const cxx_base_int &, int>::value, "base int");
  static_assert(!std::is_assignable<volatile cxx_base_ptr &, const cxx_base_ptr &>::value, "base ptr");
  static_assert(!std::is_assignable<volatile cxx_base_ptr &, cxx_base_ptr &>::value, "base ptr");
  static_assert(std::is_assignable<volatile cxx_base_ptr &, volatile cxx_base_ptr &>::value, "base ptr");
}
