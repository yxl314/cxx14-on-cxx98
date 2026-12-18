// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 单元测试（1.1.3）：载体特殊成员 / default / 访问控制。
//
// 对照口径：
//   * 类型表与查询载体（null_type / typelist / tuple_size / tuple_element /
//     contains / index_of）与分派载体（construct<T, TL>、detail::construct_param*）
//     均为**无状态空载体**：隐式默认构造/拷贝/赋值/析构 → 平凡、standard-layout、
//     empty、非多态；C++14 无同名 std 设施（本库 scoped 扩展），按「不改变
//     trivial/aggregate」口径锁定。
//   * `construct` 公开面为 value_type/typelist_type/arity/paramN/lparamN 与
//     apply/in_place 两族重载；左值族 SFINAE 判定器 `_M_lvalue_ok` 为 private
//     实现细节（1.1.3 访问收紧，探针锁定外部不可命名）。
//   * 静态 const 载体（tuple_size::value / index_of::npos）的常量表达式与
//     ODR-use 面见既有 typelist 测试与本文件 IndexNposOdrUse。
//
// 契约行：docs/test-contract/variadic.md #1 / #2 / #3 / #5 / #7 / #9 / #10 /
//         #16 / #17 / #18 / #19 / #20。
// 只包含公开聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

#include "unit/variadic/support_variadic_targets.hpp"

namespace
{

typedef cxx14::typelist<int> list_i;
typedef cxx14::typelist<int, cxx14::typelist<char> > list_ic;
typedef cxx14::typelist<int, cxx14::typelist<int&> > list_ir;
typedef cxx14::variadic::construct<vtest::Recorder, cxx14::null_type> construct0;
typedef cxx14::variadic::construct<vtest::Recorder, list_i> construct1;
typedef cxx14::variadic::construct<vtest::Recorder, list_ic> construct2;
typedef cxx14::variadic::construct<vtest::Recorder, list_ir> construct_ir;
typedef cxx14::variadic::construct<vtest::RefTarget, cxx14::typelist<int&> >
    construct_ref;
typedef cxx14::tuple_size<list_ic> size_ic;
typedef cxx14::tuple_element<0, list_ic> elem0_ic;
typedef cxx14::contains<list_ic, char> contains_char;
typedef cxx14::index_of<list_ic, char> index_char;
typedef cxx14::variadic::detail::construct_param<int> cparam_i;
typedef cxx14::variadic::detail::construct_param_lvalue<int> cparam_l_i;

} // namespace

// CONTRACT: variadic:1
// CONTRACT: variadic:2
// CONTRACT: variadic:3
// CONTRACT: variadic:5
// CONTRACT: variadic:7
// CONTRACT: variadic:9
// CONTRACT: variadic:16
// 载体均为无状态空类型：隐式特殊成员齐全且平凡（default/copy/assign/dtor），
// standard-layout、empty、非多态；聚合 `= {}` 初始化与拷贝/赋值可用。
TEST(VariadicSpecialMembers, CarrierTrivialAndAggregate)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<list_i>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<list_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<construct0>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<construct1>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<construct2>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<size_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<elem0_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<contains_char>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<index_char>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cparam_i>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cparam_l_i>::value));

  EXPECT_TRUE((cxx14::is_trivially_default_constructible<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_trivially_default_constructible<list_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_default_constructible<construct2>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<construct2>::value));

  EXPECT_TRUE((cxx14::is_empty<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_empty<list_ic>::value));
  EXPECT_TRUE((cxx14::is_empty<construct2>::value));
  EXPECT_TRUE((cxx14::is_empty<size_ic>::value));
  EXPECT_TRUE((cxx14::is_empty<cparam_l_i>::value));
  EXPECT_EQ(1u, sizeof(cxx14::null_type));
  EXPECT_EQ(1u, sizeof(list_ic));
  EXPECT_EQ(1u, sizeof(construct2));

  EXPECT_TRUE((cxx14::is_standard_layout<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<list_ic>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<construct2>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<construct2>::value));
  EXPECT_FALSE((cxx14::is_abstract<construct2>::value));

  // 聚合初始化（无用户构造）与拷贝/赋值。
  cxx14::null_type n = {};
  list_i t = {};
  construct2 c = {};
  list_ic t2;
  list_ic t3(t2);
  t2 = t3;
  construct2 c2(c);
  c2 = c;
  size_ic s = {};
  (void)n;
  (void)t;
  (void)t2;
  (void)s;
}

// CONTRACT: variadic:1
// CONTRACT: variadic:2
// 类型表载体的拷贝/赋值保持空载体的全部静态查询能力（无数据可丢）。
TEST(VariadicSpecialMembers, TypelistCarrierCopyAssign)
{
  list_ic original;
  list_ic copy(original);
  list_ic assigned;
  assigned = original;
  list_ic &self = assigned;
  assigned = self; // 自赋值

  EXPECT_EQ(2u, cxx14::tuple_size<list_ic>::value);
  EXPECT_TRUE((cxx14::is_same<list_ic::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_ic::tail, cxx14::typelist<char> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::typelist<int>, list_i>::value));
  (void)copy;
}

