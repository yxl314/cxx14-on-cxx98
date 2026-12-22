// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 1.1.5 异常规范 C++14 标准模式精确对拍测试（tests/cxx14/）。
//
// 主题：noexcept / throw / 异常规范。oracle = C++14 标准语义（std 对拍仅在本
// C++14 档进行）。对比口径：
//   * `get(pair)` 的 C++98 载体用 `const tag<pair>&` 表达 C++14 的右值重载
//     （`get<I>(pair&&)`），故 C++14 对拍行以 `get<...>(declval<tag<pair>&>())`
//     ↔ `std::get<...>(declval<pair&&>())` 同形能力对照；左值/const 形态直接
//     对照同形实参。
//   * 内部 `__pair_get` / 右值分派辅助是 C++14 参考实现 `<utility>` 无条件 noexcept 的
//     对应实现步（167-196、207/231/246 的 C++98 载体），仅对 cxx14 侧断言其
//     不抛；不引用 std 实现私有 `std::__pair_get`（保持跨标准库可移植）。
//
// P0 修复面（1.1.5，见 docs/验证/1.1.5/utility.md）：
//   P0-1 `get` 9 重载补 throw()（C++14 [utility.swap]/[pairs.pair] 无条件 noexcept）；
//   P0-2 `__pair_get` 6 个 helper 补 throw()（C++14 [pairs.pair] 无条件 noexcept）；
//   P0-3 右值分派辅助 6 个补 throw()（对应 207/231/246 实现步）；
//   P0-4 `piecewise_construct_t` 默认构造补 throw()（C++14 参考实现 stl_pair.h:76
//        `explicit piecewise_construct_t() = default` → 不抛）。
// 已登记 B 类（条件 noexcept 无法在 C++98 表达、且不属本模块可改范围；见报告
// §B 与 §跨模块）：`swap(pair&,pair&)`、`pair::swap`、`move`、`forward(tag)`
// 及 pair 的 copy/move/assign 条件规范。本测试只锁定「不得比标准更弱」的 P0
// 正向面，不对上述可跨模块演进的边界做负向锁定。
//
// 只使用公开接口：<cxx14/utility/utility.hpp>（detail 内部辅助为同头公开的
// C++98 载体实现步，与单测口径一致）。不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <type_traits>
#include <utility>


