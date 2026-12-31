// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>
#include <type_traits>

namespace
{

struct AllocStats
{
  int alloc_calls;
  int dealloc_calls;
  AllocStats() : alloc_calls(0), dealloc_calls(0) { }
};

AllocStats g_stats;

template<typename _Tp>
class FinalAlloc final
{
public:
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template<typename _Up>
  struct rebind
  {
    typedef FinalAlloc<_Up> other;
  };

  FinalAlloc() { }

  template<typename _Up>
  FinalAlloc(const FinalAlloc<_Up>&) { }

  pointer allocate(size_type __n, const void* = 0)
  {
    ++g_stats.alloc_calls;
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void deallocate(pointer __p, size_type)
  {
    ++g_stats.dealloc_calls;
    ::operator delete(__p);
  }

  bool operator==(const FinalAlloc&) const { return true; }
  bool operator!=(const FinalAlloc&) const { return false; }
};

template<typename _Tp>
class FinalPtr final
{
public:
  typedef _Tp element_type;
  typedef std::ptrdiff_t difference_type;

  template<typename _Up>
  struct rebind
  {
    typedef FinalPtr<_Up> other;
  };

  explicit FinalPtr(_Tp* __p = 0) : ptr(__p) { }

  static FinalPtr pointer_to(_Tp& __r) { return FinalPtr(&__r); }

  _Tp* ptr;
};

class FinalTarget final
{
public:
  explicit FinalTarget(int __v) : value(__v) { }
  int value;
};

struct HasFinalAlloc
{
  typedef FinalAlloc<int> allocator_type;
};

struct HasStdAlloc
{
  typedef cxx14::allocator<int> allocator_type;
};

struct NoAlloc
{
};

}

TEST(MemoryCxx14VirtualFinal, PublicTypesNonPolymorphicAndNotFinal)
{
struct DerivedAllocator : cxx14::allocator<int>
  {
    DerivedAllocator() : cxx14::allocator<int>() { }
  };
  DerivedAllocator __derived;
  cxx14::allocator<int>& __base = __derived;
  EXPECT_TRUE(__base.max_size() > 0);
  int* __p = __base.allocate(1);
  ASSERT_TRUE(__p != 0);
  __base.construct(__p, 7);
  EXPECT_EQ(7, *__p);
  __base.destroy(__p);
  __base.deallocate(__p, 1);
}

TEST(MemoryCxx14VirtualFinal, FinalAllocatorThroughAllocatorTraits)
{
  typedef cxx14::allocator_traits<FinalAlloc<int> > Tr;
g_stats.alloc_calls = 0;
  g_stats.dealloc_calls = 0;
  FinalAlloc<int> __a;
  int* __p = Tr::allocate(__a, 2);
  ASSERT_TRUE(__p != 0);
  Tr::construct(__a, __p, 7);
  Tr::construct(__a, __p + 1, 11);
  EXPECT_EQ(__p[0], 7);
  EXPECT_EQ(__p[1], 11);
  Tr::destroy(__a, __p + 1);
  Tr::destroy(__a, __p);
  Tr::deallocate(__a, __p, 2);
  EXPECT_EQ(g_stats.alloc_calls, 1);
  EXPECT_EQ(g_stats.dealloc_calls, 1);
  EXPECT_TRUE(Tr::max_size(__a) >= 2);
  FinalAlloc<int> __copy = Tr::select_on_container_copy_construction(__a);
  EXPECT_TRUE(__copy == __a);
}

TEST(MemoryCxx14VirtualFinal, FinalPointerThroughPointerTraits)
{
  typedef cxx14::pointer_traits<FinalPtr<int> > PT;
int __cxx14_value = 41;
  PT::pointer __fp = PT::pointer_to(__cxx14_value);
  EXPECT_TRUE(__fp.ptr == &__cxx14_value);
  EXPECT_EQ(*__fp.ptr, 41);

int* __ip = cxx14::pointer_traits<int*>::pointer_to(__cxx14_value);
  EXPECT_EQ(*__ip, 41);
  EXPECT_TRUE(__ip == &__cxx14_value);
}

TEST(MemoryCxx14VirtualFinal, AllocateSharedWithFinalAllocatorAndFinalTarget)
{
  g_stats.alloc_calls = 0;
  g_stats.dealloc_calls = 0;
  {
    cxx14::shared_ptr<FinalTarget> __sp =
      cxx14::allocate_shared<FinalTarget>(FinalAlloc<FinalTarget>(), 9);
    ASSERT_TRUE(__sp.get() != 0);
    EXPECT_EQ(__sp->value, 9);
    EXPECT_EQ(__sp.use_count(), 1);
    EXPECT_EQ(g_stats.alloc_calls, 1);
    {
      cxx14::weak_ptr<FinalTarget> __wp(__sp);
      EXPECT_EQ(__sp.use_count(), 1);
      EXPECT_FALSE(__wp.expired());
      __sp.reset();
      EXPECT_TRUE(__wp.expired());
      EXPECT_EQ(__wp.use_count(), 0);
      EXPECT_EQ(g_stats.dealloc_calls, 0);
    }
    EXPECT_EQ(g_stats.dealloc_calls, 1);
  }
  EXPECT_EQ(g_stats.alloc_calls, g_stats.dealloc_calls);

  cxx14::shared_ptr<FinalTarget> __ms = cxx14::make_shared<FinalTarget>(3);
  EXPECT_EQ(__ms->value, 3);
}
