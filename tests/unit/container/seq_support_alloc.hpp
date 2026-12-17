// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区测试辅助分配器（纯 C++98，只依赖标准库头）。
//
// 契约里与 allocator 相关的可观察承诺全部经「真实调用 + 计数器」锁定：
//   * IdAlloc   : 有状态分配器（is_always_equal 为假、POCMA 为假），
//                 tag 移动构造/赋值必须按**运行期 allocator 相等性**分派：
//                 相等 → O(1) 接管存储；不等 → 用目标 allocator 重建后清空源。
//                 分配/释放按 allocator id 分账：跨 allocator 释放（UB）会让
//                 某个 id 的分账不平，直接断言失败。
//   * TinyAlloc : max_size 很小的分配器，把「超 max_size → length_error /
//                 分配失败 bad_alloc」变成可移植的注入式路径，不做真实巨分配。
#ifndef CXX14_TESTS_UNIT_CONTAINER_SEQ_SUPPORT_ALLOC_HPP
#define CXX14_TESTS_UNIT_CONTAINER_SEQ_SUPPORT_ALLOC_HPP

#include <cstddef>
#include <new>
#include <stdexcept>

namespace seq_support
{

// 分配器全局统计（按 allocator id 分账；各测试用 reset 隔离）。
struct AllocStats
{
  enum
  {
    max_ids = 64 // 测试使用的 allocator id 必须 < 本上界（分账数组按 id 索引）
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

  // 注入式分配失败：fail_after >= 0 时，第 fail_after+1 次 allocate 抛
  // std::bad_alloc（用于异常回滚路径；-1 = 关闭）。
  static long& fail_after()
  {
    static long value = -1;
    return value;
  }

  static void reset()
  {
    fail_after() = -1;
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
// IdAlloc：有状态分配器。id 相同即相等；满足 C++11 allocator 概念的
// C++98 子集（value_type/pointer/size_type/rebind/allocate/deallocate/
// construct/destroy/max_size/operator==）。
// ---------------------------------------------------------------------------
template <typename T>
class IdAlloc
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
    typedef IdAlloc<U> other;
  };

  IdAlloc() : _M_id(0) { }
  explicit IdAlloc(int id) : _M_id(id) { }
  template <typename U>
  IdAlloc(const IdAlloc<U>& other) : _M_id(other.id())
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    if (AllocStats::fail_after() >= 0)
      {
        if (AllocStats::fail_after() == 0)
          throw std::bad_alloc();
        --AllocStats::fail_after();
      }
    ++AllocStats::allocation_count()[_M_id];
    AllocStats::allocated_bytes()[_M_id] += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    ++AllocStats::deallocation_count()[_M_id];
    AllocStats::freed_bytes()[_M_id] += static_cast<long>(n * sizeof(T));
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
inline bool operator==(const IdAlloc<T>& lhs, const IdAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
inline bool operator!=(const IdAlloc<T>& lhs, const IdAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

// ---------------------------------------------------------------------------
// TinyAlloc：max_size() 被人为压到一个小上界；超过即分配失败（bad_alloc）。
// 用于把契约的「超 max_size」边界变成可移植的注入式路径。
// ---------------------------------------------------------------------------
template <typename T>
class TinyAlloc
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
    typedef TinyAlloc<U> other;
  };

  enum
  {
    limit = 4
  };

  TinyAlloc() { }
  template <typename U>
  TinyAlloc(const TinyAlloc<U>&)
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    if (n > max_size())
      throw std::bad_alloc();
    ++AllocStats::allocation_count()[0];
    AllocStats::allocated_bytes()[0] += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    ++AllocStats::deallocation_count()[0];
    AllocStats::freed_bytes()[0] += static_cast<long>(n * sizeof(T));
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(limit);
  }

  void construct(pointer p, const T& value)
  {
    new (static_cast<void*>(p)) T(value);
  }

  void destroy(pointer p) { p->~T(); }
};

template <typename T, typename U>
inline bool operator==(const TinyAlloc<T>&, const TinyAlloc<U>&)
{
  return true;
}

template <typename T, typename U>
inline bool operator!=(const TinyAlloc<T>&, const TinyAlloc<U>&)
{
  return false;
}

} // namespace seq_support

#endif // CXX14_TESTS_UNIT_CONTAINER_SEQ_SUPPORT_ALLOC_HPP
