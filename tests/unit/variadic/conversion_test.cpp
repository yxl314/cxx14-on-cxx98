// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 模块 1.1.4 回归测试：construct 的隐式转换 / 显式构造 / move-only 边界。
//
// C++14 `new T(args...)` 对左值实参按转发引用折叠为 `_P&`，由目标构造函数
// 自行完成转换（派生到基类、cv 加限定、用户定义转换到左值引用等）。1.1.3
// 及以前的左值族仅接受「与 lparam 精确同型」的实参，以下 C++14 合法构造被
// 拒绝（1.1.4 P0 修复）：
//   * `construct<T, typelist<Base>>::apply(derived_lvalue)`（T 形参 `Base&`）；
//   * 多继承 / 虚继承派生类左值 → 基类引用；
//   * volatile 派生左值 → `volatile Base&`；非 volatile 左值 → `volatile Base&`；
//   * `typelist<int>` + `operator int&()` 对象 → `T(int&)`；
//   * `typelist<const int>` + int 左值 → `T(int&)`（cv 只增绑定）；
//   * `typelist<volatile int>` + int 左值 → `T(volatile int&)`。
// 1.1.4 把左值族门禁放宽为「`_P&` 可隐式绑定 `lparam&`」（同型 / 派生到基类 /
// cv 只增 / 用户定义转换 / 数组与函数引用），`apply` 与 `in_place` 同步生效。
//
// 边界：`typelist<A>` 的元素类型仍表示「声明实参类型」——`typelist<int>` +
// short 左值 + `T(short&)` 仍拒绝（C++14 转发会演绎 short&，需写
// `typelist<short>`）；混合左值/右值实参仍不模拟（1.1.2 B）；move-only 右值
// 经 `typelist<tag<X>>` 载体进入（1.1.2 既定 B）；本模块无 explicit/safe-bool
// 公开接口（构造分派为静态函数，载体无转换运算符）。
//
// 契约行：docs/test-contract/variadic.md #16 / #18 / #19 / #20 / #21 / #22 /
//         #25 / #27。
// 只包含公开聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{

// ---- 类型层级（公开继承 / 多继承 / 虚继承 / volatile） ----
struct Base
{
  Base() : b(1) {}
  int b;
};

struct Derived : Base
{
  Derived() : d(2) {}
  int d;
};

struct A1
{
  A1() : a(3) {}
  int a;
};

struct B1
{
  B1() : b(4) {}
  int b;
};

struct Multi : A1, B1
{
};

struct VBase
{
  VBase() : v(5) {}
  int v;
};

struct VDerived : virtual VBase
{
};

struct VolBase
{
  VolBase() : v(6) {}
  int v;
};

struct VolDerived : VolBase
{
};

// 用户定义转换到非 const 左值引用（C++14 `new T(obj)` 可绑定 `int&`）。
struct ConvObj
{
  ConvObj() : value(7) {}
  operator int&() { return value; }
  int value;
};

// move-only 可调用体/对象（C++98 形态：私有拷贝 + tag 移动构造）。
struct MoveOnly
{
  explicit MoveOnly(int x) : v(x) {}
  explicit MoveOnly(const cxx14::tag<MoveOnly> &o) : v(o.get().v)
  {
    o.get().v = -1;
  }
  int v;

