// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>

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

TEST(MemorySmoke, DefaultDeleteAndMakeUniqueReachable)
{
  int *raw = new int(3);
  cxx14::default_delete<int> delete_int;
  delete_int(raw);

  int *raw_array = new int[2];
  raw_array[0] = 1;
  raw_array[1] = 2;
  cxx14::default_delete<int[]> delete_array;
  delete_array(raw_array);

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
  EXPECT_EQ(1, LifetimeTracked::destroyed);

  cxx14::unique_ptr<int> number(cxx14::make_unique<int>(7));
  EXPECT_EQ(7, *number);

  cxx14::unique_ptr<int> alias_number(cxx14::memory::make_unique<int>(9));
  EXPECT_EQ(9, *alias_number);
}

TEST(MemorySmoke, AggregationHeaderWorks)
{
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

  EXPECT_TRUE(memory_smartptr_first_include_smoke());
}
