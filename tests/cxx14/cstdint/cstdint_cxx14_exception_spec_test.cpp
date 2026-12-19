// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · C++14 标准模式异常规范对拍（1.1.5 noexcept/throw 审计）。
//
// 1.1.5 主题：noexcept/throw/异常规范。cstdint 的公开面只有 28 个定宽类型别名
// 与 55 个 limits/常量构造宏（无类、无函数、无成员、无模板），不存在可写
// throw()/noexcept 的声明；本 TU 在 C++14 标准模式下逐项锁定：
//   * 28 个别名与 std 同型（std::is_same），标量值初始化/拷贝/转换/赋值均
//     noexcept；
//   * 自立 trait（cxx14::is_nothrow_*）与 std（std::is_nothrow_*）对 28 别名
//     逐值一致且为 true（默认/拷贝/移动构造、拷贝/移动赋值、析构、int 构造/
//     赋值）；
//   * 55 个宏的展开都只是标量常量表达式（noexcept 恒 true），且可参与算术/
//     转换表达式（noexcept 仍为 true）；
//   * noexcept(expr) 在 cxx14 别名与 std 别名上逐项一致。
// 分类行来源：docs/API分析/api-surface/classification/cstdint.csv（本模块为
// N/A 面：无异常规范声明对象）；C++98 侧由 tests/unit/cxx14/cstdint_* 锁定。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经
// 公开聚合头；无平台/编译器分支。

#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

// ---------------------------------------------------------------------------
// 28 个类型别名：与 std 同型 + noexcept(expr)/is_nothrow_* 对拍
// ---------------------------------------------------------------------------



static_assert(::std::is_same<::cxx14::int8_t, ::std::int8_t>::value,
              "cxx14::int8_t 与 std::int8_t 不同型");
static_assert(noexcept(::cxx14::int8_t()) == noexcept(::std::int8_t()),
              "cxx14::int8_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int8_t(::std::declval<const ::cxx14::int8_t&>()))
        == noexcept(::std::int8_t(::std::declval<const ::std::int8_t&>())),
    "cxx14::int8_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int8_t>(
        ::std::declval<const ::cxx14::int8_t&>()))
        == noexcept(static_cast<::std::int8_t>(
            ::std::declval<const ::std::int8_t&>())),
    "cxx14::int8_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int8_t&, const ::cxx14::int8_t&>::value
        == ::std::is_nothrow_assignable<::std::int8_t&, const ::std::int8_t&>::value,
    "cxx14::int8_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int8_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int8_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int8_t>::value
               == ::std::is_nothrow_default_constructible<::std::int8_t>::value,
    "is_nothrow_default_constructible<int8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int8_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int8_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int8_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int8_t>::value,
    "is_nothrow_copy_constructible<int8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int8_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int8_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int8_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int8_t>::value,
    "is_nothrow_copy_assignable<int8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int8_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int8_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int8_t>::value
               == ::std::is_nothrow_move_constructible<::std::int8_t>::value,
    "is_nothrow_move_constructible<int8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int8_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int8_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int8_t>::value
               == ::std::is_nothrow_move_assignable<::std::int8_t>::value,
    "is_nothrow_move_assignable<int8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int8_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int8_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int8_t>::value
               == ::std::is_nothrow_destructible<::std::int8_t>::value,
    "is_nothrow_destructible<int8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int8_t, int>::value
        && ::std::is_nothrow_constructible<::std::int8_t, int>::value,
    "is_nothrow_constructible<int8_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int8_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int8_t&, int>::value,
    "is_nothrow_assignable<int8_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int16_t, ::std::int16_t>::value,
              "cxx14::int16_t 与 std::int16_t 不同型");
static_assert(noexcept(::cxx14::int16_t()) == noexcept(::std::int16_t()),
              "cxx14::int16_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int16_t(::std::declval<const ::cxx14::int16_t&>()))
        == noexcept(::std::int16_t(::std::declval<const ::std::int16_t&>())),
    "cxx14::int16_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int16_t>(
        ::std::declval<const ::cxx14::int16_t&>()))
        == noexcept(static_cast<::std::int16_t>(
            ::std::declval<const ::std::int16_t&>())),
    "cxx14::int16_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int16_t&, const ::cxx14::int16_t&>::value
        == ::std::is_nothrow_assignable<::std::int16_t&, const ::std::int16_t&>::value,
    "cxx14::int16_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int16_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int16_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int16_t>::value
               == ::std::is_nothrow_default_constructible<::std::int16_t>::value,
    "is_nothrow_default_constructible<int16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int16_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int16_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int16_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int16_t>::value,
    "is_nothrow_copy_constructible<int16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int16_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int16_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int16_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int16_t>::value,
    "is_nothrow_copy_assignable<int16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int16_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int16_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int16_t>::value
               == ::std::is_nothrow_move_constructible<::std::int16_t>::value,
    "is_nothrow_move_constructible<int16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int16_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int16_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int16_t>::value
               == ::std::is_nothrow_move_assignable<::std::int16_t>::value,
    "is_nothrow_move_assignable<int16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int16_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int16_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int16_t>::value
               == ::std::is_nothrow_destructible<::std::int16_t>::value,
    "is_nothrow_destructible<int16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int16_t, int>::value
        && ::std::is_nothrow_constructible<::std::int16_t, int>::value,
    "is_nothrow_constructible<int16_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int16_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int16_t&, int>::value,
    "is_nothrow_assignable<int16_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int32_t, ::std::int32_t>::value,
              "cxx14::int32_t 与 std::int32_t 不同型");
static_assert(noexcept(::cxx14::int32_t()) == noexcept(::std::int32_t()),
              "cxx14::int32_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int32_t(::std::declval<const ::cxx14::int32_t&>()))
        == noexcept(::std::int32_t(::std::declval<const ::std::int32_t&>())),
    "cxx14::int32_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int32_t>(
        ::std::declval<const ::cxx14::int32_t&>()))
        == noexcept(static_cast<::std::int32_t>(
            ::std::declval<const ::std::int32_t&>())),
    "cxx14::int32_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int32_t&, const ::cxx14::int32_t&>::value
        == ::std::is_nothrow_assignable<::std::int32_t&, const ::std::int32_t&>::value,
    "cxx14::int32_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int32_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int32_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int32_t>::value
               == ::std::is_nothrow_default_constructible<::std::int32_t>::value,
    "is_nothrow_default_constructible<int32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int32_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int32_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int32_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int32_t>::value,
    "is_nothrow_copy_constructible<int32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int32_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int32_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int32_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int32_t>::value,
    "is_nothrow_copy_assignable<int32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int32_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int32_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int32_t>::value
               == ::std::is_nothrow_move_constructible<::std::int32_t>::value,
    "is_nothrow_move_constructible<int32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int32_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int32_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int32_t>::value
               == ::std::is_nothrow_move_assignable<::std::int32_t>::value,
    "is_nothrow_move_assignable<int32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int32_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int32_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int32_t>::value
               == ::std::is_nothrow_destructible<::std::int32_t>::value,
    "is_nothrow_destructible<int32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int32_t, int>::value
        && ::std::is_nothrow_constructible<::std::int32_t, int>::value,
    "is_nothrow_constructible<int32_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int32_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int32_t&, int>::value,
    "is_nothrow_assignable<int32_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int64_t, ::std::int64_t>::value,
              "cxx14::int64_t 与 std::int64_t 不同型");
