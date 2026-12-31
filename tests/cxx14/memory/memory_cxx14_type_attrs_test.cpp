// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include <cxx14/memory/memory.hpp>

namespace
{

struct UsesAlloc
{
  typedef cxx14::allocator<int> allocator_type;
};

struct NoAlloc
{
};

struct UsesStdAlloc
{
  typedef ::std::allocator<int> allocator_type;
};

struct TrackedPtr
{
  typedef int element_type;
  typedef long difference_type;
  int* p;

  static TrackedPtr pointer_to(int& r)
  {
    TrackedPtr t = { &r };
    return t;
  }
};

struct FinalAlloc final
{
  typedef int value_type;
  typedef value_type* pointer;
  typedef const value_type* const_pointer;
  typedef value_type& reference;
  typedef const value_type& const_reference;
  typedef ::std::size_t size_type;
  typedef ::std::ptrdiff_t difference_type;

  template<typename U>
  struct rebind
  {
    typedef FinalAlloc other;
  };

  FinalAlloc() { }

  pointer allocate(size_type n)
  {
    return static_cast<pointer>(::operator new(n * sizeof(value_type)));
  }

  void deallocate(pointer p, size_type)
  {
    ::operator delete(p);
  }
};

template<typename T>
struct MinimalAlloc
{
  typedef T value_type;

  T* allocate(::std::size_t n)
  {
    return static_cast<T*>(::operator new(n * sizeof(T)));
  }

  void deallocate(T* p, ::std::size_t)
  {
    ::operator delete(p);
  }
};

static const int tag_to_int(cxx14::allocator_arg_t)
{
  return 7;
}

TEST(MemoryCxx14TypeAttrs, T3DataMemberAndConstexprConstantSurface)
{
const cxx14::allocator_arg_t copy = cxx14::allocator_arg;
  (void)copy;
  const cxx14::allocator_arg_t* addr = &cxx14::allocator_arg;
  EXPECT_EQ(addr, &cxx14::allocator_arg);
EXPECT_EQ(cxx14::get_pointer_safety(), cxx14::pointer_safety::relaxed);
}

TEST(MemoryCxx14TypeAttrs, T4TemplateDefaultsSpecializationsAndFinalBoundary)
{
  int value = 42;

  int* p = cxx14::pointer_traits<int*>::pointer_to(value);
  EXPECT_EQ(p, &value);
  EXPECT_EQ(*p, 42);

  TrackedPtr tp = cxx14::pointer_traits<TrackedPtr>::pointer_to(value);
  EXPECT_EQ(tp.p, &value);
  EXPECT_EQ(*tp.p, 42);

FinalAlloc fa;
  int* fp = cxx14::allocator_traits<FinalAlloc>::allocate(fa, 2);
  ASSERT_TRUE(fp != 0);
  fp[0] = 1;
  fp[1] = 2;
  EXPECT_EQ(fp[0] + fp[1], 3);
  cxx14::allocator_traits<FinalAlloc>::deallocate(fa, fp, 2);
cxx14::allocator<int> a1;
  cxx14::allocator<int> a2 =
      cxx14::allocator_traits<cxx14::allocator<int> >::select_on_container_copy_construction(a1);
  EXPECT_TRUE(a2 == a1);
  EXPECT_EQ(a2.max_size(), a1.max_size());

  MinimalAlloc<int> ma;
  int* mp = cxx14::allocator_traits<MinimalAlloc<int> >::allocate(ma, 1);
  ASSERT_TRUE(mp != 0);
  *mp = 9;
  EXPECT_EQ(*mp, 9);
  cxx14::allocator_traits<MinimalAlloc<int> >::deallocate(ma, mp, 1);

}

}
