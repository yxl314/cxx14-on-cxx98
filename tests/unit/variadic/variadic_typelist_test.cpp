// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 单元测试（一）：类型表查询与变换算法。
//
// 契约来源：docs/test-contract/variadic.md 的 A/B 行（#1~#14）。
// 只用公开聚合头 <cxx14/variadic/variadic.hpp>（typelist.hpp 是模块内细头，
// 黑盒测试经聚合头使用）；类型等价判定复用公开的 <cxx14/type_traits/type_traits.hpp>。
// 契约标记格式（一行一个）：// CONTRACT: variadic:<契约行号>

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_types.hpp"

namespace
{

typedef cxx14::typelist<int> list_i;
typedef cxx14::typelist<int, cxx14::typelist<char> > list_ic;
typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::typelist<double> > >
  list_icd;

} // namespace

// CONTRACT: variadic:1
// CONTRACT: variadic:2
// null_type 是空表终结符；typelist<H, T> 是尾递归类型表（单元素可写 typelist<int>）
TEST(VariadicTypelist, BasicStructure)
{
  // 单元素表的 tail 默认是 null_type，因此 typelist<int> 与显式写法同型。
  EXPECT_TRUE((cxx14::is_same<list_i, cxx14::typelist<int, cxx14::null_type> >::value));
  EXPECT_TRUE((cxx14::is_same<list_i::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_i::tail, cxx14::null_type>::value));

  // 尾递归结构：head 首元素，tail 剩余表。
  EXPECT_TRUE((cxx14::is_same<list_ic::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_ic::tail, cxx14::typelist<char> >::value));
  EXPECT_TRUE((cxx14::is_same<list_icd::tail::tail, cxx14::typelist<double> >::value));

  // 空表是独立类型（不是某个 typelist 的别名）。
  EXPECT_TRUE((cxx14::is_same<cxx14::null_type, cxx14::null_type>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::null_type, list_i>::value));
}

// CONTRACT: variadic:3
// CONTRACT: variadic:4
// tuple_size：空表 0；N 元 = N；cv 限定类型表长度不变
TEST(VariadicTypelist, TupleSize)
{
  EXPECT_EQ(0u, vtest::meta_value(cxx14::tuple_size<cxx14::null_type>::value));
  EXPECT_EQ(1u, vtest::meta_value(cxx14::tuple_size<list_i>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<list_ic>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<list_icd>::value));
  EXPECT_EQ(8u, vtest::meta_value(cxx14::tuple_size<vtest::list8>::value));
  EXPECT_EQ(16u, vtest::meta_value(cxx14::tuple_size<vtest::list16>::value));

  // 表级 cv 转发：const/volatile/const volatile 都不改长度。
  EXPECT_EQ(0u, vtest::meta_value(cxx14::tuple_size<const cxx14::null_type>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<const list_icd>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<volatile list_icd>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<const volatile list_icd>::value));
}

// CONTRACT: variadic:5
// CONTRACT: variadic:6
// tuple_element：0 计下标；cv 表的元素加相同顶层 cv，元素已带 cv 时幂等
TEST(VariadicTypelist, TupleElement)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, list_icd>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, list_icd>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, list_icd>::type, double>::value));

  // 元素各自带不同 cv：cv 表在元素顶层 cv 上做并集（幂等）。
  typedef cxx14::typelist<int, cxx14::typelist<const double,
                                               cxx14::typelist<volatile char> > >
    cv_list;
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const cv_list>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, const cv_list>::type,
                              const double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, const cv_list>::type,
                              const volatile char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, volatile cv_list>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, volatile cv_list>::type,
                              const volatile double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, volatile cv_list>::type,
                              volatile char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const volatile cv_list>::type,
                              const volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, const volatile cv_list>::type,
                              const volatile char>::value));
}

// CONTRACT: variadic:7
// CONTRACT: variadic:8
// contains：空表假；命中真；恒等匹配（不忽略 cv）；重复类型为真；表级 cv 不改结果
TEST(VariadicTypelist, Contains)
{
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<cxx14::null_type, int>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<list_ic, int>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<list_ic, char>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<list_ic, double>::value));

  // 恒等匹配：cv 不同即不同元素。
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<cxx14::typelist<int>, const int>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<cxx14::typelist<const int>, int>::value));

  // 重复类型只要出现一次即为真（头部命中即止）。
  typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::typelist<int> > > dup;
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<dup, int>::value));

  // 表级 cv 转发：结果与无限定表一致。
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<const list_ic, char>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<volatile list_ic, double>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<const volatile list_ic, int>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<const volatile list_ic, double>::value));
}

