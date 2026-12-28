// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <new>

#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

struct UsesHolder
{
  typedef cxx14::allocator<int> allocator_type;
};

struct UsesHolderLong
{
  typedef cxx14::allocator<long> allocator_type;
};

struct NoAllocatorType
{
};

struct UaProbe
{
  typedef cxx14::allocator<int> allocator_type;
  int which;
  explicit UaProbe(int) : which(1) { }
  UaProbe(cxx14::allocator_arg_t, allocator_type, int) : which(2) { }
  UaProbe(int, allocator_type) : which(3) { }
};

struct DtorProbe
{
  static int destroyed;
  DtorProbe() { }
  ~DtorProbe() { ++destroyed; }
};
int DtorProbe::destroyed = 0;

struct MinAlloc
{
  typedef int value_type;
  int *allocate(std::size_t __n)
  {
    return static_cast<int *>(::operator new(__n * sizeof(int)));
  }
  void deallocate(int *__p, std::size_t)
  {
    ::operator delete(__p);
  }
};

struct FancyPtr
{
  typedef int element_type;
  typedef long difference_type;
  int *p;
  template <typename U>
  struct rebind
  {
    typedef FancyPtr other;
  };
  static FancyPtr pointer_to(int &__r)
  {
    FancyPtr __f;
    __f.p = &__r;
    return __f;
  }
};

struct FancyAlloc
{
  typedef int value_type;
  typedef FancyPtr pointer;
  typedef FancyPtr const_pointer;
  typedef FancyPtr void_pointer;
  typedef FancyPtr const_void_pointer;
  typedef long difference_type;
  typedef unsigned long size_type;
  pointer allocate(size_type);
  void deallocate(pointer, size_type);
};

struct MoveOnlyAlloc
{
  typedef int value_type;
  MoveOnlyAlloc() { }
  MoveOnlyAlloc(const cxx14::tag<MoveOnlyAlloc> &) { }
  int *allocate(std::size_t __n)
  {
    static int storage[4];
    (void)__n;
    return storage;
  }
  void deallocate(int *, std::size_t) { }

private:
  MoveOnlyAlloc(const MoveOnlyAlloc &);
};

struct OverloadedAddr
{
  int value;
  int *operator&() { return 0; }
  const int *operator&() const { return 0; }
};

union AlignBuf
{
  long double ld;
  char bytes[64];
};

}

TEST(MemoryExplicit, AllocatorArgTagConversions)
{
  EXPECT_TRUE((bool)(cxx14::is_default_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_nothrow_default_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::allocator_arg_t, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<bool, cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t &,
                                           cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t,
                                           cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_empty<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_standard_layout<
                         cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t, bool>::value));

  cxx14::allocator_arg_t a;
  cxx14::allocator_arg_t b = cxx14::allocator_arg;
  cxx14::allocator_arg_t c(cxx14::allocator_arg);
  cxx14::allocator_arg_t d(a);
  (void)b;
  (void)c;
  (void)d;
  const cxx14::allocator_arg_t *p = &cxx14::allocator_arg;
  EXPECT_TRUE(p == &cxx14::allocator_arg);
}

TEST(MemoryExplicit, DtorProbeCountsDestruction)
{
  {
    DtorProbe probe;
    (void)probe;
    EXPECT_EQ(0, DtorProbe::destroyed);
  }
  EXPECT_EQ(1, DtorProbe::destroyed);
}
