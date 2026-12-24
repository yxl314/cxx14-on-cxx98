// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// [C++14 类型 / 成员 / 模板属性对拍] variadic · 1.1.10 审查（task-255）：
//   1. 类型表与查询的类型成员面：typelist head/tail、tuple_element type、
//      变换 type、tuple_size/contains/index_of 的 value/npos 常量（含 cv 转发）；
//   2. tuple_size / tuple_element 的 value 与元素类型和 std::tuple_size /
//      std::tuple_element（GCC 6.4 基准语义，宿主 std 作标准强制可观察对拍）
//      逐项一致；cv 转发、重复元素首次命中、npos 哨兵、空表基例；
//   3. 元载体的类型属性：空/平凡/标准布局/字面类型/非多态/非 final、sizeof/
//      alignof = 1；静态常量成员声明类型（const std::size_t / const bool）与
//      常量表达式可用性；npos 恒等于表长；
//   4. construct 0~8 元的成员面：value_type / typelist_type / arity（匿名 enum）
//      / paramN / lparamN 逐元一致，tag/引用/数组/函数/cv/成员指针元素形状；
//   5. 模板层：显式实例化定义（_tu2.cpp）+ extern template 声明跨 TU 共享同一
//      静态常量/成员函数实体；偏特化分派（首元命中/尾递归/cv 继承）；
//   6. B8 成员面边界：tuple_size 为 value-only 常量载体，不派生
//      integral_constant、不提供 value_type/type/operator value_type/operator()；
//      与 std::tuple_size（UnaryTypeTrait / integral_constant）形状差异锁定。
// 参考：third_party/gcc-6.4（唯一基准）；宿主 ::std 仅作标准强制可观察语义补充。
// 覆盖契约 row：variadic 1/2/3/4/5/6/7/8/9/10/11/12/13/14/16/17/18/19/20。
#include "variadic_cxx14_type_member_template_shared.hpp"

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

// 显式实例化声明：禁止本 TU 隐式实例化，定义全部由 _tu2.cpp 提供。
extern template struct cxx14::tuple_size<variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<const variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<volatile variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<const volatile variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<variadic_type_member::tl8>;

extern template struct cxx14::contains<variadic_type_member::tl4, int>;
extern template struct cxx14::contains<variadic_type_member::tl4, long>;
extern template struct cxx14::contains<const variadic_type_member::tl4, char>;

extern template struct cxx14::index_of<variadic_type_member::tl4, double>;
extern template struct cxx14::index_of<variadic_type_member::tl4, long>;
extern template struct cxx14::index_of<const variadic_type_member::tl4, double>;
extern template struct cxx14::index_of<variadic_type_member::dup_tl3, int>;

extern template struct cxx14::variadic::construct<
  variadic_type_member::target4, variadic_type_member::tl4>;

namespace {

using variadic_type_member::construct_apply4_sig;
using variadic_type_member::construct_in_place4_sig;
using variadic_type_member::dup_tl3;
using variadic_type_member::target4;
using variadic_type_member::tl0;
using variadic_type_member::tl1;
using variadic_type_member::tl2;
using variadic_type_member::tl4;
using variadic_type_member::tl8;

typedef std::tuple<int, char, double, short> std_tuple4;
typedef std::tuple<int, char, double, short, long, float, unsigned, bool> std_tuple8;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int, cxx14::null_type> > > tl3;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::null_type> > > > tl4i;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::typelist<int,
                                                                                         cxx14::null_type> > > > > tl5i;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::typelist<int,
                                                                                         cxx14::typelist<int,
                                                                                                         cxx14::null_type> > > > > > tl6i;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::typelist<int,
                                                                                         cxx14::typelist<int,
                                                                                                         cxx14::typelist<int,
                                                                                                                         cxx14::null_type> > > > > > > tl7i;

// 含 cv 元素的类型表：验证 cv 转发叠加幂等/并集。
typedef cxx14::typelist<const int,
                        cxx14::typelist<volatile char,
                                        cxx14::typelist<const volatile double,
                                                        cxx14::null_type> > > cvtl3;

// 0 参/8 参构造目标（成员面与运行期调用）。
struct target0
{
  target0() : value(7) {}
  int value;
};

struct target8
{
  template <typename A1, typename A2, typename A3, typename A4,
            typename A5, typename A6, typename A7, typename A8>
  target8(A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8)
    : sum(static_cast<int>(a1) + static_cast<int>(a2)
          + static_cast<int>(a3) + static_cast<int>(a4)
          + static_cast<int>(a5) + static_cast<int>(a6)
          + static_cast<int>(a7) + static_cast<int>(a8))
  {
  }
  int sum;
};

// B8 成员面探针：检测嵌套 value_type / type / operator() 是否存在。
template <typename T>
struct has_value_type
{
  template <typename U>
  static char test(typename U::value_type*);
  template <typename U>
  static char (&test(...))[2];
  enum
  {
    value = sizeof(test<T>(0)) == 1
  };
};

template <typename T>
struct has_nested_type
{
  template <typename U>
  static char test(typename U::type*);
  template <typename U>
  static char (&test(...))[2];
  enum
  {
    value = sizeof(test<T>(0)) == 1
  };
};

template <typename T>
struct has_call_operator
{
  template <typename U>
  static auto test(int)
    -> decltype(std::declval<U>()(), std::true_type());
  template <typename U>
  static std::false_type test(...);
  static const bool value = decltype(test<T>(0))::value;
};

} // namespace

