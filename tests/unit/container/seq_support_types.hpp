// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区测试辅助类型（纯 C++98，只依赖公开聚合头）。
//
// 这些类型用于把契约里「可观察语义」变成断言：
//   * Tracked     : 非平凡值类型，统计构造/析构/拷贝/载体移动次数（生命周期与泄漏）；
//   * MoveOnly    : 只有 tag 载体移动入口、无拷贝入口（move-only 边界）；
//   * Multi       : 0~8 元构造函数（emplace 元数矩阵）；
//   * Thrower     : 拷贝构造/拷贝赋值在预算用尽时抛异常（异常保证）；无 tag 入口，
//                   使 move_if_noexcept 回退拷贝（强制走可能抛异常的搬运路径）；
//   * DefaultThrower : 默认构造在预算用尽时抛异常（resize 增长回滚）；
//   * CountedLess : 可观察比较次数的严格弱序（sort/merge/比较复杂度）。
#ifndef CXX14_TESTS_UNIT_CONTAINER_SEQ_SUPPORT_TYPES_HPP
#define CXX14_TESTS_UNIT_CONTAINER_SEQ_SUPPORT_TYPES_HPP

#include <cstddef>
#include <stdexcept>

#include <cxx14/move/move.hpp>

namespace seq_support
{

// ---------------------------------------------------------------------------
// Tracked：非平凡值类型。
//   * 拷贝构造/拷贝赋值计数；
//   * tag 载体构造/赋值是「真实转移」：值搬到新对象，源对象 value 置 -1；
//   * alive 计数 = 构造 - 析构，用于断言容器不会泄漏/重复析构元素。
// ---------------------------------------------------------------------------
class Tracked
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& copies()
  {
    static int value = 0;
    return value;
  }
  static int& moves()
  {
    static int value = 0;
    return value;
  }
  static int& assigns()
  {
    static int value = 0;
    return value;
  }
  static int& tag_assigns()
  {
    static int value = 0;
    return value;
  }
  static void reset()
  {
    alive() = 0;
    copies() = 0;
    moves() = 0;
    assigns() = 0;
    tag_assigns() = 0;
  }

  enum move_state { moved_from = -1 };

  explicit Tracked(int value_ = 0) : value(value_) { ++alive(); }

  Tracked(const Tracked& other) : value(other.value)
  {
    ++alive();
    ++copies();
  }

  Tracked(const cxx14::tag<Tracked>& other) : value(other.get().value)
  {
    ++alive();
    ++moves();
    other.get().value = moved_from; // 真实转移的可观察痕迹
  }

  Tracked& operator=(const Tracked& other)
  {
    value = other.value;
    ++assigns();
    return *this;
  }

  Tracked& operator=(const cxx14::tag<Tracked>& other)
  {
    value = other.get().value;
    ++tag_assigns();
    other.get().value = moved_from;
    return *this;
  }

  ~Tracked() { --alive(); }

  int value;
};

inline bool operator==(const Tracked& lhs, const Tracked& rhs)
{
  return lhs.value == rhs.value;
}
inline bool operator!=(const Tracked& lhs, const Tracked& rhs)
{
  return !(lhs == rhs);
}
inline bool operator<(const Tracked& lhs, const Tracked& rhs)
{
  return lhs.value < rhs.value;
}
inline bool operator>(const Tracked& lhs, const Tracked& rhs)
{
  return rhs < lhs;
}

// ---------------------------------------------------------------------------
// MoveOnly：无公开拷贝入口，只能经 tag 载体移动（C++14 move-only 的 C++98 载体）。
// ---------------------------------------------------------------------------
class MoveOnly
{
public:
  explicit MoveOnly(int value_ = 0) : value(value_) { }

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

  ~MoveOnly() { }

  int value;

private:
  MoveOnly(const MoveOnly&);
  MoveOnly& operator=(const MoveOnly&);
};

// ---------------------------------------------------------------------------
// Multi：0~8 个 int 实参的构造函数族（emplace 元数上限的正向侧）。
// ---------------------------------------------------------------------------
struct Multi
{
  int v0, v1, v2, v3, v4, v5, v6, v7;
  int argc;

