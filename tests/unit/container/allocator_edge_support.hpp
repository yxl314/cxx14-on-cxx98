// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 半区测试辅助分配器 —— R2 覆盖率收口：POC-CA 边与强异常保证口径。
//
// 只提供三件测试载体（纯 C++98，只依赖公开聚合头）：
//   * PoccaAlloc        : 有状态分配器（id 判等、POC-CA=true、is_always_equal 为假、
//                         非平凡析构函数）。用于覆盖 [container.requirements.general]/9
//                         的「实例相等 / 实例不等」两臂，以及实例不等的整体替换路径；
//                         析构函数非平凡使范围退出处的 allocator 析构调用进入
//                         gcov 行映射（vector 拷贝赋值的分支块收尾行）。
//                         armed 时拷贝赋值抛异常（allocator 契约外形态，仅用于
//                         触发 vector 拷贝赋值中 _S_on_copy 的 catch 回滚路径）。
//   * StatelessPoccaAlloc : 空类分配器（POC-CA=true、is_empty 为真 → is_always_equal
//                         为真、实例恒相等）。用于覆盖「!always_equal 为假」臂：
//                         跳过实例比较直接传播分配器（vector/deque/list/forward_list
//                         与 vector<bool> 的同型条件）。
//   * ThrowingCopy / PoisonAssign : 元素侧异常注入。ThrowingCopy 拷贝构造预算耗尽
//                         抛异常（vector 拷贝赋值按源实例构造副本时的回滚 catch）；
//                         PoisonAssign 对指定毒值的拷贝赋值抛异常（vector tag 插入
//                         原地路径的 catch 回滚）。
//
// 分账口径：分配/释放按 allocator id 记账，跨 allocator 释放（UB）会让某个 id
// 分账不平 → 断言失败；元素存活计数用于断言异常路径无泄漏/无重复析构。
#ifndef CXX14_TESTS_UNIT_CONTAINER_ALLOCATOR_EDGE_SUPPORT_HPP
#define CXX14_TESTS_UNIT_CONTAINER_ALLOCATOR_EDGE_SUPPORT_HPP

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

namespace alloc_edge
{

// 分配器全局账本（按 allocator id 分账；各测试用 reset 隔离）。
struct Ledger
{
  enum
  {
    max_ids = 64 // 测试使用的 allocator id 必须 < 本上界
  };

  static long* allocated_bytes()
  {
    static long values[max_ids] = {0};
    return values;
  }
  static long* freed_bytes()
  {
    static long values[max_ids] = {0};
    return values;
  }
  static long* allocation_count()
  {
    static long values[max_ids] = {0};
    return values;
  }
  static long* deallocation_count()
  {
    static long values[max_ids] = {0};
    return values;
  }

  static long& destructor_calls()
  {
    static long value = 0;
    return value;
  }

  static void reset()
  {
    for (int i = 0; i < max_ids; ++i)
      {
        allocated_bytes()[i] = 0;
        freed_bytes()[i] = 0;
        allocation_count()[i] = 0;
        deallocation_count()[i] = 0;
      }
    destructor_calls() = 0;
  }

  // 每个使用过的 id 分账必须配平（跨 allocator 释放会破坏本断言）。
  static bool balanced()
  {
    for (int i = 0; i < max_ids; ++i)
      {
        if (allocated_bytes()[i] != freed_bytes()[i])
          return false;
        if (allocation_count()[i] != deallocation_count()[i])
          return false;
      }
    return true;
  }
};

// ---------------------------------------------------------------------------
// PoccaAlloc：有状态分配器，POC-CA=true。id 相同即相等。
//   armed 拷贝赋值（allocator 契约外的可构造形态）用于让容器拷贝赋值里
//   _S_on_copy 的传播调用抛异常，触发实现侧的回滚 catch。
// ---------------------------------------------------------------------------
template <typename T>
class PoccaAlloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef PoccaAlloc<U> other;
  };

  PoccaAlloc() : _M_id(0) { }
  explicit PoccaAlloc(int id) : _M_id(id) { }
  template <typename U>
  PoccaAlloc(const PoccaAlloc<U>& other) : _M_id(other.id())
  {
  }
  ~PoccaAlloc() { ++Ledger::destructor_calls(); }

  // 非平凡析构函数（见文件头）：不改变 is_empty 判据，但让范围退出处的
  // allocator 析构调用进入行映射。
  typedef cxx14::true_type propagate_on_container_copy_assignment;
  typedef cxx14::false_type propagate_on_container_move_assignment;
  typedef cxx14::false_type propagate_on_container_swap;

  static bool& throwing_copy_assignment()
  {
    static bool value = false;
    return value;
  }

  PoccaAlloc& operator=(const PoccaAlloc& other)
  {
    if (throwing_copy_assignment())
      throw std::runtime_error("PoccaAlloc: copy assignment");
    _M_id = other._M_id;
    return *this;
  }

  pointer allocate(size_type n, const void* = 0)
  {
    ++Ledger::allocation_count()[_M_id];
    Ledger::allocated_bytes()[_M_id] += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    ++Ledger::deallocation_count()[_M_id];
    Ledger::freed_bytes()[_M_id] += static_cast<long>(n * sizeof(T));
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }

  int id() const { return _M_id; }