namespace
{

namespace cx = cxx14;

typedef cx::pair<int, long> P;
typedef cx::pair<int&, long&> RP;

// 元素可抛（拷贝/赋值/默认构造均非 noexcept）；get 只返回引用 / tag 载体，
// 不触碰元素构造，故即使 T 可抛，get 全形态也不得抛（P0-1/P0-2 回归面）。
struct ThrowC
{
  ThrowC() {}
  ThrowC(const ThrowC&) {}
  ThrowC& operator=(const ThrowC&) { return *this; }
};

typedef cx::pair<ThrowC, long> TP;

// ── P0-4：piecewise_construct_t 默认构造不抛（traits 与 noexcept 双重对拍）──
static_assert(noexcept(cx::piecewise_construct_t())
                  == noexcept(std::piecewise_construct_t()),
              "piecewise_construct_t 默认构造 noexcept 与 std 不一致");
static_assert(std::is_nothrow_default_constructible<cx::piecewise_construct_t>::value
                  == cx::is_nothrow_default_constructible<cx::piecewise_construct_t>::value,
              "piecewise_construct_t 默认构造 nothrow trait 与 std 不一致");
static_assert(std::is_constructible<cx::piecewise_construct_t, int>::value
                  == cx::is_constructible<cx::piecewise_construct_t, int>::value,
              "piecewise_construct_t 单参构造 trait 与 std 不一致");

// ── P0-1：公开 get 19 重载（C++14 [utility.swap]/[pairs.pair] 无条件 noexcept）──
static_assert(noexcept(cx::get<0>(std::declval<P&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<int, long>&>())),
              "get<0>(pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<1>(std::declval<P&>()))
                  == noexcept(std::get<1>(std::declval<std::pair<int, long>&>())),
              "get<1>(pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<0>(std::declval<const P&>()))
                  == noexcept(std::get<0>(std::declval<const std::pair<int, long>&>())),
              "get<0>(const pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<1>(std::declval<const P&>()))
                  == noexcept(std::get<1>(std::declval<const std::pair<int, long>&>())),
              "get<1>(const pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<0>(std::declval<cx::tag<P>&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<int, long>&&>())),
              "get<0>(tag<pair>) noexcept 与 std 右值 get 不一致");
static_assert(noexcept(cx::get<1>(std::declval<cx::tag<P>&>()))
                  == noexcept(std::get<1>(std::declval<std::pair<int, long>&&>())),
              "get<1>(tag<pair>) noexcept 与 std 右值 get 不一致");
static_assert(noexcept(cx::get<int>(std::declval<P&>()))
                  == noexcept(std::get<int>(std::declval<std::pair<int, long>&>())),
              "get<int>(pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<long>(std::declval<P&>()))
                  == noexcept(std::get<long>(std::declval<std::pair<int, long>&>())),
              "get<long>(pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<int>(std::declval<const P&>()))
                  == noexcept(std::get<int>(std::declval<const std::pair<int, long>&>())),
              "get<int>(const pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<long>(std::declval<const P&>()))
                  == noexcept(std::get<long>(std::declval<const std::pair<int, long>&>())),
              "get<long>(const pair&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<int>(std::declval<cx::tag<P>&>()))
                  == noexcept(std::get<int>(std::declval<std::pair<int, long>&&>())),
              "get<int>(tag<pair>) noexcept 与 std 右值 get 不一致");
static_assert(noexcept(cx::get<long>(std::declval<cx::tag<P>&>()))
                  == noexcept(std::get<long>(std::declval<std::pair<int, long>&&>())),
              "get<long>(tag<pair>) noexcept 与 std 右值 get 不一致");

// 引用元素对：std 侧同形 pair<int&,long&>。
static_assert(noexcept(cx::get<0>(std::declval<RP&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<int&, long&>&>())),
              "get<0>(pair<int&,long&>&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<0>(std::declval<cx::tag<RP>&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<int&, long&>&&>())),
              "get<0>(tag<pair<int&,long&>>) noexcept 与 std 右值 get 不一致");
static_assert(noexcept(cx::get<int&>(std::declval<RP&>()))
                  == noexcept(std::get<int&>(std::declval<std::pair<int&, long&>&>())),
              "get<int&>(pair<int&,long&>&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<int&>(std::declval<cx::tag<RP>&>()))
                  == noexcept(std::get<int&>(std::declval<std::pair<int&, long&>&&>())),
              "get<int&>(tag<pair<int&,long&>>) noexcept 与 std 右值 get 不一致");

// 可抛元素对：get 不触碰元素构造/赋值，故仍不抛。
static_assert(noexcept(cx::get<0>(std::declval<TP&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<ThrowC, long>&>())),
              "get<0>(pair<ThrowC,long>&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<0>(std::declval<cx::tag<TP>&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<ThrowC, long>&&>())),
              "get<0>(tag<pair<ThrowC,long>>) noexcept 与 std 右值 get 不一致");
static_assert(noexcept(cx::get<ThrowC>(std::declval<TP&>()))
                  == noexcept(std::get<ThrowC>(std::declval<std::pair<ThrowC, long>&>())),
              "get<ThrowC>(pair<ThrowC,long>&) noexcept 与 std 不一致");

// ── P0-2：内部 __pair_get 6 helper（C++14 参考实现 <utility>:167-196 无条件 noexcept）──
static_assert(noexcept(cx::detail::__pair_get<0>::__get(std::declval<P&>())),
              "__pair_get<0>::__get 应不抛");
static_assert(noexcept(cx::detail::__pair_get<1>::__get(std::declval<P&>())),
              "__pair_get<1>::__get 应不抛");
static_assert(noexcept(cx::detail::__pair_get<0>::__const_get(std::declval<const P&>())),
              "__pair_get<0>::__const_get 应不抛");
static_assert(noexcept(cx::detail::__pair_get<1>::__const_get(std::declval<const P&>())),
              "__pair_get<1>::__const_get 应不抛");
static_assert(noexcept(cx::detail::__pair_get<0>::__move_get(std::declval<P&>())),
              "__pair_get<0>::__move_get 应不抛");
static_assert(noexcept(cx::detail::__pair_get<1>::__move_get(std::declval<P&>())),
              "__pair_get<1>::__move_get 应不抛");

// ── P0-3：右值分派辅助 6 个（tag 载体实现步；C++14 下由 get(tag) 走到）──
static_assert(noexcept(cx::detail::__pair_rvalue_get<0>(
                  std::declval<P&>(), cx::false_type())),
              "__pair_rvalue_get<0>(pair&, false_type) 应不抛");
static_assert(noexcept(cx::detail::__pair_rvalue_get<1>(
                  std::declval<P&>(), cx::false_type())),
              "__pair_rvalue_get<1>(pair&, false_type) 应不抛");
static_assert(noexcept(cx::detail::__pair_rvalue_get<0>(
                  std::declval<RP&>(), cx::true_type())),
              "__pair_rvalue_get<0>(pair<int&,long&>&, true_type) 应不抛");
static_assert(noexcept(cx::detail::__pair_bytype_rvalue_get_first(
                  std::declval<P&>(), cx::false_type())),
              "__pair_bytype_rvalue_get_first(pair&, false_type) 应不抛");
static_assert(noexcept(cx::detail::__pair_bytype_rvalue_get_second(
                  std::declval<P&>(), cx::false_type())),
              "__pair_bytype_rvalue_get_second(pair&, false_type) 应不抛");
static_assert(noexcept(cx::detail::__pair_bytype_rvalue_get_first(
                  std::declval<RP&>(), cx::true_type())),
              "__pair_bytype_rvalue_get_first(pair<int&,long&>&, true_type) 应不抛");

} // namespace

