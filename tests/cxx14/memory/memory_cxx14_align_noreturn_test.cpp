// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>
#include <thread>
#include <type_traits>

namespace
{
  struct OverAligned32 { alignas(32) char c; };
  struct OverAligned64 { alignas(64) char c; };
  struct OverAligned128 { alignas(128) char c; };
  struct OverAligned256 { alignas(256) char c; };
  struct OverAligned512 { alignas(512) char c; };

  struct Plain { double d; };

  struct AllocAware
  {
    typedef cxx14::allocator<int> allocator_type;
  };

  thread_local cxx14::pointer_safety g_tls_safety = cxx14::pointer_safety::relaxed;
  thread_local cxx14::allocator<int> g_tls_alloc;
  thread_local int* g_tls_main_slot = 0;

  bool is_aligned(const void* p, std::size_t alignment)
  {
    return reinterpret_cast<std::size_t>(p) % alignment == 0;
  }

  template <typename T>
  std::size_t over_aligned_max_size()
  {
    return (static_cast<std::size_t>(-1) - alignof(T) - sizeof(void*)) / sizeof(T);
  }

  template <typename T>
  void check_over_aligned_type()
  {
    static_assert(alignof(T) == 32 || alignof(T) == 64
                      || alignof(T) == 128 || alignof(T) == 256
                      || alignof(T) == 512,
                  "test types must be standard alignas over-aligned types");
    static_assert(sizeof(T) % alignof(T) == 0,
                  "sizeof of alignas type is a multiple of its alignment");

    cxx14::allocator<T> a;
    T* p = a.allocate(3);
    ASSERT_TRUE(p != 0);
    EXPECT_TRUE(is_aligned(p, alignof(T)));
    EXPECT_TRUE(is_aligned(p + 1, alignof(T)));
    EXPECT_TRUE(is_aligned(p + 2, alignof(T)));
    p[0].c = 11;
    p[1].c = 22;
    p[2].c = 33;
    EXPECT_EQ(p[0].c, 11);
    EXPECT_EQ(p[2].c, 33);
    a.deallocate(p, 3);

    T* z = a.allocate(0);
    if (z != 0)
      {
        EXPECT_TRUE(is_aligned(z, alignof(T)));
      }
    a.deallocate(z, 0);

    cxx14::new_allocator<T> na;
    T* np = na.allocate(2);
    ASSERT_TRUE(np != 0);
    EXPECT_TRUE(is_aligned(np, alignof(T)));
    EXPECT_TRUE(is_aligned(np + 1, alignof(T)));
    np[0].c = 44;
    np[1].c = 55;
    EXPECT_EQ(np[1].c, 55);
    na.deallocate(np, 2);

    typedef cxx14::allocator_traits<cxx14::allocator<T> > traits;
    cxx14::allocator<T> ta;
    T* mem = traits::allocate(ta, 2);
    ASSERT_TRUE(mem != 0);
    EXPECT_TRUE(is_aligned(mem, alignof(T)));
    traits::construct(ta, mem);
    traits::construct(ta, mem + 1);
    mem[0].c = 66;
    EXPECT_EQ(mem[0].c, 66);
    traits::destroy(ta, mem);
    traits::destroy(ta, mem + 1);
    traits::deallocate(ta, mem, 2);

    EXPECT_EQ(a.max_size(), over_aligned_max_size<T>());
    EXPECT_EQ(na.max_size(), over_aligned_max_size<T>());
    EXPECT_EQ(traits::max_size(ta), over_aligned_max_size<T>());
    EXPECT_LT(a.max_size(), static_cast<std::size_t>(-1) / sizeof(T));

    bool threw = false;
    try
    {
      volatile std::size_t at_max = a.max_size();
      T* q = traits::allocate(ta, at_max);
      traits::deallocate(ta, q, at_max);
    }
    catch (const std::bad_alloc&)
    {
      threw = true;
    }
    EXPECT_TRUE(threw);
  }
}

