// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container-assoc 回归（HUNT-R1-C2）共享测试载体：有状态分配器（可观察
// select_on_container_copy_construction / POCCA / POCMA 传播）、无默认构造
// 比较器、有状态哈希器/等价谓词。纯 C++98，只依赖公开模块聚合头。
#ifndef CXX14_TESTS_REGRESSION_CONTAINER_HUNT_R1_C2_SUPPORT_HPP
#define CXX14_TESTS_REGRESSION_CONTAINER_HUNT_R1_C2_SUPPORT_HPP

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace hunt_r1_c2
{

// 分配器全局账本：按 allocator 实例 id 分别记分配/释放（跨 allocator 释放
// 会让某个 id 的分账不平，断言失败）。
struct Ledger
{
  enum
  {
    // 覆盖 SOCCC 钩子返回的 id+1000 实例。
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

// 有状态分配器：id 判等；select_on_container_copy_construction 返回 id+1000
// （可观察的钩子调用）；POC-CA / POC-MA / POC-SW 均为 true_type。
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

// 无传播钩子的有状态分配器：POCCA/POCMA 回退 false_type（容器不得传播实例）。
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

// 无默认构造函数的比较器（状态决定顺序，状态必须从源继承）。显式单参构造
// 抑制了隐式默认构造函数，任何 `_Compare()` 默认构造都是编译错误。
struct NoDefaultCompare
{
  int state;

  explicit NoDefaultCompare(int value) : state(value) {}

  bool operator()(int lhs, int rhs) const
  {
    return state > 0 ? (lhs > rhs) : (lhs < rhs);
  }
};

// 有状态哈希器（salt 影响桶分布）与等价谓词（tag 可观察）。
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

} // namespace hunt_r1_c2

#endif // CXX14_TESTS_REGRESSION_CONTAINER_HUNT_R1_C2_SUPPORT_HPP
