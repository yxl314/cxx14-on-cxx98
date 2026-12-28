// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{
  struct AddressHijacker
  {
    int value;
    AddressHijacker() : value(0) { }
    AddressHijacker* operator&() { return 0; }
  };

  struct CopyTracked
  {
    static int copies;
    static int destructions;
    int value;
    CopyTracked() : value(0) { }
    CopyTracked(const CopyTracked& other) : value(other.value) { ++copies; }
    ~CopyTracked() { ++destructions; }
  };
  int CopyTracked::copies = 0;
  int CopyTracked::destructions = 0;

  struct ThrowingCopy
  {
    ThrowingCopy() { }
    ThrowingCopy(const ThrowingCopy&) { throw 7; }
  };

  typedef cxx14::aligned_storage<64, 64>::type OverAligned64;

  bool is_aligned(const void* p, std::size_t alignment)
  {
    return reinterpret_cast<std::size_t>(p) % alignment == 0;
  }

  std::size_t over_aligned_max_size()
  {
    const std::size_t align = cxx14::alignment_of<OverAligned64>::value;
    return (static_cast<std::size_t>(-1) - align - sizeof(void *))
           / sizeof(OverAligned64);
  }

  std::size_t plain_max_size(std::size_t element_size)
  {
    return static_cast<std::size_t>(-1) / element_size;
  }

  std::size_t header_deducted_max_size(std::size_t element_size,
                                       std::size_t align)
  {
    return (static_cast<std::size_t>(-1) - align - sizeof(void *))
           / element_size;
  }
}

TEST(MemoryAllocator, MemberTypesAndRebind)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::const_pointer,
                              const int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::reference, int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::const_reference,
                              const int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::size_type,
                              std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::rebind<long>::other,
                              cxx14::allocator<long> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::const_pointer,
                              const int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::reference,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::const_reference,
                              const int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::size_type,
                              std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::rebind<long>::other,
                              cxx14::new_allocator<long> >::value));
}

TEST(MemoryAllocator, CrossTypeConstructionAndEquality)
{
  cxx14::allocator<int> a;
  cxx14::allocator<int> copied(a);
  cxx14::allocator<short> cross(a);
  cxx14::allocator<int> back(cross);

  EXPECT_TRUE(a == copied);
  EXPECT_TRUE(a == cross);
  EXPECT_TRUE(cross == back);
  EXPECT_FALSE(a != copied);
  EXPECT_FALSE(a != cross);
  EXPECT_TRUE(copied == back);

  cxx14::allocator<int> implicit_copy = cross;
  EXPECT_TRUE(implicit_copy == a);

  cxx14::new_allocator<int> n1;
  cxx14::new_allocator<int> n2;
  EXPECT_TRUE(n1 == n2);
  EXPECT_FALSE(n1 != n2);
}

TEST(MemoryAllocator, AddressConstructDestroy)
{
  cxx14::allocator<AddressHijacker> a;
  AddressHijacker storage[2];
  storage[0].value = 1;
  storage[1].value = 2;

  EXPECT_EQ(static_cast<AddressHijacker *>(0), &storage[0]);
  EXPECT_EQ(storage, a.address(storage[0]));
  EXPECT_EQ(cxx14::addressof(storage[0]), a.address(storage[0]));

  const AddressHijacker &const_ref = storage[1];
  const AddressHijacker *const_addr = a.address(const_ref);
  EXPECT_EQ(static_cast<const AddressHijacker *>(storage + 1), const_addr);
  EXPECT_EQ(2, const_addr->value);

  cxx14::allocator<CopyTracked> ca;
  CopyTracked *p = ca.allocate(1);
  CopyTracked source;
  source.value = 42;
  CopyTracked::copies = 0;
  CopyTracked::destructions = 0;
  ca.construct(p, source);
  EXPECT_EQ(1, CopyTracked::copies);
  EXPECT_EQ(42, p->value);
  ca.destroy(p);
  EXPECT_EQ(1, CopyTracked::destructions);
  ca.deallocate(p, 1);

  cxx14::new_allocator<AddressHijacker> na;
  EXPECT_EQ(storage, na.address(storage[0]));
  cxx14::new_allocator<CopyTracked> nca;
  CopyTracked *np = nca.allocate(1);
  nca.construct(np, source);
  EXPECT_EQ(42, np->value);
  nca.destroy(np);
  nca.deallocate(np, 1);

  cxx14::allocator<ThrowingCopy> ta;
  ThrowingCopy *tp = ta.allocate(1);
  ThrowingCopy throwing_source;
  EXPECT_THROW(ta.construct(tp, throwing_source), int);
  ta.deallocate(tp, 1);
}

TEST(MemoryAllocator, AllocateDeallocateRoundTrip)
{
  cxx14::allocator<int> a;
  int *p = a.allocate(4);
  ASSERT_TRUE(p != 0);
  for (int i = 0; i < 4; ++i)
    p[i] = i * 3;
  EXPECT_EQ(0, p[0]);
  EXPECT_EQ(6, p[2]);
  EXPECT_EQ(9, p[3]);
  a.deallocate(p, 4);

  int *zero = a.allocate(0);
  a.deallocate(zero, 0);

  cxx14::new_allocator<long> na;
  long *lp = na.allocate(2);
  ASSERT_TRUE(lp != 0);
  lp[0] = 11;
  lp[1] = 13;
  EXPECT_EQ(24, lp[0] + lp[1]);
  na.deallocate(lp, 2);
}

