// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 测试辅助：emplace 非 const 左值引用转发（B8）的可观察构造来源载体。
//
// 目的：把“元素到底用什么 value category 的实参构造”变成可断言量——
//   * 非 const 左值引用构造（下称“引用构造”）记录被绑定实参的地址；
//   * const 左值/临时量走拷贝构造（记录拷贝次数）；
//   * 引用成员载体记录成员最终绑定的对象地址；
//   * 抛异常构造器记录存活对象数，证明异常路径无泄漏。
// 纯 C++98，只依赖公开聚合头；无平台/编译器分支。
#ifndef CXX14_TESTS_UNIT_CONTAINER_EMPLACE_NONCONST_SUPPORT_HPP
#define CXX14_TESTS_UNIT_CONTAINER_EMPLACE_NONCONST_SUPPORT_HPP

#include <cstddef>

namespace emplace_probe
{

// ---------------------------------------------------------------------------
// Probe：0~8 元定长构造的“可观察构造来源”载体。
//   * Probe(Probe&...) 记录绑定源地址与元数（引用构造）；
//   * Probe(const Probe&) 记录拷贝（const 左值 / 临时量 / 容器搬运）；
//   * 其余实参为 int&，参与加和以便区分不同元数。
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// Pool / Pooled：模拟“节点池”——元素构造函数要求 **非 const 引用** 的池对象，
// 并把池引用存为成员；非 const 引用成员场景由 &element.pool == &pool 断言。
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// ThrowProbe：引用构造在预算耗尽时抛异常，存活计数证明异常路径无泄漏。
// ---------------------------------------------------------------------------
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

} // namespace emplace_probe

#endif // CXX14_TESTS_UNIT_CONTAINER_EMPLACE_NONCONST_SUPPORT_HPP
