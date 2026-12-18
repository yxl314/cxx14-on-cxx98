// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：1.1.5 noexcept / throw 异常规范（纯 C++98）。
//
// 覆盖 docs/验证/1.1.5/tuple.md 的 P0 修复与负向行为：
//   1) 正向：get（下标/类型 × 左值/const 左值/tag）、tie 0~8 元、
//      forward_as_tuple 0~8 元、tuple<>::swap 的 throw() 声明（GCC 6.4 无条件
//      noexcept 对位）——用 C++98 直接声明式函数/成员指针转换锁定；
//   2) 体无可抛操作：get/tie/forward_as_tuple 只返回或绑定引用（不可拷贝元素
//      也能通过，且地址身份一致）；
//   3) C++98 档 trait 关系：move 族与 copy 族同判据（契约 B12）；
//   4) 负向：元素拷贝/赋值、tag 移动、ADL 定制 swap 抛出时异常必须透传，
//      不得因新增 throw() 变成 terminate()（throw() 只加在不抛的 API 上）。
//
// 指针正测说明：C++98 禁止在 typedef 里写 throw()，这里用直接声明式
// `R (*p)(...) throw() = &f;` / `R (C::*p)(...) throw() = &C::f;`。
// Clang 严格校验「非 throw() 函数不能初始化带 throw() 的指针」并拒绝；
// GCC 对该转换宽松接受，GCC 侧由 tests/cxx14/tuple/tuple_cxx14_noexcept_test.cpp
// 的 C++14 noexcept 表达式矩阵严格拦截（两机互补，不依赖 GCC 扩展）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>、<cxx14/move/move.hpp>。
// 纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>

namespace
{

struct test_error
{
};

// 可武装的「拷贝/赋值炸弹」：用于验证 tuple 拷贝构造/拷贝赋值路径的异常透传。
// 默认未武装，构造/搬入 tuple 时正常；武装后下一次拷贝或赋值抛出 test_error。
struct copy_bomb
{
  int value;

  explicit copy_bomb(int v) : value(v) {}
  copy_bomb(const copy_bomb &other) : value(other.value)
  {
    if (armed())
      throw test_error();
  }
  copy_bomb &operator=(const copy_bomb &other)
  {
    if (armed())
      throw test_error();
    value = other.value;
    return *this;
  }

  static bool &armed()
  {
    static bool flag = false;
    return flag;
  }
};

// 可武装的「tag 移动炸弹」：验证 tag 移动构造/赋值路径的异常透传。
// 有 tag 移动入口 ⇒ move_if_noexcept 走 tag 分支（move 模块契约）。
struct tag_bomb
{
  int value;

  explicit tag_bomb(int v) : value(v) {}
  tag_bomb(const tag_bomb &other) : value(other.value)
  {
    if (armed())
      throw test_error();
  }
  tag_bomb(const cxx14::tag<tag_bomb> &other) : value(other.get().value)
  {
    if (armed())
      throw test_error();
  }
  tag_bomb &operator=(const tag_bomb &other)
  {
    if (armed())
      throw test_error();
    value = other.value;
    return *this;
  }
  tag_bomb &operator=(const cxx14::tag<tag_bomb> &other)
  {
    if (armed())
      throw test_error();
    value = other.get().value;
    return *this;
  }

  static bool &armed()
  {
    static bool flag = false;
    return flag;
  }
};

// 不可拷贝元素：get/tie/forward_as_tuple 只返回/绑定引用，不拷贝对象。
struct no_copy
{
  int value;

  explicit no_copy(int v) : value(v) {}

private:
  no_copy(const no_copy &);
  no_copy &operator=(const no_copy &);
};

} // namespace

// ADL 定制 swap 抛出：放在命名空间内供无限定 swap 查找命中。
namespace tuple_noexcept_swap_ns
{
struct swap_bomb
{
  int value;

  explicit swap_bomb(int v) : value(v) {}
  swap_bomb(const swap_bomb &other) : value(other.value) {}
  swap_bomb &operator=(const swap_bomb &other)
  {
    value = other.value;
    return *this;
  }

  static bool &armed()
  {
    static bool flag = false;
    return flag;
  }
};

inline void swap(swap_bomb &a, swap_bomb &b)
{
  if (swap_bomb::armed())
    throw test_error();
  const int tmp = a.value;
  a.value = b.value;
  b.value = tmp;
}
} // namespace tuple_noexcept_swap_ns

