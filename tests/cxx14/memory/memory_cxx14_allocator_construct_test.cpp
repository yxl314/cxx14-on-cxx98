// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <utility>

namespace
{

struct probe3
{
  int a;
  int b;
  int c;
  probe3() : a(0), b(0), c(-7) { }
  probe3(int x, int y) : a(x), b(y), c(x + y) { }
};

struct sum9
{
  int s;
  sum9(int a, int b, int c, int d, int e, int f, int g, int h, int i)
      : s(a + b + c + d + e + f + g + h + i) { }
};

struct base_dtor
{
  static int base_dtors;
  long pad;
  base_dtor() : pad(0) { }
  ~base_dtor() { ++base_dtors; }
};

int base_dtor::base_dtors = 0;

struct derived_dtor : base_dtor
{
  static int derived_dtors;
  derived_dtor() { }
  ~derived_dtor() { ++derived_dtors; }
};

int derived_dtor::derived_dtors = 0;

struct cp_probe
{
  static int copies;
  static int moves;
  int v;
  explicit cp_probe(int x) : v(x) { }
  cp_probe(const cp_probe &o) : v(o.v + 100) { ++copies; }
  cp_probe(cp_probe &&o) noexcept : v(o.v + 200)
  {
    ++moves;
    o.v = -1;
  }
  cp_probe &operator=(const cp_probe &) = delete;
  cp_probe &operator=(cp_probe &&) = delete;
};

int cp_probe::copies = 0;
int cp_probe::moves = 0;

struct cat_probe
{
  int kind;
  explicit cat_probe(int &) : kind(1) { }
  explicit cat_probe(const int &) : kind(2) { }
  explicit cat_probe(int &&) : kind(3) { }
};

struct mv_probe
{
  int v;
  mv_probe() : v(0) { }
  explicit mv_probe(int x) : v(x) { }
  mv_probe(const mv_probe &) = delete;
  mv_probe &operator=(const mv_probe &) = delete;
  mv_probe(mv_probe &&o) noexcept : v(o.v) { o.v = -1; }
  mv_probe &operator=(mv_probe &&o) noexcept
  {
    v = o.v;
    o.v = -1;
    return *this;
  }
  explicit mv_probe(const cxx14::tag<mv_probe> &o) : v(o.get().v) { o.get().v = -1; }
  mv_probe &operator=(const cxx14::tag<mv_probe> &o)
  {
    v = o.get().v;
    o.get().v = -1;
    return *this;
  }
};

struct fwd_alloc
{
  typedef int value_type;
  typedef int *pointer;
  typedef const int *const_pointer;
  typedef ::std::size_t size_type;
  typedef ::std::ptrdiff_t difference_type;

  static int construct_calls;
  static int destroy_calls;

  int *allocate(::std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, ::std::size_t) { ::operator delete(p); }
  template<typename U, typename... Args>
  void construct(U *p, Args &&...args)
  {
    ++construct_calls;
    ::new (static_cast<void *>(p)) U(static_cast<Args &&>(args)...);
  }
  template<typename U>
  void destroy(U *p)
  {
    ++destroy_calls;
    p->~U();
  }
};

int fwd_alloc::construct_calls = 0;
int fwd_alloc::destroy_calls = 0;

}

TEST(MemoryCxx14AllocatorConstruct, AllocatorAndNewAllocatorMemberVariadicConstruct)
{
  cxx14::allocator<probe3> a;
  probe3 *p = a.allocate(3);
  a.construct(p);
  a.construct(p + 1, 7, 0);
  a.construct(p + 2, 3, 4);
  EXPECT_EQ(0, p[0].a);
  EXPECT_EQ(-7, p[0].c);
  EXPECT_EQ(7, p[1].a);
  EXPECT_EQ(7, p[1].c);
  EXPECT_EQ(3, p[2].a);
  EXPECT_EQ(4, p[2].b);
  EXPECT_EQ(7, p[2].c);
  a.destroy(p + 2);
  a.destroy(p + 1);
  a.destroy(p);
  a.deallocate(p, 3);

  cxx14::new_allocator<probe3> na;
  probe3 *q = na.allocate(2);
  na.construct(q, 3, 4);
  na.construct(q + 1);
  EXPECT_EQ(7, q[0].c);
  EXPECT_EQ(-7, q[1].c);
  na.destroy(q + 1);
  na.destroy(q);
  na.deallocate(q, 2);

  EXPECT_TRUE((::std::is_same<cxx14::allocator<void>::value_type, void>::value));
  EXPECT_TRUE((::std::is_same<cxx14::allocator<void>::rebind<int>::other,
                              cxx14::allocator<int> >::value));
}