 private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

// ---- 目标构造函数 ----
struct BaseRefTarget
{
  explicit BaseRefTarget(Base &x) : ptr(&x) { ++x.b; }
  Base *ptr;
};

struct BaseValTarget
{
  explicit BaseValTarget(Base x) : v(x.b) {}
  int v;
};

struct BaseCRefTarget
{
  explicit BaseCRefTarget(const Base &x) : v(x.b) {}
  int v;
};

struct DerivedRefTarget
{
  explicit DerivedRefTarget(Derived &x) : ptr(&x) { ++x.d; }
  Derived *ptr;
};

struct A1RefTarget
{
  explicit A1RefTarget(A1 &x) : ptr(&x) { ++x.a; }
  A1 *ptr;
};

struct VBaseRefTarget
{
  explicit VBaseRefTarget(VBase &x) : ptr(&x) { ++x.v; }
  VBase *ptr;
};

struct VolBaseRefTarget
{
  explicit VolBaseRefTarget(volatile VolBase &x) : ptr(&x) { x.v = 9; }
  volatile VolBase *ptr;
};

struct VolIntRefTarget
{
  explicit VolIntRefTarget(volatile int &x) : ptr(&x) { x = 11; }
  volatile int *ptr;
};

struct ConstVolIntRefTarget
{
  explicit ConstVolIntRefTarget(const volatile int &x) : v(x) {}
  int v;
};

struct IntRefTarget
{
  explicit IntRefTarget(int &x) : ptr(&x) { ++x; }
  int *ptr;
};

struct IntValTarget
{
  explicit IntValTarget(int x) : v(x) {}
  int v;
};

struct IntCRefTarget
{
  explicit IntCRefTarget(const int &x) : v(x) {}
  int v;
};

struct ShortRefTarget
{
  explicit ShortRefTarget(short &x) : ptr(&x) { ++x; }
  short *ptr;
};

struct PairTarget
{
  PairTarget(Base &x, int &y) : px(&x), py(&y)
  {
    ++x.b;
    ++y;
  }
  Base *px;
  int *py;
};

// explicit 构造：`new T(arg)` 直接初始化允许显式构造（C++14 同）。
struct ExplicitBaseRefTarget
{
  explicit ExplicitBaseRefTarget(Base &x) : ptr(&x) { ++x.b; }
  Base *ptr;
};

// 不可拷贝目标：construct 就地构造，不复制目标。
struct NoCopyTarget
{
  explicit NoCopyTarget(int x) : v(x) {}
  int v;

 private:
  NoCopyTarget(const NoCopyTarget &);
  NoCopyTarget &operator=(const NoCopyTarget &);
};

struct MoveOnlyRefTarget
{
  explicit MoveOnlyRefTarget(MoveOnly &m) : ptr(&m) { ++m.v; }
  MoveOnly *ptr;
};

struct MoveOnlyCRefTarget
{
  explicit MoveOnlyCRefTarget(const MoveOnly &m) : v(m.v) {}
  int v;
};

struct MoveOnlyTagTarget
{
  explicit MoveOnlyTagTarget(const cxx14::tag<MoveOnly> &o) : m(o) {}
  MoveOnly m;
};

struct MoveOnlyRValueTarget
{
  explicit MoveOnlyRValueTarget(const cxx14::rvalue<MoveOnly> &o) : m(o) {}
  MoveOnly m;
};

template <typename T>
union AlignedBuf
{
  void *align;
  char bytes[sizeof(T)];
};

} // namespace

// CONTRACT: variadic:18
// CONTRACT: variadic:19
// CONTRACT: variadic:21
// 派生类左值 → 基类非 const 引用（单继承 / 多继承 / 虚继承），apply 与 in_place
// 同步生效，写穿可见（1.1.4 P0 修复）。
TEST(VariadicConversion, DerivedLvalueBindsBaseReference)
{
  Derived d;
  BaseRefTarget *via_base = cxx14::variadic::construct<
      BaseRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(via_base != 0);
  EXPECT_TRUE(via_base->ptr == static_cast<Base *>(&d));
  EXPECT_EQ(2, d.b); // 经 Base& 写穿
  delete via_base;

  // 派生到基类 + 目标形参为派生类引用（转发实参类型本身）。
  DerivedRefTarget *via_derived = cxx14::variadic::construct<
      DerivedRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(via_derived != 0);
  EXPECT_TRUE(via_derived->ptr == &d);
  EXPECT_EQ(3, d.d);
  delete via_derived;

  // in_place 路径同口径。
  AlignedBuf<BaseRefTarget> storage;
  BaseRefTarget *placed = cxx14::variadic::construct<
      BaseRefTarget, cxx14::typelist<Base> >::in_place(&storage, d);
  ASSERT_TRUE(placed != 0);
  EXPECT_TRUE(placed->ptr == static_cast<Base *>(&d));
  EXPECT_EQ(3, d.b);
  placed->~BaseRefTarget();

  // 多继承：Multi → A1&。
  Multi m;
  A1RefTarget *via_a1 = cxx14::variadic::construct<
      A1RefTarget, cxx14::typelist<A1> >::apply(m);
  ASSERT_TRUE(via_a1 != 0);
  EXPECT_TRUE(via_a1->ptr == static_cast<A1 *>(&m));
  EXPECT_EQ(4, m.a);
  delete via_a1;

  // 虚继承：VDerived → VBase&。
  VDerived vd;
  VBaseRefTarget *via_vbase = cxx14::variadic::construct<
      VBaseRefTarget, cxx14::typelist<VBase> >::apply(vd);
  ASSERT_TRUE(via_vbase != 0);
  EXPECT_TRUE(via_vbase->ptr == static_cast<VBase *>(&vd));
  EXPECT_EQ(6, vd.v);
  delete via_vbase;
}

