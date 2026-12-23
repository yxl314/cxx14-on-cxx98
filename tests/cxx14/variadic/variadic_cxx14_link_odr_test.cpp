// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// [C++14 链接/ODR 对拍] variadic · 1.1.9 声明与链接审查（task-235）：
//   1. typelist 静态常量（tuple_size/contains/index_of 的 value 与 npos）为
//      类内 static const + 类外定义（C++98 头内可移植载体）；本 TU 与同目录
//      *_tu2.cpp 同时取址（ODR-use），-O0 多 TU 链接必须成功且为同一实体。
//      tuple_size<null_type>::value 是全特化类成员、无类外定义，只可作常量
//      表达式（B4，本 TU 只读值，不取址）。
//   2. construct::apply/in_place 0~8 元特化为类模板静态成员函数（隐式 inline），
//      跨 TU 取函数指针并调用必须同一实体；左值族为重载函数模板，取址以目标
//      函数指针类型消歧（#17~#19）。
//   3. typelist<H, T = null_type> 的默认实参属声明的一部分（B5）；CXX14_TYPELIST_N
//      固定元数宏、CXX14_TYPELIST(...) 统一入口与 CXX14_PP_NARG 计数一致。
//   4. tag<X> 在 variadic.hpp 仅前向声明、定义在 move.hpp（B6）；本测试经共享头
//      以 variadic.hpp 先、move.hpp 后的顺序包含（既有 unit/variadic tag 测试为
//      相反顺序），两种顺序均须可用。
// 参考：本地 GCC 6.4 源码为唯一基准；宿主 ::std 仅作标准强制可观察语义补充。
// 编译标准：-std=c++14；只经公开聚合头/公开细头。
#include "variadic_cxx14_link_shared.hpp"

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

using variadic_odr::apply0_address_tu2;
using variadic_odr::apply1_lvalue_address_tu2;
using variadic_odr::apply2_address_tu2;
using variadic_odr::apply8_address_tu2;
using variadic_odr::apply_tag_address_tu2;
using variadic_odr::contains_char_address_tu2;
using variadic_odr::contains_cv_int_address_tu2;
using variadic_odr::contains_int_address_tu2;
using variadic_odr::eight;
using variadic_odr::in_place0_address_tu2;
using variadic_odr::in_place1_lvalue_address_tu2;
using variadic_odr::in_place2_address_tu2;
using variadic_odr::index_absent_npos_address_tu2;
using variadic_odr::index_char_address_tu2;
using variadic_odr::index_cv_char_address_tu2;
using variadic_odr::macro8;
using variadic_odr::payload;
using variadic_odr::payload_tag_list;
using variadic_odr::tag_consumer;
using variadic_odr::target;
using variadic_odr::tl1;
using variadic_odr::tl2;
using variadic_odr::tl_ctor2;
using variadic_odr::tuple_size_const_tl2_address_tu2;
using variadic_odr::tuple_size_cv_tl2_address_tu2;
using variadic_odr::tuple_size_tl2_address_tu2;
using variadic_odr::tuple_size_volatile_tl2_address_tu2;

// B4：空表的 tuple_size 是全特化类成员，只可作常量表达式读取。
static_assert(cxx14::tuple_size<cxx14::null_type>::value == 0,
              "tuple_size<null_type>::value must stay 0");

} // namespace