static_assert(noexcept(::cxx14::int64_t()) == noexcept(::std::int64_t()),
              "cxx14::int64_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int64_t(::std::declval<const ::cxx14::int64_t&>()))
        == noexcept(::std::int64_t(::std::declval<const ::std::int64_t&>())),
    "cxx14::int64_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int64_t>(
        ::std::declval<const ::cxx14::int64_t&>()))
        == noexcept(static_cast<::std::int64_t>(
            ::std::declval<const ::std::int64_t&>())),
    "cxx14::int64_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int64_t&, const ::cxx14::int64_t&>::value
        == ::std::is_nothrow_assignable<::std::int64_t&, const ::std::int64_t&>::value,
    "cxx14::int64_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int64_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int64_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int64_t>::value
               == ::std::is_nothrow_default_constructible<::std::int64_t>::value,
    "is_nothrow_default_constructible<int64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int64_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int64_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int64_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int64_t>::value,
    "is_nothrow_copy_constructible<int64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int64_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int64_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int64_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int64_t>::value,
    "is_nothrow_copy_assignable<int64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int64_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int64_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int64_t>::value
               == ::std::is_nothrow_move_constructible<::std::int64_t>::value,
    "is_nothrow_move_constructible<int64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int64_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int64_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int64_t>::value
               == ::std::is_nothrow_move_assignable<::std::int64_t>::value,
    "is_nothrow_move_assignable<int64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int64_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int64_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int64_t>::value
               == ::std::is_nothrow_destructible<::std::int64_t>::value,
    "is_nothrow_destructible<int64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int64_t, int>::value
        && ::std::is_nothrow_constructible<::std::int64_t, int>::value,
    "is_nothrow_constructible<int64_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int64_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int64_t&, int>::value,
    "is_nothrow_assignable<int64_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint8_t, ::std::uint8_t>::value,
              "cxx14::uint8_t 与 std::uint8_t 不同型");
static_assert(noexcept(::cxx14::uint8_t()) == noexcept(::std::uint8_t()),
              "cxx14::uint8_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint8_t(::std::declval<const ::cxx14::uint8_t&>()))
        == noexcept(::std::uint8_t(::std::declval<const ::std::uint8_t&>())),
    "cxx14::uint8_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint8_t>(
        ::std::declval<const ::cxx14::uint8_t&>()))
        == noexcept(static_cast<::std::uint8_t>(
            ::std::declval<const ::std::uint8_t&>())),
    "cxx14::uint8_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint8_t&, const ::cxx14::uint8_t&>::value
        == ::std::is_nothrow_assignable<::std::uint8_t&, const ::std::uint8_t&>::value,
    "cxx14::uint8_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint8_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint8_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint8_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint8_t>::value,
    "is_nothrow_default_constructible<uint8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint8_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint8_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint8_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint8_t>::value,
    "is_nothrow_copy_constructible<uint8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint8_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint8_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint8_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint8_t>::value,
    "is_nothrow_copy_assignable<uint8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint8_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint8_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint8_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint8_t>::value,
    "is_nothrow_move_constructible<uint8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint8_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint8_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint8_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint8_t>::value,
    "is_nothrow_move_assignable<uint8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint8_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint8_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint8_t>::value
               == ::std::is_nothrow_destructible<::std::uint8_t>::value,
    "is_nothrow_destructible<uint8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint8_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint8_t, int>::value,
    "is_nothrow_constructible<uint8_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint8_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint8_t&, int>::value,
    "is_nothrow_assignable<uint8_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint16_t, ::std::uint16_t>::value,
              "cxx14::uint16_t 与 std::uint16_t 不同型");
static_assert(noexcept(::cxx14::uint16_t()) == noexcept(::std::uint16_t()),
              "cxx14::uint16_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint16_t(::std::declval<const ::cxx14::uint16_t&>()))
        == noexcept(::std::uint16_t(::std::declval<const ::std::uint16_t&>())),
    "cxx14::uint16_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint16_t>(
        ::std::declval<const ::cxx14::uint16_t&>()))
        == noexcept(static_cast<::std::uint16_t>(
            ::std::declval<const ::std::uint16_t&>())),
    "cxx14::uint16_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint16_t&, const ::cxx14::uint16_t&>::value
        == ::std::is_nothrow_assignable<::std::uint16_t&, const ::std::uint16_t&>::value,
    "cxx14::uint16_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint16_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint16_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint16_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint16_t>::value,
    "is_nothrow_default_constructible<uint16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint16_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint16_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint16_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint16_t>::value,
    "is_nothrow_copy_constructible<uint16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint16_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint16_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint16_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint16_t>::value,
    "is_nothrow_copy_assignable<uint16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint16_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint16_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint16_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint16_t>::value,
    "is_nothrow_move_constructible<uint16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint16_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint16_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint16_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint16_t>::value,
    "is_nothrow_move_assignable<uint16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint16_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint16_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint16_t>::value
               == ::std::is_nothrow_destructible<::std::uint16_t>::value,
    "is_nothrow_destructible<uint16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint16_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint16_t, int>::value,
    "is_nothrow_constructible<uint16_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint16_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint16_t&, int>::value,
    "is_nothrow_assignable<uint16_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint32_t, ::std::uint32_t>::value,
              "cxx14::uint32_t 与 std::uint32_t 不同型");
static_assert(noexcept(::cxx14::uint32_t()) == noexcept(::std::uint32_t()),
              "cxx14::uint32_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint32_t(::std::declval<const ::cxx14::uint32_t&>()))
        == noexcept(::std::uint32_t(::std::declval<const ::std::uint32_t&>())),
    "cxx14::uint32_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint32_t>(
        ::std::declval<const ::cxx14::uint32_t&>()))
        == noexcept(static_cast<::std::uint32_t>(
            ::std::declval<const ::std::uint32_t&>())),
    "cxx14::uint32_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint32_t&, const ::cxx14::uint32_t&>::value
        == ::std::is_nothrow_assignable<::std::uint32_t&, const ::std::uint32_t&>::value,
    "cxx14::uint32_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint32_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint32_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint32_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint32_t>::value,
    "is_nothrow_default_constructible<uint32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint32_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint32_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint32_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint32_t>::value,
    "is_nothrow_copy_constructible<uint32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint32_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint32_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint32_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint32_t>::value,
    "is_nothrow_copy_assignable<uint32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint32_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint32_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint32_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint32_t>::value,
    "is_nothrow_move_constructible<uint32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint32_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint32_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint32_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint32_t>::value,
    "is_nothrow_move_assignable<uint32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint32_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint32_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint32_t>::value
               == ::std::is_nothrow_destructible<::std::uint32_t>::value,
    "is_nothrow_destructible<uint32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint32_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint32_t, int>::value,
    "is_nothrow_constructible<uint32_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint32_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint32_t&, int>::value,
    "is_nothrow_assignable<uint32_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint64_t, ::std::uint64_t>::value,
              "cxx14::uint64_t 与 std::uint64_t 不同型");
static_assert(noexcept(::cxx14::uint64_t()) == noexcept(::std::uint64_t()),
              "cxx14::uint64_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint64_t(::std::declval<const ::cxx14::uint64_t&>()))
        == noexcept(::std::uint64_t(::std::declval<const ::std::uint64_t&>())),
    "cxx14::uint64_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint64_t>(
        ::std::declval<const ::cxx14::uint64_t&>()))
        == noexcept(static_cast<::std::uint64_t>(
            ::std::declval<const ::std::uint64_t&>())),
    "cxx14::uint64_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint64_t&, const ::cxx14::uint64_t&>::value
        == ::std::is_nothrow_assignable<::std::uint64_t&, const ::std::uint64_t&>::value,
    "cxx14::uint64_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint64_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint64_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint64_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint64_t>::value,
    "is_nothrow_default_constructible<uint64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint64_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint64_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint64_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint64_t>::value,
    "is_nothrow_copy_constructible<uint64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint64_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint64_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint64_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint64_t>::value,
    "is_nothrow_copy_assignable<uint64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint64_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint64_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint64_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint64_t>::value,
    "is_nothrow_move_constructible<uint64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint64_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint64_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint64_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint64_t>::value,
    "is_nothrow_move_assignable<uint64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint64_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint64_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint64_t>::value
               == ::std::is_nothrow_destructible<::std::uint64_t>::value,
    "is_nothrow_destructible<uint64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint64_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint64_t, int>::value,
    "is_nothrow_constructible<uint64_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint64_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint64_t&, int>::value,
    "is_nothrow_assignable<uint64_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_least8_t, ::std::int_least8_t>::value,
              "cxx14::int_least8_t 与 std::int_least8_t 不同型");
