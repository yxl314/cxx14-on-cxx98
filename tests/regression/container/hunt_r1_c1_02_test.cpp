// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>
#include <new>

namespace
{

struct AllocCounters
{
  static long live_blocks;
  static long allocations;
  static long deallocations;

  static void reset()
  {
    live_blocks = 0;
    allocations = 0;
    deallocations = 0;
  }
};

long AllocCounters::live_blocks = 0;
long AllocCounters::allocations = 0;
long AllocCounters::deallocations = 0;

template <typename T>
class CountingAllocator
{
 public:
  typedef T value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;

  template <typename U>
  struct rebind
  {
    typedef CountingAllocator<U> other;
  };

  CountingAllocator() throw() {}
  CountingAllocator(const CountingAllocator&) throw() {}
  template <typename U>
  CountingAllocator(const CountingAllocator<U>&) throw() {}

  pointer allocate(size_type n, const void* = 0)
  {
    pointer p = static_cast<pointer>(::operator new(n * sizeof(T)));
    ++AllocCounters::allocations;
    ++AllocCounters::live_blocks;
    return p;
  }

  void deallocate(pointer p, size_type)
  {
    --AllocCounters::live_blocks;
    ++AllocCounters::deallocations;
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }

  void construct(pointer p, const T& value)
  {
    ::new (static_cast<void*>(p)) T(value);
  }

  void destroy(pointer p) { p->~T(); }
};

template <typename T, typename U>
bool operator==(const CountingAllocator<T>&, const CountingAllocator<U>&)
{
  return true;
}

template <typename T, typename U>
bool operator!=(const CountingAllocator<T>&, const CountingAllocator<U>&)
{
  return false;
}

typedef cxx14::list<int, CountingAllocator<int> > CountingList;

void fill_sequence(CountingList& values, int n)
{
  for (int i = 1; i <= n; ++i)
    values.push_back(i);
}

std::size_t copy_elements(const CountingList& values, int* out,
                          std::size_t capacity)
{
  std::size_t n = 0;
  for (CountingList::const_iterator it = values.begin(); it != values.end();
       ++it)
  {
    if (n >= capacity)
      return capacity + 1;
    out[n++] = *it;
  }
  return n;
}

void expect_ascending(const CountingList& values, int from, int to)
{
  int out[16];
  std::size_t n = copy_elements(values, out, 16);
  ASSERT_EQ(static_cast<std::size_t>(to - from + 1), n);
  EXPECT_EQ(static_cast<std::size_t>(to - from + 1), values.size());
  for (int i = from; i <= to; ++i)
    EXPECT_EQ(i, out[i - from]);
}

}

TEST(ContainerRegression, HuntR1C102ListSpliceWholeRangeAtEndIsNoOp)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 3);

    long live_before = AllocCounters::live_blocks;
    long alloc_before = AllocCounters::allocations;
    long dealloc_before = AllocCounters::deallocations;

    values.splice(values.end(), values, values.begin(), values.end());

    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    expect_ascending(values, 1, 3);
    EXPECT_EQ(live_before, AllocCounters::live_blocks);
    EXPECT_EQ(alloc_before, AllocCounters::allocations);
    EXPECT_EQ(dealloc_before, AllocCounters::deallocations);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

TEST(ContainerRegression, HuntR1C102ListSplicePrefixAtPositionEqualToLastIsNoOp)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 5);

    CountingList::iterator first = values.begin();
    CountingList::iterator last = first;
    ++last;
    ++last;

    long live_before = AllocCounters::live_blocks;

    values.splice(last, values, first, last);

    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    expect_ascending(values, 1, 5);
    EXPECT_EQ(live_before, AllocCounters::live_blocks);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

TEST(ContainerRegression, HuntR1C102ListSpliceSuffixAtEndIsNoOp)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 5);

    CountingList::iterator first = values.begin();
    ++first;
    ++first;

    values.splice(values.end(), values, first, values.end());

    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    expect_ascending(values, 1, 5);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

TEST(ContainerRegression, HuntR1C102OtherListSpliceBoundariesStillWork)
{
  AllocCounters::reset();
  {
    CountingList values;
    fill_sequence(values, 4);

    values.splice(values.end(), values);
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());

    CountingList::iterator i = values.begin();
    ++i;
    values.splice(i, values, i);
    CountingList::iterator j = i;
    ++j;
    values.splice(j, values, i);
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    expect_ascending(values, 1, 4);

    CountingList::iterator one = values.begin();
    CountingList::iterator three = values.begin();
    ++three;
    ++three;
    CountingList::iterator two = one;
    ++two;
    values.splice(three, values, one, two);
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    int out[8];
    std::size_t n = copy_elements(values, out, 8);
    ASSERT_EQ(static_cast<std::size_t>(4), n);
    EXPECT_EQ(2, out[0]);
    EXPECT_EQ(1, out[1]);
    EXPECT_EQ(3, out[2]);
    EXPECT_EQ(4, out[3]);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}

TEST(ContainerRegression, HuntR1C102CrossContainerRangeSpliceStillWorks)
{
  AllocCounters::reset();
  {
    CountingList a;
    fill_sequence(a, 4);
    CountingList b;

    long live_before = AllocCounters::live_blocks;

    CountingList::iterator first = a.begin();
    ++first;
    b.splice(b.begin(), a, first, a.end());

    EXPECT_EQ(static_cast<std::size_t>(1), a.size());
    EXPECT_EQ(static_cast<std::size_t>(3), b.size());
    EXPECT_EQ(live_before, AllocCounters::live_blocks);

    int out[8];
    std::size_t na = copy_elements(a, out, 8);
    ASSERT_EQ(static_cast<std::size_t>(1), na);
    EXPECT_EQ(1, out[0]);
    std::size_t nb = copy_elements(b, out, 8);
    ASSERT_EQ(static_cast<std::size_t>(3), nb);
    EXPECT_EQ(2, out[0]);
    EXPECT_EQ(3, out[1]);
    EXPECT_EQ(4, out[2]);
  }
  EXPECT_EQ(0L, AllocCounters::live_blocks);
}
