// ===========================================================================
// src/tests/unit/variadic/variadic_forward_test.cpp
//
// 契约簇：construct 的实参转发精度（B 类边界，见 variadic.hpp §4 注释与
// detail::construct_param）：
//   * 值元素 → const A&（目标按值形参时恰好一次拷贝，不额外拷贝）；
//   * 引用元素 typelist<A&> → A&（写穿原对象）；
//   * 数组元素 typelist<A[N]> → const A(&)[N]（绑定原数组，不衰变）；
//   * 函数类型元素 typelist<R(A1..)> → R(&)(A1..)（0~8 形参函数类型特化矩阵）；
//   * volatile 元素 → const volatile A&（可读不可写）；
//   * 成员指针元素 → const A B::* const&；
//   * const A 元素 → const A&。
// ===========================================================================

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "variadic_test_util.hpp"

int vtest::counted::copies = 0;

namespace
{

int add2(int a, int b) { return a + b; }
int sub2(int a, int b) { return a - b; }
int free0() { return 7; }
int free1(int a) { return a + 1; }
int free2(int a, int b) { return a + b; }
int free3(int a, int b, int c) { return a + b + c; }
int free4(int a, int b, int c, int d) { return a + b + c + d; }
int free5(int a, int b, int c, int d, int e) { return a + b + c + d + e; }
int free6(int a, int b, int c, int d, int e, int f)
{
  return a + b + c + d + e + f;
}
int free7(int a, int b, int c, int d, int e, int f, int g)
{
  return a + b + c + d + e + f + g;
}
int free8(int a, int b, int c, int d, int e, int f, int g, int h)
{
  return a + b + c + d + e + f + g + h;
}

} // namespace

// ---------------------------------------------------------------------------
// 值元素：const A& → 目标按值形参恰一次拷贝（不额外拷贝）
// ---------------------------------------------------------------------------
TEST(VariadicForward, ValueConstRef)
{
  /* 元数矩阵不覆盖 2 元的 forward 用例；显式取地址避免 unused 告警。 */
  (void)&free2;
  vtest::counted __c(5);
  vtest::counted::copies = 0;
  typedef CXX14_TYPELIST(vtest::counted) tl;
  vtest::counted_holder *__p =
      ::cxx14::variadic::construct<vtest::counted_holder, tl>::apply(__c);
  EXPECT_EQ(2, vtest::counted::copies); // 目标 by-value 形参 + 成员初始化各一次
  EXPECT_EQ(5, __p->value.v);
  delete __p;

  // const A 元素 → const A&；目标按值形参同样一次拷贝
  const vtest::counted __cc(9);
  typedef CXX14_TYPELIST(const vtest::counted) tlc;
  vtest::counted::copies = 0;
  __p = ::cxx14::variadic::construct<vtest::counted_holder, tlc>::apply(__cc);
  EXPECT_EQ(2, vtest::counted::copies);
  EXPECT_EQ(9, __p->value.v);
  delete __p;
}

// ---------------------------------------------------------------------------
// 引用元素：typelist<A&> → A&，写穿原对象
// ---------------------------------------------------------------------------
TEST(VariadicForward, ReferenceElement)
{
  int __x = 10;
  typedef ::cxx14::typelist<int &> tl_ref;
  vtest::ref_writer *__p =
      ::cxx14::variadic::construct<vtest::ref_writer, tl_ref>::apply(__x);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(&__x, &__p->ref); // 绑定同一对象，不是拷贝
  __p->bump();
  EXPECT_EQ(11, __x); // 写穿可见
  delete __p;
}

// ---------------------------------------------------------------------------
// const 引用元素：typelist<const A&>? 引用元素只支持 A&；const int& 作为元素
// 是"引用类型 const int&"，construct_param 主模板 → const (const int&)& 非法？
// 契约：引用元素用 typelist<A&>；只读绑定用 typelist<const A>。
// ---------------------------------------------------------------------------
TEST(VariadicForward, ConstValueElement)
{
  const int __x = 42;
  typedef ::cxx14::typelist<const int> tl;
  vtest::cref_holder *__p =
      ::cxx14::variadic::construct<vtest::cref_holder, tl>::apply(__x);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(42, __p->v);
  delete __p;
}

// ---------------------------------------------------------------------------
// 数组元素：typelist<int[3]> → const int(&)[3]（绑定原数组，不衰变）
// ---------------------------------------------------------------------------
TEST(VariadicForward, ArrayElement)
{
  int __arr[3] = {4, 5, 6};
  typedef ::cxx14::typelist<int[3]> tl;
  vtest::array_reader *__p =
      ::cxx14::variadic::construct<vtest::array_reader, tl>::apply(__arr);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(&__arr[0], __p->addr); // 绑定原数组，不是副本
  EXPECT_EQ(4, __p->first);
  EXPECT_EQ(15, __p->sum());
  delete __p;
}