static_assert(noexcept(::cxx14::int_least8_t()) == noexcept(::std::int_least8_t()),
              "cxx14::int_least8_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_least8_t(::std::declval<const ::cxx14::int_least8_t&>()))
        == noexcept(::std::int_least8_t(::std::declval<const ::std::int_least8_t&>())),
    "cxx14::int_least8_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_least8_t>(
        ::std::declval<const ::cxx14::int_least8_t&>()))
        == noexcept(static_cast<::std::int_least8_t>(
            ::std::declval<const ::std::int_least8_t&>())),
    "cxx14::int_least8_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least8_t&, const ::cxx14::int_least8_t&>::value
        == ::std::is_nothrow_assignable<::std::int_least8_t&, const ::std::int_least8_t&>::value,
    "cxx14::int_least8_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_least8_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_least8_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_least8_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_least8_t>::value,
    "is_nothrow_default_constructible<int_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least8_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_least8_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least8_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_least8_t>::value,
    "is_nothrow_copy_constructible<int_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least8_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_least8_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least8_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_least8_t>::value,
    "is_nothrow_copy_assignable<int_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_least8_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_least8_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_least8_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_least8_t>::value,
    "is_nothrow_move_constructible<int_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_least8_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_least8_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_least8_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_least8_t>::value,
    "is_nothrow_move_assignable<int_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_least8_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_least8_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_least8_t>::value
               == ::std::is_nothrow_destructible<::std::int_least8_t>::value,
    "is_nothrow_destructible<int_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_least8_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_least8_t, int>::value,
    "is_nothrow_constructible<int_least8_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least8_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_least8_t&, int>::value,
    "is_nothrow_assignable<int_least8_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_least16_t, ::std::int_least16_t>::value,
              "cxx14::int_least16_t 与 std::int_least16_t 不同型");
static_assert(noexcept(::cxx14::int_least16_t()) == noexcept(::std::int_least16_t()),
              "cxx14::int_least16_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_least16_t(::std::declval<const ::cxx14::int_least16_t&>()))
        == noexcept(::std::int_least16_t(::std::declval<const ::std::int_least16_t&>())),
    "cxx14::int_least16_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_least16_t>(
        ::std::declval<const ::cxx14::int_least16_t&>()))
        == noexcept(static_cast<::std::int_least16_t>(
            ::std::declval<const ::std::int_least16_t&>())),
    "cxx14::int_least16_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least16_t&, const ::cxx14::int_least16_t&>::value
        == ::std::is_nothrow_assignable<::std::int_least16_t&, const ::std::int_least16_t&>::value,
    "cxx14::int_least16_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_least16_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_least16_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_least16_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_least16_t>::value,
    "is_nothrow_default_constructible<int_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least16_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_least16_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least16_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_least16_t>::value,
    "is_nothrow_copy_constructible<int_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least16_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_least16_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least16_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_least16_t>::value,
    "is_nothrow_copy_assignable<int_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_least16_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_least16_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_least16_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_least16_t>::value,
    "is_nothrow_move_constructible<int_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_least16_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_least16_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_least16_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_least16_t>::value,
    "is_nothrow_move_assignable<int_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_least16_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_least16_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_least16_t>::value
               == ::std::is_nothrow_destructible<::std::int_least16_t>::value,
    "is_nothrow_destructible<int_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_least16_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_least16_t, int>::value,
    "is_nothrow_constructible<int_least16_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least16_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_least16_t&, int>::value,
    "is_nothrow_assignable<int_least16_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_least32_t, ::std::int_least32_t>::value,
              "cxx14::int_least32_t 与 std::int_least32_t 不同型");
static_assert(noexcept(::cxx14::int_least32_t()) == noexcept(::std::int_least32_t()),
              "cxx14::int_least32_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_least32_t(::std::declval<const ::cxx14::int_least32_t&>()))
        == noexcept(::std::int_least32_t(::std::declval<const ::std::int_least32_t&>())),
    "cxx14::int_least32_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_least32_t>(
        ::std::declval<const ::cxx14::int_least32_t&>()))
        == noexcept(static_cast<::std::int_least32_t>(
            ::std::declval<const ::std::int_least32_t&>())),
    "cxx14::int_least32_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least32_t&, const ::cxx14::int_least32_t&>::value
        == ::std::is_nothrow_assignable<::std::int_least32_t&, const ::std::int_least32_t&>::value,
    "cxx14::int_least32_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_least32_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_least32_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_least32_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_least32_t>::value,
    "is_nothrow_default_constructible<int_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least32_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_least32_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least32_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_least32_t>::value,
    "is_nothrow_copy_constructible<int_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least32_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_least32_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least32_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_least32_t>::value,
    "is_nothrow_copy_assignable<int_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_least32_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_least32_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_least32_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_least32_t>::value,
    "is_nothrow_move_constructible<int_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_least32_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_least32_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_least32_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_least32_t>::value,
    "is_nothrow_move_assignable<int_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_least32_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_least32_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_least32_t>::value
               == ::std::is_nothrow_destructible<::std::int_least32_t>::value,
    "is_nothrow_destructible<int_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_least32_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_least32_t, int>::value,
    "is_nothrow_constructible<int_least32_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least32_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_least32_t&, int>::value,
    "is_nothrow_assignable<int_least32_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_least64_t, ::std::int_least64_t>::value,
              "cxx14::int_least64_t 与 std::int_least64_t 不同型");
static_assert(noexcept(::cxx14::int_least64_t()) == noexcept(::std::int_least64_t()),
              "cxx14::int_least64_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_least64_t(::std::declval<const ::cxx14::int_least64_t&>()))
        == noexcept(::std::int_least64_t(::std::declval<const ::std::int_least64_t&>())),
    "cxx14::int_least64_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_least64_t>(
        ::std::declval<const ::cxx14::int_least64_t&>()))
        == noexcept(static_cast<::std::int_least64_t>(
            ::std::declval<const ::std::int_least64_t&>())),
    "cxx14::int_least64_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least64_t&, const ::cxx14::int_least64_t&>::value
        == ::std::is_nothrow_assignable<::std::int_least64_t&, const ::std::int_least64_t&>::value,
    "cxx14::int_least64_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_least64_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_least64_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_least64_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_least64_t>::value,
    "is_nothrow_default_constructible<int_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least64_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_least64_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_least64_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_least64_t>::value,
    "is_nothrow_copy_constructible<int_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least64_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_least64_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_least64_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_least64_t>::value,
    "is_nothrow_copy_assignable<int_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_least64_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_least64_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_least64_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_least64_t>::value,
    "is_nothrow_move_constructible<int_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_least64_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_least64_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_least64_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_least64_t>::value,
    "is_nothrow_move_assignable<int_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_least64_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_least64_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_least64_t>::value
               == ::std::is_nothrow_destructible<::std::int_least64_t>::value,
    "is_nothrow_destructible<int_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_least64_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_least64_t, int>::value,
    "is_nothrow_constructible<int_least64_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_least64_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_least64_t&, int>::value,
    "is_nothrow_assignable<int_least64_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_least8_t, ::std::uint_least8_t>::value,
              "cxx14::uint_least8_t 与 std::uint_least8_t 不同型");
