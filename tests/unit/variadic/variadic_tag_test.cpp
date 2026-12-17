// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 单元测试（五）：tag<X> 移动载体元素的透传。
//
// 契约来源：docs/test-contract/variadic.md 的 A/B 行（#27）。
// 类型表元素写 cxx14::tag<X>，调用点 cxx14::move(x)；construct 以
// const tag<X>& 原样透传（不解读、不拷贝），移动职责由目标类型自己承担。
// 使用 tag 形态必须包含 move.hpp（本文件经 support_variadic_tag.hpp 引入）。
// 契约标记格式（一行一个）：// CONTRACT: variadic:<契约行号>

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_tag.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

typedef cxx14::typelist<cxx14::tag<vtest::Payload> > payload_tag_list;

} // namespace

// CONTRACT: variadic:27
// tag 元素透传：目标拿到的是被标记原对象的地址，且不发生任何拷贝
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
  EXPECT_EQ(0, vtest::payload_copy_count()); // 只透传 tag（单指针），不拷贝载荷
  delete consumer;
}

// CONTRACT: variadic:27
// 移动职责在目标类型：目标显式消费 tag 并把原对象置为“已移动”（库不代劳）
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

// CONTRACT: variadic:27
// 转发形参类型是 const tag<X>&；in_place 路径同样只透传；目标构造异常透传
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
  EXPECT_EQ(&payload, consumer->pointer); // 就地构造也只透传、不拷贝
  EXPECT_EQ(0, vtest::payload_copy_count());
  consumer->~TagConsumer();

  // 目标类型的 tag 构造函数抛出时构造/分配异常透传。
  typedef cxx14::typelist<cxx14::tag<vtest::Payload> > throwing_tag_list;
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::ThrowingTagConsumer, throwing_tag_list>::apply(
      cxx14::move(payload))),
    int);
}