// CONTRACT: variadic:18
// CONTRACT: variadic:21
// 派生类左值/右值在按值形参与 const 引用形参下的转换（原有 const& 族语义回归）。
TEST(VariadicConversion, DerivedLvalueValueAndConstRef)
{
  Derived d;
  BaseValTarget *by_value = cxx14::variadic::construct<
      BaseValTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(by_value != 0);
  EXPECT_EQ(1, by_value->v);
  delete by_value;

  BaseCRefTarget *by_cref = cxx14::variadic::construct<
      BaseCRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(by_cref != 0);
  EXPECT_EQ(1, by_cref->v);
  delete by_cref;

  // const Derived 左值 → const Base&。
  const Derived cd;
  BaseCRefTarget *const_derived = cxx14::variadic::construct<
      BaseCRefTarget, cxx14::typelist<Base> >::apply(cd);
  ASSERT_TRUE(const_derived != 0);
  EXPECT_EQ(1, const_derived->v);
  delete const_derived;

  // Derived 右值 → 按值 / const Base&（不模拟移动，拷贝路径）。
  BaseValTarget *rvalue_value = cxx14::variadic::construct<
      BaseValTarget, cxx14::typelist<Base> >::apply(Derived());
  ASSERT_TRUE(rvalue_value != 0);
  EXPECT_EQ(1, rvalue_value->v);
  delete rvalue_value;

  BaseCRefTarget *rvalue_cref = cxx14::variadic::construct<
      BaseCRefTarget, cxx14::typelist<Base> >::apply(Derived());
  ASSERT_TRUE(rvalue_cref != 0);
  EXPECT_EQ(1, rvalue_cref->v);
  delete rvalue_cref;
}

// CONTRACT: variadic:18
// CONTRACT: variadic:25
// volatile 与 cv 加限定左值绑定：volatile 派生 → volatile Base&；非 volatile
// 左值 → volatile int&（cv 只增）；volatile int → const volatile int&。
TEST(VariadicConversion, VolatileAndCvLvalueConversions)
{
  volatile VolDerived vd;
  VolBaseRefTarget *vol_base = cxx14::variadic::construct<
      VolBaseRefTarget, cxx14::typelist<volatile VolBase> >::apply(vd);
  ASSERT_TRUE(vol_base != 0);
  EXPECT_TRUE(vol_base->ptr == static_cast<volatile VolBase *>(&vd));
  EXPECT_EQ(9, vd.v); // 经 volatile Base& 写穿
  delete vol_base;

  // 非 volatile 派生左值 → volatile Base&（加 volatile 限定）。
  VolDerived nonvol_vd;
  VolBaseRefTarget *vol_added = cxx14::variadic::construct<
      VolBaseRefTarget, cxx14::typelist<volatile VolBase> >::apply(
          nonvol_vd);
  ASSERT_TRUE(vol_added != 0);
  EXPECT_TRUE(vol_added->ptr == static_cast<volatile VolBase *>(&nonvol_vd));
  delete vol_added;

  // 非 volatile int 左值 → volatile int&；写穿可见。
  int x = 1;
  VolIntRefTarget *vol_int = cxx14::variadic::construct<
      VolIntRefTarget, cxx14::typelist<volatile int> >::apply(x);
  ASSERT_TRUE(vol_int != 0);
  EXPECT_TRUE(vol_int->ptr == &x);
  EXPECT_EQ(11, x);
  delete vol_int;

  // volatile int 左值 → const volatile int&（只读）。
  volatile int vx = 12;
  ConstVolIntRefTarget *cv_int = cxx14::variadic::construct<
      ConstVolIntRefTarget, cxx14::typelist<const volatile int> >::apply(vx);
  ASSERT_TRUE(cv_int != 0);
  EXPECT_EQ(12, cv_int->v);
  delete cv_int;
}

