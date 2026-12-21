// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstddef · 1.1.5 异常规范审计（C++14 标准模式）· A5：max_align_t 异常规范 /
// constexpr / noexcept 与 std 对拍。
//
// 契约：`docs/test-contract/cxx14.md` 行 19（`<cxx14/cstddef.hpp>`）与
// `docs/验证/1.1.5/cstddef.md`。cstddef 公开面无用户声明函数，唯一类类型
// `max_align_t` 为 4 个公开标量成员的聚合（GNU/Clang 隐式 `aligned` 载体），
// 隐式特殊成员全为平凡且 `noexcept(true)`；`size_t`/`ptrdiff_t` 为宿主标量
// 别名。本 TU 在 C++14 标准模式下把 max_align_t 的 nothrow 族、聚合构造/
// 赋值、析构、数组/引用/cv/指针形态与 `std` 逐值对拍，并以 constexpr 对象
// 与 `noexcept(...)` 表达式证明「trait 声称不抛」与实际表达式一致。
//
// 断言口径：C++14 标准模式下 cxx14 的 trait 值与类型身份同 std 逐项精确
// 对拍（本 TU 只经公开聚合头，不依赖旧门禁/能力分档宏）；`noexcept(...)`
// 与 constexpr 表达式直接证明契约。旧编译器 C++98 档由
// `tests/unit/cxx14/cstddef_nothrow_test.cpp` 锁定跨档稳定值。
// 编译标准：-std=c++14（见 tests/cxx14/README.md）；测试源码不写 #if 分支。

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

template <typename A, typename B>
struct a5_same_type : std::false_type
{
};

template <typename A>
struct a5_same_type<A, A> : std::true_type
{
};

/* 直接 static_assert：cxx14 的 trait 值 / type 与 C++14 std 逐项一致（显式断言，不经测试宏）。 */


using a5_max_align = cxx14::max_align_t;
using a5_fn_ptr = void (*)();

/* ── 1. 同一类型上的 trait 逐值对拍（cxx14 公开 trait vs std 标准 trait）── */
static_assert(
    ::cxx14::is_trivial<a5_max_align>::value == ::std::is_trivial<a5_max_align>::value,
    "is_trivial 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_standard_layout<a5_max_align>::value == ::std::is_standard_layout<a5_max_align>::value,
    "is_standard_layout 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_trivially_copyable<a5_max_align>::value == ::std::is_trivially_copyable<a5_max_align>::value,
    "is_trivially_copyable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_default_constructible<a5_max_align>::value == ::std::is_default_constructible<a5_max_align>::value,
    "is_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_copy_constructible<a5_max_align>::value == ::std::is_copy_constructible<a5_max_align>::value,
    "is_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_move_constructible<a5_max_align>::value == ::std::is_move_constructible<a5_max_align>::value,
    "is_move_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_copy_assignable<a5_max_align>::value == ::std::is_copy_assignable<a5_max_align>::value,
    "is_copy_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_move_assignable<a5_max_align>::value == ::std::is_move_assignable<a5_max_align>::value,
    "is_move_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_destructible<a5_max_align>::value == ::std::is_destructible<a5_max_align>::value,
    "is_destructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_default_constructible<a5_max_align>::value == ::std::is_nothrow_default_constructible<a5_max_align>::value,
    "is_nothrow_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_constructible<a5_max_align>::value == ::std::is_nothrow_copy_constructible<a5_max_align>::value,
    "is_nothrow_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_constructible<a5_max_align>::value == ::std::is_nothrow_move_constructible<a5_max_align>::value,
    "is_nothrow_move_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_assignable<a5_max_align>::value == ::std::is_nothrow_copy_assignable<a5_max_align>::value,
    "is_nothrow_copy_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_assignable<a5_max_align>::value == ::std::is_nothrow_move_assignable<a5_max_align>::value,
    "is_nothrow_move_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align>::value == ::std::is_nothrow_destructible<a5_max_align>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align>::value == ::std::is_nothrow_constructible<a5_max_align>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, const a5_max_align &>::value == ::std::is_nothrow_constructible<a5_max_align, const a5_max_align &>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, a5_max_align>::value == ::std::is_nothrow_constructible<a5_max_align, a5_max_align>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, a5_max_align &>::value == ::std::is_nothrow_constructible<a5_max_align, a5_max_align &>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, int>::value == ::std::is_nothrow_constructible<a5_max_align, int>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, long double>::value == ::std::is_nothrow_constructible<a5_max_align, long double>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, const a5_max_align &, int>::value == ::std::is_nothrow_constructible<a5_max_align, const a5_max_align &, int>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_constructible<a5_max_align, long double, long long, void *, a5_fn_ptr>::value == ::std::is_nothrow_constructible<a5_max_align, long double, long long, void *, a5_fn_ptr>::value,
    "is_nothrow_constructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, const a5_max_align &>::value == ::std::is_nothrow_assignable<a5_max_align &, const a5_max_align &>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, a5_max_align &>::value == ::std::is_nothrow_assignable<a5_max_align &, a5_max_align &>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, a5_max_align>::value == ::std::is_nothrow_assignable<a5_max_align &, a5_max_align>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align &, int>::value == ::std::is_nothrow_assignable<a5_max_align &, int>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_assignable<a5_max_align, const a5_max_align &>::value == ::std::is_nothrow_assignable<a5_max_align, const a5_max_align &>::value,
    "is_nothrow_assignable 在 C++14 标准模式下与 std 不一致");


