// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "unit/bitset/string_failure_test_support.hpp"

#include <cstdlib>
#include <new>

#include "support/allocator_replacement_spec.hpp"

namespace bitset_test_failure
{

namespace
{

bool& failure_flag()
{
  static bool value = false;
  return value;
}

}

bool& enabled() { return failure_flag(); }

}

void* operator new(std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  if (bitset_test_failure::enabled())
    throw std::bad_alloc();
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0) throw std::bad_alloc();
  return memory;
}

void operator delete(void* memory) throw()
{
  std::free(memory);
}

void* operator new[](std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  if (bitset_test_failure::enabled())
    throw std::bad_alloc();
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0) throw std::bad_alloc();
  return memory;
}

void operator delete[](void* memory) throw()
{
  std::free(memory);
}
