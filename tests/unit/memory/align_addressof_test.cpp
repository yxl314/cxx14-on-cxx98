// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：align / addressof（契约 docs/test-contract/memory.md 第 30、31 行）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 覆盖行：#30（7 用例）#31（4 用例）。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>

namespace
{
  // 重载一元 operator& 的类型：addressof 必须返回真实地址。
  struct AddressHijacker
  {
    int value;
    AddressHijacker() : value(0) { }
    AddressHijacker *operator&() { return 0; }
  };

  // 通过重载决议观察 addressof 返回的精确 cv 类型（1 = T*，2 = const T*）。
  int cv_kind(int *) { return 1; }
  int cv_kind(const int *) { return 2; }

  int volatile_kind(int *) { return 1; }
  int volatile_kind(volatile int *) { return 2; }

  bool aligned_to(const void *p, std::size_t alignment)
  {
    return reinterpret_cast<std::size_t>(p) % alignment == 0;
  }
}

// CONTRACT: memory:30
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
  // space 只扣“对齐开销”（ptr 推进的字节数），不扣 size。
  EXPECT_EQ(static_cast<std::size_t>(200)
              - static_cast<std::size_t>(static_cast<char *>(ptr) - base),
            space);
}

// CONTRACT: memory:30
TEST(MemoryAlign, ExactFitSucceeds)
{
  // [ptr, ptr+space) 内：对齐开销 + size=8 恰好用尽 → 必须成功。
  // 对齐开销随栈上 char 数组的实际地址变化（char 数组不保证 16 对齐），
  // 因此按真实地址计算，不硬编码「buffer 对齐时 buffer+16」。
  char buffer[256];
  char *base = buffer + 1;
  void *ptr = base;
  const std::size_t overhead =
      (16u - reinterpret_cast<std::size_t>(base) % 16u) % 16u;
  std::size_t space = overhead + 8;   // 对齐开销 + size → 精确边界

  void *result = cxx14::align(16, 8, ptr, space);
  ASSERT_TRUE(result != 0);
  EXPECT_EQ(static_cast<void *>(base + overhead), result);
  EXPECT_TRUE(aligned_to(ptr, 16));
  EXPECT_EQ(static_cast<std::size_t>(8), space);   // 精确余量，未多扣 size
}

// CONTRACT: memory:30
TEST(MemoryAlign, InsufficientSpaceFailsWithoutMutation)
{
  char buffer[256];
  char *base = buffer + 1;
  void *ptr = base;
  const std::size_t overhead =
      (16u - reinterpret_cast<std::size_t>(base) % 16u) % 16u;
  std::size_t space = overhead + 7;   // 比精确边界少 1 字节

  void *result = cxx14::align(16, 8, ptr, space);
  EXPECT_EQ(static_cast<void *>(0), result);
  EXPECT_EQ(static_cast<void *>(base), ptr);                // 失败不改 ptr
  EXPECT_EQ(overhead + 7, space);                          // 失败不改 space
}

// CONTRACT: memory:30
TEST(MemoryAlign, NonPowerOfTwoIsDocumentedBoundary)
{
  // 契约 B 边界：非 2 的幂 / 0 alignment 属 UB，本库文档化返回空且不改参数。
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

// CONTRACT: memory:30
TEST(MemoryAlign, AddressWrapAroundIsRejected)
{
  // 契约 B 边界：地址回绕防御分支返回空且不改参数。
  void *ptr = reinterpret_cast<void *>(static_cast<std::size_t>(-8));
  void *original = ptr;
  std::size_t space = 64;

  void *result = cxx14::align(16, 8, ptr, space);
  EXPECT_EQ(static_cast<void *>(0), result);
  EXPECT_EQ(original, ptr);
  EXPECT_EQ(static_cast<std::size_t>(64), space);
}

// CONTRACT: memory:30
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

// CONTRACT: memory:30
TEST(MemoryAlign, ReturnedBlockIsUsable)
{
  // 成功时返回的地址可安全当作 size 字节的存储使用。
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

// CONTRACT: memory:31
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

// CONTRACT: memory:31
TEST(MemoryAddressof, AddressOfBypassesOverloadedOperator)
{
  AddressHijacker storage[2];
  storage[0].value = 1;
  storage[1].value = 2;
  // 前置事实：operator& 确实被重载成返回空指针。
  EXPECT_EQ(static_cast<AddressHijacker *>(0), &storage[0]);

  AddressHijacker *p = cxx14::addressof(storage[0]);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage), p);
  EXPECT_EQ(1, p->value);

  AddressHijacker *q = cxx14::addressof(storage[1]);
  EXPECT_TRUE(q != 0);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage + 1), q);
  EXPECT_EQ(2, q->value);
}

// CONTRACT: memory:31
TEST(MemoryAddressof, ConstObjectsKeepCv)
{
  const int value = 11;
  const int *p = cxx14::addressof(value);
  EXPECT_EQ(&value, p);
  EXPECT_EQ(11, *p);
  // cv 保留：调用参数必须匹配 const int* 重载。
  EXPECT_EQ(2, cv_kind(cxx14::addressof(value)));

  int mutable_value = 12;
  EXPECT_EQ(1, cv_kind(cxx14::addressof(mutable_value)));
}

// CONTRACT: memory:31
TEST(MemoryAddressof, VolatileObjectsKeepCv)
{
  volatile int value = 5;
  volatile int *p = cxx14::addressof(value);
  // gtest 1.8 无法打印 volatile 指针，用布尔比较避免格式化分支。
  EXPECT_TRUE(p == &value);
  // cv 保留：调用参数必须匹配 volatile int* 重载。
  EXPECT_EQ(2, volatile_kind(cxx14::addressof(value)));

  // 非 volatile 对象走另一个（1）重载：证明探针本身有区分能力。
  int plain_value = 17;
  EXPECT_EQ(1, volatile_kind(cxx14::addressof(plain_value)));

  *cxx14::addressof(value) = 13;
  EXPECT_EQ(13, value);
}
