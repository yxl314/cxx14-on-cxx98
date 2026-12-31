// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_REGRESSION_CONTAINER_HUNT_R1_C2_SUPPORT_HPP
#define CXX14_TESTS_REGRESSION_CONTAINER_HUNT_R1_C2_SUPPORT_HPP

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace hunt_r1_c2
{

struct Ledger
{
  enum
  {
    max_ids = 4096
  };

  static long* allocated()
  {
    static long values[max_ids] = {0};
    return values;
  }
  static long* freed()
  {
    static long values[max_ids] = {0};
    return values;
  }

  static void reset()
  {
    for (int i = 0; i < max_ids; ++i)
      {
        allocated()[i] = 0;
        freed()[i] = 0;
      }
  }

  static bool balanced()
  {
    for (int i = 0; i < max_ids; ++i)
      {
        if (allocated()[i] != freed()[i])
          return false;
      }
    return true;
  }
};

template <typename T>
class PropAlloc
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
    typedef PropAlloc<U> other;
  };

  PropAlloc() : _M_id(0) {}
  explicit PropAlloc(int id) : _M_id(id) {}
  template <typename U>
  PropAlloc(const PropAlloc<U>& other) : _M_id(other.id())
  {
  }

  typedef cxx14::true_type propagate_on_container_copy_assignment;
  typedef cxx14::true_type propagate_on_container_move_assignment;
  typedef cxx14::true_type propagate_on_container_swap;
  typedef cxx14::false_type is_always_equal;

  PropAlloc select_on_container_copy_construction() const
  {
    return PropAlloc(_M_id + 1000);
  }

  pointer allocate(size_type n, const void* = 0)
  {
    Ledger::allocated()[_M_id] += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    Ledger::freed()[_M_id] += static_cast<long>(n * sizeof(T));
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
inline bool operator==(const PropAlloc<T>& lhs, const PropAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
inline bool operator!=(const PropAlloc<T>& lhs, const PropAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

template <typename T>
class PlainAlloc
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
    typedef PlainAlloc<U> other;
  };

  PlainAlloc() : _M_id(0) {}
  explicit PlainAlloc(int id) : _M_id(id) {}
  template <typename U>
  PlainAlloc(const PlainAlloc<U>& other) : _M_id(other.id())
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    Ledger::allocated()[_M_id] += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    Ledger::freed()[_M_id] += static_cast<long>(n * sizeof(T));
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
inline bool operator==(const PlainAlloc<T>& lhs, const PlainAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
inline bool operator!=(const PlainAlloc<T>& lhs, const PlainAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

struct NoDefaultCompare
{
  int state;

  explicit NoDefaultCompare(int value) : state(value) {}

  bool operator()(int lhs, int rhs) const
  {
    return state > 0 ? (lhs > rhs) : (lhs < rhs);
  }
};

struct SaltHash
{
  int salt;

  explicit SaltHash(int value) : salt(value) {}
  std::size_t operator()(int value) const
  {
    return static_cast<std::size_t>(value + salt);
  }
};

struct TagEqual
{
  int tag;

  explicit TagEqual(int value) : tag(value) {}
  bool operator()(int lhs, int rhs) const { return lhs == rhs; }
};

}

#endif
