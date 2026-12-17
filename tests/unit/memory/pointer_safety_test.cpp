// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：[util.dynamic.safety] 的 6 个公开名字（契约
// docs/test-contract/memory.md 第 45 行）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 覆盖行：#45（pointer_safety / get_pointer_safety / declare_reachable /
// undeclare_reachable / declare_no_pointers / undeclare_no_pointers）。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>

// CONTRACT: memory:45
TEST(PointerSafety, EnumConstantsAndComparison)
{
  // 枚举值 0/1/2 与 GCC 6.4 参考实现一致（scoped enum 的 C++98 载体）。
  EXPECT_EQ(0, static_cast<int>(cxx14::pointer_safety::relaxed));
  EXPECT_EQ(1, static_cast<int>(cxx14::pointer_safety::preferred));
  EXPECT_EQ(2, static_cast<int>(cxx14::pointer_safety::strict));

  // 枚举常量之间可比较（内层 enum 隐式转换），且严格弱序。
  EXPECT_TRUE(cxx14::pointer_safety::relaxed < cxx14::pointer_safety::preferred);
  EXPECT_TRUE(cxx14::pointer_safety::preferred < cxx14::pointer_safety::strict);
  EXPECT_TRUE(cxx14::pointer_safety::relaxed < cxx14::pointer_safety::strict);
  EXPECT_FALSE(cxx14::pointer_safety::strict < cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::preferred ==
              cxx14::pointer_safety::preferred);

  // 载体可默认构造，且默认值等于 relaxed（契约 #45 载体说明）。
  cxx14::pointer_safety defaulted;
  EXPECT_TRUE(defaulted == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety() == cxx14::pointer_safety::relaxed);
  EXPECT_FALSE(defaulted == cxx14::pointer_safety::preferred);

  // 由枚举常量构造（隐式转换）可用。
  cxx14::pointer_safety preferred = cxx14::pointer_safety::preferred;
  EXPECT_TRUE(preferred == cxx14::pointer_safety::preferred);
}

// CONTRACT: memory:45
TEST(PointerSafety, GetPointerSafetyIsRelaxed)
{
  // 本库只支持 relaxed pointer safety：get_pointer_safety() 恒返回 relaxed。
  EXPECT_TRUE(cxx14::pointer_safety::relaxed == cxx14::get_pointer_safety());
  EXPECT_FALSE(cxx14::pointer_safety::preferred == cxx14::get_pointer_safety());
  EXPECT_FALSE(cxx14::pointer_safety::strict == cxx14::get_pointer_safety());

  // 多次调用稳定（无隐藏状态）。
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::get_pointer_safety());
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety());
}

// CONTRACT: memory:45
TEST(PointerSafety, UndeclareReachableReturnsOriginalPointer)
{
  int value = 7;
  cxx14::declare_reachable(&value);
  int *returned = cxx14::undeclare_reachable(&value);
  EXPECT_EQ(&value, returned);
  EXPECT_EQ(7, *returned);

  // 对同一对象重复 declare/undeclare 仍是空操作且返回原指针。
  cxx14::declare_reachable(&value);
  cxx14::declare_reachable(&value);
  EXPECT_EQ(&value, cxx14::undeclare_reachable(&value));
  EXPECT_EQ(&value, cxx14::undeclare_reachable(&value));
}

// CONTRACT: memory:45
TEST(PointerSafety, DeclareReachableIsNoOp)
{
  int value = 3;
  cxx14::pointer_safety before = cxx14::get_pointer_safety();
  cxx14::declare_reachable(&value);
  cxx14::declare_reachable(&value);

  // 空操作：不改变指针安全模式，也不触碰对象。
  EXPECT_TRUE(before == cxx14::get_pointer_safety());
  EXPECT_EQ(3, value);
  value = 4;
  EXPECT_EQ(4, value);
}

// CONTRACT: memory:45
TEST(PointerSafety, NoPointersHooksAreNoOps)
{
  char buffer[8];
  for (int i = 0; i < 8; ++i)
    buffer[i] = static_cast<char>(i + 1);

  cxx14::pointer_safety before = cxx14::get_pointer_safety();
  cxx14::declare_no_pointers(buffer, sizeof(buffer));
  cxx14::declare_no_pointers(buffer + 2, 3);
  cxx14::undeclare_no_pointers(buffer, sizeof(buffer));
  cxx14::undeclare_no_pointers(buffer + 2, 3);
  // 空区间边界同样接受。
  cxx14::declare_no_pointers(buffer, 0);
  cxx14::undeclare_no_pointers(buffer, 0);

  // 空操作：不改变指针安全模式，缓冲区内容保持可读写。
  EXPECT_TRUE(before == cxx14::get_pointer_safety());
  EXPECT_EQ(1, static_cast<int>(buffer[0]));
  EXPECT_EQ(8, static_cast<int>(buffer[7]));
  buffer[0] = 42;
  EXPECT_EQ(42, static_cast<int>(buffer[0]));
}
