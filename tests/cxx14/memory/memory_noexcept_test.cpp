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
  EXPECT_TRUE(noexcept(cxx14::align(alignof(int), sizeof(int), p, space)));
  void* before = p;
  void* aligned = cxx14::align(alignof(int), sizeof(int), p, space);
  EXPECT_EQ(before, aligned);
  EXPECT_EQ(aligned, p);
  EXPECT_GE(space, sizeof(int));
}

TEST(MemoryNoexcept, PointerTraitsPointerTo)
{
  int value = 0;
  EXPECT_TRUE(noexcept(cxx14::pointer_traits<int*>::pointer_to(value)));
  EXPECT_TRUE(noexcept(std::pointer_traits<int*>::pointer_to(value)));
  EXPECT_EQ(&value, cxx14::pointer_traits<int*>::pointer_to(value));
  EXPECT_FALSE(noexcept(cxx14::pointer_traits<FancyPtr>::pointer_to(value)));
  EXPECT_FALSE(noexcept(std::pointer_traits<FancyPtr>::pointer_to(value)));
}

TEST(MemoryNoexcept, GetPointerSafety)
{
  EXPECT_TRUE(noexcept(cxx14::get_pointer_safety()));
  EXPECT_EQ(static_cast<int>(cxx14::pointer_safety::relaxed),
            static_cast<int>(cxx14::get_pointer_safety()));
}

TEST(MemoryNoexcept, AllocatorTraitsMaxSize)
{
  MinA ma;
  MaxAlloc xa;
  ThrowMaxAlloc ta;
  NotThrowAlloc na;
  EXPECT_TRUE(noexcept(MinTraits::max_size(ma)));
  EXPECT_TRUE(noexcept(cxx14::allocator_traits<MaxAlloc>::max_size(xa)));
  EXPECT_TRUE(noexcept(cxx14::allocator_traits<ThrowMaxAlloc>::max_size(ta)));
  EXPECT_TRUE(noexcept(cxx14::allocator_traits<NotThrowAlloc>::max_size(na)));
  EXPECT_TRUE(noexcept(std::allocator_traits<MinA>::max_size(ma)));
  EXPECT_TRUE(noexcept(std::allocator_traits<ThrowMaxAlloc>::max_size(ta)));
  EXPECT_EQ(1000u, cxx14::allocator_traits<MaxAlloc>::max_size(xa));
  EXPECT_EQ(1000u, cxx14::allocator_traits<ThrowMaxAlloc>::max_size(ta));
  EXPECT_EQ((std::numeric_limits<std::size_t>::max)() / sizeof(int),
            MinTraits::max_size(ma));
  EXPECT_FALSE(noexcept(MinTraits::allocate(ma, 1)));
  EXPECT_FALSE(noexcept(std::allocator_traits<MinA>::allocate(ma, 1)));
  int* ptr = 0;
  EXPECT_FALSE(noexcept(MinTraits::deallocate(ma, ptr, 1)));
  EXPECT_FALSE(noexcept(MinTraits::construct(ma, ptr, 42)));
  EXPECT_FALSE(noexcept(MinTraits::destroy(ma, ptr)));
  EXPECT_FALSE(noexcept(MinTraits::select_on_container_copy_construction(ma)));
}

TEST(MemoryNoexcept, AllocatorAndNewAllocatorMembers)
{
  cxx14::allocator<int> a;
  cxx14::new_allocator<int> na;
  int value = 0;
  const cxx14::allocator<int> ca;
  const cxx14::new_allocator<int> cna = na;
  std::allocator<int> sa;
  const std::allocator<int> csa;
  EXPECT_TRUE(noexcept(cxx14::allocator<int>()));
  EXPECT_TRUE(noexcept(cxx14::allocator<int>(a)));
  EXPECT_TRUE(noexcept(a == ca));
  EXPECT_TRUE(noexcept(a != ca));
  EXPECT_TRUE(noexcept(a.max_size()));
  EXPECT_FALSE(noexcept(a.allocate(1)));
  EXPECT_EQ(noexcept(cxx14::allocator<int>()), noexcept(std::allocator<int>()));
  EXPECT_EQ(noexcept(cxx14::allocator<int>(a)), noexcept(std::allocator<int>(sa)));
  EXPECT_EQ(noexcept(a == ca), noexcept(sa == csa));
  EXPECT_EQ(noexcept(a != ca), noexcept(sa != csa));
  EXPECT_EQ(noexcept(a.max_size()), noexcept(sa.max_size()));
  EXPECT_EQ(noexcept(a.address(value)), noexcept(sa.address(value)));
  EXPECT_EQ(noexcept(a.allocate(1)), noexcept(sa.allocate(1)));
  EXPECT_TRUE(noexcept(na.address(value)));
  EXPECT_TRUE(noexcept(cna.address(value)));
  EXPECT_TRUE(noexcept(na.max_size()));
  EXPECT_TRUE(noexcept(static_cast<const cxx14::new_allocator<int>&>(na).max_size()));
  EXPECT_FALSE(noexcept(na.allocate(1)));
}

TEST(MemoryNoexcept, UsesAllocatorAndArg)
{
  typedef cxx14::uses_allocator<int, cxx14::allocator<int> > UA;
  typedef std::uses_allocator<int, std::allocator<int> > StdUA;
  EXPECT_EQ(StdUA::value, UA::value);
  EXPECT_FALSE(UA::value);
  EXPECT_TRUE(noexcept(cxx14::allocator_arg_t()));
  EXPECT_TRUE(noexcept(std::allocator_arg_t()));
}

TEST(MemoryNoexcept, PointerSafetyCarrier)
{
  cxx14::pointer_safety ps = cxx14::pointer_safety::relaxed;
  EXPECT_TRUE(noexcept(cxx14::pointer_safety(ps)));
  EXPECT_TRUE(noexcept(static_cast<int>(ps)));
  EXPECT_TRUE(noexcept(ps == cxx14::pointer_safety::relaxed));
  EXPECT_TRUE(ps == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::preferred == cxx14::pointer_safety::preferred);
  EXPECT_FALSE(cxx14::pointer_safety::preferred == cxx14::pointer_safety::relaxed);
}

TEST(MemoryNoexcept, AddressofAndUninitialized)
{
  int value = 0;
  int src[2] = {1, 2};
  int dst[2] = {0, 0};
  EXPECT_TRUE(noexcept(cxx14::addressof(value)));
  EXPECT_TRUE(noexcept(std::addressof(value)));
  EXPECT_EQ(&value, cxx14::addressof(value));
  EXPECT_FALSE(noexcept(cxx14::uninitialized_copy(src, src + 2, dst)));
  EXPECT_FALSE(noexcept(std::uninitialized_copy(src, src + 2, dst)));
  EXPECT_FALSE(noexcept(cxx14::uninitialized_fill(dst, dst + 2, 7)));
  EXPECT_FALSE(noexcept(std::uninitialized_fill(dst, dst + 2, 7)));
  cxx14::uninitialized_copy(src, src + 2, dst);
  EXPECT_EQ(2, dst[1]);
  cxx14::uninitialized_fill(dst, dst + 2, 7);
  EXPECT_EQ(7, dst[0]);
  EXPECT_EQ(7, dst[1]);
}

}