TEST(MemoryCxx14Align, OverAlignedTypesThroughAllocatorPaths)
{
  static_assert(alignof(OverAligned32) == 32, "alignas(32) sets alignment 32");
  static_assert(alignof(OverAligned64) == 64, "alignas(64) sets alignment 64");
  static_assert(alignof(OverAligned128) == 128, "alignas(128) sets alignment 128");
  static_assert(alignof(OverAligned256) == 256, "alignas(256) sets alignment 256");
  static_assert(alignof(OverAligned512) == 512, "alignas(512) sets alignment 512");
  static_assert(sizeof(OverAligned32) == 32, "alignas(32) struct size 32");
  static_assert(sizeof(OverAligned64) == 64, "alignas(64) struct size 64");
  static_assert(sizeof(OverAligned128) == 128, "alignas(128) struct size 128");
  static_assert(sizeof(OverAligned256) == 256, "alignas(256) struct size 256");
  static_assert(sizeof(OverAligned512) == 512, "alignas(512) struct size 512");

  static_assert(alignof(OverAligned32) > alignof(long double),
                "OverAligned32 must exceed the allocator over-aligned threshold");
  static_assert(alignof(OverAligned512) > alignof(long double),
                "OverAligned512 must exceed the allocator over-aligned threshold");

  check_over_aligned_type<OverAligned32>();
  check_over_aligned_type<OverAligned64>();
  check_over_aligned_type<OverAligned128>();
  check_over_aligned_type<OverAligned256>();
  check_over_aligned_type<OverAligned512>();

  cxx14::allocator<Plain> pa;
  cxx14::new_allocator<Plain> pna;
  EXPECT_EQ(pa.max_size(), static_cast<std::size_t>(-1) / sizeof(Plain));
  EXPECT_EQ(pna.max_size(), static_cast<std::size_t>(-1) / sizeof(Plain));
  EXPECT_GT(pa.max_size(), over_aligned_max_size<OverAligned64>());
  Plain* pp = pa.allocate(2);
  ASSERT_TRUE(pp != 0);
  pp[0].d = 1.5;
  pp[1].d = 2.5;
  EXPECT_EQ(pp[1].d, 2.5);
  pa.deallocate(pp, 2);
}

