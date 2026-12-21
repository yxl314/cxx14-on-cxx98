// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试的全局分配失败注入（辅助 TU，被 <stem>_*.cpp 规则链接进
// shared_ptr_test 目标，不单独注册 CTest）。
//
// 为什么单独成 TU：GCC 的 -Wmismatched-new-delete（≥14）会把「替换全局
// operator delete 内联后调 free」与库头内联 delete 表达式误配（把 new 得到的内存
// 交给 free），严格档 -Werror 下中断构建；替换函数体放在独立 TU 时不参与该内联
// 分析。守卫关闭时等价于 ::operator new/delete；打开后下一次分配抛 bad_alloc，
// 用于验证 shared_ptr(Y*) 的强保证「控制块分配失败时 delete p」。
//
// 本 TU 替换全局 operator new/delete：sanitizer 构建下与 ASan/TSan C++ runtime
// 的同名符号冲突，由 CMake 选项 CXX14_SANITIZER_SAFE 在注册层整 TU 排除本测试
// 目标（不是仅链接层排除）。

#include <cstddef>
#include <cstdlib>
#include <new>

#include "support/allocator_replacement_spec.hpp"

namespace
{
  bool& allocation_failure_armed_impl()
  {
    static bool armed = false;
    return armed;
  }
} // namespace

bool& allocation_failure_armed()
{
  return allocation_failure_armed_impl();
}

void* operator new(std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  if (allocation_failure_armed())
    {
      allocation_failure_armed() = false;
      throw std::bad_alloc();
    }
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0)
    throw std::bad_alloc();
  return memory;
}

void operator delete(void* pointer) throw()
{
  std::free(pointer);
}