namespace
{

// CONTRACT: utility:17
TEST(UtilityCxx14Noexcept, GetIndexAndConstPreserveReferences)
{
  P p(1, 2L);
  const P cp(3, 4L);
  EXPECT_EQ(&p.first, &cx::get<0>(p));
  EXPECT_EQ(&p.second, &cx::get<1>(p));
  EXPECT_EQ(&cp.first, &cx::get<0>(cp));
  EXPECT_EQ(&cp.second, &cx::get<1>(cp));
  EXPECT_EQ(3, cx::get<0>(cp));
  EXPECT_EQ(4L, cx::get<1>(cp));

  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r0 = cx::get<0>(rp);
  EXPECT_EQ(&x, &r0);
  r0 = 7;
  EXPECT_EQ(7, x);
}

// CONTRACT: utility:19
TEST(UtilityCxx14Noexcept, GetTagCarrierIsNoexceptAndPreservesReferences)
{
  P p(1, 2L);
  // 右值载体：直接 tag 对象与 move 构造的 tag 均可绑定 const tag<pair>&。
  cx::tag<int> t0 = cx::get<0>(cx::tag<P>(p));
  cx::tag<long> t1 = cx::get<1>(cx::tag<P>(p));
  EXPECT_EQ(&p.first, &t0.get());
  EXPECT_EQ(&p.second, &t1.get());
  t0.get() = 5;
  EXPECT_EQ(5, p.first);

  cx::tag<int> m0 = cx::get<0>(cx::move(p));
  EXPECT_EQ(&p.first, &m0.get());
  m0.get() = 6;
  EXPECT_EQ(6, p.first);

  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r = cx::get<0>(cx::tag<RP>(rp));
  EXPECT_EQ(&x, &r);
  r = 9;
  EXPECT_EQ(9, x);
}

// CONTRACT: utility:41
TEST(UtilityCxx14Noexcept, GetByTypeNoexceptAndReferences)
{
  P p(1, 2L);
  const P cp(3, 4L);
  EXPECT_EQ(&p.first, &cx::get<int>(p));
  EXPECT_EQ(&p.second, &cx::get<long>(p));
  EXPECT_EQ(&cp.first, &cx::get<int>(cp));
  EXPECT_EQ(&cp.second, &cx::get<long>(cp));

  cx::tag<int> t0 = cx::get<int>(cx::tag<P>(p));
  cx::tag<long> t1 = cx::get<long>(cx::tag<P>(p));
  EXPECT_EQ(&p.first, &t0.get());
  EXPECT_EQ(&p.second, &t1.get());
  t1.get() = 8L;
  EXPECT_EQ(8L, p.second);

  int x = 1;
  long y = 2L;
  RP rp(x, y);
  EXPECT_EQ(&x, &cx::get<int&>(rp));
  EXPECT_EQ(&x, &cx::get<int&>(cx::tag<RP>(rp)));
}

// CONTRACT: utility:17
TEST(UtilityCxx14Noexcept, GetOnThrowingElementDoesNotThrow)
{
  TP p;
  p.second = 2L;
  bool threw = false;
  const ThrowC* addr = &p.first;
  try
  {
    ThrowC& a = cx::get<0>(p);
    const TP& cp = p;
    const ThrowC& b = cx::get<0>(cp);
    ThrowC& c = cx::get<ThrowC>(p);
    cx::tag<ThrowC> d = cx::get<0>(cx::tag<TP>(p));
    cx::tag<ThrowC> e = cx::get<0>(cx::move(p));
    EXPECT_EQ(addr, &a);
    EXPECT_EQ(addr, &b);
    EXPECT_EQ(addr, &c);
    EXPECT_EQ(addr, &d.get());
    EXPECT_EQ(addr, &e.get());
  }
  catch (...)
  {
    threw = true;
  }
  EXPECT_FALSE(threw);
}

// CONTRACT: utility:22
TEST(UtilityCxx14Noexcept, PiecewiseConstructTypeNoexcept)
{
  // P0-4：`explicit piecewise_construct_t() = default`（C++14 参考实现 stl_pair.h:76）
  // → noexcept 默认构造 + is_nothrow_default_constructible 与 std 一致。
  cx::piecewise_construct_t fresh;
  (void)fresh;
  EXPECT_TRUE(cx::is_nothrow_default_constructible<cx::piecewise_construct_t>::value);
  const cx::piecewise_construct_t& ref = cx::piecewise_construct;
  EXPECT_EQ(&cx::piecewise_construct, &ref);
}

// CONTRACT: utility:13
TEST(UtilityCxx14Noexcept, PairSwapAndMoveRuntimeStillWork)
{
  // B 类边界（不锁定 noexcept 值，仅验证运行期行为未被 P0 修改破坏）：
  // pair::swap / free swap(pair) 的 C++14 规范是条件 noexcept，C++98 无法
  // 表达，故 pair.hpp 不申报 throw()（保持现状，见报告 §B）。
  P a(1, 2L);
  P b(3, 4L);
  a.swap(b);
  EXPECT_EQ(3, a.first);
  EXPECT_EQ(4L, a.second);
  EXPECT_EQ(1, b.first);
  EXPECT_EQ(2L, b.second);
  cx::swap(a, b);
  EXPECT_EQ(1, a.first);
  EXPECT_EQ(2L, a.second);
  EXPECT_EQ(3, b.first);
  EXPECT_EQ(4L, b.second);

  // 跨模块 move 当前无 noexcept：配对的 tag 载体 get 与本模块 throw() 无关，
  // 仍可正常移动取用（行为侧回归）。
  P src(5, 6L);
  cx::tag<int> m = cx::get<0>(cx::move(src));
  EXPECT_EQ(&src.first, &m.get());
}

} // namespace