// ---------------------------------------------------------------------------
// 1. 类型表查询/变换：静态常量类外定义 + 跨 TU ODR-use
// ---------------------------------------------------------------------------
// CONTRACT: variadic:1
// CONTRACT: variadic:2
// CONTRACT: variadic:3
// CONTRACT: variadic:4
// CONTRACT: variadic:5
// CONTRACT: variadic:6
// CONTRACT: variadic:7
// CONTRACT: variadic:8
// CONTRACT: variadic:9
// CONTRACT: variadic:10
// CONTRACT: variadic:11
// CONTRACT: variadic:12
// CONTRACT: variadic:13
// CONTRACT: variadic:14
TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)
{
  // 取址即 ODR-use：-O0 多 TU 链接必须成功，且两 TU 指向同一实体。
  EXPECT_EQ(tuple_size_tl2_address_tu2(), (&cxx14::tuple_size<tl2>::value));
  EXPECT_EQ(tuple_size_const_tl2_address_tu2(), (&cxx14::tuple_size<const tl2>::value));
  EXPECT_EQ(tuple_size_volatile_tl2_address_tu2(), (&cxx14::tuple_size<volatile tl2>::value));
  EXPECT_EQ(tuple_size_cv_tl2_address_tu2(), (&cxx14::tuple_size<const volatile tl2>::value));
  EXPECT_EQ(contains_int_address_tu2(), (&cxx14::contains<tl2, int>::value));
  EXPECT_EQ(contains_char_address_tu2(), (&cxx14::contains<tl2, char>::value));
  EXPECT_EQ(contains_cv_int_address_tu2(), (&cxx14::contains<const tl2, int>::value));
  EXPECT_EQ(index_char_address_tu2(), (&cxx14::index_of<tl2, char>::value));
  EXPECT_EQ(index_cv_char_address_tu2(), (&cxx14::index_of<const tl2, char>::value));
  EXPECT_EQ(index_absent_npos_address_tu2(), (&cxx14::index_of<tl2, long>::npos));

  // 值与 cv 转发口径（#1~#11）。
  EXPECT_EQ(2u, (cxx14::tuple_size<tl2>::value));
  EXPECT_EQ(1u, (cxx14::tuple_size<tl1>::value));
  // B4：空表 tuple_size 无类外定义；gtest 宏按 const& 绑定实参，故先做一次
  // 左值到右值转换（一元 +）避免 ODR-use。
  EXPECT_EQ(0u, +cxx14::tuple_size<cxx14::null_type>::value);
  EXPECT_EQ(cxx14::tuple_size<tl2>::value, (cxx14::tuple_size<const tl2>::value));
  EXPECT_EQ(cxx14::tuple_size<tl2>::value, (cxx14::tuple_size<volatile tl2>::value));
  EXPECT_EQ(cxx14::tuple_size<tl2>::value, (cxx14::tuple_size<const volatile tl2>::value));

  EXPECT_TRUE((cxx14::contains<tl2, int>::value));
  EXPECT_TRUE((cxx14::contains<tl2, char>::value));
  EXPECT_FALSE((cxx14::contains<tl2, long>::value));
  EXPECT_TRUE((cxx14::contains<const tl2, int>::value));
  EXPECT_FALSE((cxx14::contains<const tl2, long>::value));

  EXPECT_EQ(1u, (cxx14::index_of<tl2, char>::value));
  EXPECT_EQ(2u, (cxx14::index_of<tl2, long>::value));
  EXPECT_EQ(2u, (cxx14::index_of<tl2, long>::npos));
  EXPECT_EQ(1u, (cxx14::index_of<const tl2, char>::value));

  // tuple_element 与 cv 并集（#5/#6）。
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, tl2>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, tl2>::type,
                              char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const tl2>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, volatile tl2>::type,
                              volatile char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1,
                                                 const volatile tl2>::type,
                              const volatile char>::value));

  // 公开变换（#12~#14）与空表基例（#1）。
  EXPECT_TRUE((cxx14::is_same<cxx14::push_front<tl2, long>::type,
                              cxx14::typelist<long, tl2> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::push_back<tl1, char>::type,
                              tl2>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<cxx14::concat<tl1, tl2>::type>::value));
  EXPECT_EQ(0u, (+cxx14::tuple_size<cxx14::concat<cxx14::null_type,
                                            cxx14::null_type>::type>::value));
}

