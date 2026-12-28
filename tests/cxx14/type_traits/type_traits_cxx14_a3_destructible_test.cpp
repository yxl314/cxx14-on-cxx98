// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support_strict_checks.hpp"

namespace
{

struct a3_plain_dtor
{
  ~a3_plain_dtor() {}
};

struct a3_noexcept_false_dtor
{
  ~a3_noexcept_false_dtor() noexcept(false) {}
};

class a3_private_dtor
{
private:
  ~a3_private_dtor() {}
};

struct a3_deleted_dtor
{
  ~a3_deleted_dtor() = delete;
};

struct a3_abstract_dtor
{
  virtual ~a3_abstract_dtor() = 0;
};

struct a3_array_element
{
  ~a3_array_element() {}
};

struct a3_noexcept_array_element
{
  ~a3_noexcept_array_element() noexcept {}
};

}

STRICT_VALUE_EQ(is_destructible, void);
STRICT_VALUE_EQ(is_destructible, int());
STRICT_VALUE_EQ(is_destructible, int&);
STRICT_VALUE_EQ(is_destructible, int);

STRICT_VALUE_EQ(is_destructible,
                        a3_plain_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        a3_plain_dtor);
STRICT_VALUE_EQ(is_destructible,
                        a3_noexcept_false_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        a3_noexcept_false_dtor);

STRICT_VALUE_EQ(is_destructible,
                        a3_private_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        a3_private_dtor);
STRICT_VALUE_EQ(is_destructible,
                        a3_deleted_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        a3_deleted_dtor);
STRICT_VALUE_EQ(is_destructible,
                        a3_abstract_dtor);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        a3_abstract_dtor);

STRICT_VALUE_EQ(is_destructible,
                        a3_array_element[2]);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        a3_array_element[2]);
STRICT_VALUE_EQ(is_destructible,
                        a3_noexcept_array_element[3]);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        a3_noexcept_array_element[3]);
STRICT_VALUE_EQ(is_destructible, int[3]);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        int[3]);
STRICT_VALUE_EQ(is_destructible, int[]);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        int[]);
STRICT_VALUE_EQ(is_destructible, int (*)());
STRICT_VALUE_EQ(is_destructible, const int);
STRICT_VALUE_EQ(is_nothrow_destructible,
                        volatile int);
STRICT_VALUE_EQ(is_destructible, int&&);

TEST(TypeTraitsCxx14A3, NonTrivialNoexceptDestructible)
{
  EXPECT_TRUE(cxx14::is_destructible<a3_plain_dtor>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<a3_plain_dtor>::value);
}

TEST(TypeTraitsCxx14A3, ThrowingDestructorIsNotNothrow)
{
  EXPECT_TRUE(cxx14::is_destructible<a3_noexcept_false_dtor>::value);
  EXPECT_FALSE(cxx14::is_nothrow_destructible<a3_noexcept_false_dtor>::value);
}

TEST(TypeTraitsCxx14A3, InaccessibleDestructorIsNotDestructible)
{
  EXPECT_FALSE(cxx14::is_destructible<a3_private_dtor>::value);
  EXPECT_FALSE(cxx14::is_destructible<a3_deleted_dtor>::value);
}

TEST(TypeTraitsCxx14A3, ArrayAndReferenceRecursion)
{
  EXPECT_TRUE(cxx14::is_nothrow_destructible<a3_noexcept_array_element[3]>::value
              == cxx14::is_nothrow_destructible<
                     a3_noexcept_array_element>::value);
  EXPECT_TRUE(cxx14::is_destructible<int&>::value);
  EXPECT_FALSE(cxx14::is_destructible<int[]>::value);
}
