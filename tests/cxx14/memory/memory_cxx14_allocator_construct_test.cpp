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

TEST(MemoryCxx14AllocatorConstruct, AllocatorMemberConstructAndNewAllocatorVariadic)
{
  cxx14::allocator<probe3> a;
  probe3 *p = a.allocate(3);
  // C++98 面：allocator<T>::construct 只有 construct(pointer, const T&)；
  // 0 值参与多值参转发属库的 C++11 层（1.1.12 在 c++98 下同样不可编译），
  // 故换入已构造对象，运行时对拍构造效果不变。
  a.construct(p, probe3());
  a.construct(p + 1, probe3(7, 0));
  a.construct(p + 2, probe3(3, 4));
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
  na.construct(q, probe3(3, 4));
  na.construct(q + 1, probe3());
  EXPECT_EQ(7, q[0].c);
  EXPECT_EQ(-7, q[1].c);
  na.destroy(q + 1);
  na.destroy(q);
  na.deallocate(q, 2);

}

TEST(MemoryCxx14AllocatorConstruct, TemplateDestroyCallsDerivedDestructor)
{
  base_dtor::base_dtors = 0;
  derived_dtor::derived_dtors = 0;
  // C++98 面：allocator<T>::destroy / allocator_traits::destroy 经 pointer(=T*) 只触发
  // T 自身的析构函数（1.1.12 与当前库在 c++98 下实测同为 derived=0/base=2），
  // 经基类入口析构派生对象属库的 C++11 层。这里按动态类型分配与析构，
  // 对拍两个析构入口的运行时效果：派生 + 基类各两次。
  cxx14::allocator<derived_dtor> a;
  derived_dtor *storage = a.allocate(2);
  derived_dtor *d0 = ::new (static_cast<void *>(storage)) derived_dtor();
  derived_dtor *d1 = ::new (static_cast<void *>(storage + 1)) derived_dtor();
  cxx14::allocator_traits<cxx14::allocator<derived_dtor> >::destroy(a, d0);
  a.destroy(d1);
  EXPECT_EQ(2, derived_dtor::derived_dtors);
  EXPECT_EQ(2, base_dtor::base_dtors);
  a.deallocate(storage, 2);
}

TEST(MemoryCxx14AllocatorConstruct, LvalueCopyConstructionMatchesStdAllocator)
{
  // C++98 面：allocator_traits::construct 的值参是 const _A1&，纯右值实参会退化为拷贝
  // 构造，移动只在 cxx14::move 的 tag 载体入口上可用（见 TagCarrierMovesThroughAllocatorTraits）。
  // 故此处就左值拷贝路径与宿主 std 对拍构造效果。
  cxx14::allocator<cp_probe> a;
  cp_probe *p = a.allocate(1);
  ::std::allocator<cp_probe> sa;
  cp_probe *sp = sa.allocate(1);
  cp_probe lv(9);

  cp_probe::copies = 0;
  cp_probe::moves = 0;
  cxx14::allocator_traits<cxx14::allocator<cp_probe> >::construct(a, p, lv);
  const int cx_copies = cp_probe::copies;
  const int cx_moves = cp_probe::moves;
  const int cx_value = p->v;

  cp_probe::copies = 0;
  cp_probe::moves = 0;
  ::std::allocator_traits< ::std::allocator<cp_probe> >::construct(sa, sp, lv);
  const int std_copies = cp_probe::copies;
  const int std_moves = cp_probe::moves;
  const int std_value = sp->v;

  EXPECT_EQ(1, cx_copies);
  EXPECT_EQ(0, cx_moves);
  EXPECT_EQ(std_copies, cx_copies);
  EXPECT_EQ(std_moves, cx_moves);
  EXPECT_EQ(std_value, cx_value);
  EXPECT_EQ(109, cx_value);
  EXPECT_EQ(9, lv.v);

  a.destroy(p);
  a.deallocate(p, 1);
  ::std::allocator_traits< ::std::allocator<cp_probe> >::destroy(sa, sp);
  sa.deallocate(sp, 1);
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
  // C++98 面：allocator_traits 的值参是 const _A1&，纯右值实参以常左值转发给成员的
  // 变参 hook（1.1.12 与当前库在 c++98 下实测同为 kind 2），右值类别保持属 C++11 层。
  EXPECT_EQ(2, cp[2].kind);

  mv_probe src(11);
  // C++98 面：allocator_traits 的值参是 const _A1&，直接传 T&& 会退化成常引用而
  // 触发已删除的拷贝构造；移动语义经 cxx14::move 的 tag 载体传递。
  cxx14::allocator_traits<fwd_alloc>::construct(
      a, mp, cxx14::move(src));
  EXPECT_EQ(11, mp[0].v);
  EXPECT_EQ(-1, src.v);

  fwd_alloc::destroy_calls = 0;
  cxx14::allocator_traits<fwd_alloc>::destroy(a, cp);
  cxx14::allocator_traits<fwd_alloc>::destroy(a, mp);
  EXPECT_EQ(2, fwd_alloc::destroy_calls);
  a.deallocate(raw, 4);
}

TEST(MemoryCxx14AllocatorConstruct, TraitsConstructZeroArgsAndSingleObjectValue)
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
      b, q, sum9(1, 2, 3, 4, 5, 6, 7, 8, 9));   // 换入对象，保持 9 元求和的运行时效果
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