// CONTRACT: variadic:18
// CONTRACT: variadic:21
// 用户定义转换到左值引用：`operator int&()` 对象作为左值实参时，目标 T(int&)
// 与 T(const int&)/T(int) 均可构造（C++14 `new T(obj)` 语义）。
TEST(VariadicConversion, UserDefinedConversionToLvalueReference)
{
  ConvObj o;
  IntRefTarget *via_conv = cxx14::variadic::construct<
      IntRefTarget, cxx14::typelist<int> >::apply(o);
  ASSERT_TRUE(via_conv != 0);
  EXPECT_TRUE(via_conv->ptr == &o.value);
  EXPECT_EQ(8, o.value); // 经 operator int&() 写穿
  delete via_conv;

  IntCRefTarget *via_cref = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<int> >::apply(o);
  ASSERT_TRUE(via_cref != 0);
  EXPECT_EQ(8, via_cref->v);
  delete via_cref;

  IntValTarget *via_val = cxx14::variadic::construct<
      IntValTarget, cxx14::typelist<int> >::apply(o);
  ASSERT_TRUE(via_val != 0);
  EXPECT_EQ(8, via_val->v);
  delete via_val;

  // 显式引用元素 typelist<int&> 同口径（const& 族原已支持）。
  IntRefTarget *via_ref_elem = cxx14::variadic::construct<
      IntRefTarget, cxx14::typelist<int &> >::apply(o);
  ASSERT_TRUE(via_ref_elem != 0);
  EXPECT_TRUE(via_ref_elem->ptr == &o.value);
  EXPECT_EQ(9, o.value);
  delete via_ref_elem;
}

// CONTRACT: variadic:18
// CONTRACT: variadic:21
// cv 限定左值边界：cv 只增绑定可用；const 左值不得绑定非 const 引用。
TEST(VariadicConversion, CvQualifiedLvalueBoundaries)
{
  // typelist<const int> + 非 const int 左值 → T(int&)（cv 只增绑定，C++14 转发
  // 实参 int 左值可绑 int&）。
  int x = 1;
  IntRefTarget *from_const_elem = cxx14::variadic::construct<
      IntRefTarget, cxx14::typelist<const int> >::apply(x);
  ASSERT_TRUE(from_const_elem != 0);
  EXPECT_TRUE(from_const_elem->ptr == &x);
  EXPECT_EQ(2, x);
  delete from_const_elem;

  // typelist<int> + const int 左值 → T(const int&)。
  const int cx = 5;
  IntCRefTarget *from_const_lv = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<int> >::apply(cx);
  ASSERT_TRUE(from_const_lv != 0);
  EXPECT_EQ(5, from_const_lv->v);
  delete from_const_lv;

  // typelist<const int> + const int 左值 → T(const int&)。
  IntCRefTarget *same_cv = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<const int> >::apply(cx);
  ASSERT_TRUE(same_cv != 0);
  EXPECT_EQ(5, same_cv->v);
  delete same_cv;

  // typelist<volatile int> + volatile int 左值 → T(const volatile int&)。
  volatile int vx = 6;
  ConstVolIntRefTarget *vol_lv = cxx14::variadic::construct<
      ConstVolIntRefTarget, cxx14::typelist<volatile int> >::apply(vx);
  ASSERT_TRUE(vol_lv != 0);
  EXPECT_EQ(6, vol_lv->v);
  delete vol_lv;

  // typelist<const volatile int> + volatile int 左值 → T(volatile int&)
  // （volatile int 左值可绑 volatile int&；C++14 转发实参 volatile int 左值）。
  VolIntRefTarget *vol_ref = cxx14::variadic::construct<
      VolIntRefTarget, cxx14::typelist<const volatile int> >::apply(vx);
  ASSERT_TRUE(vol_ref != 0);
  EXPECT_TRUE(vol_ref->ptr == &vx);
  EXPECT_EQ(11, vx);
  delete vol_ref;
}

