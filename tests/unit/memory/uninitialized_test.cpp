// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>

namespace
{
  struct Tracked
  {
    static int alive;
    static int constructed;
    static int destroyed;
    static int throw_after;
    static int value_seed;

    int value;
    Tracked() : value(value_seed) { construct(); }
    explicit Tracked(int v) : value(v) { construct(); }
    Tracked(const Tracked &other) : value(other.value) { construct(); }
    ~Tracked()
    {
      ++destroyed;
      --alive;
    }
    static void construct()
    {
      if (throw_after == 0)
        throw 7;
      if (throw_after > 0)
        --throw_after;
      ++alive;
      ++constructed;
    }
    static void reset()
    {
      alive = 0;
      constructed = 0;
      destroyed = 0;
      throw_after = -1;
      value_seed = 0;
    }
  };
  int Tracked::alive = 0;
  int Tracked::constructed = 0;
  int Tracked::destroyed = 0;
  int Tracked::throw_after = -1;
  int Tracked::value_seed = 0;

  struct CountedDtor
  {
    static int alive;
    static int destructed[4];
    static int next_slot;

    int slot;

    CountedDtor() : slot(next_slot++) { ++alive; }
    ~CountedDtor()
    {
      --alive;
      if (slot >= 0 && slot < 4)
        ++destructed[slot];
    }
    static void reset()
    {
      alive = 0;
      next_slot = 0;
      for (int i = 0; i < 4; ++i)
        destructed[i] = 0;
    }
  };
  int CountedDtor::alive = 0;
  int CountedDtor::destructed[4] = { 0, 0, 0, 0 };
  int CountedDtor::next_slot = 0;

  typedef void (*FillFn)(Tracked *, Tracked *, const Tracked &);

  Tracked *raw_storage(std::size_t count)
  {
    void *raw = ::operator new(sizeof(Tracked) * count);
    return static_cast<Tracked *>(raw);
  }

  void release_storage(Tracked *p)
  {
    ::operator delete(static_cast<void *>(p));
  }
}

TEST(MemoryUninitialized, CopyBasic)
{
  Tracked::reset();
  Tracked source[3];
  source[0].value = 10;
  source[1].value = 20;
  source[2].value = 30;

  Tracked *dst = raw_storage(3);
  Tracked *end = cxx14::uninitialized_copy(source, source + 3, dst);
  EXPECT_EQ(dst + 3, end);
  EXPECT_EQ(10, dst[0].value);
  EXPECT_EQ(20, dst[1].value);
  EXPECT_EQ(30, dst[2].value);
  EXPECT_EQ(6, Tracked::alive);
  EXPECT_EQ(6, Tracked::constructed);
  EXPECT_EQ(10, source[0].value);
  EXPECT_EQ(30, source[2].value);

  cxx14::destroy(dst, end);
  EXPECT_EQ(3, Tracked::destroyed);
  release_storage(dst);
}

TEST(MemoryUninitialized, CopyExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked source[3];
  source[0].value = 1;
  source[1].value = 2;
  source[2].value = 3;

  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 2;
  EXPECT_THROW(cxx14::uninitialized_copy(source, source + 3, dst), int);

  EXPECT_EQ(2, Tracked::constructed - 3);
  EXPECT_EQ(2, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive - 3);
  EXPECT_EQ(3, source[2].value);
  release_storage(dst);
}

TEST(MemoryUninitialized, EmptyRangesReturnResult)
{
  Tracked::reset();
  Tracked *dst = raw_storage(2);
  Tracked source[1];
  const int constructed_before = Tracked::constructed;

  EXPECT_EQ(dst, cxx14::uninitialized_copy(source, source, dst));
  EXPECT_EQ(dst, cxx14::uninitialized_copy_n(source, 0, dst));
  EXPECT_EQ(dst, cxx14::uninitialized_fill_n(dst, 0, source[0]));
  cxx14::uninitialized_fill(dst, dst, source[0]);
  EXPECT_EQ(dst, cxx14::uninitialized_default_n(dst, 0));
  EXPECT_EQ(constructed_before, Tracked::constructed);

  release_storage(dst);
}

TEST(MemoryUninitialized, CopyNBasic)
{
  Tracked::reset();
  Tracked source[3];
  source[0].value = 4;
  source[1].value = 5;
  source[2].value = 6;

  Tracked *dst = raw_storage(2);
  Tracked *end = cxx14::uninitialized_copy_n(source, 2, dst);
  EXPECT_EQ(dst + 2, end);
  EXPECT_EQ(4, dst[0].value);
  EXPECT_EQ(5, dst[1].value);
  EXPECT_EQ(5, Tracked::alive);

  cxx14::destroy(dst, end);
  EXPECT_EQ(2, Tracked::destroyed);
  release_storage(dst);
}