// CONTRACT: variadic:9
// CONTRACT: variadic:10
// CONTRACT: variadic:11
// index_of：首次出现下标；未命中 = 表长（哨兵不是 -1）；npos 恒等于表长；表级 cv 转发
TEST(VariadicTypelist, IndexOf)
{
  typedef cxx14::typelist<char, cxx14::typelist<int, cxx14::typelist<char> > >
    repeated;

  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<cxx14::null_type, int>::value)));
  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<repeated, char>::value)));
  EXPECT_EQ(1u, vtest::meta_value((cxx14::index_of<repeated, int>::value)));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::index_of<repeated, double>::value)); // 未命中 = 表长

  // npos 在命中/未命中两种特化上都定义为表长。
  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<cxx14::null_type, int>::npos)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<repeated, char>::npos)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<repeated, int>::npos)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<repeated, double>::npos)));

  // 表级 cv 转发：值不变。
  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<const repeated, char>::value)));
  EXPECT_EQ(1u, vtest::meta_value((cxx14::index_of<volatile repeated, int>::value)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<const volatile repeated, double>::value)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<const volatile repeated, char>::npos)));
}

// CONTRACT: variadic:12
// CONTRACT: variadic:13
// CONTRACT: variadic:14
// push_front / push_back / concat：空表基例、深表、两表拼接
TEST(VariadicTypelist, Transforms)
{
  // 空表插入 → 单元素表。
  typedef cxx14::push_front<cxx14::null_type, int>::type front_empty;
  typedef cxx14::push_back<cxx14::null_type, int>::type back_empty;
  EXPECT_TRUE((cxx14::is_same<front_empty, cxx14::typelist<int> >::value));
  EXPECT_TRUE((cxx14::is_same<back_empty, cxx14::typelist<int> >::value));

  // 3 元表：插到首 / 追加到尾，其余元素保持顺序。
  typedef cxx14::push_front<list_icd, long>::type front3;
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<front3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, front3>::type, long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, front3>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, front3>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, front3>::type, double>::value));

  typedef cxx14::push_back<list_icd, long>::type back3;
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<back3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, back3>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, back3>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, back3>::type, double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, back3>::type, long>::value));

  // 空+空 / 空+表 / 表+空 / 表+表。
  typedef cxx14::concat<cxx14::null_type, cxx14::null_type>::type concat00;
  EXPECT_TRUE((cxx14::is_same<concat00, cxx14::null_type>::value));
  typedef cxx14::concat<cxx14::null_type, list_icd>::type concat03;
  EXPECT_TRUE((cxx14::is_same<concat03, list_icd>::value));
  typedef cxx14::concat<list_icd, cxx14::null_type>::type concat30;
  EXPECT_TRUE((cxx14::is_same<concat30, list_icd>::value));

  typedef cxx14::concat<list_ic, list_icd>::type concat23;
  EXPECT_EQ(5u, vtest::meta_value(cxx14::tuple_size<concat23>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, concat23>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, concat23>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, concat23>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, concat23>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<4, concat23>::type, double>::value));

  // 8+8=16：类型表本身无元数上限（“0~8”是 construct 的上限）。
  typedef cxx14::concat<vtest::list8, vtest::list8>::type concat88;
  EXPECT_EQ(16u, vtest::meta_value(cxx14::tuple_size<concat88>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, concat88>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<7, concat88>::type,
                              vtest::numbered<7> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<8, concat88>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<15, concat88>::type,
                              vtest::numbered<7> >::value));

  // 16 元深表首插 → 17 元，原 16 元整体后移。
  typedef cxx14::push_front<concat88, long>::type front16;
  EXPECT_EQ(17u, vtest::meta_value(cxx14::tuple_size<front16>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, front16>::type, long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, front16>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<16, front16>::type,
                              vtest::numbered<7> >::value));
}

// CONTRACT: variadic:34
// 契约 #34 记录“头注释曾把 reverse 列为公开变换、实际实现移入非公开名”这一
// 文档-实现偏差：公开面不承诺 reverse，黑盒测试也不应断言非公开名。这里固定
// 公开变换面的自足性——需要逆序时调用方用公开的 push_front 自行折叠，不依赖任何
// 非公开类型工具（公开变换缺失/语义错误时本用例失败）。
TEST(VariadicTypelistTransforms, PublicTransformsWithoutReverse)
{
  // 用公开 push_front 把 3 元表折叠成逆序表：[] <- int <- char <- double。
  typedef cxx14::push_front<cxx14::null_type, int>::type reversed1;
  typedef cxx14::push_front<reversed1, char>::type reversed2;
  typedef cxx14::push_front<reversed2, double>::type reversed3;

  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<reversed3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, reversed3>::type, double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, reversed3>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, reversed3>::type, int>::value));

  // 公开变换面 push_front/push_back/concat 均可用，且与原表拼接语义一致。
  typedef cxx14::push_back<reversed3, long>::type appended;
  typedef cxx14::concat<reversed3, appended>::type doubled;
  EXPECT_EQ(7u, vtest::meta_value(cxx14::tuple_size<doubled>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, doubled>::type, double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<6, doubled>::type, long>::value));
}
