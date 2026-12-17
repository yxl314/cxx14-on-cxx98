// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：get 元素访问（下标 / 类型 / tag 右值载体）与
// tuple_size / tuple_element 编译期查询。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#10~#13、#23、#24）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>、<cxx14/move/move.hpp>、
// <cxx14/type_traits/type_traits.hpp>。纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::tuple<int, long, short, char, unsigned, double, float, bool> t8;

} // namespace

// CONTRACT: tuple:10 —— get<I>：左值 / const 左值 / tag 右值载体，I = 0..7
TEST(TupleGet, GetByIndexLvalueConstAndTag)
{
  t8 value(1, 2, 3, 4, 5u, 6.5, 7.5f, true);

  // 左值形态：返回第 I 个元素的引用（可写）
  int *p0 = &cxx14::get<0>(value);
  long *p1 = &cxx14::get<1>(value);
  short *p2 = &cxx14::get<2>(value);
  char *p3 = &cxx14::get<3>(value);
  unsigned *p4 = &cxx14::get<4>(value);
  double *p5 = &cxx14::get<5>(value);
  float *p6 = &cxx14::get<6>(value);
  bool *p7 = &cxx14::get<7>(value);
  EXPECT_EQ(1, *p0);
  EXPECT_EQ(2, *p1);
  EXPECT_EQ(3, *p2);
  EXPECT_EQ(4, *p3);
  EXPECT_EQ(5u, *p4);
  EXPECT_EQ(6.5, *p5);
  EXPECT_EQ(7.5f, *p6);
  EXPECT_TRUE(*p7);

  cxx14::get<0>(value) = 11;
  cxx14::get<1>(value) = 12;
  cxx14::get<2>(value) = 13;
  cxx14::get<3>(value) = 14;
  cxx14::get<4>(value) = 15u;
  cxx14::get<5>(value) = 16.5;
  cxx14::get<6>(value) = 17.5f;
  cxx14::get<7>(value) = false;
  EXPECT_EQ(11, cxx14::get<0>(value));
  EXPECT_EQ(12, cxx14::get<1>(value));
  EXPECT_EQ(13, cxx14::get<2>(value));
  EXPECT_EQ(14, cxx14::get<3>(value));
  EXPECT_EQ(15u, cxx14::get<4>(value));
  EXPECT_EQ(16.5, cxx14::get<5>(value));
  EXPECT_EQ(17.5f, cxx14::get<6>(value));
  EXPECT_FALSE(cxx14::get<7>(value));

  // const 左值形态：返回 const 引用（地址类型为 const T*）
  const t8 &const_value = value;
  const int *cp0 = &cxx14::get<0>(const_value);
  const double *cp5 = &cxx14::get<5>(const_value);
  EXPECT_EQ(11, *cp0);
  EXPECT_EQ(16.5, *cp5);

  // tag 右值载体形态：返回元素左值，调用点再 move 消费
  int &r0 = cxx14::get<0>(cxx14::move(value));
  EXPECT_EQ(11, r0);
  r0 = 21;
  EXPECT_EQ(21, cxx14::get<0>(value));
}

// CONTRACT: tuple:11 —— get<T>：按类型取元素（T 恰出现一次）
TEST(TupleGet, GetByType)
{
  cxx14::tuple<int, long, double> value(1, 2, 3.5);

  int &by_int = cxx14::get<int>(value);
  long &by_long = cxx14::get<long>(value);
  double &by_double = cxx14::get<double>(value);
  EXPECT_EQ(1, by_int);
  EXPECT_EQ(2, by_long);
  EXPECT_EQ(3.5, by_double);

  by_int = 11;
  by_long = 12;
  by_double = 13.5;
  EXPECT_EQ(11, cxx14::get<0>(value));
  EXPECT_EQ(12, cxx14::get<1>(value));
  EXPECT_EQ(13.5, cxx14::get<2>(value));

  // const 形态返回 const 引用
  const cxx14::tuple<int, long> const_value(7, 8);
  const int &const_int = cxx14::get<int>(const_value);
  EXPECT_EQ(7, const_int);

  // 8 元形态：唯一类型可按下标/类型两种方式访问
  cxx14::tuple<int, long, short, char, unsigned, double, float, bool> eight(
    1, 2, 3, 4, 5u, 6.5, 7.5f, true);
  EXPECT_TRUE(cxx14::get<bool>(eight));
  EXPECT_EQ(4, cxx14::get<char>(eight));
  EXPECT_EQ(5u, cxx14::get<unsigned>(eight));
}

