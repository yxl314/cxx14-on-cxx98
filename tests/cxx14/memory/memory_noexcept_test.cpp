// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <type_traits>

namespace
{

struct FancyPtr
{
  typedef int element_type;
  typedef std::ptrdiff_t difference_type;
  template<typename _Up>
  struct rebind
  {
    typedef FancyPtr other;
  };
  static FancyPtr pointer_to(element_type&) { return FancyPtr(); }
};

template<typename _Tp>
struct MinAlloc
{
  typedef _Tp value_type;
  _Tp* allocate(std::size_t n)
  {
    return static_cast<_Tp*>(::operator new(n * sizeof(_Tp)));
  }
  void deallocate(_Tp* p, std::size_t) { ::operator delete(p); }
};

template<typename _Tp>
bool operator==(const MinAlloc<_Tp>&, const MinAlloc<_Tp>&) { return true; }
template<typename _Tp>
bool operator!=(const MinAlloc<_Tp>&, const MinAlloc<_Tp>&) { return false; }

struct MaxAlloc : MinAlloc<int>
{
  std::size_t max_size() const { return 1000; }
};

struct ThrowMaxAlloc : MinAlloc<int>
{
  std::size_t max_size() const { return 1000; }
};

struct NotThrowAlloc : MinAlloc<int>
{
  std::size_t max_size() const throw() { return 1000; }
};

typedef MinAlloc<int> MinA;
typedef cxx14::allocator_traits<MinA> MinTraits;

TEST(MemoryNoexcept, Align)
{
  int storage = 0;
  void* p = &storage;
  std::size_t space = sizeof(storage);
void* before = p;
  void* aligned = cxx14::align(alignof(int), sizeof(int), p, space);
  EXPECT_EQ(before, aligned);
  EXPECT_EQ(aligned, p);
}

TEST(MemoryNoexcept, PointerTraitsPointerTo)
{
  int value = 0;
EXPECT_EQ(&value, cxx14::pointer_traits<int*>::pointer_to(value));
}

TEST(MemoryNoexcept, GetPointerSafety)
{
EXPECT_EQ(static_cast<int>(cxx14::pointer_safety::relaxed),
            static_cast<int>(cxx14::get_pointer_safety()));
}

TEST(MemoryNoexcept, AllocatorTraitsMaxSize)
{
  MinA ma;
  (void)ma;
  MaxAlloc xa;
  ThrowMaxAlloc ta;
  NotThrowAlloc na;
  (void)na;
EXPECT_EQ(1000u, cxx14::allocator_traits<MaxAlloc>::max_size(xa));
  EXPECT_EQ(1000u, cxx14::allocator_traits<ThrowMaxAlloc>::max_size(ta));
int* ptr = 0;
}

TEST(MemoryNoexcept, PointerSafetyCarrier)
{
  cxx14::pointer_safety ps = cxx14::pointer_safety::relaxed;
EXPECT_TRUE(ps == cxx14::pointer_safety::relaxed);
  EXPECT_FALSE(cxx14::pointer_safety::preferred ==
               cxx14::pointer_safety::strict);
  EXPECT_FALSE(cxx14::pointer_safety::preferred == cxx14::pointer_safety::relaxed);
}

TEST(MemoryNoexcept, AddressofAndUninitialized)
{
  int value = 0;
  int src[2] = {1, 2};
  int dst[2] = {0, 0};
EXPECT_EQ(&value, cxx14::addressof(value));
cxx14::uninitialized_copy(src, src + 2, dst);
  EXPECT_EQ(2, dst[1]);
  cxx14::uninitialized_fill(dst, dst + 2, 7);
  EXPECT_EQ(7, dst[0]);
  EXPECT_EQ(7, dst[1]);
}

}