// ---------------------------------------------------------------------------
// 1. typelist 成员（head/tail）与变换 type / 空表基例 / cv 转发
// ---------------------------------------------------------------------------
// CONTRACT: variadic:1
// CONTRACT: variadic:2
// CONTRACT: variadic:12
// CONTRACT: variadic:13
// CONTRACT: variadic:14
TEST(VariadicCxx14TypeMemberTemplate, TypelistHeadTailAndTransformMemberTypes)
{
  static_assert(std::is_same<tl4::head, int>::value, "typelist::head = 首元");
  static_assert(std::is_same<tl4::tail,
                             cxx14::typelist<char,
                                             cxx14::typelist<double,
                                                             cxx14::typelist<short, cxx14::null_type> > > >::value,
                "typelist::tail = 剩余表");
  static_assert(std::is_same<tl1::head, int>::value, "单元素表 head");
  static_assert(std::is_same<tl1::tail, cxx14::null_type>::value,
                "单元素表 tail = null_type（默认实参）");

  static_assert(std::is_same<cxx14::push_front<tl0, int>::type, tl1>::value,
                "空表 push_front = 单元素表");
  static_assert(std::is_same<cxx14::push_front<tl4, long>::type,
                             cxx14::typelist<long, tl4> >::value,
                "push_front 头插");
  static_assert(std::is_same<cxx14::push_back<tl0, int>::type, tl1>::value,
                "空表 push_back = 单元素表");
  static_assert(std::is_same<cxx14::push_back<tl4, long>::type,
                             cxx14::typelist<int,
                                             cxx14::typelist<char,
                                                             cxx14::typelist<double,
                                                                             cxx14::typelist<short,
                                                                                             cxx14::typelist<long, cxx14::null_type> > > > > >::value,
                "push_back 尾插");
  static_assert(std::is_same<cxx14::concat<tl0, tl0>::type, tl0>::value,
                "空 + 空 = 空");
  static_assert(std::is_same<cxx14::concat<tl0, tl2>::type, tl2>::value,
                "空 + 表 = 表");
  static_assert(std::is_same<cxx14::concat<tl2, tl0>::type, tl2>::value,
                "表 + 空 = 表");
  static_assert(cxx14::tuple_size<cxx14::concat<tl4, tl2>::type>::value == 6,
                "concat 表长相加");

  // cv 转发（公开继承面）与元素 cv 并集/幂等。
  static_assert(std::is_same<cxx14::tuple_element<0, cvtl3>::type,
                             const int>::value,
                "cv 元素原样保留");
  static_assert(std::is_same<cxx14::tuple_element<0, const cvtl3>::type,
                             const int>::value,
                "const 表 + const 元素 = const（幂等）");
  static_assert(std::is_same<cxx14::tuple_element<1, const cvtl3>::type,
                             const volatile char>::value,
                "const 表 + volatile 元素 = const volatile（并集）");
  static_assert(std::is_same<cxx14::tuple_element<2, volatile cvtl3>::type,
                             const volatile double>::value,
                "volatile 表 + const volatile 元素 = const volatile");
  static_assert(std::is_same<cxx14::tuple_element<2, const volatile cvtl3>::type,
                             const volatile double>::value,
                "cv 表 + cv 元素不变");
}