// ---------------------------------------------------------------------------
// 正向：P0 throw() 声明（GCC 6.4 无条件 noexcept 对位）
// ---------------------------------------------------------------------------

TEST(TupleNoexcept, GetCarriesNonThrowingSpec)
{
  // 下标形态：左值 / const 左值 / tag 载体。
  int &(*p_index)(cxx14::tuple<int, long> &) throw() = &cxx14::get<0>;
  const int &(*pc_index)(const cxx14::tuple<int, long> &) throw() = &cxx14::get<0>;
  int &(*p_tag)(const cxx14::tag<cxx14::tuple<int, long> > &) throw() = &cxx14::get<0>;
  // 类型形态：左值 / const 左值。
  long &(*p_type)(cxx14::tuple<int, long> &) throw() = &cxx14::get<long>;
  const long &(*pc_type)(const cxx14::tuple<int, long> &) throw() = &cxx14::get<long>;

  cxx14::tuple<int, long> t(1, 2L);
  const cxx14::tuple<int, long> &ct = t;
  cxx14::tag<cxx14::tuple<int, long> > tg(t);

  EXPECT_EQ(&cxx14::get<0>(t), &p_index(t));
  EXPECT_EQ(&cxx14::get<0>(ct), &pc_index(ct));
  EXPECT_EQ(&cxx14::get<0>(t), &p_tag(tg));
  EXPECT_EQ(&cxx14::get<long>(t), &p_type(t));
  EXPECT_EQ(&cxx14::get<long>(ct), &pc_type(ct));

  // 引用身份：通过指针调用拿到的就是元素本身，可写穿。
  p_index(t) = 11;
  EXPECT_EQ(11, cxx14::get<0>(t));
}