static_assert(noexcept(::cxx14::uint_least8_t()) == noexcept(::std::uint_least8_t()),
              "cxx14::uint_least8_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_least8_t(::std::declval<const ::cxx14::uint_least8_t&>()))
        == noexcept(::std::uint_least8_t(::std::declval<const ::std::uint_least8_t&>())),
    "cxx14::uint_least8_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_least8_t>(
        ::std::declval<const ::cxx14::uint_least8_t&>()))
        == noexcept(static_cast<::std::uint_least8_t>(
            ::std::declval<const ::std::uint_least8_t&>())),
    "cxx14::uint_least8_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least8_t&, const ::cxx14::uint_least8_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_least8_t&, const ::std::uint_least8_t&>::value,
    "cxx14::uint_least8_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least8_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_least8_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least8_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_least8_t>::value,
    "is_nothrow_default_constructible<uint_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least8_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_least8_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least8_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_least8_t>::value,
    "is_nothrow_copy_constructible<uint_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least8_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_least8_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least8_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_least8_t>::value,
    "is_nothrow_copy_assignable<uint_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least8_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_least8_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least8_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_least8_t>::value,
    "is_nothrow_move_constructible<uint_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least8_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_least8_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least8_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_least8_t>::value,
    "is_nothrow_move_assignable<uint_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_least8_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_least8_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_least8_t>::value
               == ::std::is_nothrow_destructible<::std::uint_least8_t>::value,
    "is_nothrow_destructible<uint_least8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_least8_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_least8_t, int>::value,
    "is_nothrow_constructible<uint_least8_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least8_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_least8_t&, int>::value,
    "is_nothrow_assignable<uint_least8_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_least16_t, ::std::uint_least16_t>::value,
              "cxx14::uint_least16_t 与 std::uint_least16_t 不同型");
static_assert(noexcept(::cxx14::uint_least16_t()) == noexcept(::std::uint_least16_t()),
              "cxx14::uint_least16_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_least16_t(::std::declval<const ::cxx14::uint_least16_t&>()))
        == noexcept(::std::uint_least16_t(::std::declval<const ::std::uint_least16_t&>())),
    "cxx14::uint_least16_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_least16_t>(
        ::std::declval<const ::cxx14::uint_least16_t&>()))
        == noexcept(static_cast<::std::uint_least16_t>(
            ::std::declval<const ::std::uint_least16_t&>())),
    "cxx14::uint_least16_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least16_t&, const ::cxx14::uint_least16_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_least16_t&, const ::std::uint_least16_t&>::value,
    "cxx14::uint_least16_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least16_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_least16_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least16_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_least16_t>::value,
    "is_nothrow_default_constructible<uint_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least16_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_least16_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least16_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_least16_t>::value,
    "is_nothrow_copy_constructible<uint_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least16_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_least16_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least16_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_least16_t>::value,
    "is_nothrow_copy_assignable<uint_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least16_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_least16_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least16_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_least16_t>::value,
    "is_nothrow_move_constructible<uint_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least16_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_least16_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least16_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_least16_t>::value,
    "is_nothrow_move_assignable<uint_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_least16_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_least16_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_least16_t>::value
               == ::std::is_nothrow_destructible<::std::uint_least16_t>::value,
    "is_nothrow_destructible<uint_least16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_least16_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_least16_t, int>::value,
    "is_nothrow_constructible<uint_least16_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least16_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_least16_t&, int>::value,
    "is_nothrow_assignable<uint_least16_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_least32_t, ::std::uint_least32_t>::value,
              "cxx14::uint_least32_t 与 std::uint_least32_t 不同型");
static_assert(noexcept(::cxx14::uint_least32_t()) == noexcept(::std::uint_least32_t()),
              "cxx14::uint_least32_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_least32_t(::std::declval<const ::cxx14::uint_least32_t&>()))
        == noexcept(::std::uint_least32_t(::std::declval<const ::std::uint_least32_t&>())),
    "cxx14::uint_least32_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_least32_t>(
        ::std::declval<const ::cxx14::uint_least32_t&>()))
        == noexcept(static_cast<::std::uint_least32_t>(
            ::std::declval<const ::std::uint_least32_t&>())),
    "cxx14::uint_least32_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least32_t&, const ::cxx14::uint_least32_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_least32_t&, const ::std::uint_least32_t&>::value,
    "cxx14::uint_least32_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least32_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_least32_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least32_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_least32_t>::value,
    "is_nothrow_default_constructible<uint_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least32_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_least32_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least32_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_least32_t>::value,
    "is_nothrow_copy_constructible<uint_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least32_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_least32_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least32_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_least32_t>::value,
    "is_nothrow_copy_assignable<uint_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least32_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_least32_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least32_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_least32_t>::value,
    "is_nothrow_move_constructible<uint_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least32_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_least32_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least32_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_least32_t>::value,
    "is_nothrow_move_assignable<uint_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_least32_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_least32_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_least32_t>::value
               == ::std::is_nothrow_destructible<::std::uint_least32_t>::value,
    "is_nothrow_destructible<uint_least32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_least32_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_least32_t, int>::value,
    "is_nothrow_constructible<uint_least32_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least32_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_least32_t&, int>::value,
    "is_nothrow_assignable<uint_least32_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_least64_t, ::std::uint_least64_t>::value,
              "cxx14::uint_least64_t 与 std::uint_least64_t 不同型");
static_assert(noexcept(::cxx14::uint_least64_t()) == noexcept(::std::uint_least64_t()),
              "cxx14::uint_least64_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_least64_t(::std::declval<const ::cxx14::uint_least64_t&>()))
        == noexcept(::std::uint_least64_t(::std::declval<const ::std::uint_least64_t&>())),
    "cxx14::uint_least64_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_least64_t>(
        ::std::declval<const ::cxx14::uint_least64_t&>()))
        == noexcept(static_cast<::std::uint_least64_t>(
            ::std::declval<const ::std::uint_least64_t&>())),
    "cxx14::uint_least64_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least64_t&, const ::cxx14::uint_least64_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_least64_t&, const ::std::uint_least64_t&>::value,
    "cxx14::uint_least64_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least64_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_least64_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_least64_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_least64_t>::value,
    "is_nothrow_default_constructible<uint_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least64_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_least64_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_least64_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_least64_t>::value,
    "is_nothrow_copy_constructible<uint_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least64_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_least64_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_least64_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_least64_t>::value,
    "is_nothrow_copy_assignable<uint_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least64_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_least64_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_least64_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_least64_t>::value,
    "is_nothrow_move_constructible<uint_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least64_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_least64_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_least64_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_least64_t>::value,
    "is_nothrow_move_assignable<uint_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_least64_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_least64_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_least64_t>::value
               == ::std::is_nothrow_destructible<::std::uint_least64_t>::value,
    "is_nothrow_destructible<uint_least64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_least64_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_least64_t, int>::value,
    "is_nothrow_constructible<uint_least64_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_least64_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_least64_t&, int>::value,
    "is_nothrow_assignable<uint_least64_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_fast8_t, ::std::int_fast8_t>::value,
              "cxx14::int_fast8_t 与 std::int_fast8_t 不同型");
static_assert(noexcept(::cxx14::int_fast8_t()) == noexcept(::std::int_fast8_t()),
              "cxx14::int_fast8_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_fast8_t(::std::declval<const ::cxx14::int_fast8_t&>()))
        == noexcept(::std::int_fast8_t(::std::declval<const ::std::int_fast8_t&>())),
    "cxx14::int_fast8_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_fast8_t>(
        ::std::declval<const ::cxx14::int_fast8_t&>()))
        == noexcept(static_cast<::std::int_fast8_t>(
            ::std::declval<const ::std::int_fast8_t&>())),
    "cxx14::int_fast8_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast8_t&, const ::cxx14::int_fast8_t&>::value
        == ::std::is_nothrow_assignable<::std::int_fast8_t&, const ::std::int_fast8_t&>::value,
    "cxx14::int_fast8_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast8_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_fast8_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast8_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_fast8_t>::value,
    "is_nothrow_default_constructible<int_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast8_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_fast8_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast8_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_fast8_t>::value,
    "is_nothrow_copy_constructible<int_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast8_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_fast8_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast8_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_fast8_t>::value,
    "is_nothrow_copy_assignable<int_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast8_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_fast8_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast8_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_fast8_t>::value,
    "is_nothrow_move_constructible<int_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast8_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_fast8_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast8_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_fast8_t>::value,
    "is_nothrow_move_assignable<int_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_fast8_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_fast8_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_fast8_t>::value
               == ::std::is_nothrow_destructible<::std::int_fast8_t>::value,
    "is_nothrow_destructible<int_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_fast8_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_fast8_t, int>::value,
    "is_nothrow_constructible<int_fast8_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast8_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_fast8_t&, int>::value,
    "is_nothrow_assignable<int_fast8_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_fast16_t, ::std::int_fast16_t>::value,
              "cxx14::int_fast16_t 与 std::int_fast16_t 不同型");