// CONTRACT: variadic:16
// CONTRACT: variadic:17
// CONTRACT: variadic:18
// CONTRACT: variadic:19
// CONTRACT: variadic:20
// construct 载体：无状态空类型，默认/拷贝/赋值可用；静态分派经类型与对象两种
// 写法均可调用；元数据 typedef 与 arity 对外可读。
TEST(VariadicSpecialMembers, ConstructCarrierStateless)
{
  construct2 c;
  construct2 copy(c);
  construct2 assigned;
  assigned = copy;

  EXPECT_EQ(2, static_cast<int>(construct2::arity));
  EXPECT_EQ(2, static_cast<int>(copy.arity));
  EXPECT_TRUE((cxx14::is_same<construct2::value_type, vtest::Recorder>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::typelist_type, list_ic>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::param1, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::param2, const char&>::value));
  // 1.1.2 左值族形参 typedef（公开扩展，与 paramN 对称）。
  EXPECT_TRUE((cxx14::is_same<construct2::lparam1, int&>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::lparam2, char&>::value));

  // 经对象调用静态 apply / in_place（C 族 const&）。
  vtest::Recorder *r = copy.apply(3, 'x');
  ASSERT_TRUE(r != 0);
  EXPECT_EQ(2, r->arity);
  EXPECT_EQ(3 + (int)'x' * 10, r->sum);
  delete r;

  vtest::Recorder storage;
  vtest::Recorder *placed = assigned.in_place(&storage, 4, 'y');
  EXPECT_TRUE(placed == &storage);
  EXPECT_EQ(2, placed->arity);
  EXPECT_EQ(4 + (int)'y' * 10, placed->sum);

  // 0 元与 1 元载体同样无状态可拷贝（各自同型拷贝）。
  construct0 c0;
  construct0 c0_copy(c0);
  (void)c0_copy;
  construct1 c1;
  construct1 c1_copy(c1);
  (void)c1_copy;
  vtest::Recorder *r0 = c0.apply();
  ASSERT_TRUE(r0 != 0);
  EXPECT_EQ(0, r0->arity);
  delete r0;
  vtest::Recorder *r1 = c1.apply(9);
  ASSERT_TRUE(r1 != 0);
  EXPECT_EQ(1, r1->arity);
  EXPECT_EQ(9, r1->sum);
  delete r1;
  (void)sizeof(construct_ir);
}

// CONTRACT: variadic:18
// CONTRACT: variadic:20
// 访问收紧回归：左值族 SFINAE 判定器 `_M_lvalue_ok` 为 private 实现细节，
// 但公开的 apply/in_place 左值族仍可从外部正常调用（非 const 左值写穿）。
TEST(VariadicSpecialMembers, ConstructLvalueFamilyPublicInterface)
{
  int value = 1;
  vtest::RefTarget *ref = construct_ref::apply(value);
  ASSERT_TRUE(ref != 0);
  EXPECT_TRUE(ref->pointer == &value);
  EXPECT_EQ(2, value);
  delete ref;

  int in_place_value = 5;
  union Storage
  {
    void *align;
    char bytes[sizeof(vtest::RefTarget)];
  } storage;
  vtest::RefTarget *placed =
      construct_ref::in_place(&storage, in_place_value);
  ASSERT_TRUE(placed != 0);
  EXPECT_TRUE(placed == reinterpret_cast<vtest::RefTarget *>(&storage));
  EXPECT_EQ(6, in_place_value);
  placed->~RefTarget();
}

// CONTRACT: variadic:3
// CONTRACT: variadic:5
// CONTRACT: variadic:7
// CONTRACT: variadic:9
// cv 限定类型表的查询载体（tuple_size / tuple_element / contains / index_of 的
// cv 转发特化）同样保持空/平凡载体属性与正确查询值；因继承基类而不再聚合。
TEST(VariadicSpecialMembers, CvQueryCarriers)
{
  typedef cxx14::tuple_size<const list_ic> size_c;
  typedef cxx14::tuple_size<volatile list_ic> size_v;
  typedef cxx14::tuple_size<const volatile list_ic> size_cv;
  typedef cxx14::contains<const list_ic, char> contains_c;
  typedef cxx14::index_of<const list_ic, char> index_c;

  EXPECT_TRUE((cxx14::is_trivially_copyable<size_c>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<size_v>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<size_cv>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<contains_c>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<index_c>::value));
  EXPECT_TRUE((cxx14::is_empty<size_c>::value));
  EXPECT_TRUE((cxx14::is_empty<index_c>::value));

  EXPECT_EQ(2u, size_c::value);
  EXPECT_EQ(2u, size_v::value);
  EXPECT_EQ(2u, size_cv::value);
  EXPECT_TRUE(contains_c::value);
  EXPECT_EQ(1u, index_c::value);

  // cv 查询载体可拷贝/赋值（空载体）。
  size_c s;
  size_c s2(s);
  s2 = s;
  (void)s2;
}

// CONTRACT: variadic:10
// 静态 const 载体的 ODR-use：index_of::npos 有类外定义（可绑引用/取地址），
// 非空表 tuple_size<typelist>::value 有类外定义；空表全特化仅常量表达式读取
// （ODR-use 边界见 1.1.1 报告 P1 登记）。
TEST(VariadicSpecialMembers, IndexNposOdrUse)
{
  const std::size_t &npos_ref = index_char::npos;
  EXPECT_EQ(2u, npos_ref);
  const std::size_t *npos_addr = &index_char::npos;
  EXPECT_TRUE(npos_addr == &npos_ref);

  // 非空表 tuple_size<typelist>::value 可 ODR-use。
  const std::size_t &size_ref = size_ic::value;
  EXPECT_EQ(2u, size_ref);

  // 空表全特化：常量表达式读取面（数组边界 / 枚举）。
  enum { empty_size = cxx14::tuple_size<cxx14::null_type>::value };
  char bound[empty_size + 1];
  EXPECT_EQ(1u, sizeof(bound));
  // 空表全特化：只读常量表达式（不可 ODR-use，故不用会绑 const& 的 EXPECT_EQ）。
  EXPECT_TRUE(cxx14::tuple_size<cxx14::null_type>::value == 0u);
}
