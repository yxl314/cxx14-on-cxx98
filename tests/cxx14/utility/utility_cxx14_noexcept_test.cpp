// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

struct ThrowC
{
  ThrowC() {}
  ThrowC(const ThrowC&) {}
  ThrowC& operator=(const ThrowC&) { return *this; }
};

typedef cx::pair<ThrowC, long> TP;

static_assert(noexcept(cx::piecewise_construct_t())
                  == noexcept(std::piecewise_construct_t()),
              "piecewise_construct_t 默认构造 noexcept 与 std 不一致");
static_assert(std::is_nothrow_default_constructible<cx::piecewise_construct_t>::value
                  == cx::is_nothrow_default_constructible<cx::piecewise_construct_t>::value,
              "piecewise_construct_t 默认构造 nothrow trait 与 std 不一致");
static_assert(std::is_constructible<cx::piecewise_construct_t, int>::value
                  == cx::is_constructible<cx::piecewise_construct_t, int>::value,
              "piecewise_construct_t 单参构造 trait 与 std 不一致");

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

static_assert(noexcept(cx::get<0>(std::declval<TP&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<ThrowC, long>&>())),
              "get<0>(pair<ThrowC,long>&) noexcept 与 std 不一致");
static_assert(noexcept(cx::get<0>(std::declval<cx::tag<TP>&>()))
                  == noexcept(std::get<0>(std::declval<std::pair<ThrowC, long>&&>())),
              "get<0>(tag<pair<ThrowC,long>>) noexcept 与 std 右值 get 不一致");
static_assert(noexcept(cx::get<ThrowC>(std::declval<TP&>()))
                  == noexcept(std::get<ThrowC>(std::declval<std::pair<ThrowC, long>&>())),
              "get<ThrowC>(pair<ThrowC,long>&) noexcept 与 std 不一致");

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

}

namespace
{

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

TEST(UtilityCxx14Noexcept, GetTagCarrierIsNoexceptAndPreservesReferences)
{
  P p(1, 2L);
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

TEST(UtilityCxx14Noexcept, PiecewiseConstructTypeNoexcept)
{
  cx::piecewise_construct_t fresh;
  (void)fresh;
  EXPECT_TRUE(cx::is_nothrow_default_constructible<cx::piecewise_construct_t>::value);
  const cx::piecewise_construct_t& ref = cx::piecewise_construct;
  EXPECT_EQ(&cx::piecewise_construct, &ref);
}

TEST(UtilityCxx14Noexcept, PairSwapAndMoveRuntimeStillWork)
{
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

  P src(5, 6L);
  cx::tag<int> m = cx::get<0>(cx::move(src));
  EXPECT_EQ(&src.first, &m.get());
}

}
