// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联/无序容器半区测试辅助分配器（纯 C++98，只依赖标准库头）。
//
// 契约里与 allocator 相关的可观察承诺全部经「真实调用 + 分账」锁定：
//   * TagAlloc  : 有状态分配器（按运行期 id 判等）。tag 移动构造/赋值必须按
//                 **运行期 allocator 相等性**分派：相等 -> O(1) 接管；不等 ->
//                 用目标 allocator 重建节点后清空源。分配/释放按 id 分账：
//                 跨 allocator 释放（UB）会让某个 id 的分账不平，断言失败。
//   * ThrowingAlloc : 可武装的分配失败分配器（注入 std::bad_alloc），用于
//                 insert 的强异常保证（分配失败时容器不变、无泄漏）。
#ifndef CXX14_TESTS_UNIT_CONTAINER_ASSOC_SUPPORT_ALLOC_HPP
#define CXX14_TESTS_UNIT_CONTAINER_ASSOC_SUPPORT_ALLOC_HPP

#include <cstddef>
#include <new>
#include <stdexcept>

namespace assoc_support
{

// 分配器全局账本（按 allocator id 分账；各测试用 reset 隔离）。
struct AllocLedger
{
  enum
  {
    max_ids = 8
  };

  static long* allocated_bytes()
  {
    static long values[max_ids] = {0, 0, 0, 0, 0, 0, 0, 0};
    return values;
  }
  static long* freed_bytes()
  {
    static long values[max_ids] = {0, 0, 0, 0, 0, 0, 0, 0};
    return values;
  }
  static long* allocation_count()
  {
    static long values[max_ids] = {0, 0, 0, 0, 0, 0, 0, 0};
    return values;
  }
  static long* deallocation_count()
  {
    static long values[max_ids] = {0, 0, 0, 0, 0, 0, 0, 0};
    return values;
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
  }

  static long total_allocations()
  {
    long total = 0;
    for (int i = 0; i < max_ids; ++i)
      total += allocation_count()[i];
    return total;
  }

  static long allocations(int id) { return allocation_count()[id]; }
  static long deallocations(int id) { return deallocation_count()[id]; }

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

  // 只检查某个 id 是否配平（用于「源 allocator 释放源节点」的针对性断言）。
  static bool balanced(int id)
  {
    return allocated_bytes()[id] == freed_bytes()[id]
           && allocation_count()[id] == deallocation_count()[id];
  }
};

// ---------------------------------------------------------------------------
// TagAlloc：有状态分配器。id 相同即相等；满足 C++11 allocator 概念的
// C++98 子集（value_type/pointer/size_type/rebind/allocate/deallocate/
// construct/destroy/max_size/operator==）。无 POCMA/is_always_equal 声明，
// 因此库按「运行期 allocator 相等性」分派（契约 §6 A-011 的口径）。
// ---------------------------------------------------------------------------
template <typename T>
class TagAlloc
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
    typedef TagAlloc<U> other;
  };

  TagAlloc() : _M_id(0) { }
  explicit TagAlloc(int id) : _M_id(id) { }
  template <typename U>
  TagAlloc(const TagAlloc<U>& other) : _M_id(other.id())
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    ++AllocLedger::allocation_count()[_M_id];
    AllocLedger::allocated_bytes()[_M_id]
        += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    ++AllocLedger::deallocation_count()[_M_id];
    AllocLedger::freed_bytes()[_M_id] += static_cast<long>(n * sizeof(T));
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }

  void construct(pointer p, const T& value)
  {
    new (static_cast<void*>(p)) T(value);
  }

  void destroy(pointer p) { p->~T(); }

  int id() const { return _M_id; }

  int _M_id;
};

template <typename T, typename U>
inline bool operator==(const TagAlloc<T>& lhs, const TagAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
inline bool operator!=(const TagAlloc<T>& lhs, const TagAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

// ---------------------------------------------------------------------------
// ThrowingAlloc：armed 时 allocate 抛 std::bad_alloc。
//   用于验证 insert/emplace 的强异常保证：分配失败容器不变、无泄漏。
// ---------------------------------------------------------------------------
struct ThrowLedger
{
  static int& armed()
  {
    static int value = 0;
    return value;
  }
  static long& allocations()
  {
    static long value = 0;
    return value;
  }
  static long& deallocations()
  {
    static long value = 0;
    return value;
  }
  static void reset()
  {
    armed() = 0;
    allocations() = 0;
    deallocations() = 0;
  }
};

template <typename T>
class ThrowingAlloc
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
    typedef ThrowingAlloc<U> other;
  };

  ThrowingAlloc() { }
  template <typename U>
  ThrowingAlloc(const ThrowingAlloc<U>&)
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    if (ThrowLedger::armed())
      throw std::bad_alloc();
    ++ThrowLedger::allocations();
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type)
  {
    ++ThrowLedger::deallocations();
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }

  void construct(pointer p, const T& value)
  {
    new (static_cast<void*>(p)) T(value);
  }

  void destroy(pointer p) { p->~T(); }
};

template <typename T, typename U>
inline bool operator==(const ThrowingAlloc<T>&, const ThrowingAlloc<U>&)
{
  return true;
}

template <typename T, typename U>
inline bool operator!=(const ThrowingAlloc<T>&, const ThrowingAlloc<U>&)
{
  return false;
}

} // namespace assoc_support

#endif // CXX14_TESTS_UNIT_CONTAINER_ASSOC_SUPPORT_ALLOC_HPP
