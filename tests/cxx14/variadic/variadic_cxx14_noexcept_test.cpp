// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

namespace
{

struct NoThrowTarget
{
  NoThrowTarget() noexcept {}
  NoThrowTarget(int) noexcept {}
  NoThrowTarget(int, int) noexcept {}
  NoThrowTarget(int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int, int, int) noexcept {}
  NoThrowTarget(int, int, int, int, int, int, int, int) noexcept {}
};

struct ThrowTarget
{
  ThrowTarget() { throw 0; }
  ThrowTarget(int) { throw 1; }
  ThrowTarget(int, int) { throw 2; }
  ThrowTarget(int, int, int) { throw 3; }
  ThrowTarget(int, int, int, int) { throw 4; }
  ThrowTarget(int, int, int, int, int) { throw 5; }
  ThrowTarget(int, int, int, int, int, int) { throw 6; }
  ThrowTarget(int, int, int, int, int, int, int) { throw 7; }
  ThrowTarget(int, int, int, int, int, int, int, int) { throw 8; }
};

struct Payload
{
  Payload() : value(0) {}
  int value;
};

struct NoThrowTagConsumer
{
  explicit NoThrowTagConsumer(const cxx14::tag<Payload>&) noexcept {}
};

struct ThrowTagConsumer
{
  explicit ThrowTagConsumer(const cxx14::tag<Payload>&) { throw 7; }
};

typedef cxx14::typelist<cxx14::tag<Payload> > tag_list;
typedef CXX14_TYPELIST_2(int, char) type_list2;
typedef cxx14::variadic::construct<NoThrowTagConsumer, tag_list> nothrow_tag_construct;
typedef cxx14::variadic::construct<ThrowTagConsumer, tag_list> throw_tag_construct;

alignas(16) unsigned char g_storage[64];

}

TEST(VariadicCxx14Noexcept, ConstructEntryPointsArePotentiallyThrowing)
{
  typedef cxx14::variadic::construct<NoThrowTarget, CXX14_TYPELIST_1(int)>
    no_throw_construct;
  typedef cxx14::variadic::construct<ThrowTarget, CXX14_TYPELIST_1(int)>
    throw_construct;

  EXPECT_THROW(throw_construct::apply(1), int);
  EXPECT_THROW(throw_construct::in_place(g_storage, 1), int);

  Payload payload;
  EXPECT_THROW(throw_tag_construct::apply(cxx14::move(payload)), int);
  EXPECT_THROW(throw_tag_construct::in_place(g_storage, cxx14::move(payload)), int);
}
