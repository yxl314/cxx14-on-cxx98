// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_CONTAINER_ALLOCATOR_EDGE_SUPPORT_HPP
#define CXX14_TESTS_UNIT_CONTAINER_ALLOCATOR_EDGE_SUPPORT_HPP

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

namespace alloc_edge
{

struct Ledger
{
  enum
  {
    max_ids = 64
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
    static int value = -1;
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

}

#endif
