// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/utility/utility_cxx14_trait_parity_test.cpp
//
// utility · C++14 模式类类型 trait 精确对拍（从 C++98 单元测试迁入的精确档断言）：
//   * `piecewise_construct_t` 默认构造/单参构造 trait（C++14 [pairs.pair]）；
//   * `pair` 默认/拷贝/赋值/标准布局/移动/转换构造 trait（C++14 [pairs.pair]）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

typedef ::std::pair<short, short> host_short_pair;

class copy_sealed
{
public:
  copy_sealed() : value(0) {}
  explicit copy_sealed(int v) : value(v) {}
  int value;

private:
  copy_sealed(const copy_sealed &);
  copy_sealed &operator=(const copy_sealed &);
};

class move_only
{
public:
  move_only() : value(0) {}
  explicit move_only(int v) : value(v) {}
  move_only(move_only &&other) : value(other.value) { other.value = -1; }
  move_only &operator=(move_only &&other)
  {
    value = other.value;
    other.value = -1;
    return *this;
  }
  int value;

private:
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

typedef cxx14::pair<int, int> int_pair;
typedef cxx14::pair<long, long> wide_pair;
typedef cxx14::pair<short, short> narrow_pair;
typedef cxx14::pair<copy_sealed, int> sealed_pair;
typedef cxx14::pair<const int, int> const_first_pair;
typedef cxx14::pair<move_only, int> move_pair;

// piecewise_construct_t：默认构造不抛（P0-4）。
static_assert(cxx14::is_default_constructible<cxx14::piecewise_construct_t>::value,
              "piecewise_construct_t 应可默认构造");
static_assert(cxx14::is_nothrow_default_constructible<cxx14::piecewise_construct_t>::value,
              "piecewise_construct_t 默认构造应 nothrow");
static_assert(std::is_nothrow_default_constructible<cxx14::piecewise_construct_t>::value
                  == cxx14::is_nothrow_default_constructible<cxx14::piecewise_construct_t>::value,
              "piecewise_construct_t nothrow trait 与 std 不一致");
static_assert(!cxx14::is_constructible<cxx14::piecewise_construct_t, int>::value,
              "piecewise_construct_t 不应可从 int 构造");
static_assert(std::is_constructible<cxx14::piecewise_construct_t, int>::value
                  == cxx14::is_constructible<cxx14::piecewise_construct_t, int>::value,
              "piecewise_construct_t 单参构造 trait 与 std 不一致");

// pair 特殊成员/布局 trait。
static_assert(cxx14::is_default_constructible<int_pair>::value, "pair<int,int> 应可默认构造");
static_assert(cxx14::is_copy_constructible<int_pair>::value, "pair<int,int> 应可拷贝构造");
static_assert(cxx14::is_copy_assignable<int_pair>::value, "pair<int,int> 应可拷贝赋值");
static_assert(cxx14::is_standard_layout<int_pair>::value, "pair<int,int> 应为标准布局");
static_assert(cxx14::is_standard_layout<int_pair>::value
                  == std::is_standard_layout<int_pair>::value,
              "pair 标准布局 trait 与 std 不一致");

static_assert(cxx14::is_default_constructible<sealed_pair>::value,
              "pair<copy_sealed,int> 默认构造可用（元素默认构造）");
static_assert(!cxx14::is_copy_constructible<sealed_pair>::value,
              "pair<copy_sealed,int> 不可拷贝构造");
static_assert(!cxx14::is_copy_assignable<sealed_pair>::value,
              "pair<copy_sealed,int> 不可拷贝赋值");
static_assert(cxx14::is_copy_constructible<sealed_pair>::value
                  == std::is_copy_constructible<sealed_pair>::value,
              "封装元素 pair 拷贝构造 trait 与 std 不一致");
static_assert(cxx14::is_copy_assignable<sealed_pair>::value
                  == std::is_copy_assignable<sealed_pair>::value,
              "封装元素 pair 拷贝赋值 trait 与 std 不一致");

static_assert(!cxx14::is_copy_assignable<const_first_pair>::value,
              "pair<const int,int> 不可拷贝赋值");
static_assert(cxx14::is_copy_assignable<const_first_pair>::value
                  == std::is_copy_assignable<const_first_pair>::value,
              "pair<const int,int> 拷贝赋值 trait 与 std 不一致");

static_assert(!cxx14::is_copy_constructible<move_pair>::value,
              "pair<move_only,int> 不可拷贝构造");
static_assert(cxx14::is_copy_constructible<move_pair>::value
                  == std::is_copy_constructible<move_pair>::value,
              "move-only 元素 pair 拷贝构造 trait 与 std 不一致");

// 转换/互操作构造 trait。
static_assert(cxx14::is_constructible<wide_pair, const narrow_pair &>::value,
              "pair<long,long> 应可从 pair<short,short> 转换构造");
static_assert(cxx14::is_constructible<wide_pair, const host_short_pair &>::value,
              "pair<long,long> 应可从 std::pair<short,short> 转换构造");
static_assert(cxx14::is_convertible<narrow_pair, wide_pair>::value,
              "pair<short,short> 应隐式转换为 pair<long,long>");
static_assert(!cxx14::is_constructible<wide_pair, const narrow_pair &, int>::value,
              "pair 转换构造不应接受越权尾随实参");
static_assert(!cxx14::is_constructible<wide_pair, const host_short_pair &, int>::value,
              "pair 互操作构造不应接受越权尾随实参");
static_assert(cxx14::is_constructible<int_pair, int, int>::value,
              "pair<int,int> 应可两参构造");
static_assert(!cxx14::is_constructible<int_pair, int, int, int>::value,
              "pair<int,int> 不应接受三参");

} // namespace

TEST(UtilityCxx14TraitParity, PiecewiseAndPairTraitsMatchStd)
{
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14::piecewise_construct_t>::value));
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::piecewise_construct_t, int>::value));

  EXPECT_TRUE((cxx14::is_default_constructible<int_pair>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<int_pair>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<int_pair>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<int_pair>::value));
  EXPECT_FALSE((cxx14::is_copy_constructible<sealed_pair>::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<sealed_pair>::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<const_first_pair>::value));
  EXPECT_FALSE((cxx14::is_copy_constructible<move_pair>::value));

  EXPECT_TRUE((cxx14::is_convertible<narrow_pair, wide_pair>::value));
  EXPECT_TRUE((cxx14::is_constructible<wide_pair, const host_short_pair &>::value));
  EXPECT_FALSE((cxx14::is_constructible<wide_pair, const host_short_pair &, int>::value));

  // 运行期：转换与互操作构造按值正确、不改变源。
  const narrow_pair narrow(3, 4);
  const wide_pair wide(narrow);
  EXPECT_EQ(3L, wide.first);
  EXPECT_EQ(4L, wide.second);
  ::std::pair<short, short> host(5, 6);
  const wide_pair from_host(host);
  EXPECT_EQ(5L, from_host.first);
  EXPECT_EQ(6L, from_host.second);
  EXPECT_EQ(5, host.first);
  EXPECT_EQ(6, host.second);
}
