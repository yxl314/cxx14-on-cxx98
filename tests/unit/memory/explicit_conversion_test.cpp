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

TEST(MemoryExplicit, AllocatorAndNewAllocatorConversions)
{
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator<int>,
                                           cxx14::allocator<long> >::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::allocator<long>,
                                             cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator<void>,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::allocator<int>,
                                             cxx14::allocator<void> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator<int>,
                                            cxx14::allocator<void> >::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::allocator<void>,
                                              cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::allocator<int>, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::allocator<void> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int,
                                            cxx14::new_allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::new_allocator<int>,
                                              int>::value));

  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::new_allocator<int>,
                                           cxx14::new_allocator<long> >::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator<int>,
                                           cxx14::new_allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::new_allocator<int>,
                                            cxx14::allocator<int> >::value));

  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_move_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::allocator<void> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::new_allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<cxx14::allocator<int> >::value));

  cxx14::allocator<long> al = cxx14::allocator<int>();
  EXPECT_TRUE(al == cxx14::allocator<long>());
  cxx14::allocator<int> ai = cxx14::allocator<void>();
  EXPECT_TRUE(ai == cxx14::allocator<int>());
  cxx14::new_allocator<long> nl = cxx14::new_allocator<int>();
  EXPECT_TRUE(nl == cxx14::new_allocator<long>());
  cxx14::allocator<int> a;
  cxx14::new_allocator<int> na = a;
  EXPECT_TRUE(na == cxx14::new_allocator<int>());
  EXPECT_TRUE(a == na);
  cxx14::allocator<int> b;
  cxx14::allocator<long> c;
  EXPECT_TRUE(b == c);
  EXPECT_FALSE(b != c);

  int x = 0;
  int *px = a.address(x);
  const int cx = 0;
  const int *pcx = a.address(cx);
  EXPECT_TRUE(px == &x);
  EXPECT_TRUE(pcx == &cx);
  EXPECT_TRUE(a.max_size() > 0u);
  int *p = a.allocate(1);
  a.construct(p, 7);
  EXPECT_EQ(7, *p);
  a.destroy(p);
  a.deallocate(p, 1);
  cxx14::new_allocator<int> n;
  EXPECT_TRUE(n.max_size() > 0u);
  int *np = n.allocate(1);
  n.construct(np, 9);
  EXPECT_EQ(9, *np);
  n.destroy(np);
  n.deallocate(np, 1);
}

TEST(MemoryExplicit, UsesAllocatorTraitMatrix)
{
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolder,
                                           cxx14::allocator<long> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolderLong,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolder,
                                           cxx14::allocator<void> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<
                         UsesHolder, const cxx14::allocator<int> &>::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<
                         UsesHolder, cxx14::allocator<int> &>::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<const UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<volatile UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<const volatile UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<UsesHolder, int>::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<int,
                                            cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<cxx14::allocator<int>,
                                            cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<NoAllocatorType,
                                            cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<UsesHolder,
                                            cxx14::new_allocator<int> >::value));
}

namespace
{
UaProbe *at_ua_alloc(cxx14::allocator<UaProbe> &__a)
{
  return cxx14::allocator_traits<cxx14::allocator<UaProbe> >::allocate(__a, 1);
}
}