TEST(MemoryCxx14Align, AlignHelperStandardAlignmentsAndBoundaries)
{
  alignas(64) unsigned char buffer[8192];

  const std::size_t alignments[] = {1, 2, 4, 8, 16, 32, 64, 128, 256};
  for (std::size_t i = 0; i < sizeof(alignments) / sizeof(alignments[0]); ++i)
  {
    const std::size_t a = alignments[i];
    for (std::size_t off = 0; off < 8; ++off)
    {
      void* ptr = buffer + off;
      std::size_t space = sizeof(buffer) - off;
      void* r = cxx14::align(a, 16, ptr, space);
      EXPECT_TRUE(r != 0);
      EXPECT_TRUE(is_aligned(r, a));
      EXPECT_EQ(ptr, r);
      EXPECT_GE(space, static_cast<std::size_t>(16));
    }
  }

  {
    void* ptr = buffer + 1;
    std::size_t space = 63 + 8 - 1;
    EXPECT_EQ(cxx14::align(64, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(70));

    ptr = buffer + 1;
    space = 63 + 8;
    void* r = cxx14::align(64, 8, ptr, space);
    EXPECT_EQ(r, static_cast<void*>(buffer + 64));
    EXPECT_EQ(ptr, r);
    EXPECT_EQ(space, static_cast<std::size_t>(8));
  }

  {
    void* ptr = buffer + 1;
    std::size_t space = 4;
    EXPECT_EQ(cxx14::align(64, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(4));
  }

  {
    void* ptr = buffer + 1;
    std::size_t space = 4096;
    EXPECT_EQ(cxx14::align(3, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(4096));

    EXPECT_EQ(cxx14::align(0, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(4096));
  }

  {
    void* ptr = buffer + 5;
    std::size_t space = 10;
    void* r = cxx14::align(1, 8, ptr, space);
    EXPECT_EQ(r, static_cast<void*>(buffer + 5));
    EXPECT_EQ(ptr, r);
    EXPECT_EQ(space, static_cast<std::size_t>(10));
  }

  {
    void* ptr = buffer + 3;
    std::size_t space = sizeof(buffer) - 3;
    unsigned char* r = static_cast<unsigned char*>(cxx14::align(256, 32, ptr, space));
    ASSERT_TRUE(r != 0);
    EXPECT_TRUE(is_aligned(r, 256));
    for (std::size_t i = 0; i < 32; ++i)
      r[i] = static_cast<unsigned char>(i + 1);
    EXPECT_EQ(r[0], static_cast<unsigned char>(1));
    EXPECT_EQ(r[31], static_cast<unsigned char>(32));
  }

  {
    alignas(4096) static unsigned char big_buffer[16384];
    const std::size_t wide[] = {512, 1024, 2048, 4096};
    for (std::size_t i = 0; i < sizeof(wide) / sizeof(wide[0]); ++i)
    {
      for (std::size_t off = 0; off < 8; ++off)
      {
        void* ptr = big_buffer + off;
        std::size_t space = sizeof(big_buffer) - off;
        void* r = cxx14::align(wide[i], 16, ptr, space);
        ASSERT_TRUE(r != 0);
        EXPECT_TRUE(is_aligned(r, wide[i]));
        EXPECT_EQ(ptr, r);
        EXPECT_GE(space, static_cast<std::size_t>(16));
      }
    }
  }
}

TEST(MemoryCxx14Align, ExceptionSpecificationsMatchGCC64Reference)
{
  void* vp = 0;
  std::size_t sp = 0;
  static_assert(noexcept(cxx14::align(64, 8, vp, sp)),
                "align() must be noexcept (C++14 [ptr.align], GCC 6.4 memory:115)");

  static_assert(noexcept(cxx14::get_pointer_safety()),
                "get_pointer_safety() must be noexcept (GCC 6.4 memory:147)");

  static_assert(!noexcept(cxx14::declare_reachable(static_cast<void*>(0))),
                "declare_reachable is not noexcept (GCC 6.4 memory:131)");
  int reachable = 0;
  static_assert(!noexcept(cxx14::undeclare_reachable(&reachable)),
                "undeclare_reachable is not noexcept (GCC 6.4 memory:134-136)");
  static_assert(!noexcept(cxx14::declare_no_pointers(static_cast<char*>(0), 0)),
                "declare_no_pointers is not noexcept (GCC 6.4 memory:138-139)");
  static_assert(!noexcept(cxx14::undeclare_no_pointers(static_cast<char*>(0), 0)),
                "undeclare_no_pointers is not noexcept (GCC 6.4 memory:141-142)");

  int x = 0;
  static_assert(noexcept(cxx14::pointer_traits<int*>::pointer_to(x)),
                "pointer_traits<T*>::pointer_to must be noexcept (GCC 6.4 ptr_traits.h:141)");
  EXPECT_EQ(cxx14::pointer_traits<int*>::pointer_to(x), &x);

  cxx14::allocator<OverAligned64> oa;
  cxx14::new_allocator<OverAligned64> ona;
  cxx14::allocator_traits<cxx14::allocator<OverAligned64> > otr;
  static_assert(noexcept(otr.max_size(oa)),
                "allocator_traits::max_size must be noexcept (GCC 6.4 alloc_traits.h:366)");
  static_assert(noexcept(oa.max_size()), "allocator::max_size must be noexcept");
  static_assert(noexcept(ona.max_size()), "new_allocator::max_size must be noexcept");

  cxx14::declare_reachable(&reachable);
  int* same = cxx14::undeclare_reachable(&reachable);
  EXPECT_EQ(same, &reachable);
  char bytes[4] = {0, 0, 0, 0};
  cxx14::declare_no_pointers(bytes, sizeof(bytes));
  cxx14::undeclare_no_pointers(bytes, sizeof(bytes));
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);
}

TEST(MemoryCxx14Align, AllocateSharedOverAlignedThroughAllocatorPath)
{
  cxx14::shared_ptr<OverAligned64> sp =
      cxx14::allocate_shared<OverAligned64>(cxx14::allocator<OverAligned64>());
  ASSERT_TRUE(sp.get() != 0);
  EXPECT_TRUE(is_aligned(sp.get(), alignof(OverAligned64)));
  sp->c = 7;
  EXPECT_EQ(sp->c, 7);
  sp.reset();
  EXPECT_TRUE(sp.get() == 0);

  cxx14::shared_ptr<OverAligned256> sp256 =
      cxx14::allocate_shared<OverAligned256>(cxx14::allocator<OverAligned256>());
  ASSERT_TRUE(sp256.get() != 0);
  EXPECT_TRUE(is_aligned(sp256.get(), alignof(OverAligned256)));
}

TEST(MemoryCxx14Tls, ThreadLocalStorageCarriesIndependentMemoryObjects)
{
  static_assert(std::is_same<decltype(g_tls_safety), cxx14::pointer_safety>::value,
                "thread_local cxx14::pointer_safety keeps the public type");
  static_assert(std::is_same<decltype(g_tls_alloc), cxx14::allocator<int> >::value,
                "thread_local cxx14::allocator<int> keeps the public type");
  static_assert(alignof(decltype(g_tls_safety)) == alignof(cxx14::pointer_safety),
                "thread_local instance has the type's alignment");

  EXPECT_TRUE(g_tls_safety == cxx14::pointer_safety::relaxed);
  g_tls_safety = cxx14::pointer_safety::strict;

  g_tls_main_slot = g_tls_alloc.allocate(1);
  ASSERT_TRUE(g_tls_main_slot != 0);
  *g_tls_main_slot = 42;

  const cxx14::allocator<int>::size_type expected_max =
      static_cast<cxx14::allocator<int>::size_type>(-1) / sizeof(int);
  bool worker_initially_relaxed = false;
  bool worker_state_preferred = false;
  bool worker_values_ok = false;
  int* worker_slot_seen = 0;
  std::thread worker([&]() {
    worker_initially_relaxed = (g_tls_safety == cxx14::pointer_safety::relaxed);
    g_tls_safety = cxx14::pointer_safety::preferred;
    worker_state_preferred = (g_tls_safety == cxx14::pointer_safety::preferred);
    int* p = g_tls_alloc.allocate(2);
    worker_slot_seen = p;
    if (p != 0)
    {
      p[0] = 7;
      p[1] = 8;
      worker_values_ok = (p[0] == 7 && p[1] == 8);
      g_tls_alloc.deallocate(p, 2);
    }
  });
  worker.join();

  EXPECT_TRUE(worker_initially_relaxed);
  EXPECT_TRUE(worker_state_preferred);
  EXPECT_TRUE(worker_values_ok);
  EXPECT_TRUE(worker_slot_seen != 0);
  EXPECT_TRUE(g_tls_safety == cxx14::pointer_safety::strict);
  EXPECT_EQ(*g_tls_main_slot, 42);
  EXPECT_EQ(g_tls_alloc.max_size(), expected_max);
  g_tls_alloc.deallocate(g_tls_main_slot, 1);
  g_tls_main_slot = 0;
}

TEST(MemoryCxx14Attr, PublicSurfaceIsUsableWithoutAttributeConsumption)
{
  cxx14::default_delete<int> del;
  int* raw_heap = new int(5);
  del(raw_heap);
  cxx14::unique_ptr<int> up(cxx14::make_unique<int>(9));
  EXPECT_EQ(*up, 9);

  cxx14::allocator<int> a;
  cxx14::new_allocator<int> na;
  int* p = a.allocate(2);
  ASSERT_TRUE(p != 0);
  a.construct(p, 3);
  a.construct(p + 1, 4);
  EXPECT_EQ(p[0], 3);
  EXPECT_EQ(p[1], 4);
  a.destroy(p);
  a.destroy(p + 1);
  a.deallocate(p, 2);
  int* np = na.allocate(1);
  ASSERT_TRUE(np != 0);
  na.deallocate(np, 1);
  typedef cxx14::allocator_traits<cxx14::allocator<int> > int_traits;
  int_traits::pointer tp = int_traits::allocate(a, 1);
  ASSERT_TRUE(tp != 0);
  int_traits::construct(a, tp, 6);
  EXPECT_EQ(*tp, 6);
  int_traits::destroy(a, tp);
  int_traits::deallocate(a, tp, 1);
  EXPECT_GT(int_traits::max_size(a), static_cast<int_traits::size_type>(0));

  int target = 11;
  EXPECT_EQ(cxx14::pointer_traits<int*>::pointer_to(target), &target);
  EXPECT_EQ(cxx14::addressof(target), &target);

  alignas(32) unsigned char buf[128];
  void* ap = buf + 1;
  std::size_t aps = sizeof(buf) - 1;
  EXPECT_TRUE(cxx14::align(32, 16, ap, aps) != 0);

  int raw[2] = {0, 0};
  int src[2] = {5, 6};
  cxx14::uninitialized_copy(src, src + 2, raw);
  EXPECT_EQ(raw[0], 5);
  EXPECT_EQ(raw[1], 6);
  cxx14::uninitialized_fill(raw, raw + 2, 8);
  EXPECT_EQ(raw[0], 8);
  EXPECT_EQ(raw[1], 8);
  cxx14::destroy(raw, raw + 2);

  EXPECT_FALSE((cxx14::uses_allocator<int, cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<AllocAware, cxx14::allocator<int> >::value));
  cxx14::allocator_arg_t alloc_tag;
  const cxx14::allocator_arg_t& alloc_tag_ref = cxx14::allocator_arg;
  EXPECT_EQ(&alloc_tag_ref, &cxx14::allocator_arg);
  EXPECT_EQ(sizeof(alloc_tag), sizeof(cxx14::allocator_arg_t));

  cxx14::declare_reachable(&target);
  int* same = cxx14::undeclare_reachable(&target);
  EXPECT_EQ(same, &target);
  char bytes[4] = {0, 0, 0, 0};
  cxx14::declare_no_pointers(bytes, sizeof(bytes));
  cxx14::undeclare_no_pointers(bytes, sizeof(bytes));
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);

  cxx14::shared_ptr<int> sp = cxx14::make_shared<int>(13);
  ASSERT_TRUE(sp.get() != 0);
  EXPECT_EQ(*sp, 13);
  cxx14::shared_ptr<int> asp = cxx14::allocate_shared<int>(cxx14::allocator<int>());
  ASSERT_TRUE(asp.get() != 0);
  *asp = 14;
  EXPECT_EQ(*asp, 14);
}