// ---------------------------------------------------------------------------
// 2. tuple_size / tuple_element 与 std::tuple 对拍（值/元素/cv 转发）
// ---------------------------------------------------------------------------
// CONTRACT: variadic:3
// CONTRACT: variadic:4
// CONTRACT: variadic:5
// CONTRACT: variadic:6
// CONTRACT: variadic:7
// CONTRACT: variadic:8
// CONTRACT: variadic:9
// CONTRACT: variadic:10
// CONTRACT: variadic:11
TEST(VariadicCxx14TypeMemberTemplate, TupleQueriesMatchStdTupleAnalogs)
{
  // 表长：空表/1/2/4/8 元与 std::tuple 对应长度一致。
  static_assert(cxx14::tuple_size<tl0>::value == std::tuple_size<std::tuple<> >::value,
                "空表长度 = 0");
  static_assert(cxx14::tuple_size<tl1>::value == std::tuple_size<std::tuple<int> >::value,
                "1 元表长度");
  static_assert(cxx14::tuple_size<tl2>::value == std::tuple_size<std::tuple<int, char> >::value,
                "2 元表长度");
  static_assert(cxx14::tuple_size<tl4>::value == std::tuple_size<std_tuple4>::value,
                "4 元表长度与 std 一致");
  static_assert(cxx14::tuple_size<tl8>::value == std::tuple_size<std_tuple8>::value,
                "8 元表长度与 std 一致");
  static_assert(cxx14::tuple_size<tl4>::value == 4, "4 元表长度 = 4");
  static_assert(cxx14::tuple_size<tl8>::value == 8, "8 元表长度 = 8");

  // cv 转发：const/volatile/const volatile 表长度不变。
  static_assert(cxx14::tuple_size<const tl4>::value == std::tuple_size<const std_tuple4>::value,
                "const 表长与 std 一致");
  static_assert(cxx14::tuple_size<volatile tl4>::value == 4, "volatile 表长");
  static_assert(cxx14::tuple_size<const volatile tl4>::value == 4, "cv 表长");
  static_assert(cxx14::tuple_size<const tl0>::value == 0, "const 空表长");
  static_assert(cxx14::tuple_size<volatile tl0>::value == 0, "volatile 空表长");

  // tuple_element：非 cv 表逐元素与 std::tuple_element 类型一致。
  static_assert(std::is_same<cxx14::tuple_element<0, tl4>::type,
                             std::tuple_element<0, std_tuple4>::type>::value,
                "元素 0 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<1, tl4>::type,
                             std::tuple_element<1, std_tuple4>::type>::value,
                "元素 1 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<2, tl4>::type,
                             std::tuple_element<2, std_tuple4>::type>::value,
                "元素 2 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<3, tl4>::type,
                             std::tuple_element<3, std_tuple4>::type>::value,
                "元素 3 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<0, tl8>::type,
                             std::tuple_element<0, std_tuple8>::type>::value,
                "8 元表元素 0 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<7, tl8>::type,
                             std::tuple_element<7, std_tuple8>::type>::value,
                "8 元表尾元素与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<0, tl1>::type, int>::value,
                "1 元表元素 0");

  // cv 表元素类型与 std 的 cv tuple_element 逐项一致。
  static_assert(std::is_same<cxx14::tuple_element<0, const tl4>::type,
                             std::tuple_element<0, const std_tuple4>::type>::value,
                "const 表元素 0 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<1, const tl4>::type,
                             std::tuple_element<1, const std_tuple4>::type>::value,
                "const 表元素 1 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<2, volatile tl4>::type,
                             std::tuple_element<2, volatile std_tuple4>::type>::value,
                "volatile 表元素 2 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<3, const volatile tl4>::type,
                             std::tuple_element<3, const volatile std_tuple4>::type>::value,
                "cv 表元素 3 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<1, const volatile tl4>::type,
                             const volatile char>::value,
                "cv 表元素 cv 并集");

  // 含 cv 元素的表：与 std::tuple<const int, volatile char, const volatile double>。
  typedef std::tuple<const int, volatile char, const volatile double> std_cvtl;
  static_assert(std::is_same<cxx14::tuple_element<0, cvtl3>::type,
                             std::tuple_element<0, std_cvtl>::type>::value,
                "cv 元素 0 与 std 一致");
  static_assert(std::is_same<cxx14::tuple_element<1, const cvtl3>::type,
                             std::tuple_element<1, const std_cvtl>::type>::value,
                "cv 表 + cv 元素 1 与 std 一致");

  // contains / index_of：与 std 语义可对照部分（表长哨兵、首次出现）。
  static_assert(cxx14::contains<tl4, int>::value, "contains 首元");
  static_assert(cxx14::contains<tl4, short>::value, "contains 尾元");
  static_assert(!cxx14::contains<tl4, long>::value, "contains 未命中");
  static_assert(cxx14::contains<const tl4, char>::value, "cv 表 contains 转发");
  static_assert(!cxx14::contains<volatile tl4, long>::value, "volatile 表 contains");
  static_assert(!cxx14::contains<tl0, int>::value, "空表 contains 恒假");

  static_assert(cxx14::index_of<tl4, int>::value == 0, "首元命中 = 0");
  static_assert(cxx14::index_of<tl4, double>::value == 2, "中间命中");
  static_assert(cxx14::index_of<tl4, short>::value == 3, "尾元命中");
  static_assert(cxx14::index_of<tl4, long>::value == 4, "未命中 value = 表长");
  static_assert(cxx14::index_of<tl4, long>::npos == 4, "npos = 表长");
  static_assert(cxx14::index_of<tl4, double>::npos == 4, "命中时 npos 仍为表长");
  static_assert(cxx14::index_of<tl0, int>::value == 0, "空表 index_of value = 0");
  static_assert(cxx14::index_of<tl0, int>::npos == 0, "空表 npos = 0");
  static_assert(cxx14::index_of<const tl4, double>::value == 2, "cv 表 index_of 转发");
  static_assert(cxx14::index_of<volatile tl4, long>::npos == 4, "cv 表 npos");

  // 重复元素：取首次出现（头匹配偏特化优先于尾递归）。
  static_assert(cxx14::index_of<dup_tl3, int>::value == 0, "重复 int 首次命中 0");
  static_assert(cxx14::index_of<dup_tl3, char>::value == 2, "char 命中 2");
  static_assert(cxx14::index_of<dup_tl3, int>::npos == 3, "dup_tl3 npos = 3");
  static_assert(cxx14::contains<dup_tl3, int>::value, "dup_tl3 contains int");
  static_assert(cxx14::index_of<dup_tl3, double>::value == 3, "dup_tl3 未命中 = 表长");

  // 运行期读取（一元 + 避免对全特化 tuple_size<null_type>::value 的 ODR-use，B4）。
  EXPECT_EQ(4u, +cxx14::tuple_size<tl4>::value);
  EXPECT_EQ(8u, +cxx14::tuple_size<tl8>::value);
  EXPECT_EQ(0u, +cxx14::tuple_size<cxx14::null_type>::value);
  EXPECT_EQ(4u, +cxx14::tuple_size<const tl4>::value);
  EXPECT_TRUE((cxx14::contains<tl4, char>::value));
  EXPECT_FALSE((cxx14::contains<tl4, long>::value));
  EXPECT_EQ(2u, (cxx14::index_of<tl4, double>::value));
  EXPECT_EQ(4u, (cxx14::index_of<tl4, long>::npos));
  EXPECT_EQ(0u, (cxx14::index_of<dup_tl3, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<2, tl4>::type, double>::value));
}

