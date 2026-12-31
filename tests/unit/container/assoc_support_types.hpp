// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_CONTAINER_ASSOC_SUPPORT_TYPES_HPP
#define CXX14_TESTS_UNIT_CONTAINER_ASSOC_SUPPORT_TYPES_HPP

#include <cstddef>
#include <stdexcept>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

namespace assoc_support
{

class Tracked
{
public:
  enum move_state
  {
    moved_from = -1
  };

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
  static int& tag_copies()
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
    tag_copies() = 0;
    assigns() = 0;
    tag_assigns() = 0;
  }

  Tracked() : value(0) { ++alive(); }

  explicit Tracked(int value_) : value(value_) { ++alive(); }

  Tracked(const Tracked& other) : value(other.value)
  {
    ++alive();
    ++copies();
  }

  Tracked(const cxx14::tag<Tracked>& other) : value(other.get().value)
  {
    ++alive();
    ++tag_copies();
    other.get().value = moved_from;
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

struct TrackedHash
{
  std::size_t operator()(const Tracked& key) const
  {
    return static_cast<std::size_t>(key.value < 0 ? -key.value : key.value);
  }
};

struct TrackedEq
{
  bool operator()(const Tracked& lhs, const Tracked& rhs) const
  {
    return lhs.value == rhs.value;
  }
};

class MoveKey
{
public:
  enum move_state
  {
    moved_from = -1
  };

  explicit MoveKey(int value_ = 0) : value(value_) { }

  MoveKey(const cxx14::tag<MoveKey>& other) : value(other.get().value)
  {
    other.get().value = moved_from;
  }

  MoveKey& operator=(const cxx14::tag<MoveKey>& other)
  {
    value = other.get().value;
    other.get().value = moved_from;
    return *this;
  }

  ~MoveKey() { }

  int value;

private:
  MoveKey(const MoveKey&);
  MoveKey& operator=(const MoveKey&);
};

inline bool operator<(const MoveKey& lhs, const MoveKey& rhs)
{
  return lhs.value < rhs.value;
}

inline bool operator==(const MoveKey& lhs, const MoveKey& rhs)
{
  return lhs.value == rhs.value;
}

struct MoveKeyHash
{
  std::size_t operator()(const MoveKey& key) const
  {
    return static_cast<std::size_t>(key.value);
  }
};

struct MoveKeyEq
{
  bool operator()(const MoveKey& lhs, const MoveKey& rhs) const
  {
    return lhs.value == rhs.value;
  }
};

struct Multi
{
  int v0;
  int v1;
  int v2;
  int v3;
  int v4;
  int v5;
  int v6;
  int v7;
  int argc;

  Multi() : v0(0), v1(0), v2(0), v3(0), v4(0), v5(0), v6(0), v7(0), argc(0) { }
  Multi(int a1)
    : v0(a1), v1(0), v2(0), v3(0), v4(0), v5(0), v6(0), v7(0), argc(1)
  {
  }
  Multi(int a1, int a2)
    : v0(a1), v1(a2), v2(0), v3(0), v4(0), v5(0), v6(0), v7(0), argc(2)
  {
  }
  Multi(int a1, int a2, int a3)
    : v0(a1), v1(a2), v2(a3), v3(0), v4(0), v5(0), v6(0), v7(0), argc(3)
  {
  }
  Multi(int a1, int a2, int a3, int a4)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(0), v5(0), v6(0), v7(0), argc(4)
  {
  }
  Multi(int a1, int a2, int a3, int a4, int a5)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(0), v6(0), v7(0), argc(5)
  {
  }
  Multi(int a1, int a2, int a3, int a4, int a5, int a6)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(a6), v6(0), v7(0), argc(6)
  {
  }
  Multi(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(a6), v6(a7), v7(0), argc(7)
  {
  }
  Multi(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : v0(a1), v1(a2), v2(a3), v3(a4), v4(a5), v5(a6), v6(a7), v7(a8), argc(8)
  {
  }
};

inline bool operator<(const Multi& lhs, const Multi& rhs)
{
  if (lhs.v0 != rhs.v0)
    return lhs.v0 < rhs.v0;
  if (lhs.v1 != rhs.v1)
    return lhs.v1 < rhs.v1;
  if (lhs.v2 != rhs.v2)
    return lhs.v2 < rhs.v2;
  if (lhs.v3 != rhs.v3)
    return lhs.v3 < rhs.v3;
  if (lhs.v4 != rhs.v4)
    return lhs.v4 < rhs.v4;
  if (lhs.v5 != rhs.v5)
    return lhs.v5 < rhs.v5;
  if (lhs.v6 != rhs.v6)
    return lhs.v6 < rhs.v6;
  return lhs.v7 < rhs.v7;
}

inline bool operator==(const Multi& lhs, const Multi& rhs)
{
  return lhs.v0 == rhs.v0 && lhs.v1 == rhs.v1 && lhs.v2 == rhs.v2
         && lhs.v3 == rhs.v3 && lhs.v4 == rhs.v4 && lhs.v5 == rhs.v5
         && lhs.v6 == rhs.v6 && lhs.v7 == rhs.v7;
}

inline bool operator!=(const Multi& lhs, const Multi& rhs)
{
  return !(lhs == rhs);
}

struct MultiHash
{
  std::size_t operator()(const Multi& key) const
  {
    return static_cast<std::size_t>(key.v0 * 31 + key.v1 * 17 + key.v2 * 7
                                    + key.v3);
  }
};

struct MultiEq
{
  bool operator()(const Multi& lhs, const Multi& rhs) const
  {
    return lhs == rhs;
  }
};

class Thrower
{
public:
  static int& copy_budget()
  {
    static int value = 0;
    return value;
  }
  static void arm(int copies) { copy_budget() = copies; }

  explicit Thrower(int value_ = 0) : value(value_) { }

  Thrower(const Thrower& other) : value(other.value)
  {
    if (copy_budget() <= 0)
      throw std::runtime_error("Thrower: copy budget exhausted");
    --copy_budget();
  }

  Thrower& operator=(const Thrower& other)
  {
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

class DefaultThrower
{
public:
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void arm(int constructions) { budget() = constructions; }

  DefaultThrower()
  {
    if (budget() <= 0)
      throw std::runtime_error("DefaultThrower: budget exhausted");
    --budget();
    value = 0;
  }

  explicit DefaultThrower(int value_) : value(value_) { }

  DefaultThrower(const DefaultThrower& other) : value(other.value) { }

  DefaultThrower(const cxx14::tag<DefaultThrower>& other)
    : value(other.get().value)
  {
    other.get().value = -1;
  }

  DefaultThrower& operator=(const DefaultThrower& other)
  {
    value = other.value;
    return *this;
  }

  DefaultThrower& operator=(const cxx14::tag<DefaultThrower>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }

  int value;
};

struct CountedLess
{
  int* calls;

  CountedLess() : calls(0) { }
  explicit CountedLess(int* counter) : calls(counter) { }

  bool operator()(int lhs, int rhs) const
  {
    if (calls)
      ++*calls;
    return lhs < rhs;
  }
};

struct StatefulLess
{
  int bias;

  StatefulLess() : bias(0) { }
  explicit StatefulLess(int bias_) : bias(bias_) { }

  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

struct TransparentLess
{
  typedef void is_transparent;

  template <typename T, typename U>
  bool operator()(const T& lhs, const U& rhs) const
  {
    return lhs < rhs;
  }
};

struct TaggedKey
{
  explicit TaggedKey(int key_value) : value(key_value) { }

  int value;
};

inline bool operator<(const TaggedKey& lhs, int rhs) { return lhs.value < rhs; }
inline bool operator<(int lhs, const TaggedKey& rhs) { return lhs < rhs.value; }
inline bool operator<(const TaggedKey& lhs, const TaggedKey& rhs)
{
  return lhs.value < rhs.value;
}
inline bool operator==(const TaggedKey& lhs, int rhs) { return lhs.value == rhs; }
inline bool operator==(int lhs, const TaggedKey& rhs) { return lhs == rhs.value; }

struct CountingHash
{
  int* calls;

  CountingHash() : calls(0) { }
  explicit CountingHash(int* counter) : calls(counter) { }

  std::size_t operator()(int key) const
  {
    if (calls)
      ++*calls;
    return static_cast<std::size_t>(key) * 2654435761u % 4294967291u;
  }
};

struct IdentityHash
{
  int* calls;

  IdentityHash() : calls(0) { }
  explicit IdentityHash(int* counter) : calls(counter) { }

  std::size_t operator()(int key) const
  {
    if (calls)
      ++*calls;
    return static_cast<std::size_t>(key);
  }
};

struct CountingEq
{
  int* calls;

  CountingEq() : calls(0) { }
  explicit CountingEq(int* counter) : calls(counter) { }

  bool operator()(int lhs, int rhs) const
  {
    if (calls)
      ++*calls;
    return lhs == rhs;
  }
};

struct StatefulHash
{
  int id;
  int* calls;

  StatefulHash() : id(0), calls(0) { }
  StatefulHash(int id_, int* counter) : id(id_), calls(counter) { }

  std::size_t operator()(int key) const
  {
    if (calls)
      ++*calls;
    return static_cast<std::size_t>(key + id * 1000);
  }
};

struct StatefulEq
{
  int id;
  int* calls;

  StatefulEq() : id(0), calls(0) { }
  StatefulEq(int id_, int* counter) : id(id_), calls(counter) { }

  bool operator()(int lhs, int rhs) const
  {
    if (calls)
      ++*calls;
    return lhs == rhs;
  }
};

}

#endif