TEST(MemoryAllocator, BadAllocPath)
{
  cxx14::allocator<int> a;
  const std::size_t max_n = a.max_size();
  ASSERT_GT(max_n, static_cast<std::size_t>(0));

  volatile std::size_t too_many = max_n + 1;
  EXPECT_THROW(a.allocate(too_many), std::bad_alloc);

  cxx14::allocator<OverAligned64> oa;
  volatile std::size_t oa_at_max = oa.max_size();
  EXPECT_THROW(oa.allocate(oa_at_max), std::bad_alloc);

  cxx14::new_allocator<int> na;
  volatile std::size_t na_too_many = na.max_size() + 1;
  EXPECT_THROW(na.allocate(na_too_many), std::bad_alloc);
}

TEST(MemoryAllocator, OverAlignedAllocation)
{
  const std::size_t alignment = cxx14::alignment_of<OverAligned64>::value;
  ASSERT_EQ(static_cast<std::size_t>(64), alignment);

  cxx14::allocator<OverAligned64> a;
  EXPECT_TRUE(a.max_size() > 0);
  OverAligned64 *p = a.allocate(3);
  ASSERT_TRUE(p != 0);
  EXPECT_TRUE(is_aligned(p, alignment));
  EXPECT_TRUE(is_aligned(p + 1, alignment));
  EXPECT_TRUE(is_aligned(p + 2, alignment));
  a.deallocate(p, 3);

  cxx14::new_allocator<OverAligned64> na;
  OverAligned64 *np = na.allocate(2);
  ASSERT_TRUE(np != 0);
  EXPECT_TRUE(is_aligned(np, alignment));
  EXPECT_TRUE(is_aligned(np + 1, alignment));
  na.deallocate(np, 2);
}

TEST(MemoryAllocator, OverAlignedMaxSizeDeductsHeader)
{
  cxx14::allocator<OverAligned64> a;
  EXPECT_EQ(over_aligned_max_size(), a.max_size());

  EXPECT_TRUE(a.max_size() < static_cast<std::size_t>(-1) / sizeof(OverAligned64));

  volatile std::size_t too_many = a.max_size() + 1;
  EXPECT_THROW(a.allocate(too_many), std::bad_alloc);
  volatile std::size_t at_max = a.max_size();
  EXPECT_THROW(a.allocate(at_max), std::bad_alloc);
}

TEST(MemoryAllocator, MaxSizeValue)
{
  cxx14::allocator<int> ai;
  cxx14::allocator<char> ac;
  cxx14::allocator<double> ad;

  EXPECT_EQ(plain_max_size(sizeof(int)), ai.max_size());
  const std::size_t ad_plain = plain_max_size(sizeof(double));
  const std::size_t ad_deducted =
      header_deducted_max_size(sizeof(double),
                               cxx14::alignment_of<double>::value);
  EXPECT_TRUE(ad.max_size() == ad_plain || ad.max_size() == ad_deducted)
      << "max_size()=" << ad.max_size() << "，契约允许 " << ad_plain << " 或 "
      << ad_deducted;

  EXPECT_EQ(plain_max_size(sizeof(char)), ac.max_size());

  EXPECT_GT(ai.max_size(), static_cast<std::size_t>(0));
  EXPECT_GT(ac.max_size(), static_cast<std::size_t>(0));
  EXPECT_GT(ad.max_size(), static_cast<std::size_t>(0));

  cxx14::new_allocator<int> ni;
  EXPECT_EQ(ai.max_size(), ni.max_size());
  EXPECT_EQ(plain_max_size(sizeof(int)), ni.max_size());
}

TEST(MemoryAllocator, PropagateAndAlwaysEqualMembers)
{
  EXPECT_TRUE((cxx14::is_same<
               cxx14::allocator<int>::propagate_on_container_move_assignment,
               cxx14::true_type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::is_always_equal,
                              cxx14::true_type>::value));
  EXPECT_TRUE(cxx14::allocator<int>::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator<int>::is_always_equal::value);

  EXPECT_TRUE(cxx14::allocator_traits<
              cxx14::allocator<int> >::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value);

  EXPECT_TRUE(cxx14::new_allocator<int>::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator_traits<
              cxx14::new_allocator<int> >::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator_traits<
              cxx14::new_allocator<int> >::is_always_equal::value);
}

TEST(MemoryAllocator, VoidAllocatorTypes)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::const_pointer,
                              const void *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::rebind<int>::other,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE(cxx14::allocator<void>::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator<void>::is_always_equal::value);
}

TEST(MemoryAllocator, AllocatorVoidTraits)
{
  typedef cxx14::allocator_traits<cxx14::allocator<void> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::const_pointer, const void *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::size_type, std::size_t>::value));
  EXPECT_TRUE(Traits::is_always_equal::value);
}

TEST(MemoryAllocator, InvalidUsageConstraintsAreCompileTimeOnly)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator_traits<
               cxx14::allocator<int> >::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::rebind<int>::other,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<int *>::rebind<long>::other,
                              long *>::value));
}