/* ── 2. 数组 / cv / 引用 / 指针 / 标量形态（cstddef 别名与载体）──
 * 析构族与 nothrow 构造/赋值直接与 std 逐值对拍；数组/cv/引用/指针/标量
 * 各形态同口径。 */
static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align[2]>::value == ::std::is_nothrow_destructible<a5_max_align[2]>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<const a5_max_align>::value == ::std::is_nothrow_destructible<const a5_max_align>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<volatile a5_max_align>::value == ::std::is_nothrow_destructible<volatile a5_max_align>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align &>::value == ::std::is_nothrow_destructible<a5_max_align &>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_max_align *>::value == ::std::is_nothrow_destructible<a5_max_align *>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<a5_fn_ptr>::value == ::std::is_nothrow_destructible<a5_fn_ptr>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");


static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14::size_t>::value == ::std::is_nothrow_default_constructible<cxx14::size_t>::value,
    "is_nothrow_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14::size_t>::value == ::std::is_nothrow_copy_constructible<cxx14::size_t>::value,
    "is_nothrow_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_constructible<cxx14::size_t>::value == ::std::is_nothrow_move_constructible<cxx14::size_t>::value,
    "is_nothrow_move_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_assignable<cxx14::size_t>::value == ::std::is_nothrow_copy_assignable<cxx14::size_t>::value,
    "is_nothrow_copy_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_move_assignable<cxx14::size_t>::value == ::std::is_nothrow_move_assignable<cxx14::size_t>::value,
    "is_nothrow_move_assignable 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<cxx14::size_t>::value == ::std::is_nothrow_destructible<cxx14::size_t>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14::ptrdiff_t>::value == ::std::is_nothrow_default_constructible<cxx14::ptrdiff_t>::value,
    "is_nothrow_default_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14::ptrdiff_t>::value == ::std::is_nothrow_copy_constructible<cxx14::ptrdiff_t>::value,
    "is_nothrow_copy_constructible 在 C++14 标准模式下与 std 不一致");

static_assert(
    ::cxx14::is_nothrow_destructible<cxx14::ptrdiff_t>::value == ::std::is_nothrow_destructible<cxx14::ptrdiff_t>::value,
    "is_nothrow_destructible 在 C++14 标准模式下与 std 不一致");


/* cxx14::size_t / ptrdiff_t 是宿主 std::size_t / std::ptrdiff_t 的同一类型
   （含 cv 形态，from tests/unit/cxx14/cstddef_* 迁入的宿主同一性对拍）。 */
static_assert(
    a5_same_type<::cxx14::remove_cv<cxx14::size_t>::type, ::std::remove_cv<cxx14::size_t>::type>::value,
    "remove_cv::type 在 C++14 标准模式下与 std 不一致");

static_assert(
    a5_same_type<::cxx14::remove_cv<cxx14::ptrdiff_t>::type, ::std::remove_cv<cxx14::ptrdiff_t>::type>::value,
    "remove_cv::type 在 C++14 标准模式下与 std 不一致");

static_assert(a5_same_type<cxx14::size_t, std::size_t>::value,
              "cxx14::size_t 必须与 std::size_t 同型");
static_assert(a5_same_type<cxx14::ptrdiff_t, std::ptrdiff_t>::value,
              "cxx14::ptrdiff_t 必须与 std::ptrdiff_t 同型");
static_assert(a5_same_type<const cxx14::size_t, const std::size_t>::value,
              "const cxx14::size_t 必须与 const std::size_t 同型");
static_assert(a5_same_type<volatile cxx14::size_t, volatile std::size_t>::value,
              "volatile cxx14::size_t 必须与 volatile std::size_t 同型");
