// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 聚合头自足性辅助 TU：与 memory_smoke_test.cpp 相反的包含顺序
// （smart_ptr 先包含，再包含 memory）。链接进 memory_smoke_test 目标，
// 不单独注册为 CTest。
//
// 契约 #42：聚合头与 smart_ptr 任一 include 顺序下名字唯一、同一批公开面可用。

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/memory/memory.hpp>

namespace
{
  struct SmokeLifetime
  {
    static int alive;
    static int destroyed;
    SmokeLifetime() { ++alive; }
    SmokeLifetime(const SmokeLifetime &) { ++alive; }
    ~SmokeLifetime()
    {
      --alive;
      ++destroyed;
    }
  };
  int SmokeLifetime::alive = 0;
  int SmokeLifetime::destroyed = 0;
}

bool memory_smartptr_first_include_smoke()
{
  cxx14::allocator<int> alloc;
  int *p = alloc.allocate(1);
  if (p == 0)
    return false;
  alloc.construct(p, 5);
  const bool value_ok = (*p == 5);
  alloc.destroy(p);
  alloc.deallocate(p, 1);

  bool unique_ok = false;
  {
    // smart_ptr 先包含时，make_unique/default_delete 由 smart_ptr 提供实体，
    // memory.hpp 只做 using 转发；两个模块的名字必须同时可用且不重定义。
    cxx14::unique_ptr<int> owned(cxx14::make_unique<int>(7));
    unique_ok = (*owned == 7);

    cxx14::unique_ptr<int> memory_owned(cxx14::memory::make_unique<int>(8));
    unique_ok = unique_ok && (*memory_owned == 8);

    cxx14::unique_ptr<SmokeLifetime> lifetime(
      cxx14::make_unique<SmokeLifetime>());
    unique_ok = unique_ok && (lifetime.get() != 0);
  }

  cxx14::default_delete<int> delete_int;
  delete_int(new int(2));
  cxx14::default_delete<int[]> delete_array;
  delete_array(new int[2]);

  // unique_ptr 析构只 delete 一次。
  const bool lifetime_ok =
    (SmokeLifetime::alive == 0) && (SmokeLifetime::destroyed == 1);

  return value_ok && unique_ok && lifetime_ok;
}
