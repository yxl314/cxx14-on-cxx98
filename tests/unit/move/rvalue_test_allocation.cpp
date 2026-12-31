// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cstddef>
#include <cstdlib>
#include <new>

#include "support/allocator_replacement_spec.hpp"

namespace
{
  unsigned long g_new_calls = 0;
}

unsigned long rvalue_test_new_calls()
{
  return g_new_calls;
}

void* operator new(std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  ++g_new_calls;
  void* raw = std::malloc(size == 0 ? 1 : size);
  if (raw == 0)
  {
    throw std::bad_alloc();
  }
  return raw;
}

void* operator new[](std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  void* raw = std::malloc(size == 0 ? 1 : size);
  if (raw == 0)
  {
    throw std::bad_alloc();
  }
  return raw;
}

void operator delete(void* raw) throw()
{
  std::free(raw);
}

void operator delete[](void* raw) throw()
{
  std::free(raw);
}
