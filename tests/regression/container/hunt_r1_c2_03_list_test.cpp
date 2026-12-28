// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{

struct Ledger
{
  enum
  {
    max_ids = 16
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

  static long total_allocated()
  {
    long total = 0;
    for (int i = 0; i < max_ids; ++i)
      total += allocated()[i];
    return total;
  }

  static long total_freed()
  {
    long total = 0;
    for (int i = 0; i < max_ids; ++i)
      total += freed()[i];
    return total;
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
      if (allocated()[i] != freed()[i])
        return false;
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

  typedef cxx14::true_type propagate_on_container_move_assignment;

  PropAlloc() : _M_id(0) {}
  explicit PropAlloc(int id) : _M_id(id) {}
  template <typename U>
  PropAlloc(const PropAlloc<U>& other) : _M_id(other.id())
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    allocated_count(_M_id) += 1;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type)
  {
    freed_count(_M_id) += 1;
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }

  void construct(pointer p, const T& value)
  {
    ::new (static_cast<void*>(p)) T(value);
  }

  void destroy(pointer p) { p->~T(); }

  int id() const { return _M_id; }

 private:
  static long& allocated_count(int id) { return Ledger::allocated()[id]; }
  static long& freed_count(int id) { return Ledger::freed()[id]; }

  int _M_id;
};

template <typename T, typename U>
bool operator==(const PropAlloc<T>& lhs, const PropAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
bool operator!=(const PropAlloc<T>& lhs, const PropAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

typedef cxx14::list<int, PropAlloc<int> > PropList;

std::size_t copy_elements(const PropList& values, int* out, std::size_t capacity)
{
  std::size_t n = 0;
  for (PropList::const_iterator it = values.begin(); it != values.end(); ++it)
  {
    if (n >= capacity)
      return capacity + 1;
    out[n++] = *it;
  }
  return n;
}

void expect_sequence(const PropList& values, const int* expected,
                     std::size_t count)
{
  int out[8];
  std::size_t n = copy_elements(values, out, 8);
  ASSERT_EQ(count, n);
  ASSERT_EQ(count, values.size());
  for (std::size_t i = 0; i < count; ++i)
    EXPECT_EQ(expected[i], out[i]);
}

}

TEST(ContainerRegression, HuntR1C203ListTagMoveAssignPropagatesAllocator)
{
  Ledger::reset();
  {
    PropList source(PropAlloc<int>(1));
    source.push_back(10);
    source.push_back(20);
    source.push_back(30);

    PropList target(PropAlloc<int>(2));
    ASSERT_TRUE(target.empty());

    long allocations_before = Ledger::total_allocated();

    target = cxx14::move(source);

    EXPECT_EQ(1, target.get_allocator().id());
    EXPECT_EQ(1, source.get_allocator().id());

    const int expected[3] = {10, 20, 30};
    expect_sequence(target, expected, 3);
    EXPECT_TRUE(source.empty());

    EXPECT_EQ(allocations_before, Ledger::total_allocated());
  }
  EXPECT_TRUE(Ledger::balanced());
  EXPECT_EQ(0L, Ledger::total_allocated() - Ledger::total_freed());
}

TEST(ContainerRegression, HuntR1C203ListTagMoveAssignFreesOldNodesWithOldAllocator)
{
  Ledger::reset();
  {
    PropList source(PropAlloc<int>(3));
    source.push_back(1);
    source.push_back(2);

    PropList target(PropAlloc<int>(4));
    target.push_back(7);
    target.push_back(8);

    long allocations_before = Ledger::total_allocated();

    target = cxx14::move(source);

    EXPECT_EQ(3, target.get_allocator().id());
    const int expected[2] = {1, 2};
    expect_sequence(target, expected, 2);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(allocations_before, Ledger::total_allocated());

    EXPECT_EQ(2L, Ledger::allocated()[4]);
    EXPECT_EQ(2L, Ledger::freed()[4]);
    EXPECT_EQ(2L, Ledger::allocated()[3]);
    EXPECT_EQ(0L, Ledger::freed()[3]);
  }
  EXPECT_EQ(2L, Ledger::freed()[4]);
  EXPECT_EQ(2L, Ledger::freed()[3]);
  EXPECT_TRUE(Ledger::balanced());
}

TEST(ContainerRegression, HuntR1C203ListTagMoveAssignEqualAllocatorsStillSteals)
{
  Ledger::reset();
  {
    PropList source(PropAlloc<int>(5));
    source.push_back(100);

    PropList target(PropAlloc<int>(5));
    target.push_back(200);

    long allocations_before = Ledger::total_allocated();

    target = cxx14::move(source);

    EXPECT_EQ(5, target.get_allocator().id());
    const int expected[1] = {100};
    expect_sequence(target, expected, 1);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(allocations_before, Ledger::total_allocated());
  }
  EXPECT_TRUE(Ledger::balanced());
}

TEST(ContainerRegression, HuntR1C203ListTagSelfMoveAssignIsNoOp)
{
  Ledger::reset();
  {
    PropList values(PropAlloc<int>(6));
    values.push_back(1);
    values.push_back(2);
    values.push_back(3);

    long allocations_before = Ledger::total_allocated();

    values = cxx14::move(values);

    EXPECT_EQ(6, values.get_allocator().id());
    const int expected[3] = {1, 2, 3};
    expect_sequence(values, expected, 3);
    EXPECT_EQ(allocations_before, Ledger::total_allocated());
  }
  EXPECT_TRUE(Ledger::balanced());
}