TEST(MemoryExplicit, AllocatorTraitsTypesAndConversions)
{
  typedef cxx14::allocator_traits<cxx14::allocator<int> > at_int;
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::value_type, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::allocator_type,
                                    cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::pointer, int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::const_pointer, const int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::void_pointer, void *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::const_void_pointer,
                                    const void *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::difference_type,
                                    std::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::size_type,
                                    std::size_t>::value));
  EXPECT_FALSE((bool)(at_int::propagate_on_container_copy_assignment::value));
  EXPECT_TRUE((bool)(at_int::propagate_on_container_move_assignment::value));
  EXPECT_FALSE((bool)(at_int::propagate_on_container_swap::value));
  EXPECT_TRUE((bool)(at_int::is_always_equal::value));
  EXPECT_TRUE(at_int::is_always_equal());
  EXPECT_TRUE((bool)(cxx14::is_convertible<at_int::is_always_equal,
                                           bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::uses_allocator<UsesHolder,
                                               cxx14::allocator<int> >,
                         bool>::value));

  EXPECT_TRUE((bool)(cxx14::is_same<
                         at_int::rebind_traits<long>::pointer, long *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         at_int::rebind_traits<long>::value_type, long>::value));
  cxx14::allocator<int> a;
  EXPECT_EQ(a.max_size(), at_int::max_size(a));

  typedef cxx14::allocator_traits<cxx14::allocator<void> > at_void;
  EXPECT_TRUE((bool)(cxx14::is_same<at_void::value_type, void>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_void::pointer, void *>::value));
  cxx14::allocator<void> av;
  cxx14::allocator<void> av2 = at_void::select_on_container_copy_construction(av);
  (void)av2;
  char raw[sizeof(DtorProbe)];
  DtorProbe *dp = reinterpret_cast<DtorProbe *>(raw);
  int before = DtorProbe::destroyed;
  at_void::construct(av, dp);
  at_void::destroy(av, dp);
  EXPECT_EQ(before + 1, DtorProbe::destroyed);

  typedef cxx14::allocator_traits<MinAlloc> at_min;
  EXPECT_TRUE((bool)(cxx14::is_same<at_min::pointer, int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_min::difference_type,
                                    std::ptrdiff_t>::value));
  EXPECT_FALSE((bool)(at_min::propagate_on_container_copy_assignment::value));
  EXPECT_TRUE((bool)(at_min::is_always_equal::value));
  MinAlloc m;
  const std::size_t expected_max =
      (std::numeric_limits<std::size_t>::max)() / sizeof(int);
  EXPECT_EQ(expected_max, at_min::max_size(m));
  int *mp = at_min::allocate(m, 1);
  at_min::construct(m, mp, 5);
  EXPECT_EQ(5, *mp);
  at_min::destroy(m, mp);
  at_min::deallocate(m, mp, 1);

  typedef cxx14::allocator_traits<FancyAlloc> at_fancy;
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::pointer, FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::const_pointer, FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::void_pointer, FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::const_void_pointer,
                                    FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::difference_type, long>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::size_type,
                                    unsigned long>::value));

  cxx14::allocator<UaProbe> ua_alloc;
  UaProbe *up = at_ua_alloc(ua_alloc);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::construct(
      ua_alloc, up, 42);
  EXPECT_EQ(1, up->which);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::destroy(ua_alloc, up);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::construct(
      ua_alloc, up, 42, ua_alloc);
  EXPECT_EQ(3, up->which);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::destroy(ua_alloc, up);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::deallocate(
      ua_alloc, up, 1);

  typedef cxx14::allocator_traits<MoveOnlyAlloc> at_mo;
  EXPECT_TRUE((bool)(at_mo::is_always_equal::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_mo::pointer, int *>::value));
  MoveOnlyAlloc mo;
  int *mop = at_mo::allocate(mo, 1);
  at_mo::construct(mo, mop, 8);
  EXPECT_EQ(8, *mop);
  at_mo::destroy(mo, mop);
  at_mo::deallocate(mo, mop, 1);

}