static_assert(noexcept(::cxx14::int_fast16_t()) == noexcept(::std::int_fast16_t()),
              "cxx14::int_fast16_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_fast16_t(::std::declval<const ::cxx14::int_fast16_t&>()))
        == noexcept(::std::int_fast16_t(::std::declval<const ::std::int_fast16_t&>())),
    "cxx14::int_fast16_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_fast16_t>(
        ::std::declval<const ::cxx14::int_fast16_t&>()))
        == noexcept(static_cast<::std::int_fast16_t>(
            ::std::declval<const ::std::int_fast16_t&>())),
    "cxx14::int_fast16_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast16_t&, const ::cxx14::int_fast16_t&>::value
        == ::std::is_nothrow_assignable<::std::int_fast16_t&, const ::std::int_fast16_t&>::value,
    "cxx14::int_fast16_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast16_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_fast16_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast16_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_fast16_t>::value,
    "is_nothrow_default_constructible<int_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast16_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_fast16_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast16_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_fast16_t>::value,
    "is_nothrow_copy_constructible<int_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast16_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_fast16_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast16_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_fast16_t>::value,
    "is_nothrow_copy_assignable<int_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast16_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_fast16_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast16_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_fast16_t>::value,
    "is_nothrow_move_constructible<int_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast16_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_fast16_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast16_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_fast16_t>::value,
    "is_nothrow_move_assignable<int_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_fast16_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_fast16_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_fast16_t>::value
               == ::std::is_nothrow_destructible<::std::int_fast16_t>::value,
    "is_nothrow_destructible<int_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_fast16_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_fast16_t, int>::value,
    "is_nothrow_constructible<int_fast16_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast16_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_fast16_t&, int>::value,
    "is_nothrow_assignable<int_fast16_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_fast32_t, ::std::int_fast32_t>::value,
              "cxx14::int_fast32_t 与 std::int_fast32_t 不同型");
static_assert(noexcept(::cxx14::int_fast32_t()) == noexcept(::std::int_fast32_t()),
              "cxx14::int_fast32_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_fast32_t(::std::declval<const ::cxx14::int_fast32_t&>()))
        == noexcept(::std::int_fast32_t(::std::declval<const ::std::int_fast32_t&>())),
    "cxx14::int_fast32_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_fast32_t>(
        ::std::declval<const ::cxx14::int_fast32_t&>()))
        == noexcept(static_cast<::std::int_fast32_t>(
            ::std::declval<const ::std::int_fast32_t&>())),
    "cxx14::int_fast32_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast32_t&, const ::cxx14::int_fast32_t&>::value
        == ::std::is_nothrow_assignable<::std::int_fast32_t&, const ::std::int_fast32_t&>::value,
    "cxx14::int_fast32_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast32_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_fast32_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast32_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_fast32_t>::value,
    "is_nothrow_default_constructible<int_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast32_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_fast32_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast32_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_fast32_t>::value,
    "is_nothrow_copy_constructible<int_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast32_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_fast32_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast32_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_fast32_t>::value,
    "is_nothrow_copy_assignable<int_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast32_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_fast32_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast32_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_fast32_t>::value,
    "is_nothrow_move_constructible<int_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast32_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_fast32_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast32_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_fast32_t>::value,
    "is_nothrow_move_assignable<int_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_fast32_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_fast32_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_fast32_t>::value
               == ::std::is_nothrow_destructible<::std::int_fast32_t>::value,
    "is_nothrow_destructible<int_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_fast32_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_fast32_t, int>::value,
    "is_nothrow_constructible<int_fast32_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast32_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_fast32_t&, int>::value,
    "is_nothrow_assignable<int_fast32_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::int_fast64_t, ::std::int_fast64_t>::value,
              "cxx14::int_fast64_t 与 std::int_fast64_t 不同型");
static_assert(noexcept(::cxx14::int_fast64_t()) == noexcept(::std::int_fast64_t()),
              "cxx14::int_fast64_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::int_fast64_t(::std::declval<const ::cxx14::int_fast64_t&>()))
        == noexcept(::std::int_fast64_t(::std::declval<const ::std::int_fast64_t&>())),
    "cxx14::int_fast64_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::int_fast64_t>(
        ::std::declval<const ::cxx14::int_fast64_t&>()))
        == noexcept(static_cast<::std::int_fast64_t>(
            ::std::declval<const ::std::int_fast64_t&>())),
    "cxx14::int_fast64_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast64_t&, const ::cxx14::int_fast64_t&>::value
        == ::std::is_nothrow_assignable<::std::int_fast64_t&, const ::std::int_fast64_t&>::value,
    "cxx14::int_fast64_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast64_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::int_fast64_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::int_fast64_t>::value
               == ::std::is_nothrow_default_constructible<::std::int_fast64_t>::value,
    "is_nothrow_default_constructible<int_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast64_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::int_fast64_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::int_fast64_t>::value
               == ::std::is_nothrow_copy_constructible<::std::int_fast64_t>::value,
    "is_nothrow_copy_constructible<int_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast64_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::int_fast64_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::int_fast64_t>::value
               == ::std::is_nothrow_copy_assignable<::std::int_fast64_t>::value,
    "is_nothrow_copy_assignable<int_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast64_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::int_fast64_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::int_fast64_t>::value
               == ::std::is_nothrow_move_constructible<::std::int_fast64_t>::value,
    "is_nothrow_move_constructible<int_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast64_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::int_fast64_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::int_fast64_t>::value
               == ::std::is_nothrow_move_assignable<::std::int_fast64_t>::value,
    "is_nothrow_move_assignable<int_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::int_fast64_t>::value
        && ::std::is_nothrow_destructible<::cxx14::int_fast64_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::int_fast64_t>::value
               == ::std::is_nothrow_destructible<::std::int_fast64_t>::value,
    "is_nothrow_destructible<int_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::int_fast64_t, int>::value
        && ::std::is_nothrow_constructible<::std::int_fast64_t, int>::value,
    "is_nothrow_constructible<int_fast64_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::int_fast64_t&, int>::value
        && ::std::is_nothrow_assignable<::std::int_fast64_t&, int>::value,
    "is_nothrow_assignable<int_fast64_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_fast8_t, ::std::uint_fast8_t>::value,
              "cxx14::uint_fast8_t 与 std::uint_fast8_t 不同型");
