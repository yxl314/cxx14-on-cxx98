// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TAG_HPP
#define CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TAG_HPP

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>

namespace vtest
{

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

struct TagConsumer
{
  explicit TagConsumer(const cxx14::tag<Payload>& t) : pointer(&t.get())
  {
    t.get().moved = true;
  }

  Payload* pointer;
};

struct ThrowingTagConsumer
{
  explicit ThrowingTagConsumer(const cxx14::tag<Payload>&) { throw 7; }
};

}

#endif