// ---------------------------------------------------------------------------
// 3. 载体类型属性与静态常量成员声明类型/常量表达式
// ---------------------------------------------------------------------------
// CONTRACT: variadic:3
// CONTRACT: variadic:4
// CONTRACT: variadic:7
// CONTRACT: variadic:8
// CONTRACT: variadic:9
// CONTRACT: variadic:10
// CONTRACT: variadic:11
TEST(VariadicCxx14TypeMemberTemplate, CarrierTraitsAndStaticConstantTypes)
{
  // 元载体为空类型：sizeof/alignof = 1，空、平凡、标准布局、字面类型、非多态、
  // 非 final（1.1.7/1.1.8 结论不回退）。
  static_assert(sizeof(tl4) == 1 && alignof(tl4) == 1, "typelist 大小/对齐 1");
  static_assert(sizeof(cxx14::tuple_size<tl4>) == 1, "tuple_size 大小 1");
  static_assert(alignof(cxx14::tuple_size<tl4>) == 1, "tuple_size 对齐 1");
  static_assert(sizeof(cxx14::tuple_size<const tl4>) == 1,
                "cv tuple_size 大小 1");
  static_assert(sizeof(cxx14::tuple_element<0, tl4>) == 1, "tuple_element 大小 1");
  static_assert(sizeof(cxx14::contains<tl4, int>) == 1, "contains 大小 1");
  static_assert(sizeof(cxx14::index_of<tl4, double>) == 1, "index_of 大小 1");
  static_assert(sizeof(cxx14::push_back<tl4, long>) == 1, "变换大小 1");
  static_assert(sizeof(cxx14::variadic::construct<target4, tl4>) == 1,
                "construct 大小 1");

  static_assert(std::is_empty<cxx14::tuple_size<tl4> >::value, "tuple_size 空");
  static_assert(std::is_empty<cxx14::tuple_size<const tl4> >::value,
                "cv tuple_size 空");
  static_assert(std::is_trivial<cxx14::tuple_size<tl4> >::value, "tuple_size 平凡");
  static_assert(std::is_trivially_copyable<cxx14::tuple_size<tl4> >::value,
                "tuple_size 可平凡复制");
  static_assert(std::is_standard_layout<cxx14::tuple_size<tl4> >::value,
                "tuple_size 标准布局");
  static_assert(std::is_standard_layout<cxx14::tuple_size<const tl4> >::value,
                "cv tuple_size 标准布局（单公开空基）");
  static_assert(std::is_literal_type<cxx14::tuple_size<tl4> >::value,
                "tuple_size 字面类型");
  static_assert(std::is_literal_type<cxx14::tuple_size<const tl4> >::value,
                "cv tuple_size 字面类型");
  static_assert(!std::is_polymorphic<cxx14::tuple_size<tl4> >::value,
                "tuple_size 非多态");
  static_assert(!std::is_final<cxx14::tuple_size<tl4> >::value, "非 final");
  static_assert(!std::is_final<cxx14::tuple_size<const tl4> >::value, "cv 非 final");
  static_assert(std::is_empty<cxx14::contains<tl4, int> >::value, "contains 空");
  static_assert(std::is_empty<cxx14::index_of<tl4, double> >::value, "index_of 空");
  static_assert(std::is_empty<cxx14::tuple_element<0, tl4> >::value,
                "tuple_element 空");
  static_assert(std::is_empty<cxx14::variadic::construct<target4, tl4> >::value,
                "construct 空");
  static_assert(std::is_trivially_copyable<cxx14::typelist<int> >::value,
                "typelist 可平凡复制");
  static_assert(!std::is_polymorphic<cxx14::typelist<int> >::value,
                "typelist 非多态");
  static_assert(!std::is_final<cxx14::typelist<int> >::value, "typelist 非 final");

  // 静态常量声明类型：value 为 const std::size_t，contains::value 为 const bool，
  // index_of::npos 为 const std::size_t（与 std/GCC 6.4 常量成员同形，1.1.6 语义）。
  static_assert(std::is_same<decltype(cxx14::tuple_size<tl4>::value),
                             const std::size_t>::value,
                "tuple_size::value 类型 const std::size_t");
  static_assert(std::is_same<decltype(cxx14::tuple_size<const tl4>::value),
                             const std::size_t>::value,
                "cv tuple_size::value 继承后仍为 const std::size_t");
  static_assert(std::is_same<decltype(cxx14::contains<tl4, int>::value),
                             const bool>::value,
                "contains::value 类型 const bool");
  static_assert(std::is_same<decltype(cxx14::index_of<tl4, double>::value),
                             const std::size_t>::value,
                "index_of::value 类型 const std::size_t");
  static_assert(std::is_same<decltype(cxx14::index_of<tl4, double>::npos),
                             const std::size_t>::value,
                "index_of::npos 类型 const std::size_t");

  // 常量表达式可用性（含 npos 与 enum arity）。
  static_assert(cxx14::tuple_size<tl8>::value == 8, "常量表达式");
  static_assert((cxx14::index_of<tl4, short>::npos + 1u) == 5u, "npos 常量表达式");
  static_assert(cxx14::variadic::construct<target4, tl4>::arity == 4,
                "arity 常量表达式");
  static_assert(cxx14::variadic::construct<target0, tl0>::arity == 0,
                "arity 0 常量表达式");
  static_assert(std::is_enum<decltype(cxx14::variadic::construct<target4, tl4>::arity)>::value,
                "arity 为匿名 enum（非 static const）");
  static_assert(sizeof(cxx14::variadic::construct<target4, tl4>::arity) == 4,
                "arity 枚举底层大小 4 字节");
  static_assert(static_cast<int>(cxx14::variadic::construct<target4, tl4>::arity) == 4,
                "arity 可转 int");
  EXPECT_EQ(4, static_cast<int>(cxx14::variadic::construct<target4, tl4>::arity));
  EXPECT_EQ(0, static_cast<int>(cxx14::variadic::construct<target0, tl0>::arity));
}

