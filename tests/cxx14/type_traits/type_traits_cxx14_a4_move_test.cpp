// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式 · A4：move 族严格 std 对拍。
//
// 契约：`docs/test-contract/type_traits.md` §7 #14（A4 标准模式差异）：
// C++11/14 标准模式按 std 定义 `is_constructible<T, T&&>` / `is_assignable<T&, T&&>`
// 等展开 `is_move_*` / `is_nothrow_move_*`：move-only 类型判真、noexcept move
// 判真、throw move 的 nothrow 族判假，与 std 逐值一致；C++98 档保持「移动即拷贝」。
// 本文件无条件与 std 严格对拍，不设能力分档；C++98 档「移动即拷贝」的近似语义
// 由 `tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 锁定，本目录不注册
// C++98 构建。
//
// 编译标准：-std=c++14（见 tests/cxx14/README.md）。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support_strict_checks.hpp"

namespace
{

struct a4_move_only
{
  a4_move_only() {}
  a4_move_only(a4_move_only&&) {}
  a4_move_only& operator=(a4_move_only&&) { return *this; }
  a4_move_only(const a4_move_only&) = delete;
  a4_move_only& operator=(const a4_move_only&) = delete;
};

struct a4_noexcept_move_only
{
  a4_noexcept_move_only() {}
  a4_noexcept_move_only(a4_noexcept_move_only&&) noexcept {}
  a4_noexcept_move_only& operator=(a4_noexcept_move_only&&) noexcept
  {
    return *this;
  }
  a4_noexcept_move_only(const a4_noexcept_move_only&) = delete;
  a4_noexcept_move_only& operator=(const a4_noexcept_move_only&) = delete;
};

struct a4_throw_move_only
{
  a4_throw_move_only() {}
  a4_throw_move_only(a4_throw_move_only&&) noexcept(false) {}
  a4_throw_move_only& operator=(a4_throw_move_only&&) noexcept(false)
  {
    return *this;
  }
  a4_throw_move_only(const a4_throw_move_only&) = delete;
  a4_throw_move_only& operator=(const a4_throw_move_only&) = delete;
};

struct a4_copy_only
{
  a4_copy_only() {}
  a4_copy_only(const a4_copy_only&) {}
  a4_copy_only& operator=(const a4_copy_only&) { return *this; }
};

struct a4_noexcept_copy
{
  a4_noexcept_copy() {}
  a4_noexcept_copy(const a4_noexcept_copy&) noexcept {}
  a4_noexcept_copy& operator=(const a4_noexcept_copy&) noexcept
  {
    return *this;
  }
};

} // namespace

// ── 定义等价（两档都成立）：move 族必须按 std 定义展开，不允许各自独立实现 ──
static_assert(
    ::cxx14::is_move_constructible<a4_move_only>::value
        == ::cxx14::is_constructible<a4_move_only, a4_move_only&&>::value,
    "is_move_constructible 必须按 is_constructible<T, T&&> 定义");
static_assert(
    ::cxx14::is_move_constructible<a4_noexcept_move_only>::value
        == ::cxx14::is_constructible<a4_noexcept_move_only,
                                     a4_noexcept_move_only&&>::value,
    "is_move_constructible 定义等价（noexcept move）");
static_assert(
    ::cxx14::is_move_assignable<a4_move_only>::value
        == ::cxx14::is_assignable<a4_move_only&, a4_move_only&&>::value,
    "is_move_assignable 必须按 is_assignable<T&, T&&> 定义");
static_assert(
    ::cxx14::is_nothrow_move_constructible<a4_noexcept_move_only>::value
        == ::cxx14::is_nothrow_constructible<a4_noexcept_move_only,
                                             a4_noexcept_move_only&&>::value,
    "is_nothrow_move_constructible 定义等价");
static_assert(
    ::cxx14::is_nothrow_move_assignable<a4_noexcept_move_only>::value
        == ::cxx14::is_nothrow_assignable<a4_noexcept_move_only&,
                                          a4_noexcept_move_only&&>::value,
    "is_nothrow_move_assignable 定义等价");