// ---------------------------------------------------------------------------
// 2. construct 入口：模板静态成员函数跨 TU 同一实体 + 可调用
// ---------------------------------------------------------------------------
// CONTRACT: variadic:16
// CONTRACT: variadic:17
// CONTRACT: variadic:18
// CONTRACT: variadic:19
// CONTRACT: variadic:20
TEST(VariadicCxx14LinkOdr, ConstructEntryPointsAreOdrUsableAcrossTus)
{
  // 左值族与 const& 族是同名重载函数模板/函数；跨 TU 取址须以目标函数指针
  // 类型消歧（#17~#19）。0 元无左值重载，直接取址即可。
  typedef target* (*apply0_sig)();
  typedef target* (*in_place0_sig)(void*);
  typedef target* (*apply2_sig)(const int&, const char* const&);
  typedef target* (*in_place2_sig)(void*, const int&, const char* const&);
  typedef target* (*apply1_lvalue_sig)(int&);
  typedef target* (*in_place1_lvalue_sig)(void*, int&);
  typedef eight* (*apply8_sig)(const int&, const int&, const int&, const int&,
                               const int&, const int&, const int&, const int&);

  apply0_sig p_apply0 =
    &cxx14::variadic::construct<target, cxx14::null_type>::apply;
  in_place0_sig p_in_place0 =
    &cxx14::variadic::construct<target, cxx14::null_type>::in_place;
  apply2_sig p_apply2 =
    &cxx14::variadic::construct<target, tl_ctor2>::apply;
  in_place2_sig p_in_place2 =
    &cxx14::variadic::construct<target, tl_ctor2>::in_place;
  apply1_lvalue_sig p_apply1_lvalue =
    &cxx14::variadic::construct<target, tl1>::apply;
  in_place1_lvalue_sig p_in_place1_lvalue =
    &cxx14::variadic::construct<target, tl1>::in_place;
  apply8_sig p_apply8 =
    &cxx14::variadic::construct<eight, macro8>::apply;

  EXPECT_EQ(apply0_address_tu2(), p_apply0);
  EXPECT_EQ(in_place0_address_tu2(), p_in_place0);
  EXPECT_EQ(apply2_address_tu2(), p_apply2);
  EXPECT_EQ(in_place2_address_tu2(), p_in_place2);
  EXPECT_EQ(apply1_lvalue_address_tu2(), p_apply1_lvalue);
  EXPECT_EQ(in_place1_lvalue_address_tu2(), p_in_place1_lvalue);
  EXPECT_EQ(apply8_address_tu2(), p_apply8);

  // 跨 TU 调用：0 元 apply、2 元 apply、左值族 apply、8 元 apply。
  target* zero = apply0_address_tu2()();
  ASSERT_TRUE((zero != 0));
  EXPECT_EQ(0, zero->a);
  EXPECT_EQ(0, zero->b);
  delete zero;

  target* two = apply2_address_tu2()(7, "x");
  ASSERT_TRUE((two != 0));
  EXPECT_EQ(7, two->a);
  ASSERT_TRUE((two->b != 0));
  EXPECT_EQ('x', two->b[0]);
  delete two;

  int lvalue = 5;
  target* lv = apply1_lvalue_address_tu2()(lvalue);
  ASSERT_TRUE((lv != 0));
  EXPECT_EQ(5, lv->a);
  delete lv;

  eight* eight_obj = apply8_address_tu2()(1, 2, 3, 4, 5, 6, 7, 8);
  ASSERT_TRUE((eight_obj != 0));
  EXPECT_EQ(36, eight_obj->sum);
  delete eight_obj;

  // in_place 路径：按目标自身对齐落位，返回 storage 地址。
  alignas(target) unsigned char storage[sizeof(target)];
  target* placed = in_place2_address_tu2()(storage, 9, "y");
  ASSERT_TRUE((placed != 0));
  EXPECT_EQ(reinterpret_cast<void*>(storage), (reinterpret_cast<void*>(placed)));
  EXPECT_EQ(9, placed->a);
  ASSERT_TRUE((placed->b != 0));
  EXPECT_EQ('y', placed->b[0]);
  placed->~target();

  // 左值族 in_place：1 元 int& 形态。
  alignas(target) unsigned char storage1[sizeof(target)];
  int slot = 4;
  target* placed1 = in_place1_lvalue_address_tu2()(storage1, slot);
  ASSERT_TRUE((placed1 != 0));
  EXPECT_EQ(4, placed1->a);
  placed1->~target();
}