// ---------------------------------------------------------------------------
// 4. construct 0~8 元成员面：value_type / typelist_type / arity / paramN / lparamN
// ---------------------------------------------------------------------------
// CONTRACT: variadic:16
// CONTRACT: variadic:17
// CONTRACT: variadic:18
// CONTRACT: variadic:19
// CONTRACT: variadic:20
TEST(VariadicCxx14TypeMemberTemplate, ConstructMemberTypedefsAndArities)
{
  // 0~8 元：value_type / typelist_type / arity 一致；paramN=const A&、lparamN=A&。
  typedef cxx14::variadic::construct<target0, tl0> c0;
  static_assert(std::is_same<c0::value_type, target0>::value, "0 元 value_type");
  static_assert(std::is_same<c0::typelist_type, cxx14::null_type>::value,
                "0 元 typelist_type = null_type");
  static_assert(c0::arity == 0, "0 元 arity");

  typedef cxx14::variadic::construct<int, tl1> c1;
  typedef cxx14::variadic::construct<int, tl2> c2;
  typedef cxx14::variadic::construct<int, tl3> c3;
  typedef cxx14::variadic::construct<int, tl4i> c4;
  typedef cxx14::variadic::construct<int, tl5i> c5;
  typedef cxx14::variadic::construct<int, tl6i> c6;
  typedef cxx14::variadic::construct<int, tl7i> c7;
  typedef cxx14::variadic::construct<int, tl8> c8;

  static_assert(std::is_same<c1::value_type, int>::value, "1 元 value_type");
  static_assert(std::is_same<c1::typelist_type, tl1>::value, "1 元 typelist_type");
  static_assert(std::is_same<c2::typelist_type, tl2>::value, "2 元 typelist_type");
  static_assert(std::is_same<c3::typelist_type, tl3>::value, "3 元 typelist_type");
  static_assert(std::is_same<c4::typelist_type, tl4i>::value, "4 元 typelist_type");
  static_assert(std::is_same<c5::typelist_type, tl5i>::value, "5 元 typelist_type");
  static_assert(std::is_same<c6::typelist_type, tl6i>::value, "6 元 typelist_type");
  static_assert(std::is_same<c7::typelist_type, tl7i>::value, "7 元 typelist_type");
  static_assert(std::is_same<c8::typelist_type, tl8>::value, "8 元 typelist_type");
  static_assert(c1::arity == 1 && c2::arity == 2 && c3::arity == 3 && c4::arity == 4,
                "arity 1~4");
  static_assert(c5::arity == 5 && c6::arity == 6 && c7::arity == 7 && c8::arity == 8,
                "arity 5~8");
  static_assert(std::is_same<c8::value_type, int>::value, "8 元 value_type");

  static_assert(std::is_same<c1::param1, const int&>::value, "1 元 param1");
  static_assert(std::is_same<c1::lparam1, int&>::value, "1 元 lparam1");
  static_assert(std::is_same<c2::param2, const char&>::value, "2 元 param2");
  static_assert(std::is_same<c2::lparam2, char&>::value, "2 元 lparam2");
  static_assert(std::is_same<c3::param3, const int&>::value, "3 元 param3");
  static_assert(std::is_same<c3::lparam3, int&>::value, "3 元 lparam3");
  static_assert(std::is_same<c4::param4, const int&>::value, "4 元 param4");
  static_assert(std::is_same<c4::lparam4, int&>::value, "4 元 lparam4");
  static_assert(std::is_same<c5::param5, const int&>::value, "5 元 param5");
  static_assert(std::is_same<c5::lparam5, int&>::value, "5 元 lparam5");
  static_assert(std::is_same<c6::param6, const int&>::value, "6 元 param6");
  static_assert(std::is_same<c6::lparam6, int&>::value, "6 元 lparam6");
  static_assert(std::is_same<c7::param7, const int&>::value, "7 元 param7");
  static_assert(std::is_same<c7::lparam7, int&>::value, "7 元 lparam7");
  static_assert(std::is_same<c8::param8, const bool&>::value, "8 元 param8");
  static_assert(std::is_same<c8::lparam8, bool&>::value, "8 元 lparam8");

  // 元素种类 → paramN/lparamN 形状（tag/引用/数组/函数类型）。
  typedef cxx14::typelist<cxx14::tag<int>,
                          cxx14::typelist<int&,
                                          cxx14::typelist<int[3],
                                                          cxx14::typelist<int(double),
                                                                          cxx14::null_type> > > > kinds4;
  typedef cxx14::variadic::construct<target4, kinds4> ck;
  static_assert(std::is_same<ck::param1, const cxx14::tag<int>&>::value,
                "tag 元素 param = const tag<X>&");
  static_assert(std::is_same<ck::lparam1, cxx14::tag<int>&>::value,
                "tag 元素 lparam = tag<X>&");
  static_assert(std::is_same<ck::param2, int&>::value, "引用元素 param = A&");
  static_assert(std::is_same<ck::lparam2, int&>::value, "引用元素 lparam = A&");
  static_assert(std::is_same<ck::param3, const int (&)[3]>::value,
                "数组元素 param = const A(&)[N]");
  static_assert(std::is_same<ck::lparam3, int (&)[3]>::value,
                "数组元素 lparam = A(&)[N]");
  static_assert(std::is_same<ck::param4, int (&)(double)>::value,
                "函数元素 param = R(&)(A...)");
  static_assert(std::is_same<ck::lparam4, int (&)(double)>::value,
                "函数元素 lparam = R(&)(A...)");

  // cv 元素：param 保留 const/volatile 并集；lparam 保留 cv 并集（cxx14 约定）。
  typedef cxx14::typelist<volatile int,
                          cxx14::typelist<const int,
                                          cxx14::typelist<const volatile int,
                                                          cxx14::null_type> > > cv3;
  typedef cxx14::variadic::construct<target4, cv3> ccv;
  static_assert(std::is_same<ccv::param1, const volatile int&>::value,
                "volatile 元素 param = const volatile int&");
  static_assert(std::is_same<ccv::param2, const int&>::value,
                "const 元素 param = const int&");
  static_assert(std::is_same<ccv::param3, const volatile int&>::value,
                "cv 元素 param = const volatile int&");
  static_assert(std::is_same<ccv::lparam1, volatile int&>::value,
                "volatile 元素 lparam = volatile int&");
  static_assert(std::is_same<ccv::lparam2, const int&>::value,
                "const 元素 lparam = const int&");
  static_assert(std::is_same<ccv::lparam3, const volatile int&>::value,
                "cv 元素 lparam = const volatile int&");

  // 运行期：0 元 apply/in_place；8 元 apply/in_place（左值族/const& 族）。
  target0* p0 = cxx14::variadic::construct<target0, tl0>::apply();
  EXPECT_EQ(7, p0->value);
  delete p0;
  {
    void* storage = ::operator new(sizeof(target0));
    target0* q0 = cxx14::variadic::construct<target0, tl0>::in_place(storage);
    EXPECT_EQ(storage, static_cast<void*>(q0));
    EXPECT_EQ(7, q0->value);
    q0->~target0();
    ::operator delete(storage);
  }
  // tl8 元素依次为 int/char/double/short/long/float/unsigned/bool；实参取
  // 同型，避免 MSVC /W4 把 int→char/short/float/double 判 C4244（/WX）。
  int a1 = 1;
  char a2 = 2;
  double a3 = 3.0;
  short a4 = 4;
  long a5 = 5;
  float a6 = 6.0f;
  unsigned a7 = 7;
  bool a8 = true;
  target8* p8 = cxx14::variadic::construct<target8, tl8>::apply(
    a1, a2, a3, a4, a5, a6, a7, a8);
  EXPECT_EQ(29, p8->sum); // 1+2+3+4+5+6+7+bool(8→1)
  delete p8;
  {
    void* storage = ::operator new(sizeof(target8));
    target8* q8 = cxx14::variadic::construct<target8, tl8>::in_place(
      storage, a1, a2, a3, a4, a5, a6, a7, a8);
    EXPECT_EQ(storage, static_cast<void*>(q8));
    EXPECT_EQ(29, q8->sum);
    q8->~target8();
    ::operator delete(storage);
  }
}