// ---------------------------------------------------------------------------
// 函数类型元素：R(&)(A1..) 的 0~8 形参特化矩阵
// ---------------------------------------------------------------------------
TEST(VariadicForward, FunctionElementMatrix)
{
  {
    typedef ::cxx14::typelist<int()> tl;
    vtest::fn0_user *p =
        ::cxx14::variadic::construct<vtest::fn0_user, tl>::apply(free0);
    EXPECT_EQ(&free0, p->fn);
    EXPECT_EQ(7, p->call());
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int)> tl;
    vtest::fn1_user *p =
        ::cxx14::variadic::construct<vtest::fn1_user, tl>::apply(free1);
    EXPECT_EQ(6, p->call(5));
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int, int)> tl;
    vtest::fn2_user *p =
        ::cxx14::variadic::construct<vtest::fn2_user, tl>::apply(add2);
    EXPECT_EQ(9, p->call(4, 5));
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int, int, int)> tl;
    vtest::fn3_user *p =
        ::cxx14::variadic::construct<vtest::fn3_user, tl>::apply(free3);
    EXPECT_EQ(6, p->call(1, 2, 3));
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int, int, int, int)> tl;
    vtest::fn4_user *p =
        ::cxx14::variadic::construct<vtest::fn4_user, tl>::apply(free4);
    EXPECT_EQ(10, p->call(1, 2, 3, 4));
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int, int, int, int, int)> tl;
    vtest::fn5_user *p =
        ::cxx14::variadic::construct<vtest::fn5_user, tl>::apply(free5);
    EXPECT_EQ(15, p->call(1, 2, 3, 4, 5));
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int, int, int, int, int, int)> tl;
    vtest::fn6_user *p =
        ::cxx14::variadic::construct<vtest::fn6_user, tl>::apply(free6);
    EXPECT_EQ(21, p->call(1, 2, 3, 4, 5, 6));
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int, int, int, int, int, int, int)> tl;
    vtest::fn7_user *p =
        ::cxx14::variadic::construct<vtest::fn7_user, tl>::apply(free7);
    EXPECT_EQ(28, p->call(1, 2, 3, 4, 5, 6, 7));
    delete p;
  }
  {
    typedef ::cxx14::typelist<int(int, int, int, int, int, int, int, int)> tl;
    vtest::fn8_user *p =
        ::cxx14::variadic::construct<vtest::fn8_user, tl>::apply(free8);
    EXPECT_EQ(36, p->call(1, 2, 3, 4, 5, 6, 7, 8));
    delete p;
  }

  // 函数指针元素（不是函数类型）走 const A&：目标声明函数指针
  typedef ::cxx14::typelist<int (*)(int, int)> tl_ptr;
  int (*__fp)(int, int) = sub2;
  vtest::ptr_holder *__p =
      ::cxx14::variadic::construct<vtest::ptr_holder, tl_ptr>::apply(__fp);
  EXPECT_EQ(3, __p->fn(5, 2));
  delete __p;
}

// ---------------------------------------------------------------------------
// volatile / 成员指针元素
// ---------------------------------------------------------------------------
TEST(VariadicForward, VolatileAndMemberPointer)
{
  volatile int __vx = 33;
  typedef ::cxx14::typelist<volatile int> tl_v;
  vtest::vol_reader *__p =
      ::cxx14::variadic::construct<vtest::vol_reader, tl_v>::apply(__vx);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(33, __p->v);
  delete __p;

  int vtest::widget_for_mem::*__pm = &vtest::widget_for_mem::m;
  typedef ::cxx14::typelist<int vtest::widget_for_mem::*> tl_m;
  vtest::mem_user *__mu =
      ::cxx14::variadic::construct<vtest::mem_user, tl_m>::apply(__pm);
  ASSERT_TRUE(__mu != 0);
  EXPECT_EQ(__pm, __mu->pm);
  vtest::widget_for_mem __w(77);
  EXPECT_EQ(77, __w.*(__mu->pm));
  delete __mu;
}

// ---------------------------------------------------------------------------
// 8 元混合转发：引用 + 数组 + 函数 + 值 + 成员指针 + volatile + const
// ---------------------------------------------------------------------------
TEST(VariadicForward, EightArgMix)
{
  int __r = 1;
  int __arr[2] = {2, 3};
  const int __c = 4;
  volatile int __vol = 5;
  int vtest::widget_for_mem::*__pm = &vtest::widget_for_mem::m;
  vtest::fn2ptr __fp = sub2;

  typedef CXX14_TYPELIST_8(int &, int[2], vtest::fn2sig, int, const int,
                           volatile int, int vtest::widget_for_mem::*,
                           vtest::fn2ptr) tl8;

  vtest::giant_mix *__g = ::cxx14::variadic::construct<vtest::giant_mix,
                                                      tl8>::apply(__r, __arr,
                                                                  add2, 6, __c,
                                                                  __vol, __pm,
                                                                  __fp);
  ASSERT_TRUE(__g != 0);
  EXPECT_EQ(&__r, &__g->r);
  EXPECT_EQ(&__arr[0], __g->arr);
  EXPECT_EQ(3, __g->arr[1]);
  EXPECT_EQ(9, __g->fn(4, 5));
  EXPECT_EQ(6, __g->v);
  EXPECT_EQ(4, __g->c);
  EXPECT_EQ(5, __g->vol);
  vtest::widget_for_mem __w(8);
  EXPECT_EQ(8, __w.*(__g->pm));
  EXPECT_EQ(1, __g->fp(3, 2));
  delete __g;
}