// CONTRACT: variadic:18
// CONTRACT: variadic:21
// 类型表元素表示「声明实参类型」的模型边界：`typelist<A>` + 实际左值类型与 A
// 不同且不能绑定到 A& 时走 const& 族（隐式转换到 A）；若目标要的是实际类型的
// 非 const 引用，需把元素写成实际类型（B 模型边界，探针锁定）。
TEST(VariadicConversion, TypelistElementTypeModelBoundary)
{
  // typelist<int> + short 左值：隐式 short→int 后按 const int& 传参。
  short s = 3;
  IntValTarget *via_val = cxx14::variadic::construct<
      IntValTarget, cxx14::typelist<int> >::apply(s);
  ASSERT_TRUE(via_val != 0);
  EXPECT_EQ(3, via_val->v);
  delete via_val;

  IntCRefTarget *via_cref = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<int> >::apply(s);
  ASSERT_TRUE(via_cref != 0);
  EXPECT_EQ(3, via_cref->v);
  delete via_cref;

  // 元素写实际类型 short：左值族绑定 short& 并写穿。
  ShortRefTarget *via_short = cxx14::variadic::construct<
      ShortRefTarget, cxx14::typelist<short> >::apply(s);
  ASSERT_TRUE(via_short != 0);
  EXPECT_TRUE(via_short->ptr == &s);
  EXPECT_EQ(4, s);
  delete via_short;
}

// CONTRACT: variadic:18
// CONTRACT: variadic:19
// explicit 目标构造与不可拷贝目标：construct 为直接初始化 `new T(args...)`，
// 允许目标显式构造；就地构造不复制目标（不可拷贝目标可用）。
TEST(VariadicConversion, ExplicitTargetConstructorAndNoCopyTarget)
{
  Derived d;
  ExplicitBaseRefTarget *explicit_target = cxx14::variadic::construct<
      ExplicitBaseRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(explicit_target != 0);
  EXPECT_TRUE(explicit_target->ptr == static_cast<Base *>(&d));
  EXPECT_EQ(2, d.b);
  delete explicit_target;

  NoCopyTarget *no_copy = cxx14::variadic::construct<
      NoCopyTarget, cxx14::typelist<int> >::apply(7);
  ASSERT_TRUE(no_copy != 0);
  EXPECT_EQ(7, no_copy->v);
  delete no_copy;

  AlignedBuf<NoCopyTarget> storage;
  NoCopyTarget *placed = cxx14::variadic::construct<
      NoCopyTarget, cxx14::typelist<int> >::in_place(&storage, 8);
  ASSERT_TRUE(placed != 0);
  EXPECT_TRUE(placed == reinterpret_cast<NoCopyTarget *>(&storage));
  EXPECT_EQ(8, placed->v);
  placed->~NoCopyTarget();
}