// ---------------------------------------------------------------------------
// 3. tag<X> 透传：前向声明（variadic.hpp）+ 定义（move.hpp）跨 TU 可用（B6）
// ---------------------------------------------------------------------------
// CONTRACT: variadic:27
// CONTRACT: variadic:B6
TEST(VariadicCxx14LinkOdr, TagForwardingComposesAcrossTusAndUsesForwardDeclaration)
{
  // tag<X> 透传族同样有 const& 与左值重载两族，取址以目标函数指针类型消歧。
  typedef tag_consumer* (*apply_tag_sig)(const cxx14::tag<payload>&);
  apply_tag_sig p_apply_tag =
    &cxx14::variadic::construct<tag_consumer, payload_tag_list>::apply;
  EXPECT_EQ(apply_tag_address_tu2(), p_apply_tag);

  payload p;
  p.value = 11;
  tag_consumer* consumer = apply_tag_address_tu2()(cxx14::move(p));
  ASSERT_TRUE((consumer != 0));
  EXPECT_EQ(&p, consumer->pointer);
  EXPECT_EQ(11, p.value);
  EXPECT_TRUE((p.moved));
  delete consumer;
}

// ---------------------------------------------------------------------------
// 4. 默认实参 / 宏面：声明一致性（B5、#2、#28、#29、#31）
// ---------------------------------------------------------------------------
// CONTRACT: variadic:2
// CONTRACT: variadic:28
// CONTRACT: variadic:29
// CONTRACT: variadic:31
// CONTRACT: variadic:B5
TEST(VariadicCxx14LinkOdr, DefaultedTailAndMacroExpansionsAgreeAcrossTus)
{
  // B5：默认实参 T = null_type 属声明的一部分，两 TU 解释一致。
  EXPECT_TRUE((cxx14::is_same<cxx14::typelist<int>,
                              cxx14::typelist<int, cxx14::null_type> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::typelist<char>,
                              cxx14::typelist<char, cxx14::null_type> >::value));

  // #28 固定元数宏。
  typedef CXX14_TYPELIST_1(int) m1;
  typedef CXX14_TYPELIST_3(int, char, long) m3;
  EXPECT_EQ(1u, (cxx14::tuple_size<m1>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<m3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, m1>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, m3>::type,
                              long>::value));

  // #29 统一入口按实参个数分派，与固定元数宏同构。
  typedef CXX14_TYPELIST(int, char, long) unified3;
  EXPECT_TRUE((cxx14::is_same<unified3, m3>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<unified3>::value));

  // #31 计数哨兵 1~16 内正确。
  EXPECT_EQ(1, CXX14_PP_NARG(a));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(8, CXX14_PP_NARG(a, b, c, d, e, f, g, h));
  EXPECT_EQ(16, CXX14_PP_NARG(a1, a2, a3, a4, a5, a6, a7, a8,
                              a9, a10, a11, a12, a13, a14, a15, a16));
}

// ---------------------------------------------------------------------------
// 5. 空表 tuple_size：值语境边界（B4）
// ---------------------------------------------------------------------------
// CONTRACT: variadic:B4
TEST(VariadicCxx14LinkOdr, NullTypeTupleSizeIsValueOnlyBoundary)
{
  // 只读值（常量表达式/直接读取）；不取地址、不绑引用（无类外定义）。
  EXPECT_EQ(0u, +cxx14::tuple_size<cxx14::null_type>::value);
  EXPECT_FALSE((cxx14::contains<cxx14::null_type, int>::value));
  EXPECT_EQ(0u, (cxx14::index_of<cxx14::null_type, int>::value));
  EXPECT_EQ(0u, (cxx14::index_of<cxx14::null_type, int>::npos));
  EXPECT_EQ(1u, (cxx14::tuple_size<
                  cxx14::push_front<cxx14::null_type, int>::type>::value));
  EXPECT_EQ(0u, (+cxx14::tuple_size<
                  cxx14::concat<cxx14::null_type, cxx14::null_type>::type>::value));
}