  Multi() : v0(0), v1(0), v2(0), v3(0), v4(0), v5(0), v6(0), v7(0), argc(0) { }
  Multi(int a1)
    : v0(a1), v1(0), v2(0), v3(0), v4(0), v5(0), v6(0), v7(0), argc(1) { }
  Multi(int a1, int a2)
    : v0(a1), v1(a2), v2(0), v3(0), v4(0), v5(0), v6(0), v7(0), argc(2) { }
  Multi(int a1, int a2, int a3)
    : v0(a1), v1(a2), v2(a3), v3(0), v4(0), v5(0), v6(0), v7(0), argc(3) { }
  Multi(int a1, int a2, int a3, int a4)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(0), v5(0), v6(0), v7(0), argc(4) { }
  Multi(int a1, int a2, int a3, int a4, int a5)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(0), v6(0), v7(0), argc(5) { }
  Multi(int a1, int a2, int a3, int a4, int a5, int a6)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(a6), v6(0), v7(0), argc(6) { }
  Multi(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(a6), v6(a7), v7(0), argc(7) { }
  Multi(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(a6), v6(a7), v7(a8), argc(8) { }
};

// ---------------------------------------------------------------------------
// Thrower：拷贝构造/拷贝赋值在预算用尽时抛 std::runtime_error。
// 没有 tag 入口 → move_if_noexcept 回退 const T&（搬运走可能抛的拷贝）。
// ---------------------------------------------------------------------------
class Thrower
{
public:
  static int& copy_budget()
  {
    static int value = 0;
    return value;
  }
  static int& assign_budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int copy_ops = 0, int assign_ops = 0)
  {
    copy_budget() = copy_ops;
    assign_budget() = assign_ops;
  }

  explicit Thrower(int value_ = 0) : value(value_) { }

  Thrower(const Thrower& other) : value(other.value)
  {
    if (copy_budget() <= 0)
      throw std::runtime_error("Thrower: copy budget exhausted");
    --copy_budget();
  }

  Thrower& operator=(const Thrower& other)
  {
    if (assign_budget() <= 0)
      throw std::runtime_error("Thrower: assign budget exhausted");
    --assign_budget();
    value = other.value;
    return *this;
  }

  int value;
};

inline bool operator==(const Thrower& lhs, const Thrower& rhs)
{
  return lhs.value == rhs.value;
}
inline bool operator<(const Thrower& lhs, const Thrower& rhs)
{
  return lhs.value < rhs.value;
}

// ---------------------------------------------------------------------------
// DefaultThrower：默认构造在预算用尽时抛异常；拷贝正常。
// ---------------------------------------------------------------------------
class DefaultThrower
{
public:
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int ops = 0) { budget() = ops; }

  DefaultThrower()
  {
    if (budget() <= 0)
      throw std::runtime_error("DefaultThrower: budget exhausted");
    --budget();
  }

  DefaultThrower(const DefaultThrower&) { }

  DefaultThrower& operator=(const DefaultThrower&) { return *this; }
};

// ---------------------------------------------------------------------------
// TagThrower：tag 载体构造在预算用尽时抛异常（节点构造回滚路径）。
// ---------------------------------------------------------------------------
class TagThrower
{
public:
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int ops = 0) { budget() = ops; }

  explicit TagThrower(int value_ = 0) : value(value_) { }

  TagThrower(const cxx14::tag<TagThrower>& other) : value(other.get().value)
  {
    if (budget() <= 0)
      throw std::runtime_error("TagThrower: tag ctor budget exhausted");
    --budget();
    other.get().value = -1;
  }

  TagThrower& operator=(const cxx14::tag<TagThrower>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }

  int value;
};

// ---------------------------------------------------------------------------
// ThrowingLess：比较预算用尽时抛异常（sort/merge 异常回滚路径）。
// ---------------------------------------------------------------------------
struct ThrowingLess
{
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int ops = 0) { budget() = ops; }

  bool operator()(int lhs, int rhs) const
  {
    if (budget() <= 0)
      throw std::runtime_error("ThrowingLess: compare budget exhausted");
    --budget();
    return lhs < rhs;
  }
};

// ---------------------------------------------------------------------------
// ThrowingValue：operator< 在预算用尽时抛异常（list::sort()/merge() 的
// 默认比较入口异常回滚路径；非模板比较器版本走 operator<）。
// ---------------------------------------------------------------------------
class ThrowingValue
{
public:
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int ops = 0) { budget() = ops; }

  explicit ThrowingValue(int value_ = 0) : value(value_) { }
  ThrowingValue(const ThrowingValue& other) : value(other.value) { }

  ThrowingValue& operator=(const ThrowingValue& other)
  {
    value = other.value;
    return *this;
  }

  int value;
};

inline bool operator<(const ThrowingValue& lhs, const ThrowingValue& rhs)
{
  if (ThrowingValue::budget() <= 0)
    throw std::runtime_error("ThrowingValue: compare budget exhausted");
  --ThrowingValue::budget();
  return lhs.value < rhs.value;
}

// ---------------------------------------------------------------------------
// CountedLess：记录比较次数的严格弱序（复杂度/排序稳定性辅助）。
// ---------------------------------------------------------------------------
struct CountedLess
{
  int* calls;

  explicit CountedLess(int* counter = 0) : calls(counter) { }

  bool operator()(int lhs, int rhs) const
  {
    if (calls)
      ++*calls;
    return lhs < rhs;
  }
};

// 适配器用的反向比较器（priority_queue 小顶堆）。
struct GreaterInt
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

} // namespace seq_support

#endif // CXX14_TESTS_UNIT_CONTAINER_SEQ_SUPPORT_TYPES_HPP