static_assert(noexcept(::cxx14::uint_fast8_t()) == noexcept(::std::uint_fast8_t()),
              "cxx14::uint_fast8_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_fast8_t(::std::declval<const ::cxx14::uint_fast8_t&>()))
        == noexcept(::std::uint_fast8_t(::std::declval<const ::std::uint_fast8_t&>())),
    "cxx14::uint_fast8_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_fast8_t>(
        ::std::declval<const ::cxx14::uint_fast8_t&>()))
        == noexcept(static_cast<::std::uint_fast8_t>(
            ::std::declval<const ::std::uint_fast8_t&>())),
    "cxx14::uint_fast8_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast8_t&, const ::cxx14::uint_fast8_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_fast8_t&, const ::std::uint_fast8_t&>::value,
    "cxx14::uint_fast8_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast8_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_fast8_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast8_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_fast8_t>::value,
    "is_nothrow_default_constructible<uint_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast8_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_fast8_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast8_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_fast8_t>::value,
    "is_nothrow_copy_constructible<uint_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast8_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_fast8_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast8_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_fast8_t>::value,
    "is_nothrow_copy_assignable<uint_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast8_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_fast8_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast8_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_fast8_t>::value,
    "is_nothrow_move_constructible<uint_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast8_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_fast8_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast8_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_fast8_t>::value,
    "is_nothrow_move_assignable<uint_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_fast8_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_fast8_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_fast8_t>::value
               == ::std::is_nothrow_destructible<::std::uint_fast8_t>::value,
    "is_nothrow_destructible<uint_fast8_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_fast8_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_fast8_t, int>::value,
    "is_nothrow_constructible<uint_fast8_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast8_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_fast8_t&, int>::value,
    "is_nothrow_assignable<uint_fast8_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_fast16_t, ::std::uint_fast16_t>::value,
              "cxx14::uint_fast16_t 与 std::uint_fast16_t 不同型");
static_assert(noexcept(::cxx14::uint_fast16_t()) == noexcept(::std::uint_fast16_t()),
              "cxx14::uint_fast16_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_fast16_t(::std::declval<const ::cxx14::uint_fast16_t&>()))
        == noexcept(::std::uint_fast16_t(::std::declval<const ::std::uint_fast16_t&>())),
    "cxx14::uint_fast16_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_fast16_t>(
        ::std::declval<const ::cxx14::uint_fast16_t&>()))
        == noexcept(static_cast<::std::uint_fast16_t>(
            ::std::declval<const ::std::uint_fast16_t&>())),
    "cxx14::uint_fast16_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast16_t&, const ::cxx14::uint_fast16_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_fast16_t&, const ::std::uint_fast16_t&>::value,
    "cxx14::uint_fast16_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast16_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_fast16_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast16_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_fast16_t>::value,
    "is_nothrow_default_constructible<uint_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast16_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_fast16_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast16_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_fast16_t>::value,
    "is_nothrow_copy_constructible<uint_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast16_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_fast16_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast16_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_fast16_t>::value,
    "is_nothrow_copy_assignable<uint_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast16_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_fast16_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast16_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_fast16_t>::value,
    "is_nothrow_move_constructible<uint_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast16_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_fast16_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast16_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_fast16_t>::value,
    "is_nothrow_move_assignable<uint_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_fast16_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_fast16_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_fast16_t>::value
               == ::std::is_nothrow_destructible<::std::uint_fast16_t>::value,
    "is_nothrow_destructible<uint_fast16_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_fast16_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_fast16_t, int>::value,
    "is_nothrow_constructible<uint_fast16_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast16_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_fast16_t&, int>::value,
    "is_nothrow_assignable<uint_fast16_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_fast32_t, ::std::uint_fast32_t>::value,
              "cxx14::uint_fast32_t 与 std::uint_fast32_t 不同型");
static_assert(noexcept(::cxx14::uint_fast32_t()) == noexcept(::std::uint_fast32_t()),
              "cxx14::uint_fast32_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_fast32_t(::std::declval<const ::cxx14::uint_fast32_t&>()))
        == noexcept(::std::uint_fast32_t(::std::declval<const ::std::uint_fast32_t&>())),
    "cxx14::uint_fast32_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_fast32_t>(
        ::std::declval<const ::cxx14::uint_fast32_t&>()))
        == noexcept(static_cast<::std::uint_fast32_t>(
            ::std::declval<const ::std::uint_fast32_t&>())),
    "cxx14::uint_fast32_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast32_t&, const ::cxx14::uint_fast32_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_fast32_t&, const ::std::uint_fast32_t&>::value,
    "cxx14::uint_fast32_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast32_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_fast32_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast32_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_fast32_t>::value,
    "is_nothrow_default_constructible<uint_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast32_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_fast32_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast32_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_fast32_t>::value,
    "is_nothrow_copy_constructible<uint_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast32_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_fast32_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast32_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_fast32_t>::value,
    "is_nothrow_copy_assignable<uint_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast32_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_fast32_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast32_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_fast32_t>::value,
    "is_nothrow_move_constructible<uint_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast32_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_fast32_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast32_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_fast32_t>::value,
    "is_nothrow_move_assignable<uint_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_fast32_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_fast32_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_fast32_t>::value
               == ::std::is_nothrow_destructible<::std::uint_fast32_t>::value,
    "is_nothrow_destructible<uint_fast32_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_fast32_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_fast32_t, int>::value,
    "is_nothrow_constructible<uint_fast32_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast32_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_fast32_t&, int>::value,
    "is_nothrow_assignable<uint_fast32_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uint_fast64_t, ::std::uint_fast64_t>::value,
              "cxx14::uint_fast64_t 与 std::uint_fast64_t 不同型");
static_assert(noexcept(::cxx14::uint_fast64_t()) == noexcept(::std::uint_fast64_t()),
              "cxx14::uint_fast64_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uint_fast64_t(::std::declval<const ::cxx14::uint_fast64_t&>()))
        == noexcept(::std::uint_fast64_t(::std::declval<const ::std::uint_fast64_t&>())),
    "cxx14::uint_fast64_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uint_fast64_t>(
        ::std::declval<const ::cxx14::uint_fast64_t&>()))
        == noexcept(static_cast<::std::uint_fast64_t>(
            ::std::declval<const ::std::uint_fast64_t&>())),
    "cxx14::uint_fast64_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast64_t&, const ::cxx14::uint_fast64_t&>::value
        == ::std::is_nothrow_assignable<::std::uint_fast64_t&, const ::std::uint_fast64_t&>::value,
    "cxx14::uint_fast64_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast64_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uint_fast64_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uint_fast64_t>::value
               == ::std::is_nothrow_default_constructible<::std::uint_fast64_t>::value,
    "is_nothrow_default_constructible<uint_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast64_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uint_fast64_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uint_fast64_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uint_fast64_t>::value,
    "is_nothrow_copy_constructible<uint_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast64_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uint_fast64_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uint_fast64_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uint_fast64_t>::value,
    "is_nothrow_copy_assignable<uint_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast64_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uint_fast64_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uint_fast64_t>::value
               == ::std::is_nothrow_move_constructible<::std::uint_fast64_t>::value,
    "is_nothrow_move_constructible<uint_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast64_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uint_fast64_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uint_fast64_t>::value
               == ::std::is_nothrow_move_assignable<::std::uint_fast64_t>::value,
    "is_nothrow_move_assignable<uint_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uint_fast64_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uint_fast64_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uint_fast64_t>::value
               == ::std::is_nothrow_destructible<::std::uint_fast64_t>::value,
    "is_nothrow_destructible<uint_fast64_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uint_fast64_t, int>::value
        && ::std::is_nothrow_constructible<::std::uint_fast64_t, int>::value,
    "is_nothrow_constructible<uint_fast64_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uint_fast64_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uint_fast64_t&, int>::value,
    "is_nothrow_assignable<uint_fast64_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::intptr_t, ::std::intptr_t>::value,
              "cxx14::intptr_t 与 std::intptr_t 不同型");
