// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：聚合头自足性与 default_delete/make_unique 可达性（契约
// docs/test-contract/memory.md 第 41、42 行）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 本 TU 只包含 <cxx14/memory/memory.hpp>（memory-first 包含顺序）；另一种包含
// 顺序（smart_ptr-first）由同目录辅助 TU memory_smoke_test_tu2.cpp 覆盖，两个
// 顺序都必须提供同一批名字。
//
// 覆盖行：#41 #42。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>

// 辅助 TU（smart_ptr 先包含）导出的冒烟函数；不单独注册 CTest。
bool memory_smartptr_first_include_smoke();

namespace
{
  struct LifetimeTracked
  {
    static int alive;
    static int destroyed;
    LifetimeTracked() { ++alive; }
    LifetimeTracked(const LifetimeTracked &) { ++alive; }
    ~LifetimeTracked()
    {
      --alive;
      ++destroyed;
    }
  };
  int LifetimeTracked::alive = 0;
  int LifetimeTracked::destroyed = 0;
}

// CONTRACT: memory:41
TEST(MemorySmoke, DefaultDeleteAndMakeUniqueReachable)
{
  // default_delete<T>：单次 delete 语义（智能指针所有权释放）。
  int *raw = new int(3);
  cxx14::default_delete<int> delete_int;
  delete_int(raw);

  // default_delete<T[]>：数组释放（数组 delete 与单对象 delete 不同重载）。
  int *raw_array = new int[2];
  raw_array[0] = 1;
  raw_array[1] = 2;
  cxx14::default_delete<int[]> delete_array;
  delete_array(raw_array);

  // make_unique<T>(...)：返回 unique_ptr，且只 delete 一次（析构计数）。
  LifetimeTracked::alive = 0;
  LifetimeTracked::destroyed = 0;
  {
    cxx14::unique_ptr<LifetimeTracked> owned(
      cxx14::make_unique<LifetimeTracked>());
    ASSERT_TRUE(owned.get() != 0);
    EXPECT_EQ(1, LifetimeTracked::alive);
    EXPECT_EQ(0, LifetimeTracked::destroyed);
  }
  EXPECT_EQ(0, LifetimeTracked::alive);
  EXPECT_EQ(1, LifetimeTracked::destroyed);   // 单次 delete

  // unique_ptr + make_unique<int> 的值语义（聚合头转发后名字可用）。
  cxx14::unique_ptr<int> number(cxx14::make_unique<int>(7));
  EXPECT_EQ(7, *number);

  // 同一批名字也经 cxx14::memory:: 命名空间暴露（memory.hpp / unique_ptr.hpp 转发）。
  cxx14::unique_ptr<int> alias_number(cxx14::memory::make_unique<int>(9));
  EXPECT_EQ(9, *alias_number);
}

// CONTRACT: memory:42
TEST(MemorySmoke, AggregationHeaderWorks)
{
  // 只包含聚合头即可使用全部公开面：allocator 族 / traits / pointer_traits /
  // addressof / uninitialized_* / destroy / uses_allocator / pointer_safety。
  cxx14::allocator<int> alloc;
  int *p = alloc.allocate(1);
  ASSERT_TRUE(p != 0);
  alloc.construct(p, 21);
  EXPECT_EQ(21, *p);
  alloc.destroy(p);
  alloc.deallocate(p, 1);

  EXPECT_TRUE((cxx14::is_same<
               cxx14::allocator_traits<cxx14::allocator<int> >::value_type,
               int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<int *>::element_type, int>::value));

  int value = 4;
  EXPECT_EQ(&value, cxx14::addressof(value));

  int storage[1];
  int *end = cxx14::uninitialized_fill_n(storage, 1, 6);
  EXPECT_EQ(storage + 1, end);
  EXPECT_EQ(6, storage[0]);
  EXPECT_EQ(storage + 1, cxx14::destroy_n(storage, 1));

  EXPECT_FALSE((cxx14::uses_allocator<LifetimeTracked,
                                      cxx14::allocator<int> >::value));
  EXPECT_TRUE(cxx14::pointer_safety::relaxed == cxx14::get_pointer_safety());

  // 另一包含顺序（smart_ptr-first）下名字唯一且语义一致。
  EXPECT_TRUE(memory_smartptr_first_include_smoke());
}
