// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · C++14 标准模式测试（铁面整改 R12）：标准惯用法
// `using std::swap; swap(a, b)` 对 cxx14 类左值经 ADL 命中 cxx14::swap，
// 不产生与 std::swap 的二义；交换结果与 std 同类左值对拍（原 C++98 测试
// tests/unit/cxx14/ref_boundary_test.cpp 中的 using std::swap 用例迁入）。
//
// 对拍口径：C++14 下 `using std::swap; swap(a, b)` 合法；cxx14 侧与 std 侧
// 交换后内容一致。
//
// 编译标准：-std=c++14；只经公开聚合头。

#include <cxx14/container/container.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <utility>
#include <vector>

TEST(MoveCxx14StdSwap, UsingStdSwapAdlOnCxx14Lvalues)
{
  cxx14::vector<int> left_vector(2, 1);
  cxx14::vector<int> right_vector(2, 2);
  std::vector<int> std_left_vector(2, 1);
  std::vector<int> std_right_vector(2, 2);
  {
    using std::swap;
    swap(left_vector, right_vector);
    swap(std_left_vector, std_right_vector);
  }
  EXPECT_EQ(2, left_vector[0]);
  EXPECT_EQ(1, right_vector[0]);
  EXPECT_EQ(std_left_vector[0], left_vector[0]);
  EXPECT_EQ(std_right_vector[0], right_vector[0]);

  cxx14::unique_ptr<int> left_pointer(new int(3));
  cxx14::unique_ptr<int> right_pointer(new int(4));
  std::unique_ptr<int> std_left_pointer(new int(3));
  std::unique_ptr<int> std_right_pointer(new int(4));
  {
    using std::swap;
    swap(left_pointer, right_pointer);
    swap(std_left_pointer, std_right_pointer);
  }
  ASSERT_TRUE(left_pointer.get() != 0);
  ASSERT_TRUE(right_pointer.get() != 0);
  EXPECT_EQ(4, *left_pointer);
  EXPECT_EQ(3, *right_pointer);
  EXPECT_EQ(*std_left_pointer, *left_pointer);
  EXPECT_EQ(*std_right_pointer, *right_pointer);
}
