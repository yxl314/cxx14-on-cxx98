// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：uninitialized_* / destroy（契约 docs/test-contract/memory.md 第 32~37 行）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 覆盖行：#32 #33 #34 #35 #36 #37。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>

namespace
{
  // 生命周期计数 + 可控构造异常：throw_after 为剩余允许构造次数（<0 表示不限）。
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

  // 计数型析构对象：每个实例在构造时领取一个槽位，析构时只给本槽位计数 +1。
  // 用于锁定 destroy 的可移植契约「区间内每个元素恰好析构一次」（memory#37）：
  // 重复析构 / 漏析构都会让槽位计数偏离 1。
  //
  // 本测试不再用「析构函数抛异常」验证异常透传：C++11 起析构函数默认 noexcept，
  // MSVC `/std:c++14` 下析构抛异常会直接 std::terminate（不可捕获、无法断言
  // 透传），g++ 严格扫描会报 `-Wc++11-compat` —— 跨编译器/跨标准不可移植。
  // 该契约边界（C++98 无隐式 noexcept，故 C++98 口径下析构异常确可透传）由
  // docs/test-contract/memory.md §7 登记；跨平台测试只锁可移植子集。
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

  // 供“fill 返回 void”的编译期断言使用：若 fill 返回非 void，赋值不成立。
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

// CONTRACT: memory:32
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
  EXPECT_EQ(6, Tracked::alive);        // 源 3 个 + 目标 3 个
  EXPECT_EQ(6, Tracked::constructed);   // 源 3 个 + 目标 3 个
  // 源对象不变。
  EXPECT_EQ(10, source[0].value);
  EXPECT_EQ(30, source[2].value);

  cxx14::destroy(dst, end);
  EXPECT_EQ(3, Tracked::destroyed);
  release_storage(dst);
}

// CONTRACT: memory:32
TEST(MemoryUninitialized, CopyExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked source[3];
  source[0].value = 1;
  source[1].value = 2;
  source[2].value = 3;

  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 2;   // 第 3 次拷贝构造抛
  EXPECT_THROW(cxx14::uninitialized_copy(source, source + 3, dst), int);

  // 已构造的 2 个必须被析构（2/2 配平），没有对象泄漏。
  EXPECT_EQ(2, Tracked::constructed - 3);   // 减去源 3 个
  EXPECT_EQ(2, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive - 3);         // 仅源对象存活
  // 源不变。
  EXPECT_EQ(3, source[2].value);
  release_storage(dst);
}

// CONTRACT: memory:32
// CONTRACT: memory:33
// CONTRACT: memory:34
// CONTRACT: memory:35
// CONTRACT: memory:36
TEST(MemoryUninitialized, EmptyRangesReturnResult)
{
  Tracked::reset();
  Tracked *dst = raw_storage(2);
  Tracked source[1];
  const int constructed_before = Tracked::constructed;   // 仅 source 一个

  // 空区间：返回目标末迭代器（= result）且不构造任何对象。
  EXPECT_EQ(dst, cxx14::uninitialized_copy(source, source, dst));
  EXPECT_EQ(dst, cxx14::uninitialized_copy_n(source, 0, dst));
  EXPECT_EQ(dst, cxx14::uninitialized_fill_n(dst, 0, source[0]));
  cxx14::uninitialized_fill(dst, dst, source[0]);   // 返回 void
  EXPECT_EQ(dst, cxx14::uninitialized_default_n(dst, 0));
  EXPECT_EQ(constructed_before, Tracked::constructed);

  release_storage(dst);
}

// CONTRACT: memory:33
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
  EXPECT_EQ(5, Tracked::alive);        // 源 3 个 + 目标 2 个

  cxx14::destroy(dst, end);
  EXPECT_EQ(2, Tracked::destroyed);
  release_storage(dst);
}

// CONTRACT: memory:33
TEST(MemoryUninitialized, CopyNExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked source[3];
  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 1;   // 第 2 次拷贝构造抛

  EXPECT_THROW(cxx14::uninitialized_copy_n(source, 3, dst), int);
  EXPECT_EQ(1, Tracked::destroyed);          // 已构造 1 个被析构
  EXPECT_EQ(0, Tracked::alive - 3);          // 仅源对象存活
  release_storage(dst);
}