// ---------------------------------------------------------------------------
// 5. 模板层：extern template + 显式实例化定义跨 TU 同一实体
// ---------------------------------------------------------------------------
// CONTRACT: variadic:3
// CONTRACT: variadic:4
// CONTRACT: variadic:7
// CONTRACT: variadic:8
// CONTRACT: variadic:9
// CONTRACT: variadic:10
// CONTRACT: variadic:16
// CONTRACT: variadic:17
// CONTRACT: variadic:18
// CONTRACT: variadic:19
TEST(VariadicCxx14TypeMemberTemplate, ExplicitInstantiationSharesEntityAcrossTus)
{
  // 静态常量：本 TU（extern template 抑制隐式实例化）取址必须等于 _tu2 显式
  // 实例化定义的实体地址（跨 TU 唯一）。
  EXPECT_EQ(variadic_type_member::tuple_size_tl4_address_tu2(),
            (&cxx14::tuple_size<tl4>::value));
  EXPECT_EQ(variadic_type_member::tuple_size_const_tl4_address_tu2(),
            (&cxx14::tuple_size<const tl4>::value));
  EXPECT_EQ(variadic_type_member::tuple_size_volatile_tl4_address_tu2(),
            (&cxx14::tuple_size<volatile tl4>::value));
  EXPECT_EQ(variadic_type_member::tuple_size_cv_tl4_address_tu2(),
            (&cxx14::tuple_size<const volatile tl4>::value));
  EXPECT_EQ(variadic_type_member::tuple_size_tl8_address_tu2(),
            (&cxx14::tuple_size<tl8>::value));

  EXPECT_EQ(variadic_type_member::contains_int_tl4_address_tu2(),
            (&cxx14::contains<tl4, int>::value));
  EXPECT_EQ(variadic_type_member::contains_absent_tl4_address_tu2(),
            (&cxx14::contains<tl4, long>::value));
  EXPECT_EQ(variadic_type_member::contains_char_cv_tl4_address_tu2(),
            (&cxx14::contains<const tl4, char>::value));

  EXPECT_EQ(variadic_type_member::index_double_value_tl4_address_tu2(),
            (&cxx14::index_of<tl4, double>::value));
  EXPECT_EQ(variadic_type_member::index_double_npos_tl4_address_tu2(),
            (&cxx14::index_of<tl4, double>::npos));
  EXPECT_EQ(variadic_type_member::index_absent_npos_tl4_address_tu2(),
            (&cxx14::index_of<tl4, long>::npos));
  EXPECT_EQ(variadic_type_member::index_cv_double_value_tl4_address_tu2(),
            (&cxx14::index_of<const tl4, double>::value));
  EXPECT_EQ(variadic_type_member::index_int_dup_tl3_value_address_tu2(),
            (&cxx14::index_of<dup_tl3, int>::value));
  EXPECT_EQ(variadic_type_member::index_int_dup_tl3_npos_address_tu2(),
            (&cxx14::index_of<dup_tl3, int>::npos));

  // construct<target4, tl4> 的非模板成员函数（apply/in_place）跨 TU 同一实体。
  construct_apply4_sig apply4 =
    &cxx14::variadic::construct<target4, tl4>::apply;
  construct_in_place4_sig in_place4 =
    &cxx14::variadic::construct<target4, tl4>::in_place;
  EXPECT_EQ(variadic_type_member::construct_apply4_address_tu2(), apply4);
  EXPECT_EQ(variadic_type_member::construct_in_place4_address_tu2(), in_place4);

  target4* p = apply4(5, 'x', 2.5, 9);
  ASSERT_TRUE(p != 0);
  EXPECT_EQ(5, p->a_);
  EXPECT_EQ('x', p->b_);
  EXPECT_DOUBLE_EQ(2.5, p->c_);
  EXPECT_EQ(9, p->d_);
  delete p;
  {
    void* storage = ::operator new(sizeof(target4));
    target4* q = in_place4(storage, -1, 'y', 0.5, 3);
    EXPECT_EQ(storage, static_cast<void*>(q));
    EXPECT_EQ(-1, q->a_);
    EXPECT_EQ('y', q->b_);
    EXPECT_DOUBLE_EQ(0.5, q->c_);
    EXPECT_EQ(3, q->d_);
    q->~target4();
    ::operator delete(storage);
  }
}

