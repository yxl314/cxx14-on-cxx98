// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

TEST(UtilityCxx14TraitParity, PiecewiseAndPairTraitsMatchStd)
{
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