// CONTRACT: memory:34
// CONTRACT: memory:35
TEST(MemoryUninitialized, FillAndFillNBasic)
{
  Tracked::reset();
  Tracked value;
  value.value = 8;

  Tracked *dst = raw_storage(3);
  // uninitialized_fill 返回 void：函数指针赋值即编译期返回类型断言。
  FillFn fill_fn = &cxx14::uninitialized_fill<Tracked *, Tracked>;
  ASSERT_TRUE(fill_fn != 0);
  fill_fn(dst, dst + 2, value);
  EXPECT_EQ(8, dst[0].value);
  EXPECT_EQ(8, dst[1].value);
  EXPECT_EQ(3, Tracked::alive);        // value 1 个 + 目标 2 个
  cxx14::destroy(dst, dst + 2);

  Tracked::reset();
  Tracked value2;
  value2.value = 9;
  Tracked *end = cxx14::uninitialized_fill_n(dst, 3, value2);
  EXPECT_EQ(dst + 3, end);
  EXPECT_EQ(9, dst[0].value);
  EXPECT_EQ(9, dst[1].value);
  EXPECT_EQ(9, dst[2].value);
  EXPECT_EQ(4, Tracked::alive);        // value2 1 个 + 目标 3 个
  cxx14::destroy(dst, end);
  EXPECT_EQ(3, Tracked::destroyed);
  release_storage(dst);
}

// CONTRACT: memory:34
TEST(MemoryUninitialized, FillExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked value;
  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 1;   // 第 2 次拷贝构造抛

  EXPECT_THROW(cxx14::uninitialized_fill(dst, dst + 3, value), int);
  EXPECT_EQ(1, Tracked::destroyed);          // 1/1 配平
  EXPECT_EQ(0, Tracked::alive - 1);          // 仅 value 存活
  release_storage(dst);
}

// CONTRACT: memory:35
TEST(MemoryUninitialized, FillNExceptionSafetyDestroysConstructed)
{
  Tracked::reset();
  Tracked value;
  Tracked *dst = raw_storage(3);
  Tracked::throw_after = 2;   // 第 3 次拷贝构造抛

  EXPECT_THROW(cxx14::uninitialized_fill_n(dst, 3, value), int);
  EXPECT_EQ(2, Tracked::destroyed);          // 2/2 配平
  EXPECT_EQ(0, Tracked::alive - 1);          // 仅 value 存活
  release_storage(dst);
}

// CONTRACT: memory:36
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
  Tracked::throw_after = 1;   // 第 2 次默认构造抛
  EXPECT_THROW(cxx14::uninitialized_default_n(dst, 3), int);
  EXPECT_EQ(1, Tracked::destroyed);          // 1/1 配平
  EXPECT_EQ(0, Tracked::alive);
  release_storage(dst);
}

// CONTRACT: memory:37
TEST(MemoryUninitialized, DestroyRangeAndDestroyN)
{
  Tracked::reset();
  Tracked *dst = raw_storage(3);
  Tracked *end = cxx14::uninitialized_default_n(dst, 3);
  EXPECT_EQ(3, Tracked::alive);

  cxx14::destroy(dst, end);
  EXPECT_EQ(3, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive);

  // destroy 空区间安全（无额外析构）。
  cxx14::destroy(dst, dst);
  EXPECT_EQ(3, Tracked::destroyed);

  // 析构后归还原始存储（只 destroy 不释放会泄漏）。
  release_storage(dst);

  // destroy_n 返回推进 n 后的迭代器。
  Tracked::reset();
  Tracked *dst2 = raw_storage(3);
  Tracked *end2 = cxx14::uninitialized_default_n(dst2, 3);
  Tracked *returned = cxx14::destroy_n(dst2, 3);
  EXPECT_EQ(dst2 + 3, returned);
  EXPECT_EQ(end2, returned);
  EXPECT_EQ(3, Tracked::destroyed);
  EXPECT_EQ(0, Tracked::alive);
  release_storage(dst2);

  // destroy 对区间内每个元素恰好调用一次析构（逐槽位计数直接观察，
  // 不依赖任何平台/编译器布局；见文件上方 CountedDtor 的可移植性说明）。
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

  // 空区间不触发额外析构（计数仍是 1/1/1，不变成 2）。
  cxx14::destroy(objects, objects);
  EXPECT_EQ(1, CountedDtor::destructed[0]);
  EXPECT_EQ(1, CountedDtor::destructed[1]);

  ::operator delete(static_cast<void *>(objects));
}