static_assert(noexcept(::cxx14::intptr_t()) == noexcept(::std::intptr_t()),
              "cxx14::intptr_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::intptr_t(::std::declval<const ::cxx14::intptr_t&>()))
        == noexcept(::std::intptr_t(::std::declval<const ::std::intptr_t&>())),
    "cxx14::intptr_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::intptr_t>(
        ::std::declval<const ::cxx14::intptr_t&>()))
        == noexcept(static_cast<::std::intptr_t>(
            ::std::declval<const ::std::intptr_t&>())),
    "cxx14::intptr_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::intptr_t&, const ::cxx14::intptr_t&>::value
        == ::std::is_nothrow_assignable<::std::intptr_t&, const ::std::intptr_t&>::value,
    "cxx14::intptr_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::intptr_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::intptr_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::intptr_t>::value
               == ::std::is_nothrow_default_constructible<::std::intptr_t>::value,
    "is_nothrow_default_constructible<intptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::intptr_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::intptr_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::intptr_t>::value
               == ::std::is_nothrow_copy_constructible<::std::intptr_t>::value,
    "is_nothrow_copy_constructible<intptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::intptr_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::intptr_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::intptr_t>::value
               == ::std::is_nothrow_copy_assignable<::std::intptr_t>::value,
    "is_nothrow_copy_assignable<intptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::intptr_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::intptr_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::intptr_t>::value
               == ::std::is_nothrow_move_constructible<::std::intptr_t>::value,
    "is_nothrow_move_constructible<intptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::intptr_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::intptr_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::intptr_t>::value
               == ::std::is_nothrow_move_assignable<::std::intptr_t>::value,
    "is_nothrow_move_assignable<intptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::intptr_t>::value
        && ::std::is_nothrow_destructible<::cxx14::intptr_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::intptr_t>::value
               == ::std::is_nothrow_destructible<::std::intptr_t>::value,
    "is_nothrow_destructible<intptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::intptr_t, int>::value
        && ::std::is_nothrow_constructible<::std::intptr_t, int>::value,
    "is_nothrow_constructible<intptr_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::intptr_t&, int>::value
        && ::std::is_nothrow_assignable<::std::intptr_t&, int>::value,
    "is_nothrow_assignable<intptr_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uintptr_t, ::std::uintptr_t>::value,
              "cxx14::uintptr_t 与 std::uintptr_t 不同型");
static_assert(noexcept(::cxx14::uintptr_t()) == noexcept(::std::uintptr_t()),
              "cxx14::uintptr_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uintptr_t(::std::declval<const ::cxx14::uintptr_t&>()))
        == noexcept(::std::uintptr_t(::std::declval<const ::std::uintptr_t&>())),
    "cxx14::uintptr_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uintptr_t>(
        ::std::declval<const ::cxx14::uintptr_t&>()))
        == noexcept(static_cast<::std::uintptr_t>(
            ::std::declval<const ::std::uintptr_t&>())),
    "cxx14::uintptr_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uintptr_t&, const ::cxx14::uintptr_t&>::value
        == ::std::is_nothrow_assignable<::std::uintptr_t&, const ::std::uintptr_t&>::value,
    "cxx14::uintptr_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uintptr_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uintptr_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uintptr_t>::value
               == ::std::is_nothrow_default_constructible<::std::uintptr_t>::value,
    "is_nothrow_default_constructible<uintptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uintptr_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uintptr_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uintptr_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uintptr_t>::value,
    "is_nothrow_copy_constructible<uintptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uintptr_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uintptr_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uintptr_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uintptr_t>::value,
    "is_nothrow_copy_assignable<uintptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uintptr_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uintptr_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uintptr_t>::value
               == ::std::is_nothrow_move_constructible<::std::uintptr_t>::value,
    "is_nothrow_move_constructible<uintptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uintptr_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uintptr_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uintptr_t>::value
               == ::std::is_nothrow_move_assignable<::std::uintptr_t>::value,
    "is_nothrow_move_assignable<uintptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uintptr_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uintptr_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uintptr_t>::value
               == ::std::is_nothrow_destructible<::std::uintptr_t>::value,
    "is_nothrow_destructible<uintptr_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uintptr_t, int>::value
        && ::std::is_nothrow_constructible<::std::uintptr_t, int>::value,
    "is_nothrow_constructible<uintptr_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uintptr_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uintptr_t&, int>::value,
    "is_nothrow_assignable<uintptr_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::intmax_t, ::std::intmax_t>::value,
              "cxx14::intmax_t 与 std::intmax_t 不同型");
static_assert(noexcept(::cxx14::intmax_t()) == noexcept(::std::intmax_t()),
              "cxx14::intmax_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::intmax_t(::std::declval<const ::cxx14::intmax_t&>()))
        == noexcept(::std::intmax_t(::std::declval<const ::std::intmax_t&>())),
    "cxx14::intmax_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::intmax_t>(
        ::std::declval<const ::cxx14::intmax_t&>()))
        == noexcept(static_cast<::std::intmax_t>(
            ::std::declval<const ::std::intmax_t&>())),
    "cxx14::intmax_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::intmax_t&, const ::cxx14::intmax_t&>::value
        == ::std::is_nothrow_assignable<::std::intmax_t&, const ::std::intmax_t&>::value,
    "cxx14::intmax_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::intmax_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::intmax_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::intmax_t>::value
               == ::std::is_nothrow_default_constructible<::std::intmax_t>::value,
    "is_nothrow_default_constructible<intmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::intmax_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::intmax_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::intmax_t>::value
               == ::std::is_nothrow_copy_constructible<::std::intmax_t>::value,
    "is_nothrow_copy_constructible<intmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::intmax_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::intmax_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::intmax_t>::value
               == ::std::is_nothrow_copy_assignable<::std::intmax_t>::value,
    "is_nothrow_copy_assignable<intmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::intmax_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::intmax_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::intmax_t>::value
               == ::std::is_nothrow_move_constructible<::std::intmax_t>::value,
    "is_nothrow_move_constructible<intmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::intmax_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::intmax_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::intmax_t>::value
               == ::std::is_nothrow_move_assignable<::std::intmax_t>::value,
    "is_nothrow_move_assignable<intmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::intmax_t>::value
        && ::std::is_nothrow_destructible<::cxx14::intmax_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::intmax_t>::value
               == ::std::is_nothrow_destructible<::std::intmax_t>::value,
    "is_nothrow_destructible<intmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::intmax_t, int>::value
        && ::std::is_nothrow_constructible<::std::intmax_t, int>::value,
    "is_nothrow_constructible<intmax_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::intmax_t&, int>::value
        && ::std::is_nothrow_assignable<::std::intmax_t&, int>::value,
    "is_nothrow_assignable<intmax_t&, int> 非 true 或与 std 不一致");

static_assert(::std::is_same<::cxx14::uintmax_t, ::std::uintmax_t>::value,
              "cxx14::uintmax_t 与 std::uintmax_t 不同型");
static_assert(noexcept(::cxx14::uintmax_t()) == noexcept(::std::uintmax_t()),
              "cxx14::uintmax_t() 的 noexcept 与 std 不一致");
static_assert(
    noexcept(::cxx14::uintmax_t(::std::declval<const ::cxx14::uintmax_t&>()))
        == noexcept(::std::uintmax_t(::std::declval<const ::std::uintmax_t&>())),
    "cxx14::uintmax_t 拷贝构造的 noexcept 与 std 不一致");
