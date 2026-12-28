// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>

namespace
{
  struct AddressHijacker
  {
    int value;
    AddressHijacker() : value(0) { }
    AddressHijacker *operator&() { return 0; }
  };

  int cv_kind(int *) { return 1; }
  int cv_kind(const int *) { return 2; }

  int volatile_kind(int *) { return 1; }
  int volatile_kind(volatile int *) { return 2; }

  bool aligned_to(const void *p, std::size_t alignment)
  {
    return reinterpret_cast<std::size_t>(p) % alignment == 0;
  }
}

TEST(MemoryAlign, AlignsWithinBufferAndUpdatesSpace)
{
  char buffer[256];
  char *base = buffer + 1;
  void *ptr = base;
  std::size_t space = 200;

  void *result = cxx14::align(16, 8, ptr, space);
  ASSERT_TRUE(result != 0);
  EXPECT_EQ(result, ptr);
  EXPECT_TRUE(aligned_to(ptr, 16));
  EXPECT_TRUE(static_cast<char *>(ptr) >= base);
  EXPECT_TRUE(static_cast<char *>(ptr) < base + 200);
  EXPECT_EQ(static_cast<std::size_t>(200)
              - static_cast<std::size_t>(static_cast<char *>(ptr) - base),
            space);
}

TEST(MemoryAlign, ExactFitSucceeds)
{
  char buffer[256];
  char *base = buffer + 1;
  void *ptr = base;
  const std::size_t overhead =
      (16u - reinterpret_cast<std::size_t>(base) % 16u) % 16u;
  std::size_t space = overhead + 8;

  void *result = cxx14::align(16, 8, ptr, space);
  ASSERT_TRUE(result != 0);
  EXPECT_EQ(static_cast<void *>(base + overhead), result);
  EXPECT_TRUE(aligned_to(ptr, 16));
  EXPECT_EQ(static_cast<std::size_t>(8), space);
}

TEST(MemoryAlign, InsufficientSpaceFailsWithoutMutation)
{
  char buffer[256];
  char *base = buffer + 1;
  void *ptr = base;
  const std::size_t overhead =
      (16u - reinterpret_cast<std::size_t>(base) % 16u) % 16u;
  std::size_t space = overhead + 7;

  void *result = cxx14::align(16, 8, ptr, space);
  EXPECT_EQ(static_cast<void *>(0), result);
  EXPECT_EQ(static_cast<void *>(base), ptr);
  EXPECT_EQ(overhead + 7, space);
}

TEST(MemoryAlign, NonPowerOfTwoIsDocumentedBoundary)
{
  char buffer[256];
  char *base = buffer + 1;
  void *ptr = base;
  std::size_t space = 256;

  void *result_three = cxx14::align(3, 8, ptr, space);
  EXPECT_EQ(static_cast<void *>(0), result_three);
  EXPECT_EQ(static_cast<void *>(base), ptr);
  EXPECT_EQ(static_cast<std::size_t>(256), space);

  void *result_zero = cxx14::align(0, 8, ptr, space);
  EXPECT_EQ(static_cast<void *>(0), result_zero);
  EXPECT_EQ(static_cast<void *>(base), ptr);
  EXPECT_EQ(static_cast<std::size_t>(256), space);
}

TEST(MemoryAlign, AddressWrapAroundIsRejected)
{
  void *ptr = reinterpret_cast<void *>(static_cast<std::size_t>(-8));
  void *original = ptr;
  std::size_t space = 64;

  void *result = cxx14::align(16, 8, ptr, space);
  EXPECT_EQ(static_cast<void *>(0), result);
  EXPECT_EQ(original, ptr);
  EXPECT_EQ(static_cast<std::size_t>(64), space);
}

TEST(MemoryAlign, AlignmentOneIsNoOp)
{
  char buffer[256];
  char *base = buffer + 3;
  void *ptr = base;
  std::size_t space = 100;

  void *result = cxx14::align(1, 10, ptr, space);
  EXPECT_EQ(static_cast<void *>(base), result);
  EXPECT_EQ(static_cast<void *>(base), ptr);
  EXPECT_EQ(static_cast<std::size_t>(100), space);
}

TEST(MemoryAlign, ReturnedBlockIsUsable)
{
  char buffer[256];
  void *ptr = buffer;
  std::size_t space = 256;
  void *result = cxx14::align(16, sizeof(int) * 4, ptr, space);
  ASSERT_TRUE(result != 0);
  EXPECT_TRUE(aligned_to(result, 16));

  int *values = static_cast<int *>(result);
  for (int i = 0; i < 4; ++i)
    values[i] = i * i;
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(9, values[3]);
  EXPECT_EQ(14, values[0] + values[1] + values[2] + values[3]);
}

TEST(MemoryAddressof, AddressOfPlainObject)
{
  int value = 3;
  EXPECT_EQ(&value, cxx14::addressof(value));
  int &reference = value;
  EXPECT_EQ(&value, cxx14::addressof(reference));

  int storage[2];
  storage[0] = 4;
  storage[1] = 6;
  EXPECT_EQ(storage, cxx14::addressof(storage[0]));
  EXPECT_EQ(storage + 1, cxx14::addressof(storage[1]));
  EXPECT_EQ(6, *cxx14::addressof(storage[1]));
}

TEST(MemoryAddressof, AddressOfBypassesOverloadedOperator)
{
  AddressHijacker storage[2];
  storage[0].value = 1;
  storage[1].value = 2;
  EXPECT_EQ(static_cast<AddressHijacker *>(0), &storage[0]);

  AddressHijacker *p = cxx14::addressof(storage[0]);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage), p);
  EXPECT_EQ(1, p->value);

  AddressHijacker *q = cxx14::addressof(storage[1]);
  EXPECT_TRUE(q != 0);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage + 1), q);
  EXPECT_EQ(2, q->value);
}

TEST(MemoryAddressof, ConstObjectsKeepCv)
{
  const int value = 11;
  const int *p = cxx14::addressof(value);
  EXPECT_EQ(&value, p);
  EXPECT_EQ(11, *p);
  EXPECT_EQ(2, cv_kind(cxx14::addressof(value)));

  int mutable_value = 12;
  EXPECT_EQ(1, cv_kind(cxx14::addressof(mutable_value)));
}

TEST(MemoryAddressof, VolatileObjectsKeepCv)
{
  volatile int value = 5;
  volatile int *p = cxx14::addressof(value);
  EXPECT_TRUE(p == &value);
  EXPECT_EQ(2, volatile_kind(cxx14::addressof(value)));

  int plain_value = 17;
  EXPECT_EQ(1, volatile_kind(cxx14::addressof(plain_value)));

  *cxx14::addressof(value) = 13;
  EXPECT_EQ(13, value);
}