TEST(MemoryUninitialized, CopyNExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked source[3];
  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 1;

  EXPECT_THROW(cxx14::uninitialized_copy_n(source, 3, dst), int);
  EXPECT_EQ(1, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive - 3);
  release_storage(dst);
}

TEST(MemoryUninitialized, FillAndFillNBasic)
{
  Tracked::reset();
  Tracked value;
  value.value = 8;

  Tracked *dst = raw_storage(3);
  FillFn fill_fn = &cxx14::uninitialized_fill<Tracked *, Tracked>;
  ASSERT_TRUE(fill_fn != 0);
  fill_fn(dst, dst + 2, value);
  EXPECT_EQ(8, dst[0].value);
  EXPECT_EQ(8, dst[1].value);
  EXPECT_EQ(3, Tracked::alive);
  cxx14::destroy(dst, dst + 2);

  Tracked::reset();
  Tracked value2;
  value2.value = 9;
  Tracked *end = cxx14::uninitialized_fill_n(dst, 3, value2);
  EXPECT_EQ(dst + 3, end);
  EXPECT_EQ(9, dst[0].value);
  EXPECT_EQ(9, dst[1].value);
  EXPECT_EQ(9, dst[2].value);
  EXPECT_EQ(4, Tracked::alive);
  cxx14::destroy(dst, end);
  EXPECT_EQ(3, Tracked::destroyed);
  release_storage(dst);
}

TEST(MemoryUninitialized, FillExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked value;
  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 1;

  EXPECT_THROW(cxx14::uninitialized_fill(dst, dst + 3, value), int);
  EXPECT_EQ(1, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive - 1);
  release_storage(dst);
}

TEST(MemoryUninitialized, FillNExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked value;
  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 2;

  EXPECT_THROW(cxx14::uninitialized_fill_n(dst, 3, value), int);
  EXPECT_EQ(2, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive - 1);
  release_storage(dst);
}

TEST(MemoryUninitialized, DefaultNBasicAndExceptionSafety)
{
  Tracked::reset();
  Tracked *dst = raw_storage(3);

  Tracked *end = cxx14::uninitialized_default_n(dst, 3);
  EXPECT_EQ(dst + 3, end);
  EXPECT_EQ(3, Tracked::alive);
  EXPECT_EQ(3, Tracked::constructed);
  cxx14::destroy(dst, end);

  Tracked::reset();
  Tracked::throw_after = 1;
  EXPECT_THROW(cxx14::uninitialized_default_n(dst, 3), int);
  EXPECT_EQ(1, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive);
  release_storage(dst);
}

TEST(MemoryUninitialized, DestroyRangeAndDestroyN)
{
  Tracked::reset();
  Tracked *dst = raw_storage(3);
  Tracked *end = cxx14::uninitialized_default_n(dst, 3);
  EXPECT_EQ(3, Tracked::alive);

  cxx14::destroy(dst, end);
  EXPECT_EQ(3, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive);

  cxx14::destroy(dst, dst);
  EXPECT_EQ(3, Tracked::destroyed);

  release_storage(dst);

  Tracked::reset();
  Tracked *dst2 = raw_storage(3);
  Tracked *end2 = cxx14::uninitialized_default_n(dst2, 3);
  Tracked *returned = cxx14::destroy_n(dst2, 3);
  EXPECT_EQ(dst2 + 3, returned);
  EXPECT_EQ(end2, returned);
  EXPECT_EQ(3, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive);
  release_storage(dst2);

  CountedDtor::reset();
  CountedDtor *objects = static_cast<CountedDtor *>(
    ::operator new(sizeof(CountedDtor) * 3));
  (void)cxx14::uninitialized_default_n(objects, 3);
  EXPECT_EQ(3, CountedDtor::alive);
  EXPECT_EQ(0, CountedDtor::destructed[0]);
  EXPECT_EQ(0, CountedDtor::destructed[2]);

  cxx14::destroy(objects, objects + 3);
  EXPECT_EQ(0, CountedDtor::alive);
  EXPECT_EQ(1, CountedDtor::destructed[0]);
  EXPECT_EQ(1, CountedDtor::destructed[1]);
  EXPECT_EQ(1, CountedDtor::destructed[2]);

  cxx14::destroy(objects, objects);
  EXPECT_EQ(1, CountedDtor::destructed[0]);
  EXPECT_EQ(1, CountedDtor::destructed[1]);

  ::operator delete(static_cast<void *>(objects));
}
