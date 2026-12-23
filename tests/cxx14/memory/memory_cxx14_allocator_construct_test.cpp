// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 模块 · 1.1.9 构造 / 析构成员与 allocator_traits::construct 转发回归
// （C++14 标准模式正向测试）。
//
// 契约行：`docs/test-contract/memory.md` §1 #6（allocator/new_allocator C++14
// 成员面，P0-1 修复）、#10（new_allocator 同族）、#21（allocator_traits::construct
// C++14 完美转发，P0-2 修复）、#9（allocator<void> 成员收敛于负向，见
// neg_cxx14_allocator_void_no_construct_member.cpp）。
//
// 1.1.9 口径（GCC 6.4 唯一基准）：
//   * GCC 6.4 C++11+ 分支（ext/new_allocator.h:116-124、bits/allocator.h:88-95）：
//     allocator<T>/new_allocator<T> 的 construct 为变参完美转发模板、destroy 为
//     模板（destroy(pDerived) 走派生类析构）；C++98 分支为单参 construct(pointer,
//     const _Tp&) + destroy(pointer)（C++98 载体由 unit 侧锁定）；
//   * GCC 6.4 allocator_traits::_S_construct（bits/alloc_traits.h:120-160）：按
//     `_Args&&` 形态探测分配器成员 construct，可调用则转发（LWG2070），否则就地
//     placement new；左值/const 左值/右值/自定义转发分配器/tag 载体均按值类别
//     转发；0~N 元（含 >8 元）均可用；
//   * 右值不再绑到 const&：move-only 右值可构造、移动计数与宿主 std 一致（宿主
//     std 仅作 C++14 标准强制可观察语义补充对照）。
//
// 仅使用公开聚合头 <cxx14/memory/memory.hpp>、<cxx14/move/move.hpp> 与标准头；
// 不引用实现细节名（铁面测试规范 R14）。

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

// 值类别探针：左值 / const 左值 / 右值分别命中不同构造函数并记录 kind。
struct cat_probe
{
  int kind;
  explicit cat_probe(int &) : kind(1) { }
  explicit cat_probe(const int &) : kind(2) { }
  explicit cat_probe(int &&) : kind(3) { }
};

// 同时支持普通右值（move ctor）与 cxx14::tag 载体（tag ctor）的 move-only 类型。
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

// 自定义转发分配器：成员 construct 为变参完美转发模板、destroy 为模板（GCC 6.4
// 同族形态）。用于锁定 LWG2070 成员优先 + 值类别/元数透传。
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

} // namespace

// 契约 #6 / #10：C++14 档 allocator<T>/new_allocator<T> 成员 construct 为变参完美
// 转发模板（0/2/2 元直调均可），destroy 为模板；C++98 档单参载体不在本 TU 范围。
// CONTRACT: memory:6
// CONTRACT: memory:10
// CONTRACT: memory:47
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

  // 契约 #47：allocator<void> 按标准最小面只给类型与 rebind；construct/destroy 扩展
  // 不提供（负向 neg_cxx14_allocator_void_no_construct_member.cpp 锁定）。
  EXPECT_TRUE((::std::is_same<cxx14::allocator<void>::value_type, void>::value));
  EXPECT_TRUE((::std::is_same<cxx14::allocator<void>::rebind<int>::other,
                              cxx14::allocator<int> >::value));
}

// 契约 #6：C++14 档 destroy(_Up*) 为模板（GCC 6.4 同构）；经 allocator_traits 与
// 成员直调两种路径都按实参静态类型析构（destroy(pDerived) 走派生类析构）。
// 1.1.9 P0-1 回归：修复前非模板 destroy(pointer) 只调 ~base_dtor，派生析构计数为 0。
// CONTRACT: memory:6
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

// 契约 #21：C++14 档 allocator_traits::construct 右值完美转发 —— 右值命中移动
// 构造（拷贝 0 / 移动 1），左值命中拷贝构造，宿主 std 对照一致。
// 1.1.9 P0-2 回归：修复前右值被绑到 const&，move-only 硬错、Cp 右值退化为拷贝。
// CONTRACT: memory:21
TEST(MemoryCxx14AllocatorConstruct, RvalueForwardingMatchesStdAllocator)
{
  // 右值：cxx14 侧
  cp_probe::copies = 0;
  cp_probe::moves = 0;
  cxx14::allocator<cp_probe> a;
  cp_probe *p = a.allocate(2);
  cxx14::allocator_traits<cxx14::allocator<cp_probe> >::construct(a, p, cp_probe(5));
  const int cx_copies = cp_probe::copies;
  const int cx_moves = cp_probe::moves;
  const int cx_value = p[0].v;

  // 右值：宿主 std 对照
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

  // 左值：cxx14 侧与 std 对照均为拷贝 1 / 移动 0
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

// 契约 #21：值类别保持 —— 左值命中 T(int&)、const 左值命中 T(const int&)、右值
// 命中 T(int&&)。1.1.9 P0-2 回归：修复前右值落到 T(const int&)（kind=2）。
// CONTRACT: memory:21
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

  // 成员直调同样按值类别转发
  a.construct(p, 5);
  EXPECT_EQ(3, p[0].kind);
  a.destroy(p);
  a.destroy(p + 1);
  a.destroy(p + 2);
  a.destroy(p + 3);
  a.deallocate(p, 4);
}

// 契约 #21：LWG2070 成员优先 + 值类别透传 —— 自定义转发分配器的成员 construct 被
// 调用（计数），右值按移动构造、左值按拷贝构造、move-only 右值可用；成员 destroy
// 被调用。1.1.9 P0-2 回归：修复前成员 construct 收到 `const T&` 形态实参。
// CONTRACT: memory:21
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

// 契约 #21：0 元与 >8 元变参构造 —— C++14 档成员/转发按任意元数工作（C++98 档
// 0~8 元定长载体边界不适用于本 TU）。
// CONTRACT: memory:21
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

// 契约 #21：cxx14::tag 载体经 allocator_traits 与成员直调都按移动构造消费（源对象
// 被清空）；目标类型无普通右值构造时仍可用（tag 是库的移动载体）。
// CONTRACT: memory:21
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
