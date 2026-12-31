// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_tag.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

typedef cxx14::typelist<cxx14::tag<vtest::Payload> > payload_tag_list;

}

TEST(VariadicTag, TagPassThroughPreservesIdentity)
{
  vtest::Payload payload;
  payload.value = 21;
  vtest::reset_payload_copy_count();

  vtest::TagConsumer* consumer =
    cxx14::variadic::construct<vtest::TagConsumer, payload_tag_list>::apply(
      cxx14::move(payload));

  EXPECT_EQ(&payload, consumer->pointer);
  EXPECT_EQ(21, consumer->pointer->value);
  EXPECT_EQ(0, vtest::payload_copy_count());
  delete consumer;
}

TEST(VariadicTag, TagConsumerOwnsMoveResponsibility)
{
  vtest::Payload payload;
  EXPECT_FALSE(payload.moved);

  vtest::TagConsumer* consumer =
    cxx14::variadic::construct<vtest::TagConsumer, payload_tag_list>::apply(
      cxx14::move(payload));

  EXPECT_TRUE(payload.moved);
  EXPECT_EQ(&payload, consumer->pointer);
  delete consumer;
}

TEST(VariadicTag, TagForwardedAsConstReference)
{
  typedef cxx14::variadic::construct<vtest::TagConsumer, payload_tag_list>
    tag_construct;
  EXPECT_TRUE((cxx14::is_same<tag_construct::param1,
                              const cxx14::tag<vtest::Payload>&>::value));

  vtest::Payload payload;
  payload.value = 5;
  vtest::storage<vtest::TagConsumer> storage;
  vtest::TagConsumer* consumer = tag_construct::in_place(storage.address(),
                                                          cxx14::move(payload));
  EXPECT_EQ(storage.address(), static_cast<void*>(consumer));
  EXPECT_EQ(&payload, consumer->pointer);
  EXPECT_EQ(0, vtest::payload_copy_count());
  consumer->~TagConsumer();

  typedef cxx14::typelist<cxx14::tag<vtest::Payload> > throwing_tag_list;
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::ThrowingTagConsumer, throwing_tag_list>::apply(
      cxx14::move(payload))),
    int);
}