TEST(TupleNoexcept, TieAndForwardAsTupleCarryNonThrowingSpec)
{
  typedef cxx14::tuple<int &, long &, char &, short &, float &, double &,
                       bool &, unsigned &>
      tuple8_refs;

  // tie：0~8 元全部 throw()。
  cxx14::tuple<> (*pt0)() throw() = &cxx14::tie;
  cxx14::tuple<int &> (*pt1)(int &) throw() = &cxx14::tie;
  cxx14::tuple<int &, long &> (*pt2)(int &, long &) throw() = &cxx14::tie;
  cxx14::tuple<int &, long &, char &> (*pt3)(int &, long &, char &) throw() = &cxx14::tie;
  cxx14::tuple<int &, long &, char &, short &> (*pt4)(
      int &, long &, char &, short &) throw() = &cxx14::tie;
  cxx14::tuple<int &, long &, char &, short &, float &> (*pt5)(
      int &, long &, char &, short &, float &) throw() = &cxx14::tie;
  cxx14::tuple<int &, long &, char &, short &, float &, double &> (*pt6)(
      int &, long &, char &, short &, float &, double &) throw() = &cxx14::tie;
  cxx14::tuple<int &, long &, char &, short &, float &, double &, bool &> (*pt7)(
      int &, long &, char &, short &, float &, double &, bool &) throw() = &cxx14::tie;
  tuple8_refs (*pt8)(int &, long &, char &, short &, float &, double &, bool &,
                     unsigned &) throw() = &cxx14::tie;

  // forward_as_tuple：0~8 元全部 throw()。
  cxx14::tuple<> (*pf0)() throw() = &cxx14::forward_as_tuple;
  cxx14::tuple<int &> (*pf1)(int &) throw() = &cxx14::forward_as_tuple;
  cxx14::tuple<int &, long &> (*pf2)(int &, long &) throw() = &cxx14::forward_as_tuple;
  cxx14::tuple<int &, long &, char &> (*pf3)(
      int &, long &, char &) throw() = &cxx14::forward_as_tuple;
  cxx14::tuple<int &, long &, char &, short &> (*pf4)(
      int &, long &, char &, short &) throw() = &cxx14::forward_as_tuple;
  cxx14::tuple<int &, long &, char &, short &, float &> (*pf5)(
      int &, long &, char &, short &, float &) throw() = &cxx14::forward_as_tuple;
  cxx14::tuple<int &, long &, char &, short &, float &, double &> (*pf6)(
      int &, long &, char &, short &, float &, double &) throw() = &cxx14::forward_as_tuple;
  cxx14::tuple<int &, long &, char &, short &, float &, double &, bool &> (*pf7)(
      int &, long &, char &, short &, float &, double &, bool &) throw() = &cxx14::forward_as_tuple;
  tuple8_refs (*pf8)(int &, long &, char &, short &, float &, double &, bool &,
                     unsigned &) throw() = &cxx14::forward_as_tuple;

  int i = 1;
  long l = 2;
  char c = 3;
  short s = 4;
  float f = 5;
  double d = 6;
  bool b = true;
  unsigned u = 8;

  // 调用并通过地址验证引用绑定。
  cxx14::tuple<> e0 = pt0();
  (void)e0;
  cxx14::tuple<int &> tr1 = pt1(i);
  cxx14::tuple<int &, long &> tr2 = pt2(i, l);
  cxx14::tuple<int &, long &, char &> tr3 = pt3(i, l, c);
  cxx14::tuple<int &, long &, char &, short &> tr4 = pt4(i, l, c, s);
  cxx14::tuple<int &, long &, char &, short &, float &> tr5 = pt5(i, l, c, s, f);
  cxx14::tuple<int &, long &, char &, short &, float &, double &> tr6 =
      pt6(i, l, c, s, f, d);
  cxx14::tuple<int &, long &, char &, short &, float &, double &, bool &> tr7 =
      pt7(i, l, c, s, f, d, b);
  tuple8_refs tr8 = pt8(i, l, c, s, f, d, b, u);

  EXPECT_EQ(&i, &cxx14::get<0>(tr1));
  EXPECT_EQ(&l, &cxx14::get<1>(tr2));
  EXPECT_EQ(&c, &cxx14::get<2>(tr3));
  EXPECT_EQ(&s, &cxx14::get<3>(tr4));
  EXPECT_EQ(&f, &cxx14::get<4>(tr5));
  EXPECT_EQ(&d, &cxx14::get<5>(tr6));
  EXPECT_EQ(&b, &cxx14::get<6>(tr7));
  EXPECT_EQ(&i, &cxx14::get<0>(tr8));
  EXPECT_EQ(&u, &cxx14::get<7>(tr8));

  cxx14::tuple<> f0 = pf0();
  (void)f0;
  cxx14::tuple<int &> fr1 = pf1(i);
  cxx14::tuple<int &, long &> fr2 = pf2(i, l);
  cxx14::tuple<int &, long &, char &> fr3 = pf3(i, l, c);
  cxx14::tuple<int &, long &, char &, short &> fr4 = pf4(i, l, c, s);
  cxx14::tuple<int &, long &, char &, short &, float &> fr5 = pf5(i, l, c, s, f);
  cxx14::tuple<int &, long &, char &, short &, float &, double &> fr6 =
      pf6(i, l, c, s, f, d);
  cxx14::tuple<int &, long &, char &, short &, float &, double &, bool &> fr7 =
      pf7(i, l, c, s, f, d, b);
  tuple8_refs fr8 = pf8(i, l, c, s, f, d, b, u);

  EXPECT_EQ(&i, &cxx14::get<0>(fr1));
  EXPECT_EQ(&l, &cxx14::get<1>(fr2));
  EXPECT_EQ(&c, &cxx14::get<2>(fr3));
  EXPECT_EQ(&s, &cxx14::get<3>(fr4));
  EXPECT_EQ(&f, &cxx14::get<4>(fr5));
  EXPECT_EQ(&d, &cxx14::get<5>(fr6));
  EXPECT_EQ(&b, &cxx14::get<6>(fr7));
  EXPECT_EQ(&i, &cxx14::get<0>(fr8));
  EXPECT_EQ(&u, &cxx14::get<7>(fr8));
}

TEST(TupleNoexcept, EmptyTupleSwapCarriesNonThrowingSpec)
{
  void (cxx14::tuple<>::*p_swap)(cxx14::tuple<> &) throw() = &cxx14::tuple<>::swap;

  cxx14::tuple<> a;
  cxx14::tuple<> b;
  (a.*p_swap)(b);
  (b.*p_swap)(a);
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
}

// 体无可抛操作：get/tie/forward_as_tuple 对不可拷贝元素也能通过，且只绑定引用。
TEST(TupleNoexcept, AccessorsOnlyBindReferences)
{
  no_copy x(42);
  cxx14::tuple<no_copy &> t = cxx14::tie(x);
  cxx14::tuple<no_copy &> f = cxx14::forward_as_tuple(x);

  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&x, &cxx14::get<0>(f));
  cxx14::get<0>(t).value = 43;
  EXPECT_EQ(43, x.value);
}