// CONTRACT: tuple:12 —— tuple_size：元数 0~8 与 cv 形式
// CONTRACT: tuple:13 —— tuple_element：第 I 个元素类型；引用/const 保留；cv 加限定
TEST(TupleGet, TupleSizeAndElementTraits)
{
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::tuple<> >::value);
  EXPECT_EQ(1u, cxx14::tuple_size<cxx14::tuple<int> >::value);
  EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::tuple<int, long> >::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<cxx14::tuple<int, long, short> >::value));
  EXPECT_EQ(4u, (cxx14::tuple_size<cxx14::tuple<int, long, short, char> >::value));
  EXPECT_EQ(5u, (cxx14::tuple_size<cxx14::tuple<int, long, short, char, unsigned> >::value));
  EXPECT_EQ(6u,
    (cxx14::tuple_size<cxx14::tuple<int, long, short, char, unsigned, double> >::value));
  EXPECT_EQ(7u,
    (cxx14::tuple_size<cxx14::tuple<int, long, short, char, unsigned, double, float> >::value));
  EXPECT_EQ(8u, cxx14::tuple_size<t8>::value);
  EXPECT_EQ(8u, cxx14::tuple_size<const t8>::value);
  EXPECT_EQ(8u, cxx14::tuple_size<volatile t8>::value);
  EXPECT_EQ(8u, cxx14::tuple_size<const volatile t8>::value);

  typedef cxx14::tuple<int &, const long, double> mixed;
  EXPECT_TRUE((cxx14::is_same<int &, cxx14::tuple_element<0, mixed>::type>::value));
  EXPECT_TRUE((cxx14::is_same<const long, cxx14::tuple_element<1, mixed>::type>::value));
  EXPECT_TRUE((cxx14::is_same<double, cxx14::tuple_element<2, mixed>::type>::value));

  // cv 形式：元素类型加 cv（引用元素对 cv 无操作）
  EXPECT_TRUE((cxx14::is_same<const int,
    cxx14::tuple_element<0, const cxx14::tuple<int, long> >::type>::value));
  EXPECT_TRUE((cxx14::is_same<volatile int,
    cxx14::tuple_element<0, volatile cxx14::tuple<int, long> >::type>::value));
  EXPECT_TRUE((cxx14::is_same<int &,
    cxx14::tuple_element<0, const cxx14::tuple<int &> >::type>::value));
  EXPECT_TRUE((cxx14::is_same<bool, cxx14::tuple_element<7, t8>::type>::value));
}

// CONTRACT: tuple:23 —— 引用元素 tuple<T&...>：get 返回引用身份；拷贝/移动绑定原对象
TEST(TupleGet, ReferenceElementIdentity)
{
  int x = 1;
  cxx14::tuple<int &> single(x);
  EXPECT_EQ(1, cxx14::get<0>(single));
  cxx14::get<0>(single) = 2;
  EXPECT_EQ(2, x);

  // 拷贝构造：仍绑定同一对象
  cxx14::tuple<int &> copy(single);
  cxx14::get<0>(copy) = 3;
  EXPECT_EQ(3, x);

  // 移动构造（tag 载体）：引用元素按引用原样绑定（BUG-TUPLE-004 回归）
  cxx14::tuple<int &> moved(cxx14::move(single));
  cxx14::get<0>(moved) = 4;
  EXPECT_EQ(4, x);

  // 赋值：写穿被引用对象
  cxx14::tuple<int &> assigned(x);
  assigned = single;
  cxx14::get<0>(assigned) = 5;
  EXPECT_EQ(5, x);

  // const tuple 不改变元素的引用语义（referent 仍可写）
  const cxx14::tuple<int &> &const_single = single;
  cxx14::get<0>(const_single) = 6;
  EXPECT_EQ(6, x);

  // 2 元引用元素
  int a = 10;
  int b = 20;
  cxx14::tuple<int &, int &> pair_refs(a, b);
  cxx14::get<0>(pair_refs) = 11;
  cxx14::get<1>(pair_refs) = 21;
  EXPECT_EQ(11, a);
  EXPECT_EQ(21, b);
}

// CONTRACT: tuple:24 —— const 元素 tuple<const T...>：只读；get 返回 const 引用
TEST(TupleGet, ConstElement)
{
  cxx14::tuple<const int> single(7);
  EXPECT_EQ(7, cxx14::get<0>(single));

  const int *address = &cxx14::get<0>(single);
  EXPECT_EQ(7, *address);

  // tuple_element 保留 const
  EXPECT_TRUE((cxx14::is_same<const int,
    cxx14::tuple_element<0, cxx14::tuple<const int> >::type>::value));

  // 拷贝构造可用（const 元素可拷贝）
  cxx14::tuple<const int> copy(single);
  EXPECT_EQ(7, cxx14::get<0>(copy));

  // 2 元混合 const
  cxx14::tuple<const int, long> mixed(1, 2);
  EXPECT_EQ(1, cxx14::get<0>(mixed));
  EXPECT_EQ(2, cxx14::get<1>(mixed));
  EXPECT_TRUE((cxx14::is_same<const int,
    cxx14::tuple_element<0, cxx14::tuple<const int, long> >::type>::value));
  EXPECT_TRUE((cxx14::is_same<long,
    cxx14::tuple_element<1, cxx14::tuple<const int, long> >::type>::value));
}