static_assert(a5_same_type<const volatile cxx14::size_t,
                           const volatile std::size_t>::value,
              "const volatile cxx14::size_t 必须与 const volatile std::size_t 同型");
static_assert(a5_same_type<const cxx14::ptrdiff_t,
                           const std::ptrdiff_t>::value,
              "const cxx14::ptrdiff_t 必须与 const std::ptrdiff_t 同型");

/* ── 3. noexcept 表达式：trait 声称不抛 ⇔ 实际表达式 no-throw ── */
static_assert(noexcept(a5_max_align {}), "max_align_t{} 必须 noexcept");
static_assert(noexcept(a5_max_align ()), "max_align_t() 必须 noexcept");
static_assert(noexcept(a5_max_align {1.0L, 2LL, nullptr, nullptr}),
              "max_align_t 满参聚合初始化必须 noexcept");
static_assert(noexcept(a5_max_align(std::declval<const a5_max_align &>())),
              "max_align_t 拷贝构造表达式必须 noexcept");
static_assert(noexcept(a5_max_align(std::declval<a5_max_align &>())),
              "max_align_t 同型直接初始化表达式必须 noexcept");
static_assert(noexcept(std::declval<a5_max_align &>() =
                           std::declval<const a5_max_align &>()),
              "max_align_t 拷贝赋值表达式必须 noexcept");
static_assert(noexcept(std::declval<a5_max_align &>() =
                           std::declval<a5_max_align &>()),
              "max_align_t 同型赋值表达式必须 noexcept");
static_assert(noexcept(std::declval<a5_max_align &>().~a5_max_align()),
              "max_align_t 析构表达式必须 noexcept");

/* ── 4. 与 std::max_align_t 的异常规范行为一致（数值布局不要求相同）── */
static_assert(std::is_nothrow_default_constructible<cxx14::max_align_t>::value
                  == std::is_nothrow_default_constructible<std::max_align_t>::value,
              "max_align_t 默认构造异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_copy_constructible<cxx14::max_align_t>::value
                  == std::is_nothrow_copy_constructible<std::max_align_t>::value,
              "max_align_t 拷贝构造异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_move_constructible<cxx14::max_align_t>::value
                  == std::is_nothrow_move_constructible<std::max_align_t>::value,
              "max_align_t 移动构造异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_copy_assignable<cxx14::max_align_t>::value
                  == std::is_nothrow_copy_assignable<std::max_align_t>::value,
              "max_align_t 拷贝赋值异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_move_assignable<cxx14::max_align_t>::value
                  == std::is_nothrow_move_assignable<std::max_align_t>::value,
              "max_align_t 移动赋值异常规范必须与 std::max_align_t 一致");
static_assert(std::is_nothrow_destructible<cxx14::max_align_t>::value
                  == std::is_nothrow_destructible<std::max_align_t>::value,
              "max_align_t 析构异常规范必须与 std::max_align_t 一致");

/* constexpr 聚合对象：字面类型 + 常量初始化（GCC 6.4 与 C++14 std 同口径）。 */
constexpr a5_max_align a5_constexpr_empty = {};
constexpr a5_max_align a5_constexpr_full = {1.0L, 2LL, nullptr, nullptr};

/* 对齐载体：max_align_t 的对齐不小于各标量成员的对齐（B 类布局不比较 sizeof）。 */
static_assert(alignof(a5_max_align) >= alignof(long double), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(long long), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(void *), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(a5_fn_ptr), "对齐载体语义");
static_assert(alignof(a5_max_align) >= alignof(std::max_align_t), "对齐载体语义");

} // namespace

TEST(CstddefCxx14A5, NothrowSpecsOfMaxAlignMatchStd)
{
  // 默认/拷贝/移动构造、拷贝/移动赋值、析构：全部不抛且与 std 一致。
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_assignable<a5_max_align>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<a5_max_align>::value));
  EXPECT_TRUE(
      (std::is_nothrow_default_constructible<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_copy_constructible<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_move_constructible<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_copy_assignable<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_move_assignable<cxx14::max_align_t>::value));
  EXPECT_TRUE((std::is_nothrow_destructible<cxx14::max_align_t>::value));

  // 多参：C++14 聚合不能括号构造（父系初始化），全为 false 且与 std 一致。
  EXPECT_FALSE((cxx14::is_constructible<a5_max_align, long double>::value));
  EXPECT_FALSE((cxx14::is_constructible<a5_max_align, long double, long long,
                                        void *, a5_fn_ptr>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<a5_max_align, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<a5_max_align, long double>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<a5_max_align,
                                               long double, long long, void *,
                                               a5_fn_ptr>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_assignable<a5_max_align &, int>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_constructible<const a5_max_align, int>::value));

  // 类类型右值赋值：C++14 无引用限定的隐式赋值运算符可由右值调用（与 std
  // `is_nothrow_assignable<max_align_t, const max_align_t&>` 一致为真）。
  EXPECT_TRUE((cxx14::is_nothrow_assignable<
                      a5_max_align, const a5_max_align &>::value));
  EXPECT_TRUE((std::is_nothrow_assignable<cxx14::max_align_t,
                                          const cxx14::max_align_t &>::value));
}