TEST(MemoryCxx14AllocatorConstruct, TemplateDestroyCallsDerivedDestructor)
{
  base_dtor::base_dtors = 0;
  derived_dtor::derived_dtors = 0;
  cxx14::allocator<base_dtor> a;
  base_dtor *storage = a.allocate(2);
  derived_dtor *d0 = ::new (static_cast<void *>(storage)) derived_dtor();
  derived_dtor *d1 = ::new (static_cast<void *>(storage + 1)) derived_dtor();
  cxx14::allocator_traits<cxx14::allocator<base_dtor> >::destroy(a, d0);
  a.destroy(d1);
  EXPECT_EQ(2, derived_dtor::derived_dtors);
  EXPECT_EQ(2, base_dtor::base_dtors);
  a.deallocate(storage, 2);
}

TEST(MemoryCxx14AllocatorConstruct, RvalueForwardingMatchesStdAllocator)
{
  cp_probe::copies = 0;
  cp_probe::moves = 0;
  cxx14::allocator<cp_probe> a;
  cp_probe *p = a.allocate(2);
  cxx14::allocator_traits<cxx14::allocator<cp_probe> >::construct(a, p, cp_probe(5));
  const int cx_copies = cp_probe::copies;
  const int cx_moves = cp_probe::moves;
  const int cx_value = p[0].v;

  cp_probe::copies = 0;
  cp_probe::moves = 0;
  ::std::allocator<cp_probe> sa;
  cp_probe *sp = sa.allocate(2);
  ::std::allocator_traits< ::std::allocator<cp_probe> >::construct(sa, sp, cp_probe(5));
  const int std_copies = cp_probe::copies;
  const int std_moves = cp_probe::moves;
  const int std_value = sp[0].v;
  EXPECT_EQ(0, cx_copies);
  EXPECT_EQ(1, cx_moves);
  EXPECT_EQ(std_copies, cx_copies);
  EXPECT_EQ(std_moves, cx_moves);
  EXPECT_EQ(std_value, cx_value);
  EXPECT_EQ(205, cx_value);

  cp_probe::copies = 0;
  cp_probe::moves = 0;
  cp_probe lv(9);
  cxx14::allocator_traits<cxx14::allocator<cp_probe> >::construct(a, p + 1, lv);
  const int cx_lv_copies = cp_probe::copies;
  const int cx_lv_moves = cp_probe::moves;
  const int cx_lv_value = p[1].v;

  cp_probe::copies = 0;
  cp_probe::moves = 0;
  ::std::allocator_traits< ::std::allocator<cp_probe> >::construct(sa, sp + 1, lv);
  const int std_lv_copies = cp_probe::copies;
  const int std_lv_moves = cp_probe::moves;
  const int std_lv_value = sp[1].v;
  EXPECT_EQ(1, cx_lv_copies);
  EXPECT_EQ(0, cx_lv_moves);
  EXPECT_EQ(std_lv_copies, cx_lv_copies);
  EXPECT_EQ(std_lv_moves, cx_lv_moves);
  EXPECT_EQ(std_lv_value, cx_lv_value);
  EXPECT_EQ(109, cx_lv_value);

  a.destroy(p);
  a.destroy(p + 1);
  a.deallocate(p, 2);
  ::std::allocator_traits< ::std::allocator<cp_probe> >::destroy(sa, sp);
  ::std::allocator_traits< ::std::allocator<cp_probe> >::destroy(sa, sp + 1);
  sa.deallocate(sp, 2);
}