TEST(MemoryExplicit, PointerTraitsAlignAndAddressof)
{
  int x = 0;
  int *p = cxx14::pointer_traits<int *>::pointer_to(x);
  const int *cp = cxx14::pointer_traits<int *>::pointer_to(x);
  void *vp = cxx14::pointer_traits<int *>::pointer_to(x);
  EXPECT_TRUE(p == &x);
  EXPECT_TRUE(cp == &x);
  EXPECT_TRUE(vp == &x);
  const int cx = 0;
  const int *ccp = cxx14::pointer_traits<const int *>::pointer_to(cx);
  EXPECT_TRUE(ccp == &cx);
  volatile int vx = 0;
  volatile int *vvp = cxx14::pointer_traits<volatile int *>::pointer_to(vx);
  EXPECT_TRUE(vvp == &vx);
  const volatile int cvx = 0;
  const volatile int *cvvp =
      cxx14::pointer_traits<const volatile int *>::pointer_to(cvx);
  EXPECT_TRUE(cvvp == &cvx);

  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<int *>::rebind<const int>::other,
                         const int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<void *>::rebind<int>::other,
                         int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<int *>::element_type, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<const void *>::element_type,
                         const void>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<int *>::difference_type,
                         std::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<FancyPtr>::element_type,
                         int>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<FancyPtr>::difference_type,
                         long>::value));
  FancyPtr fp = cxx14::pointer_traits<FancyPtr>::pointer_to(x);
  EXPECT_TRUE(fp.p == &x);

  AlignBuf buf;
  void *base = &buf;
  std::size_t space = sizeof(buf);
  void *aligned = cxx14::align(8, 4, base, space);
  EXPECT_TRUE(aligned != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(aligned) % 8u);
  EXPECT_TRUE(base == aligned);
  EXPECT_TRUE(space <= sizeof(buf));
  void *bad = cxx14::align(3, 4, base, space);
  EXPECT_TRUE(bad == 0);
  std::size_t small = 1;
  void *smallp = &buf;
  EXPECT_TRUE(cxx14::align(8, 4, smallp, small) == 0);
  std::size_t zero = 0;
  void *zerop = &buf;
  EXPECT_TRUE(cxx14::align(1, 0, zerop, zero) == &buf);

  void *(*fp_align)(std::size_t, std::size_t, void *&, std::size_t &) =
      &cxx14::align;
  int *(*fp_addr)(int &) = &cxx14::addressof<int>;
  cxx14::pointer_safety (*fp_ps)() = &cxx14::get_pointer_safety;
  void (*fp_decl)(void *) = &cxx14::declare_reachable;
  int *(*fp_undecl)(int *) = &cxx14::undeclare_reachable<int>;
  void (*fp_noptr)(char *, std::size_t) = &cxx14::declare_no_pointers;
  EXPECT_TRUE(fp_align == &cxx14::align);
  EXPECT_TRUE(fp_addr ==
      static_cast<int *(*)(int &)>(&cxx14::addressof<int>));
  EXPECT_TRUE(fp_ps == &cxx14::get_pointer_safety);
  EXPECT_TRUE(fp_decl == &cxx14::declare_reachable);
  EXPECT_TRUE(fp_undecl ==
      static_cast<int *(*)(int *)>(&cxx14::undeclare_reachable<int>));
  EXPECT_TRUE(fp_noptr == &cxx14::declare_no_pointers);

  OverloadedAddr oa;
  oa.value = 5;
  EXPECT_TRUE((&oa) == 0);
  OverloadedAddr *ap = cxx14::addressof(oa);
  EXPECT_TRUE(ap != 0);
  EXPECT_EQ(5, ap->value);
  const OverloadedAddr coa = oa;
  EXPECT_TRUE((&coa) == 0);
  const OverloadedAddr *cap = cxx14::addressof(coa);
  EXPECT_TRUE(cap != 0);
  EXPECT_EQ(5, cap->value);
  volatile int vi = 0;
  volatile int *vip = cxx14::addressof(vi);
  EXPECT_TRUE(vip == &vi);
  const volatile int cvi = 0;
  const volatile int *cvip = cxx14::addressof(cvi);
  EXPECT_TRUE(cvip == &cvi);
}

TEST(MemoryExplicit, PointerSafetyCarrierAndSafeBoolBoundaries)
{
  cxx14::pointer_safety relaxed = cxx14::pointer_safety::relaxed;
  cxx14::pointer_safety preferred = cxx14::pointer_safety::preferred;
  cxx14::pointer_safety strict = cxx14::pointer_safety::strict;
  EXPECT_EQ(0, static_cast<int>(relaxed));
  EXPECT_EQ(1, static_cast<int>(preferred));
  EXPECT_EQ(2, static_cast<int>(strict));
  EXPECT_TRUE(relaxed == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::relaxed == relaxed);
  EXPECT_TRUE(relaxed != strict);
  EXPECT_TRUE(relaxed < strict);
  int seen = 0;
  switch (preferred)
    {
    case cxx14::pointer_safety::preferred:
      seen = 1;
      break;
    default:
      break;
    }
  EXPECT_EQ(1, seen);
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);
  cxx14::pointer_safety copy = strict;
  EXPECT_TRUE(copy == strict);

  cxx14::pointer_safety def;
  EXPECT_TRUE(def == cxx14::pointer_safety::relaxed);

  int obj = 0;
  char region[4] = { 0, 0, 0, 0 };
  cxx14::declare_reachable(&obj);
  EXPECT_TRUE(cxx14::undeclare_reachable(&obj) == &obj);
  const int cobj = 0;
  EXPECT_TRUE(cxx14::undeclare_reachable(&cobj) == &cobj);
  cxx14::declare_no_pointers(region, sizeof(region));
  cxx14::undeclare_no_pointers(region, sizeof(region));

  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::pointer_safety, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::pointer_safety, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::pointer_safety>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::pointer_safety, int>::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator<int>, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator<void>, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal,
                         bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::uses_allocator<UsesHolder,
                                               cxx14::allocator<int> >,
                         bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::pointer_safety>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::new_allocator<int> >::value));
}