private:
  int _M_id;
};

template <typename T, typename U>
inline bool operator==(const PoccaAlloc<T>& lhs, const PoccaAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
inline bool operator!=(const PoccaAlloc<T>& lhs, const PoccaAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

// ---------------------------------------------------------------------------
// StatelessPoccaAlloc：空类分配器 → is_empty 为真 → is_always_equal 为真。
//   POC-CA=true 但恒相等，容器拷贝赋值跳过实例比较直接传播（编译期/运行期
//   常量臂的另一方向）。
// ---------------------------------------------------------------------------
template <typename T>
class StatelessPoccaAlloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef StatelessPoccaAlloc<U> other;
  };

  StatelessPoccaAlloc() { }
  template <typename U>
  StatelessPoccaAlloc(const StatelessPoccaAlloc<U>&)
  {
  }
  ~StatelessPoccaAlloc() { ++Ledger::destructor_calls(); }

  typedef cxx14::true_type propagate_on_container_copy_assignment;

  pointer allocate(size_type n, const void* = 0)
  {
    ++Ledger::allocation_count()[0];
    Ledger::allocated_bytes()[0] += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    ++Ledger::deallocation_count()[0];
    Ledger::freed_bytes()[0] += static_cast<long>(n * sizeof(T));
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }
};

template <typename T, typename U>
inline bool operator==(const StatelessPoccaAlloc<T>&,
                       const StatelessPoccaAlloc<U>&)
{
  return true;
}

template <typename T, typename U>
inline bool operator!=(const StatelessPoccaAlloc<T>&,
                       const StatelessPoccaAlloc<U>&)
{
  return false;
}

// ---------------------------------------------------------------------------
// ThrowingCopy：拷贝构造预算耗尽即抛；alive 计数用于断言异常回滚无泄漏。
// ---------------------------------------------------------------------------
class ThrowingCopy
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& budget()
  {
    static int value = -1; // -1 = 不限制
    return value;
  }
  static void reset(int copy_budget)
  {
    alive() = 0;
    budget() = copy_budget;
  }

  explicit ThrowingCopy(int value_ = 0) : value(value_) { ++alive(); }

  ThrowingCopy(const ThrowingCopy& other) : value(other.value)
  {
    if (budget() == 0)
      throw std::runtime_error("ThrowingCopy: copy budget exhausted");
    if (budget() > 0)
      --budget();
    ++alive();
  }

  ThrowingCopy& operator=(const ThrowingCopy& other)
  {
    value = other.value;
    return *this;
  }

  ~ThrowingCopy() { --alive(); }

  int value;
};

// ---------------------------------------------------------------------------
// PoisonAssign：拷贝赋值遇到「毒值」即抛；其余赋值正常。
//   用于让 vector tag 插入原地路径的最后一步赋值抛异常，触发 catch 回滚。
// ---------------------------------------------------------------------------
class PoisonAssign
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& poison()
  {
    static int value = -1000;
    return value;
  }
  static void reset()
  {
    alive() = 0;
    poison() = -1000;
  }

  explicit PoisonAssign(int value_ = 0) : value(value_) { ++alive(); }

  PoisonAssign(const PoisonAssign& other) : value(other.value) { ++alive(); }

  PoisonAssign& operator=(const PoisonAssign& other)
  {
    if (other.value == poison())
      throw std::runtime_error("PoisonAssign: poisoned copy assignment");
    value = other.value;
    return *this;
  }

  ~PoisonAssign() { --alive(); }

  int value;
};

} // namespace alloc_edge

#endif // CXX14_TESTS_UNIT_CONTAINER_ALLOCATOR_EDGE_SUPPORT_HPP