TEST(MemoryCxx14AllocatorConstruct, PreservesLvalueConstAndRvalueCategories)
{
  cxx14::allocator<cat_probe> a;
  cat_probe *p = a.allocate(4);
  int x = 1;
  const int cx = 2;
  int y = 4;

  cxx14::allocator_traits<cxx14::allocator<cat_probe> >::construct(a, p, x);
  cxx14::allocator_traits<cxx14::allocator<cat_probe> >::construct(a, p + 1, cx);
  cxx14::allocator_traits<cxx14::allocator<cat_probe> >::construct(a, p + 2, 3);
  cxx14::allocator_traits<cxx14::allocator<cat_probe> >::construct(
      a, p + 3, static_cast<int &&>(y));
  EXPECT_EQ(1, p[0].kind);
  EXPECT_EQ(2, p[1].kind);
  EXPECT_EQ(3, p[2].kind);
  EXPECT_EQ(3, p[3].kind);

  a.construct(p, 5);
  EXPECT_EQ(3, p[0].kind);
  a.destroy(p);
  a.destroy(p + 1);
  a.destroy(p + 2);
  a.destroy(p + 3);
  a.deallocate(p, 4);
}

TEST(MemoryCxx14AllocatorConstruct, ForwardsToCustomAllocatorMemberHook)
{
  fwd_alloc a;
  int *raw = a.allocate(4);
  cat_probe *cp = static_cast<cat_probe *>(static_cast<void *>(raw));
  mv_probe *mp = static_cast<mv_probe *>(static_cast<void *>(raw + 2));
  int x = 1;
  const int cx = 2;

  fwd_alloc::construct_calls = 0;
  fwd_alloc::destroy_calls = 0;
  cxx14::allocator_traits<fwd_alloc>::construct(a, cp, x);
  cxx14::allocator_traits<fwd_alloc>::construct(a, cp + 1, cx);
  cxx14::allocator_traits<fwd_alloc>::construct(a, cp + 2, 3);
  EXPECT_EQ(3, fwd_alloc::construct_calls);
  EXPECT_EQ(1, cp[0].kind);
  EXPECT_EQ(2, cp[1].kind);
  EXPECT_EQ(3, cp[2].kind);

  mv_probe src(11);
  cxx14::allocator_traits<fwd_alloc>::construct(
      a, mp, static_cast<mv_probe &&>(src));
  EXPECT_EQ(11, mp[0].v);
  EXPECT_EQ(-1, src.v);

  fwd_alloc::destroy_calls = 0;
  cxx14::allocator_traits<fwd_alloc>::destroy(a, cp);
  cxx14::allocator_traits<fwd_alloc>::destroy(a, mp);
  EXPECT_EQ(2, fwd_alloc::destroy_calls);
  a.deallocate(raw, 4);
}

TEST(MemoryCxx14AllocatorConstruct, VariadicConstructSupportsZeroAndMoreThanEightArguments)
{
  cxx14::allocator<probe3> a;
  probe3 *p = a.allocate(2);
  cxx14::allocator_traits<cxx14::allocator<probe3> >::construct(a, p);
  EXPECT_EQ(0, p[0].a);
  EXPECT_EQ(-7, p[0].c);
  a.destroy(p);
  a.deallocate(p, 2);

  cxx14::allocator<sum9> b;
  sum9 *q = b.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<sum9> >::construct(
      b, q, 1, 2, 3, 4, 5, 6, 7, 8, 9);
  EXPECT_EQ(45, q[0].s);
  b.destroy(q);
  b.deallocate(q, 1);
}

TEST(MemoryCxx14AllocatorConstruct, TagCarrierMovesThroughAllocatorTraits)
{
  cxx14::allocator<mv_probe> a;
  mv_probe *p = a.allocate(2);

  mv_probe x(11);
  cxx14::allocator_traits<cxx14::allocator<mv_probe> >::construct(a, p, cxx14::move(x));
  EXPECT_EQ(11, p[0].v);
  EXPECT_EQ(-1, x.v);

  mv_probe y(13);
  a.construct(p + 1, cxx14::move(y));
  EXPECT_EQ(13, p[1].v);
  EXPECT_EQ(-1, y.v);

  a.destroy(p);
  a.destroy(p + 1);
  a.deallocate(p, 2);
}
