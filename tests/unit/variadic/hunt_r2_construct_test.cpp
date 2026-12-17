// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 模块 bughunt round2 探针 2：construct 0~8 + 宏 + 异常/就地/转发
#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdio>
#include <cstddef>
#include <new>
#include <stdexcept>
#include <utility>

template <typename A, typename B> struct Same
{
  static const bool value = cxx14::is_same<A, B>::value;
};
template <typename A, typename B> const bool Same<A, B>::value;

// 0~8 元目标类型：记录构造参数
struct Target {
  int n;
  int a[8];
  Target() : n(0) { for (int i = 0; i < 8; ++i) a[i] = -1; }
  explicit Target(int x) : n(1) { a[0] = x; }
  Target(int x, int y) : n(2) { a[0] = x; a[1] = y; }
  Target(int x, int y, int z) : n(3) { a[0] = x; a[1] = y; a[2] = z; }
  Target(int x1, int x2, int x3, int x4) : n(4)
  { a[0] = x1; a[1] = x2; a[2] = x3; a[3] = x4; }
  Target(int x1, int x2, int x3, int x4, int x5) : n(5)
  { a[0] = x1; a[1] = x2; a[2] = x3; a[3] = x4; a[4] = x5; }
  Target(int x1, int x2, int x3, int x4, int x5, int x6) : n(6)
  { a[0] = x1; a[1] = x2; a[2] = x3; a[3] = x4; a[4] = x5; a[5] = x6; }
  Target(int x1, int x2, int x3, int x4, int x5, int x6, int x7) : n(7)
  { a[0] = x1; a[1] = x2; a[2] = x3; a[3] = x4; a[4] = x5; a[5] = x6; a[6] = x7; }
  Target(int x1, int x2, int x3, int x4, int x5, int x6, int x7, int x8) : n(8)
  { a[0] = x1; a[1] = x2; a[2] = x3; a[3] = x4; a[4] = x5; a[5] = x6; a[6] = x7; a[7] = x8; }
};

// 引用元素写穿
struct RefTarget {
  int* p;
  explicit RefTarget(int& r) : p(&r) {}
  void set(int v) { *p = v; }
};
// 数组元素
struct ArrTarget {
  const int* p;
  int n;
  ArrTarget(const int (&a)[4]) : p(a), n(4) {}
};
// 函数元素（0~8 形参）
static int f0() { return 10; }
static int f1(int a) { return a; }
static int f2(int a, int b) { return a + b; }
struct FnTarget {
  int (*fp0)();
  int (*fp1)(int);
  int (*fp2)(int, int);
  explicit FnTarget(int (*f)()) : fp0(f), fp1(0), fp2(0) {}
  FnTarget(int (*f0_)(), int (*f1_)(int)) : fp0(f0_), fp1(f1_), fp2(0) {}
  FnTarget(int (*f0_)(), int (*f1_)(int), int (*f2_)(int, int))
  : fp0(f0_), fp1(f1_), fp2(f2_) {}
};
// volatile 元素
struct VolTarget {
  const volatile int* p;
  explicit VolTarget(const volatile int& v) : p(&v) {}
};
// 成员指针元素
struct C { int x; };
struct MemTarget {
  int C::* mp;
  explicit MemTarget(int C::* const& m) : mp(m) {}
};
// tag 透传（类类型才产生 tag<T> 载体；trivial 类型 move 返回 T）
struct Mv {
  int v;
  explicit Mv(int x) : v(x) {}
};
struct MoveTarget {
  int v;
  explicit MoveTarget(const cxx14::tag<Mv>& t) : v(t.get().v) {}
};
// 抛异常构造
struct ThrowTarget {
  static int throw_at;
  ThrowTarget(int x) { if (throw_at-- == 0) throw std::runtime_error("ctor"); (void)x; }
  ThrowTarget(int x, int y) { if (throw_at-- == 0) throw std::runtime_error("ctor2"); (void)x; (void)y; }
};
int ThrowTarget::throw_at = -1;