// ── A4 move 构造/赋值：与 std 精确对拍（需 __is_constructible/__is_assignable）──
STRICT_VALUE_EQ(is_move_constructible,
                        a4_move_only);
STRICT_VALUE_EQ(is_move_constructible,
                        a4_noexcept_move_only);
STRICT_VALUE_EQ(is_move_constructible,
                        a4_throw_move_only);
STRICT_VALUE_EQ(is_move_constructible,
                        a4_copy_only);
STRICT_VALUE_EQ(is_move_assignable,
                        a4_move_only);
STRICT_VALUE_EQ(is_move_assignable,
                        a4_noexcept_move_only);
STRICT_VALUE_EQ(is_move_assignable,
                        a4_copy_only);
STRICT_VALUE_EQ(is_move_constructible,
                        int);

// 引用类型的 copy 族引用折叠（ARM64/macOS 深度测试发现）：
// `copy_arg<T>`/`lref_arg<T>` 对 T=U&& 必须折叠为 U&，否则
// is_copy_constructible<int&&> 误判真、is_copy_assignable<int&&> 误判假。
STRICT_VALUE_EQ(is_copy_constructible,
                        int&&);
STRICT_VALUE_EQ(is_copy_constructible,
                        const int&);
STRICT_VALUE_EQ(is_copy_constructible,
                        int&);
STRICT_VALUE_EQ(is_copy_constructible,
                        const int&&);
STRICT_VALUE_EQ(is_copy_constructible,
                        volatile int&);
STRICT_VALUE_EQ(is_copy_assignable,
                        int&&);
STRICT_VALUE_EQ(is_copy_assignable,
                        const int&);
STRICT_VALUE_EQ(is_copy_assignable,
                        int&);
STRICT_VALUE_EQ(is_copy_assignable,
                        const int&&);
STRICT_VALUE_EQ(is_copy_assignable,
                        volatile int&);
STRICT_VALUE_EQ(is_assignable,
                        a4_move_only&, a4_move_only&&);

// ── A4 nothrow move 族：与 std 精确对拍（需 __is_nothrow_* 内建）──
STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_noexcept_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_throw_move_only);
STRICT_VALUE_EQ(is_nothrow_move_assignable, a4_noexcept_move_only);
STRICT_VALUE_EQ(is_nothrow_move_assignable, a4_throw_move_only);
STRICT_VALUE_EQ(is_nothrow_move_constructible, a4_noexcept_copy);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a4_noexcept_move_only, a4_noexcept_move_only&&);
STRICT_VALUE_EQ(is_nothrow_assignable,
                        a4_noexcept_move_only&, a4_noexcept_move_only&&);
STRICT_VALUE_EQ(is_nothrow_constructible,
                        a4_throw_move_only, a4_throw_move_only&&);

TEST(TypeTraitsCxx14A4, MoveOnlyTypesAreMovable)
{
  EXPECT_TRUE(cxx14::is_move_constructible<a4_move_only>::value);
  EXPECT_TRUE(cxx14::is_move_assignable<a4_move_only>::value);
  EXPECT_TRUE((cxx14::is_constructible<a4_move_only, a4_move_only&&>::value));
}

TEST(TypeTraitsCxx14A4, NoexceptMoveFamily)
{
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<
              a4_noexcept_move_only>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_assignable<a4_noexcept_move_only>::value);
  EXPECT_FALSE(cxx14::is_nothrow_move_constructible<a4_throw_move_only>::value);
  EXPECT_FALSE(cxx14::is_nothrow_move_assignable<a4_throw_move_only>::value);
}

TEST(TypeTraitsCxx14A4, CopyOnlyTypesRemainMovableViaCopy)
{
  // copy-only 类型的 rvalue 可经 copy 构造/赋值 → std 的 move 族判真。
  EXPECT_TRUE(cxx14::is_move_constructible<a4_copy_only>::value);
  EXPECT_TRUE(cxx14::is_move_assignable<a4_copy_only>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<a4_noexcept_copy>::value);
}