// C++98 档 trait 关系：move 族与 copy 族同判据（契约 B12），且不把可抛操作
// 误报为 nothrow。
TEST(TupleNoexcept, MoveTraitsFollowCopyTraits)
{
  // tuple<int,long>：隐式拷贝构造可用；赋值/元素构造为带约束的用户提供操作。
  EXPECT_EQ((cxx14::is_nothrow_copy_constructible<cxx14::tuple<int, long> >::value),
            (cxx14::is_nothrow_move_constructible<cxx14::tuple<int, long> >::value));
  EXPECT_EQ((cxx14::is_nothrow_copy_assignable<cxx14::tuple<int, long> >::value),
            (cxx14::is_nothrow_move_assignable<cxx14::tuple<int, long> >::value));

  // 元素拷贝可抛 ⇒ tuple 拷贝构造 trait 必须为假（不得声称 nothrow）。
  EXPECT_FALSE(cxx14::is_nothrow_copy_constructible<cxx14::tuple<copy_bomb> >::value);
  EXPECT_FALSE(cxx14::is_nothrow_move_constructible<cxx14::tuple<copy_bomb> >::value);

  // 空 tuple 只有隐式特殊成员，四类操作均为 nothrow。
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<cxx14::tuple<> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<cxx14::tuple<> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_assignable<cxx14::tuple<> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<cxx14::tuple<> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_assignable<cxx14::tuple<> >::value);
}

// ---------------------------------------------------------------------------
// 负向：可抛路径必须透传异常（不得 terminate / 吞掉）
// ---------------------------------------------------------------------------

TEST(TupleNoexcept, ThrowingElementCopyPropagates)
{
  copy_bomb::armed() = false;
  copy_bomb first(1);
  copy_bomb second(2);
  cxx14::tuple<copy_bomb, int> a(first, 7);
  cxx14::tuple<copy_bomb, int> b(second, 8);

  copy_bomb::armed() = true;

  bool caught = false;
  try
  {
    cxx14::tuple<copy_bomb, int> c(a);
    (void)c;
  }
  catch (const test_error &)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);

  caught = false;
  try
  {
    b = a;
  }
  catch (const test_error &)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);

  copy_bomb::armed() = false;
  EXPECT_EQ(1, cxx14::get<0>(a).value);
  EXPECT_EQ(2, cxx14::get<0>(b).value);
}

TEST(TupleNoexcept, ThrowingElementTagMovePropagates)
{
  tag_bomb::armed() = false;
  tag_bomb first(1);
  tag_bomb second(2);
  cxx14::tuple<tag_bomb, int> a(first, 7);
  cxx14::tuple<tag_bomb, int> b(second, 8);

  // tag 移动构造：move_if_noexcept 走 tag 分支 ⇒ 元素 tag 构造抛出须透传。
  tag_bomb::armed() = true;
  bool caught = false;
  try
  {
    cxx14::tuple<tag_bomb, int> c(cxx14::move(a));
    (void)c;
  }
  catch (const test_error &)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);

  // tag 移动赋值：逐元素 tag 赋值抛出须透传。
  caught = false;
  try
  {
    b = cxx14::move(a);
  }
  catch (const test_error &)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);

  tag_bomb::armed() = false;
  // 基础保证：tag 赋值在写入元素前抛出；b 保持原值、a 源元素不变（不承诺强保证，
  // 但也不发生半写/破坏）。
  EXPECT_EQ(2, cxx14::get<0>(b).value);
  EXPECT_EQ(1, cxx14::get<0>(a).value);
}

TEST(TupleNoexcept, ThrowingElementAdlSwapPropagates)
{
  tuple_noexcept_swap_ns::swap_bomb::armed() = false;
  tuple_noexcept_swap_ns::swap_bomb x(1);
  tuple_noexcept_swap_ns::swap_bomb y(2);
  cxx14::tuple<tuple_noexcept_swap_ns::swap_bomb, int> a(x, 7);
  cxx14::tuple<tuple_noexcept_swap_ns::swap_bomb, int> b(y, 8);

  tuple_noexcept_swap_ns::swap_bomb::armed() = true;
  bool caught = false;
  try
  {
    a.swap(b);
  }
  catch (const test_error &)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);

  caught = false;
  try
  {
    cxx14::swap(a, b);
  }
  catch (const test_error &)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);

  tuple_noexcept_swap_ns::swap_bomb::armed() = false;
  a.swap(b);
  EXPECT_EQ(2, cxx14::get<0>(a).value);
  EXPECT_EQ(1, cxx14::get<0>(b).value);
  EXPECT_EQ(8, cxx14::get<1>(a));
  EXPECT_EQ(7, cxx14::get<1>(b));
}