TEST(HuntR2VariadicConstruct, ApplyArity) {
  cxx14::typelist<int, cxx14::null_type> t1;
  (void)t1;
  // 0 元
  Target* p0 = cxx14::variadic::construct<Target, cxx14::null_type>::apply();
  EXPECT_TRUE(p0->n == 0);
  delete p0;
  // 1~8 元
  Target* p1 = cxx14::variadic::construct<Target, CXX14_TYPELIST_1(int)>::apply(7);
  EXPECT_TRUE(p1->n == 1 && p1->a[0] == 7); delete p1;
  Target* p2 = cxx14::variadic::construct<Target, CXX14_TYPELIST_2(int, int)>::apply(1, 2);
  EXPECT_TRUE(p2->n == 2 && p2->a[0] == 1 && p2->a[1] == 2); delete p2;
  Target* p3 = cxx14::variadic::construct<Target, CXX14_TYPELIST_3(int, int, int)>::apply(1, 2, 3);
  EXPECT_TRUE(p3->n == 3 && p3->a[2] == 3); delete p3;
  Target* p4 = cxx14::variadic::construct<Target, CXX14_TYPELIST_4(int, int, int, int)>::apply(1, 2, 3, 4);
  EXPECT_TRUE(p4->n == 4 && p4->a[3] == 4); delete p4;
  Target* p5 = cxx14::variadic::construct<Target, CXX14_TYPELIST_5(int, int, int, int, int)>::apply(1, 2, 3, 4, 5);
  EXPECT_TRUE(p5->n == 5 && p5->a[4] == 5); delete p5;
  Target* p6 = cxx14::variadic::construct<Target, CXX14_TYPELIST_6(int, int, int, int, int, int)>::apply(1, 2, 3, 4, 5, 6);
  EXPECT_TRUE(p6->n == 6 && p6->a[5] == 6); delete p6;
  Target* p7 = cxx14::variadic::construct<Target, CXX14_TYPELIST_7(int, int, int, int, int, int, int)>::apply(1, 2, 3, 4, 5, 6, 7);
  EXPECT_TRUE(p7->n == 7 && p7->a[6] == 7); delete p7;
  Target* p8 = cxx14::variadic::construct<Target, CXX14_TYPELIST_8(int, int, int, int, int, int, int, int)>::apply(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_TRUE(p8->n == 8 && p8->a[7] == 8); delete p8;

  // 元数据类型自查
  typedef cxx14::variadic::construct<Target, CXX14_TYPELIST_3(int, char, double)> C3;
  EXPECT_TRUE((Same<C3::value_type, Target>::value));
  EXPECT_TRUE((Same<C3::typelist_type, CXX14_TYPELIST_3(int, char, double)>::value));
  EXPECT_TRUE(C3::arity == 3);
  EXPECT_TRUE((Same<C3::param1, const int&>::value));
  EXPECT_TRUE((Same<C3::param2, const char&>::value));
  EXPECT_TRUE((Same<C3::param3, const double&>::value));
  typedef cxx14::variadic::construct<Target, cxx14::null_type> C0;
  EXPECT_TRUE(C0::arity == 0);
}

TEST(HuntR2VariadicConstruct, InPlace) {
  union Storage {
    char bytes[sizeof(Target)];
    long double align_ld;
    void* p;
    long l;
  } st;
  Target* p = cxx14::variadic::construct<Target, CXX14_TYPELIST_2(int, int)>::in_place(&st, 3, 4);
  EXPECT_TRUE(p == (Target*)&st);
  EXPECT_TRUE(p->n == 2 && p->a[0] == 3 && p->a[1] == 4);
  p->~Target();

  // 0 元 in_place
  Target* p0 = cxx14::variadic::construct<Target, cxx14::null_type>::in_place(&st);
  EXPECT_TRUE(p0->n == 0);
  p0->~Target();

  // long double 就地对齐（V-02 回归）
  union LDStorage {
    char bytes[sizeof(long double)];
    long double align_ld;
  } lst;
  long double* lp = cxx14::variadic::construct<long double, cxx14::null_type>::in_place(&lst);
  EXPECT_TRUE(((char*)lp - (char*)&lst) == 0);
  *lp = 3.5L;
  EXPECT_TRUE(*lp == 3.5L);
}

TEST(HuntR2VariadicConstruct, Forwarding) {
  // 引用元素：写穿
  int r = 0;
  RefTarget* rp = cxx14::variadic::construct<RefTarget, CXX14_TYPELIST_1(int&)>::apply(r);
  rp->set(42);
  EXPECT_TRUE(r == 42);
  delete rp;
  // 值元素：const& 绑定
  typedef cxx14::variadic::construct<RefTarget, CXX14_TYPELIST_1(int)>::param1 RP1;
  EXPECT_TRUE((Same<RP1, const int&>::value));
  // 数组元素：不衰变
  int arr[4] = {1, 2, 3, 4};
  ArrTarget* ap = cxx14::variadic::construct<ArrTarget, CXX14_TYPELIST_1(int[4])>::apply(arr);
  EXPECT_TRUE(ap->p == arr && ap->n == 4);
  delete ap;
  // 函数元素
  FnTarget* fp = cxx14::variadic::construct<FnTarget, CXX14_TYPELIST_3(int(), int(int), int(int, int))>::apply(f0, f1, f2);
  EXPECT_TRUE(fp->fp0 == f0 && fp->fp1 == f1 && fp->fp2 == f2);
  EXPECT_TRUE(fp->fp0() == 10 && fp->fp1(5) == 5 && fp->fp2(2, 3) == 5);
  delete fp;
  FnTarget* fp0 = cxx14::variadic::construct<FnTarget, CXX14_TYPELIST_1(int())>::apply(f0);
  EXPECT_TRUE(fp0->fp0 == f0); delete fp0;
  // volatile 元素
  volatile int vi = 9;
  VolTarget* vp = cxx14::variadic::construct<VolTarget, CXX14_TYPELIST_1(volatile int)>::apply(vi);
  EXPECT_TRUE(vp->p == &vi); delete vp;
  // 成员指针元素
  int C::* mp = &C::x;
  MemTarget* mpp = cxx14::variadic::construct<MemTarget, CXX14_TYPELIST_1(int C::*)>::apply(mp);
  EXPECT_TRUE(mpp->mp == mp); delete mpp;
  // tag 透传（类类型）
  Mv tv(77);
  MoveTarget* mt = cxx14::variadic::construct<MoveTarget, CXX14_TYPELIST_1(cxx14::tag<Mv>)>::apply(cxx14::move(tv));
  EXPECT_TRUE(mt->v == 77); delete mt;
}

TEST(HuntR2VariadicConstruct, Exceptions) {
  // 构造抛出：apply 透传、不泄漏（new 表达式自动回收）
  ThrowTarget::throw_at = 0;
  bool caught = false;
  try { delete cxx14::variadic::construct<ThrowTarget, CXX14_TYPELIST_1(int)>::apply(1); }
  catch (const std::runtime_error&) { caught = true; }
  EXPECT_TRUE(caught);
  // 第二次正常
  ThrowTarget::throw_at = -1;
  ThrowTarget* ok = cxx14::variadic::construct<ThrowTarget, CXX14_TYPELIST_2(int, int)>::apply(1, 2);
  EXPECT_TRUE(ok != 0); delete ok;
  // in_place 抛出：调用方负责（不构造成功则无对象）
  ThrowTarget::throw_at = 0;
  union Storage { char b[sizeof(ThrowTarget)]; long double a; } st;
  caught = false;
  try { cxx14::variadic::construct<ThrowTarget, CXX14_TYPELIST_1(int)>::in_place(&st, 1); }
  catch (const std::runtime_error&) { caught = true; }
  EXPECT_TRUE(caught);
}

TEST(HuntR2VariadicConstruct, Macros) {
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_1(int)>::value == 1));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_2(int, char)>::value == 2));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_3(int, char, short)>::value == 3));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_4(int, char, short, long)>::value == 4));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_5(int, char, short, long, float)>::value == 5));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_6(int, char, short, long, float, double)>::value == 6));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_7(int, char, short, long, float, double, unsigned)>::value == 7));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_8(int, char, short, long, float, double, unsigned, signed char)>::value == 8));
  // CXX14_TYPELIST(...) 统一入口
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int)>::value == 1));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int, char)>::value == 2));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int, char, short)>::value == 3));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int, char, short, long)>::value == 4));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int, char, short, long, float)>::value == 5));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int, char, short, long, float, double)>::value == 6));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int, char, short, long, float, double, unsigned)>::value == 7));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(int, char, short, long, float, double, unsigned, signed char)>::value == 8));
  // 宏作为类型实参
  typedef CXX14_TYPELIST_2(int, char) T2;
  EXPECT_TRUE((cxx14::tuple_size<T2>::value == 2));
  // 计数宏 1~16
  EXPECT_TRUE(CXX14_PP_NARG(a) == 1);
  EXPECT_TRUE(CXX14_PP_NARG(a, b) == 2);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c) == 3);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d) == 4);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d, e) == 5);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d, e, f) == 6);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d, e, f, g) == 7);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d, e, f, g, h) == 8);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d, e, f, g, h, i) == 9);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j) == 10);
  EXPECT_TRUE(CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p) == 16);
  // 含裸逗号类型：typedef 中转
  typedef std::pair<int, int> pair_ii;
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST_1(pair_ii)>::value == 1));
  EXPECT_TRUE((cxx14::tuple_size<CXX14_TYPELIST(pair_ii, int)>::value == 2));
}