TEST(CstddefCxx14A5, AggregateConstructionAssignmentAndDestroyAreNoexcept)
{
  // 满参 / 部分 / 空聚合初始化与值初始化：noexcept(true)，运行期可用。
  a5_max_align empty_initialized = {};
  a5_max_align full_initialized = {1.0L, 2LL, nullptr, nullptr};
  a5_max_align value_initialized = a5_max_align();
  a5_max_align copied(full_initialized);
  a5_max_align assigned = {};
  assigned = copied;

  EXPECT_NO_THROW((void)a5_max_align {});
  EXPECT_NO_THROW((void)a5_max_align(empty_initialized));
  EXPECT_NO_THROW(assigned = full_initialized);
  EXPECT_NO_THROW((void)(empty_initialized = value_initialized));
  EXPECT_TRUE(noexcept(a5_max_align {1.0L, 2LL, nullptr, nullptr}));
  EXPECT_TRUE(noexcept(a5_max_align {}));

  // constexpr 对象可用（常量初始化 = 字面类型）。
  (void)a5_constexpr_empty;
  (void)a5_constexpr_full;
}

TEST(CstddefCxx14A5, CvArrayReferencePointerFormsFollowStd)
{
  static_assert(cxx14::is_nothrow_destructible<a5_max_align[2]>::value
                           == std::is_nothrow_destructible<
                                  a5_max_align[2]>::value,
                "max_align_t[2] 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<
                           const a5_max_align>::value
                           == std::is_nothrow_destructible<
                                  const a5_max_align>::value,
                "const max_align_t 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<
                           volatile a5_max_align>::value
                           == std::is_nothrow_destructible<
                                  volatile a5_max_align>::value,
                "volatile max_align_t 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<a5_max_align &>::value
                           == std::is_nothrow_destructible<
                                  a5_max_align &>::value,
                "max_align_t& 析构异常规范必须与 std 一致");
  static_assert(cxx14::is_nothrow_destructible<a5_max_align *>::value
                           == std::is_nothrow_destructible<
                                  a5_max_align *>::value,
                "max_align_t* 析构异常规范必须与 std 一致");

  // 运行期数组/引用/指针形态可用性。
  a5_max_align array[2] = {};
  a5_max_align &ref = array[0];
  a5_max_align *ptr = &ref;
  const a5_max_align *cptr = ptr;
  EXPECT_EQ(ptr, &array[0]);
  EXPECT_EQ(cptr, &array[0]);
}

TEST(CstddefCxx14A5, SizeAndPtrdiffAliasesAreScalarNothrow)
{
  static_assert(std::is_same<cxx14::size_t, std::size_t>::value,
                "cxx14::size_t 必须是宿主 std::size_t 的别名");
  static_assert(std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value,
                "cxx14::ptrdiff_t 必须是宿主 std::ptrdiff_t 的别名");
  static_assert(cxx14::is_nothrow_default_constructible<cxx14::size_t>::value,
                "size_t 默认构造不抛");
  static_assert(cxx14::is_nothrow_copy_constructible<cxx14::size_t>::value,
                "size_t 拷贝构造不抛");
  static_assert(cxx14::is_nothrow_move_constructible<cxx14::size_t>::value,
                "size_t 移动构造不抛");
  static_assert(cxx14::is_nothrow_copy_assignable<cxx14::size_t>::value,
                "size_t 拷贝赋值不抛");
  static_assert(cxx14::is_nothrow_move_assignable<cxx14::size_t>::value,
                "size_t 移动赋值不抛");
  static_assert(cxx14::is_nothrow_destructible<cxx14::size_t>::value,
                "size_t 析构不抛");
  static_assert(cxx14::is_nothrow_destructible<cxx14::ptrdiff_t>::value,
                "ptrdiff_t 析构不抛");

  cxx14::size_t sz = 0;
  cxx14::ptrdiff_t diff = 0;
  sz += 1;
  diff -= 1;
  EXPECT_EQ(sz, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(diff, static_cast<cxx14::ptrdiff_t>(-1));
}