// ---------------------------------------------------------------------------
// 6. B8 边界：tuple_size 成员面为 value-only 常量（与 std 形状差异）
// ---------------------------------------------------------------------------
// CONTRACT: variadic:3
// CONTRACT: variadic:4
// CONTRACT: variadic:7
// CONTRACT: variadic:8
// CONTRACT: variadic:9
// CONTRACT: variadic:10
// CONTRACT: variadic:11
TEST(VariadicCxx14TypeMemberTemplate, TupleSizeMemberSurfaceIsValueOnlyBoundary)
{
  // 当前成员面仅 value（及其 cv 继承），无嵌套 value_type / type、无
  // operator value_type() / operator()()、不派生 integral_constant；
  // 与 GCC 6.4 std::tuple_size（UnaryTypeTrait，BaseCharacteristic =
  // integral_constant<size_t, N>）形状不同（B8，仅承诺 value 语义）。
  static_assert(!has_value_type<cxx14::tuple_size<tl4> >::value,
                "cxx14::tuple_size 无 value_type（B8）");
  static_assert(!has_nested_type<cxx14::tuple_size<tl4> >::value,
                "cxx14::tuple_size 无 type（B8）");
  static_assert(!has_call_operator<cxx14::tuple_size<tl4> >::value,
                "cxx14::tuple_size 无 operator()（B8）");
  static_assert(!std::is_convertible<cxx14::tuple_size<tl4>,
                                     std::size_t>::value,
                "cxx14::tuple_size 无到 size_t 的转换（B8）");
  static_assert(!std::is_base_of<cxx14::integral_constant<std::size_t, 4>,
                                 cxx14::tuple_size<tl4> >::value,
                "cxx14::tuple_size 不派生 integral_constant（B8）");
  static_assert(!std::is_base_of<cxx14::integral_constant<std::size_t, 4>,
                                 cxx14::tuple_size<const tl4> >::value,
                "cv tuple_size 也不派生 integral_constant（B8）");

  // 同一探针在 std::tuple_size<std::tuple<...>> 上为真（GCC 6.4 基准与宿主
  // std 一致），证明探针本身有效、差异属 cxx14 自定载体边界。
  static_assert(has_value_type<std::tuple_size<std_tuple4> >::value,
                "std::tuple_size 有 value_type");
  static_assert(has_nested_type<std::tuple_size<std_tuple4> >::value,
                "std::tuple_size 有 type");
  static_assert(has_call_operator<std::tuple_size<std_tuple4> >::value,
                "std::tuple_size 可调用（C++14 integral_constant）");
  static_assert(std::is_base_of<std::integral_constant<std::size_t, 4>,
                                std::tuple_size<std_tuple4> >::value,
                "std::tuple_size 派生 integral_constant");

  // cv 转发 / contains / index_of 同样为 value-only；条件成员由 SFINAE 保持
  // 不出现（行为锁定，不影响 value 读取）。
  static_assert(!has_value_type<cxx14::tuple_size<const tl4> >::value,
                "cv tuple_size 无 value_type");
  static_assert(!has_value_type<cxx14::contains<tl4, int> >::value,
                "contains 无 value_type");
  static_assert(!has_nested_type<cxx14::index_of<tl4, double> >::value,
                "index_of 无 type");
  static_assert(!std::is_convertible<cxx14::contains<tl4, int>, bool>::value,
                "contains 无到 bool 的隐式转换");

  // 成员面仍可空初始化/默认构造（非聚合性变化见报告探针 __is_aggregate：
  // 非 cv 载体 = 1，cv 转发类因公开继承 = 0，属 C++14 继承规则与同源 B8）。
  cxx14::tuple_size<tl4> agg = {};
  EXPECT_EQ(4u, +agg.value);
  cxx14::tuple_size<const tl4> cv_obj = cxx14::tuple_size<const tl4>();
  EXPECT_EQ(4u, +cv_obj.value);
  static_assert(std::is_default_constructible<cxx14::tuple_size<tl4> >::value,
                "tuple_size 可默认构造");
  static_assert(std::is_trivially_default_constructible<
                  cxx14::tuple_size<tl4> >::value,
                "tuple_size 平凡默认构造");
  static_assert(std::is_default_constructible<
                  cxx14::tuple_size<const tl4> >::value,
                "cv tuple_size 可默认构造");
}
