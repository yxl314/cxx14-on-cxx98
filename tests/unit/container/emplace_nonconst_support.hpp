// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_CONTAINER_EMPLACE_NONCONST_SUPPORT_HPP
#define CXX14_TESTS_UNIT_CONTAINER_EMPLACE_NONCONST_SUPPORT_HPP

#include <cstddef>

namespace emplace_probe
{

class Probe
{
public:
  static const void*& last_source()
  {
    static const void* value = 0;
    return value;
  }
  static int& last_arity()
  {
    static int value = 0;
    return value;
  }
  static int& ref_ctors()
  {
    static int value = 0;
    return value;
  }
  static int& copy_ctors()
  {
    static int value = 0;
    return value;
  }
  static int& value_ctors()
  {
    static int value = 0;
    return value;
  }
  static void reset()
  {
    last_source() = 0;
    last_arity() = 0;
    ref_ctors() = 0;
    copy_ctors() = 0;
    value_ctors() = 0;
  }

  static void record_ref(const Probe& source, int arity)
  {
    ++ref_ctors();
    last_source() = &source;
    last_arity() = arity;
  }

  explicit Probe(int value_ = 0) : value(value_) { ++value_ctors(); }

  Probe(const Probe& other) : value(other.value) { ++copy_ctors(); }

  Probe(Probe& other) : value(other.value)
  { record_ref(other, 1); }

  Probe(Probe& other, int& a1) : value(other.value + a1)
  { record_ref(other, 2); }

  Probe(Probe& other, int& a1, int& a2) : value(other.value + a1 + a2)
  { record_ref(other, 3); }

  Probe(Probe& other, int& a1, int& a2, int& a3)
      : value(other.value + a1 + a2 + a3)
  { record_ref(other, 4); }

  Probe(Probe& other, int& a1, int& a2, int& a3, int& a4)
      : value(other.value + a1 + a2 + a3 + a4)
  { record_ref(other, 5); }

  Probe(Probe& other, int& a1, int& a2, int& a3, int& a4, int& a5)
      : value(other.value + a1 + a2 + a3 + a4 + a5)
  { record_ref(other, 6); }

  Probe(Probe& other, int& a1, int& a2, int& a3, int& a4, int& a5, int& a6)
      : value(other.value + a1 + a2 + a3 + a4 + a5 + a6)
  { record_ref(other, 7); }

  Probe(Probe& other, int& a1, int& a2, int& a3, int& a4, int& a5, int& a6,
        int& a7)
      : value(other.value + a1 + a2 + a3 + a4 + a5 + a6 + a7)
  { record_ref(other, 8); }

  ~Probe() { }

  int value;
};

inline bool operator<(const Probe& lhs, const Probe& rhs)
{
  return lhs.value < rhs.value;
}
inline bool operator==(const Probe& lhs, const Probe& rhs)
{
  return lhs.value == rhs.value;
}

struct ProbeHash
{
  std::size_t operator()(const Probe& probe) const
  { return static_cast<std::size_t>(probe.value); }
};

struct ProbeEqual
{
  bool operator()(const Probe& lhs, const Probe& rhs) const
  { return lhs.value == rhs.value; }
};

class Pool
{
public:
  explicit Pool(int id_ = 0) : id(id_) { }
  int id;
};

class Pooled
{
public:
  Pooled(Pool& pool_, int key_) : pool(pool_), key(key_) { }
  Pooled(const Pooled& other) : pool(other.pool), key(other.key) { }

  Pool& pool;
  int key;
};

class ThrowProbe
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset()
  {
    alive() = 0;
    budget() = 0;
  }

  static bool would_throw(int index)
  {
    if (budget() > 0)
      {
        --budget();
        return false;
      }
    (void)index;
    return true;
  }

  explicit ThrowProbe(int value_ = 0) : value(value_) { ++alive(); }

  ThrowProbe(const ThrowProbe& other) : value(other.value) { ++alive(); }

  ThrowProbe(ThrowProbe& other) : value(other.value)
  {
    if (would_throw(0))
      throw 1;
    ++alive();
  }

  ThrowProbe(ThrowProbe& other, int& a1) : value(other.value + a1)
  {
    if (would_throw(1))
      throw 1;
    ++alive();
  }

  ThrowProbe(const ThrowProbe& other, int& a1) : value(other.value + a1)
  {
    if (would_throw(2))
      throw 1;
    ++alive();
  }

  ~ThrowProbe() { --alive(); }

  int value;
};

inline bool operator<(const ThrowProbe& lhs, const ThrowProbe& rhs)
{
  return lhs.value < rhs.value;
}
inline bool operator==(const ThrowProbe& lhs, const ThrowProbe& rhs)
{
  return lhs.value == rhs.value;
}

struct ThrowProbeHash
{
  std::size_t operator()(const ThrowProbe& probe) const
  { return static_cast<std::size_t>(probe.value); }
};

struct ThrowProbeEqual
{
  bool operator()(const ThrowProbe& lhs, const ThrowProbe& rhs) const
  { return lhs.value == rhs.value; }
};

}

#endif
