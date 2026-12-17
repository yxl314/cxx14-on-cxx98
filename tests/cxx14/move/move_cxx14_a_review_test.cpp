// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · C++14 标准模式测试（1.0.7 A 复审）：trivial move / 数组 swap / 类 swap
// 与 C++14 std::move/std::swap 的可观察行为对拍。
//
// 对拍口径：A 行（classification/meta-extensions.csv 数据行 612/636/637）声明
// “平凡类型 move 即拷贝”“数组逐元素交换”“类/联合三档 move 感知交换与
// std::swap 语义等价”；用独立的 std 侧类型（`&&` 移动）与 cxx14 侧类型
// （tag 移动）比较交换结果与移动次数。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经
// 公开聚合头。

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <utility>

namespace
{

// cxx14 载体：tag 移动构造/赋值（与 std 的 && 移动一一对应）。
struct TagTracked
{
  int value;
  static int moves;

  TagTracked() : value(0) {}
  explicit TagTracked(int v) : value(v) {}
  TagTracked(const TagTracked& other) : value(other.value) {}
  TagTracked(const cxx14::tag<TagTracked>& other) : value(other.get().value)
  {
    other.get().value = -1;
    ++moves;
  }
  TagTracked& operator=(const TagTracked& other)
  {
    value = other.value;
    return *this;
  }
  TagTracked& operator=(const cxx14::tag<TagTracked>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    ++moves;
    return *this;
  }
};

int TagTracked::moves = 0;

// std 载体：`&&` 移动构造/赋值。
struct StdTracked
{
  int value;
  static int moves;

  StdTracked() : value(0) {}
  explicit StdTracked(int v) : value(v) {}
  StdTracked(const StdTracked& other) : value(other.value) {}
  StdTracked(StdTracked&& other) noexcept : value(other.value)
  {
    other.value = -1;
    ++moves;
  }
  StdTracked& operator=(const StdTracked& other)
  {
    value = other.value;
    return *this;
  }
  StdTracked& operator=(StdTracked&& other) noexcept
  {
    value = other.value;
    other.value = -1;
    ++moves;
    return *this;
  }
};

int StdTracked::moves = 0;

// 仅 tag 移动的类（验证 swap 不要求拷贝、能驱动 move-only 类型）。
struct MoveOnly
{
  int value;
  MoveOnly() : value(0) {}
  explicit MoveOnly(int v) : value(v) {}
  MoveOnly(const cxx14::tag<MoveOnly>& other) : value(other.get().value)
  {
    other.get().value = -1;
  }
  MoveOnly& operator=(const cxx14::tag<MoveOnly>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }

private:
  MoveOnly(const MoveOnly&);
  MoveOnly& operator=(const MoveOnly&);
};

} // namespace

// A 复审（行 612）：平凡类型 move 返回独立副本、源不变——与 std::move 消费后
// 的可观察行为一致。
TEST(MoveCxx14AReview, TrivialMoveCopiesAndSourceUnchanged)
{
  int source = 42;
  int copy = cxx14::move(source);
  EXPECT_EQ(source, 42);
  EXPECT_EQ(copy, 42);
  copy = 7;
  EXPECT_EQ(source, 42);

  double double_source = 3.5;
  double double_copy = cxx14::move(double_source);
  EXPECT_EQ(double_source, 3.5);
  EXPECT_EQ(double_copy, 3.5);

  int* pointer_source = &source;
  int* pointer_copy = cxx14::move(pointer_source);
  EXPECT_EQ(pointer_source, &source);
  EXPECT_EQ(pointer_copy, &source);

  // std 侧同形：int copy = std::move(source)（平凡类型即拷贝）。
  int std_source = 42;
  int std_copy = std::move(std_source);
  EXPECT_EQ(std_source, 42);
  EXPECT_EQ(std_copy, 42);
}

// A 复审（行 636/637）：数组逐元素交换、类类型三档交换（含移动次数）与
// std::swap 一致；自交换受保护。
TEST(MoveCxx14AReview, ArrayAndClassSwapMatchStdSwap)
{
  // 数组：逐元素交换（递归覆盖多维数组）。
  int actual_left[3] = {1, 2, 3};
  int actual_right[3] = {7, 8, 9};
  int expected_left[3] = {1, 2, 3};
  int expected_right[3] = {7, 8, 9};
  cxx14::swap(actual_left, actual_right);
  std::swap(expected_left, expected_right);
  for (int i = 0; i < 3; ++i)
  {
    EXPECT_EQ(actual_left[i], expected_left[i]);
    EXPECT_EQ(actual_right[i], expected_right[i]);
  }

  int actual_2d_left[2][2] = {{1, 2}, {3, 4}};
  int actual_2d_right[2][2] = {{5, 6}, {7, 8}};
  cxx14::swap(actual_2d_left, actual_2d_right);
  EXPECT_EQ(actual_2d_left[0][0], 5);
  EXPECT_EQ(actual_2d_left[1][1], 8);
  EXPECT_EQ(actual_2d_right[0][0], 1);
  EXPECT_EQ(actual_2d_right[1][1], 4);

  // 自交换数组：保持不变。
  cxx14::swap(actual_left, actual_left);
  EXPECT_EQ(actual_left[0], 7);
  EXPECT_EQ(actual_left[2], 9);

  // 类：结果与 std::swap 一致；移动次数一致（std::swap 语义：1 次移动构造 +
  // 2 次移动赋值）。
  TagTracked::moves = 0;
  StdTracked::moves = 0;
  TagTracked actual_first(1);
  TagTracked actual_second(2);
  cxx14::swap(actual_first, actual_second);
  StdTracked expected_first(1);
  StdTracked expected_second(2);
  std::swap(expected_first, expected_second);
  EXPECT_EQ(actual_first.value, expected_first.value);
  EXPECT_EQ(actual_second.value, expected_second.value);
  EXPECT_EQ(TagTracked::moves, StdTracked::moves);

  // 自交换类：保持不变（不依赖未定义的自移动赋值）。
  const int before = actual_first.value;
  cxx14::swap(actual_first, actual_first);
  EXPECT_EQ(actual_first.value, before);

  // move-only 类可交换（std::swap 对 move-only 类型同样合法）。
  MoveOnly move_first(3);
  MoveOnly move_second(4);
  cxx14::swap(move_first, move_second);
  EXPECT_EQ(move_first.value, 4);
  EXPECT_EQ(move_second.value, 3);
}
