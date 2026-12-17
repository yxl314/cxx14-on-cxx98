// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TAG_HPP
#define CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TAG_HPP 1

// variadic 的 tag<X> 移动载体单元测试辅助类型。
//
// 契约要求：类型表元素写 cxx14::tag<X>，调用点 cxx14::move(x)；construct 只以
// const tag<X>& 原样透传，移动职责在目标类型自己（本头的 TagConsumer 就是这种
// 目标类型）。使用 tag 形态必须包含 move.hpp（或伞头），这里显式包含。
// 包含方式："unit/variadic/support_variadic_tag.hpp"。

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>

namespace vtest
{

// 被移动的载荷：拷贝构造计数用于证明“透传不拷贝”。
inline int& payload_copy_count()
{
  static int count = 0;
  return count;
}

inline void reset_payload_copy_count() { payload_copy_count() = 0; }

struct Payload
{
  Payload() : value(0), moved(false) {}

  Payload(const Payload& other) : value(other.value), moved(other.moved)
  {
    ++payload_copy_count();
  }

  int value;
  bool moved;
};

// 目标类型显式消费 tag：构造时取回被标记对象的地址，并由目标类型自己完成
// “置空/转移”职责（库只透传 tag，不解读）。
struct TagConsumer
{
  explicit TagConsumer(const cxx14::tag<Payload>& t) : pointer(&t.get())
  {
    t.get().moved = true;
  }

  Payload* pointer;
};

// 目标构造函数抛异常：验证 tag 透传路径上的异常原样传播。
struct ThrowingTagConsumer
{
  explicit ThrowingTagConsumer(const cxx14::tag<Payload>&) { throw 7; }
};

} // namespace vtest

#endif // CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TAG_HPP
