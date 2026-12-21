// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 异常回退测试的分配器替换（helper TU，不注册 CTest 用例）。
//
// CMake 按 `<stem>_*.cpp` 匹配把本 TU 链入 cxx14_test_unit_algorithm_
// exception_fallback_test；主测试 TU 通过 exception_fallback_test_allocation.hpp
// 的访问器开关「分配失败」注入。
//
// 替换成对保持标准形态：operator new / new[] 用 std::malloc，operator delete /
// delete[] 用 std::free（C++98 标准签名）。定义与测试体分属不同 TU，替换版
// 分配/释放函数不会被内联到调用点；守卫语义与原先同 TU 版本逐字一致（仅在
// 守卫作用域内按字节阈值抛 std::bad_alloc）。
#include "unit/algorithm/exception_fallback_test_allocation.hpp"

#include <cstdlib>
#include <new>

#include "support/allocator_replacement_spec.hpp"

namespace algorithm_test_allocation
{

namespace
{

bool& failure_flag()
{
  static bool value = false;
  return value;
}

std::size_t& failure_threshold()
{
  static std::size_t value = 0;
  return value;
}

} // namespace

bool& failure_enabled() { return failure_flag(); }
std::size_t& failure_min_bytes() { return failure_threshold(); }

} // namespace algorithm_test_allocation

// 全局分配器替换（C++98 标准签名）：守卫关闭时等价于 ::operator new/delete。
void* operator new(std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  if (algorithm_test_allocation::failure_enabled()
      && size >= algorithm_test_allocation::failure_min_bytes())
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
  if (algorithm_test_allocation::failure_enabled()
      && size >= algorithm_test_allocation::failure_min_bytes())
    throw std::bad_alloc();
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0) throw std::bad_alloc();
  return memory;
}

void operator delete[](void* memory) throw()
{
  std::free(memory);
}
