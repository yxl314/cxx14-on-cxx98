// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-R2-A-03 —— list 拷贝构造必须经
// select_on_container_copy_construction(other.get_allocator()) 取得分配器
// （C++14 [container.requirements.general]/7）。修复前直接复制源分配器实例，
// 钩子未被调用；其它序列容器（vector / deque / forward_list）已正确。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{

// 分配器全局账本：按 allocator 实例 id 分别记分配/释放。副本存储必须由
// SOCCC 钩子返回的实例释放，否则分账不平。
struct Ledger
{
  enum
  {
    max_ids = 512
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

// 有状态分配器：id 判等；select_on_container_copy_construction 钩子返回
// id+100（可观察 SOCCC 是否被调用）。POC-CA/POC-MA/POC-SW 均为 false，
// 以隔离拷贝构造路径。
template <typename T>
class SocccAlloc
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
    typedef SocccAlloc<U> other;
  };

  SocccAlloc() : _M_id(0) {}
  explicit SocccAlloc(int id) : _M_id(id) {}
  template <typename U>
  SocccAlloc(const SocccAlloc<U>& other) : _M_id(other.id())
  {
  }

  typedef cxx14::false_type propagate_on_container_copy_assignment;
  typedef cxx14::false_type propagate_on_container_move_assignment;
  typedef cxx14::false_type propagate_on_container_swap;

  // SOCCC 钩子：副本分配器实例为源实例 id+100。
  SocccAlloc select_on_container_copy_construction() const
  {
    return SocccAlloc(_M_id + 100);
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
inline bool operator==(const SocccAlloc<T>& lhs, const SocccAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
inline bool operator!=(const SocccAlloc<T>& lhs, const SocccAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

} // namespace

// REGRESSION: HUNT-R2-A-03
TEST(ContainerRegression, HuntR2A03ListCopyConstructorUsesSoccc)
{
  Ledger::reset();
  {
    typedef SocccAlloc<int> Alloc;
    typedef cxx14::list<int, Alloc> IntList;

    IntList source((Alloc(1)));
    source.push_back(11);
    source.push_back(12);

    IntList copy(source);
    // 修复前：copy.get_allocator().id == 1（钩子未调用）。
    EXPECT_EQ(101, copy.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), copy.size());
    EXPECT_EQ(11, *copy.begin());
    EXPECT_EQ(12, *(++copy.begin()));

    // 副本独立于源：修改副本不影响源。
    *copy.begin() = 21;
    EXPECT_EQ(11, *source.begin());
    EXPECT_EQ(21, *copy.begin());

    // 嵌套拷贝继续走钩子：101 -> 201。
    IntList copy_of_copy(copy);
    EXPECT_EQ(201, copy_of_copy.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), copy_of_copy.size());

    // 分配器扩展拷贝构造用传入实例（标准如此，不触发 SOCCC）。
    Alloc given(7);
    IntList extended(source, given);
    EXPECT_EQ(7, extended.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), extended.size());
    EXPECT_EQ(11, *extended.begin());

    // 空容器拷贝构造同样传播钩子结果。
    IntList empty((Alloc(3)));
    IntList empty_copy(empty);
    EXPECT_EQ(103, empty_copy.get_allocator().id());
    EXPECT_TRUE(empty_copy.empty());
  }
  // 各实例只释放自己分配的内存：按 id 分账必须配平。
  EXPECT_TRUE(Ledger::balanced());
}