// CONTRACT: variadic:18
// CONTRACT: variadic:27
// move-only 元素与 tag/rvalue 载体：左值族可绑定 move-only 左值；右值移动经
// `typelist<tag<X>>` / `typelist<rvalue<X>>` 载体进入（源被搬空）；类型表查询
// 不复制 move-only 元素。
TEST(VariadicConversion, MoveOnlyElementAndTagCarrier)
{
  // move-only 左值：绑定 MoveOnly&（写穿）与 const MoveOnly&（只读）。
  MoveOnly m(7);
  MoveOnlyRefTarget *ref = cxx14::variadic::construct<
      MoveOnlyRefTarget, cxx14::typelist<MoveOnly> >::apply(m);
  ASSERT_TRUE(ref != 0);
  EXPECT_TRUE(ref->ptr == &m);
  EXPECT_EQ(8, m.v);
  delete ref;

  MoveOnlyCRefTarget *cref = cxx14::variadic::construct<
      MoveOnlyCRefTarget, cxx14::typelist<MoveOnly> >::apply(m);
  ASSERT_TRUE(cref != 0);
  EXPECT_EQ(8, cref->v);
  delete cref;

  // tag<MoveOnly> 载体：cxx14::move(m) 被搬入目标，源被搬空。
  MoveOnly source(10);
  MoveOnlyTagTarget *tag_target = cxx14::variadic::construct<
      MoveOnlyTagTarget, cxx14::typelist<cxx14::tag<MoveOnly> > >::apply(
          cxx14::move(source));
  ASSERT_TRUE(tag_target != 0);
  EXPECT_EQ(10, tag_target->m.v);
  EXPECT_EQ(-1, source.v);
  delete tag_target;

  // rvalue<MoveOnly> 载体同口径。
  MoveOnly source2(11);
  MoveOnlyRValueTarget *rvalue_target = cxx14::variadic::construct<
      MoveOnlyRValueTarget, cxx14::typelist<cxx14::rvalue<MoveOnly> > >::apply(
          cxx14::move(source2));
  ASSERT_TRUE(rvalue_target != 0);
  EXPECT_EQ(11, rvalue_target->m.v);
  EXPECT_EQ(-1, source2.v);
  delete rvalue_target;

  // 类型表查询对 move-only 元素只做类型运算，不要求可拷贝。
  typedef cxx14::typelist<MoveOnly, cxx14::typelist<int> > mo_list;
  EXPECT_EQ(2u, cxx14::tuple_size<mo_list>::value);
  EXPECT_TRUE((cxx14::contains<mo_list, MoveOnly>::value));
  EXPECT_EQ(0u, (cxx14::index_of<mo_list, MoveOnly>::value));
  EXPECT_EQ(1u, (cxx14::index_of<mo_list, int>::value));
}

// CONTRACT: variadic:18
// CONTRACT: variadic:20
// 双元左值转换：派生类左值 + 非 const int 左值同时绑定到 (Base&, int&)；
// 元数据 paramN/lparamN 与载体无状态属性回归（1.1.3）。
TEST(VariadicConversion, PairDerivedAndLvalueConversion)
{
  Derived d;
  int x = 1;
  PairTarget *pair = cxx14::variadic::construct<
      PairTarget, cxx14::typelist<Base, cxx14::typelist<int> > >::apply(d,
                                                                          x);
  ASSERT_TRUE(pair != 0);
  EXPECT_TRUE(pair->px == static_cast<Base *>(&d));
  EXPECT_TRUE(pair->py == &x);
  EXPECT_EQ(2, d.b);
  EXPECT_EQ(2, x);
  delete pair;

  typedef cxx14::variadic::construct<
      PairTarget, cxx14::typelist<Base, cxx14::typelist<int> > > pair_construct;
  EXPECT_EQ(2, static_cast<int>(pair_construct::arity));
  EXPECT_TRUE((cxx14::is_same<pair_construct::value_type, PairTarget>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::param1, const Base &>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::param2, const int &>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::lparam1, Base &>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::lparam2, int &>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<pair_construct>::value));
  EXPECT_TRUE((cxx14::is_empty<pair_construct>::value));
}