static_assert(
    noexcept(static_cast<::cxx14::uintmax_t>(
        ::std::declval<const ::cxx14::uintmax_t&>()))
        == noexcept(static_cast<::std::uintmax_t>(
            ::std::declval<const ::std::uintmax_t&>())),
    "cxx14::uintmax_t 转换的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uintmax_t&, const ::cxx14::uintmax_t&>::value
        == ::std::is_nothrow_assignable<::std::uintmax_t&, const ::std::uintmax_t&>::value,
    "cxx14::uintmax_t 赋值的 noexcept 与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<::cxx14::uintmax_t>::value
        && ::std::is_nothrow_default_constructible<::cxx14::uintmax_t>::value
        && ::cxx14::is_nothrow_default_constructible<::cxx14::uintmax_t>::value
               == ::std::is_nothrow_default_constructible<::std::uintmax_t>::value,
    "is_nothrow_default_constructible<uintmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<::cxx14::uintmax_t>::value
        && ::std::is_nothrow_copy_constructible<::cxx14::uintmax_t>::value
        && ::cxx14::is_nothrow_copy_constructible<::cxx14::uintmax_t>::value
               == ::std::is_nothrow_copy_constructible<::std::uintmax_t>::value,
    "is_nothrow_copy_constructible<uintmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<::cxx14::uintmax_t>::value
        && ::std::is_nothrow_copy_assignable<::cxx14::uintmax_t>::value
        && ::cxx14::is_nothrow_copy_assignable<::cxx14::uintmax_t>::value
               == ::std::is_nothrow_copy_assignable<::std::uintmax_t>::value,
    "is_nothrow_copy_assignable<uintmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_constructible<::cxx14::uintmax_t>::value
        && ::std::is_nothrow_move_constructible<::cxx14::uintmax_t>::value
        && ::cxx14::is_nothrow_move_constructible<::cxx14::uintmax_t>::value
               == ::std::is_nothrow_move_constructible<::std::uintmax_t>::value,
    "is_nothrow_move_constructible<uintmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_move_assignable<::cxx14::uintmax_t>::value
        && ::std::is_nothrow_move_assignable<::cxx14::uintmax_t>::value
        && ::cxx14::is_nothrow_move_assignable<::cxx14::uintmax_t>::value
               == ::std::is_nothrow_move_assignable<::std::uintmax_t>::value,
    "is_nothrow_move_assignable<uintmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_destructible<::cxx14::uintmax_t>::value
        && ::std::is_nothrow_destructible<::cxx14::uintmax_t>::value
        && ::cxx14::is_nothrow_destructible<::cxx14::uintmax_t>::value
               == ::std::is_nothrow_destructible<::std::uintmax_t>::value,
    "is_nothrow_destructible<uintmax_t> 在 cxx14/std 间不一致或非 true");
static_assert(
    ::cxx14::is_nothrow_constructible<::cxx14::uintmax_t, int>::value
        && ::std::is_nothrow_constructible<::std::uintmax_t, int>::value,
    "is_nothrow_constructible<uintmax_t, int> 非 true 或与 std 不一致");
static_assert(
    ::cxx14::is_nothrow_assignable<::cxx14::uintmax_t&, int>::value
        && ::std::is_nothrow_assignable<::std::uintmax_t&, int>::value,
    "is_nothrow_assignable<uintmax_t&, int> 非 true 或与 std 不一致");


// ---------------------------------------------------------------------------
// 55 个宏：展开均为标量常量表达式，noexcept(M) 恒 true
// ---------------------------------------------------------------------------


static_assert(noexcept(INT8_MIN), "INT8_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT16_MIN), "INT16_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT32_MIN), "INT32_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT64_MIN), "INT64_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT8_MAX), "INT8_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT16_MAX), "INT16_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT32_MAX), "INT32_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT64_MAX), "INT64_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT8_MAX), "UINT8_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT16_MAX), "UINT16_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT32_MAX), "UINT32_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT64_MAX), "UINT64_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST8_MIN), "INT_LEAST8_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST16_MIN), "INT_LEAST16_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST32_MIN), "INT_LEAST32_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST64_MIN), "INT_LEAST64_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST8_MAX), "INT_LEAST8_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST16_MAX), "INT_LEAST16_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST32_MAX), "INT_LEAST32_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_LEAST64_MAX), "INT_LEAST64_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_LEAST8_MAX), "UINT_LEAST8_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_LEAST16_MAX), "UINT_LEAST16_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_LEAST32_MAX), "UINT_LEAST32_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_LEAST64_MAX), "UINT_LEAST64_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST8_MIN), "INT_FAST8_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST16_MIN), "INT_FAST16_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST32_MIN), "INT_FAST32_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST64_MIN), "INT_FAST64_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST8_MAX), "INT_FAST8_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST16_MAX), "INT_FAST16_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST32_MAX), "INT_FAST32_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT_FAST64_MAX), "INT_FAST64_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_FAST8_MAX), "UINT_FAST8_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_FAST16_MAX), "UINT_FAST16_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_FAST32_MAX), "UINT_FAST32_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT_FAST64_MAX), "UINT_FAST64_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INTPTR_MIN), "INTPTR_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INTPTR_MAX), "INTPTR_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINTPTR_MAX), "UINTPTR_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INTMAX_MIN), "INTMAX_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INTMAX_MAX), "INTMAX_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINTMAX_MAX), "UINTMAX_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(PTRDIFF_MIN), "PTRDIFF_MIN 的展开不是 noexcept 标量表达式");

static_assert(noexcept(PTRDIFF_MAX), "PTRDIFF_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(SIZE_MAX), "SIZE_MAX 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT8_C(1)), "INT8_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT16_C(1)), "INT16_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT32_C(1)), "INT32_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INT64_C(1)), "INT64_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT8_C(1)), "UINT8_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT16_C(1)), "UINT16_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT32_C(1)), "UINT32_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINT64_C(1)), "UINT64_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(INTMAX_C(1)), "INTMAX_C(1) 的展开不是 noexcept 标量表达式");

static_assert(noexcept(UINTMAX_C(1)), "UINTMAX_C(1) 的展开不是 noexcept 标量表达式");


// 标量算术/转换/比较表达式沿用同一 noexcept 结论（不因类型而改变）。
static_assert(noexcept(static_cast<::cxx14::int64_t>(::cxx14::uint32_t(1))),
              "int64_t 转换不应抛");
static_assert(noexcept(static_cast<::cxx14::intmax_t>(UINTMAX_C(1))),
              "intmax_t 转换不应抛");
static_assert(noexcept(::cxx14::int32_t(1) + ::cxx14::uint32_t(2)),
              "int32_t + uint32_t 不应抛");
static_assert(noexcept(::cxx14::uint64_t(8) / ::cxx14::uint32_t(2)),
              "uint64_t / uint32_t 不应抛");
static_assert(noexcept(INT64_C(1) + UINT64_C(1)), "INT64_C + UINT64_C 不应抛");
static_assert(noexcept(PTRDIFF_MAX > 0) && noexcept(SIZE_MAX > 0),
              "PTRDIFF_MAX/SIZE_MAX 比较不应抛");


TEST(CstdintCxx14ExceptionSpec, TypesTraitsMacrosAndExpressionsAreNoexcept)
{
  EXPECT_TRUE(noexcept(cxx14::int8_t()));
  EXPECT_TRUE(noexcept(cxx14::int64_t(INT64_C(1))));
  EXPECT_TRUE(noexcept(INT64_MIN));
  EXPECT_TRUE(noexcept(UINTMAX_C(1)));
  EXPECT_TRUE(noexcept(SIZE_MAX));
  EXPECT_TRUE(noexcept(PTRDIFF_MAX > 0));
  EXPECT_TRUE(noexcept(static_cast<cxx14::uint64_t>(cxx14::int32_t(-1))));
  EXPECT_TRUE(noexcept(cxx14::int32_t(1) + cxx14::int32_t(2)));
  EXPECT_TRUE((std::is_same<cxx14::intptr_t, std::intptr_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::intmax_t, std::intmax_t>::value));
  EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(INT64_C(1)));
  EXPECT_EQ(static_cast<cxx14::intmax_t>(INTMAX_C(1)),
            static_cast<cxx14::intmax_t>(1));
  EXPECT_EQ(static_cast<cxx14::uintmax_t>(UINTMAX_C(2)),
            static_cast<cxx14::uintmax_t>(2));
}
