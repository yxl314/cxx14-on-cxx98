// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式（标准版本分支）· A3：析构族精确对拍。
//
// 契约：`docs/test-contract/type_traits.md` §7 #5（A3 标准模式差异）与
// `project-platform/type_traits_language.hpp` 的 `CXX14_TT_CXX11_EXPR_PROBE` 口径：
// 标准模式下 `is_destructible` / `is_nothrow_destructible` 用内建
// （Clang/MSVC）或 `decltype/noexcept(declval<T&>().~T())` 表达式探针（GCC 4.7+）
// **精确**：非平凡但 noexcept 的析构判真、私有/删除析构判假、数组按元素递归、
// void/函数判假、引用/标量判真。
//
// 能力分档：`CXX14_TEST_TT_A3_EXACT`（CMake configure 期 include 公开头探测后注入）
// 为 1 时要求与 std 逐值一致；为 0 的档位（理论上的无内建/无表达式探针编译器）
// 按契约 §7 #5 降级为近似，对应断言退化为恒过（不硬编码近似值）。测试源码不写
// #if 分支。C++98 档（`CXX14_TT_CXX11 == 0`）的近似语义由
// `tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 锁定，本目录不注册 C++98 构建。
//
// 编译标准：-std=c++14（见 tests/cxx14/README.md）。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support/cxx14_std14_checks.hpp"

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

} // namespace

// ── 两档一致的基本不变量（C++98 近似也承诺：void/函数假、引用/标量真）──
CXX14_STD14_VALUE_EQ(is_destructible, void);
CXX14_STD14_VALUE_EQ(is_destructible, int());
CXX14_STD14_VALUE_EQ(is_destructible, int&);
CXX14_STD14_VALUE_EQ(is_destructible, int);

// ── 非平凡析构 / noexcept(false) 析构 ──
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible,
                        a3_plain_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        a3_plain_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible,
                        a3_noexcept_false_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        a3_noexcept_false_dtor);

// ── 私有/删除析构、抽象类析构 ──
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible,
                        a3_private_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        a3_private_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible,
                        a3_deleted_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        a3_deleted_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible,
                        a3_abstract_dtor);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        a3_abstract_dtor);

// ── 数组按元素递归（已知界）与未知界数组、指针、cv 限定 ──
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible,
                        a3_array_element[2]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        a3_array_element[2]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible,
                        a3_noexcept_array_element[3]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        a3_noexcept_array_element[3]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible, int[3]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        int[3]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible, int[]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        int[]);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible, int (*)());
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible, const int);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_nothrow_destructible,
                        volatile int);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A3_EXACT, is_destructible, int&&);

TEST(TypeTraitsCxx14A3, NonTrivialNoexceptDestructible) {
  // 假阴性面：C++98 近似会把「非平凡但 noexcept」的公共析构误判 false。
  EXPECT_TRUE((CXX14_TEST_TT_A3_EXACT == 0
               || cxx14::is_destructible<a3_plain_dtor>::value));
  EXPECT_TRUE((CXX14_TEST_TT_A3_EXACT == 0
               || cxx14::is_nothrow_destructible<a3_plain_dtor>::value));
}

TEST(TypeTraitsCxx14A3, ThrowingDestructorIsNotNothrow) {
  EXPECT_TRUE((CXX14_TEST_TT_A3_EXACT == 0
               || cxx14::is_destructible<a3_noexcept_false_dtor>::value));
  EXPECT_FALSE((CXX14_TEST_TT_A3_EXACT == 1
                && cxx14::is_nothrow_destructible<
                       a3_noexcept_false_dtor>::value));
}

TEST(TypeTraitsCxx14A3, InaccessibleDestructorIsNotDestructible) {
  EXPECT_FALSE((CXX14_TEST_TT_A3_EXACT == 1
                && cxx14::is_destructible<a3_private_dtor>::value));
  EXPECT_FALSE((CXX14_TEST_TT_A3_EXACT == 1
                && cxx14::is_destructible<a3_deleted_dtor>::value));
}

TEST(TypeTraitsCxx14A3, ArrayAndReferenceRecursion) {
  EXPECT_TRUE((CXX14_TEST_TT_A3_EXACT == 0
               || (cxx14::is_nothrow_destructible<
                       a3_noexcept_array_element[3]>::value
                   == cxx14::is_nothrow_destructible<
                       a3_noexcept_array_element>::value)));
  EXPECT_TRUE((cxx14::is_destructible<int&>::value));
  EXPECT_FALSE((cxx14::is_destructible<int[]>::value));
}
