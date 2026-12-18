// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 模块 const / volatile / mutable 属性 1.1.1 回归测试：
//   * const/volatile/const volatile 限定类型表的查询载体（tuple_size /
//     tuple_element / contains / index_of）；
//   * cv 元素（const/volatile/const volatile/引用/数组/函数/成员指针）的
//     construct 转发形参；
//   * const 实参、volatile 实参、const 引用元素的构造调用；
//   * static const 载体作常量表达式使用（不触发 ODR-use 的合法读取面）。
//
// 契约行：docs/test-contract/variadic.md #3 / #4 / #5 / #6 / #7 / #8 / #9 /
// #11 / #16 / #17 / #19 / #20 / #21 / #22 / #23 / #24 / #25 / #26。
// 只包含模块聚合头 <cxx14/variadic/variadic.hpp>（测试辅助头除外）。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_targets.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

// 只读目标：构造函数要求 const int&（证明值/const 元素的 const 绑定）。
struct ReadOnlyTarget
{
  explicit ReadOnlyTarget(const int &v) : value(v) {}
  int value;
};

// const 引用元素目标：只读绑定，写穿不可用。
struct ConstRefTarget
{
  explicit ConstRefTarget(const int &v) : pointer(&v) {}
  const int *pointer;
};

// const 限定表的类型别名（用公开 typelist 拼装）。
typedef cxx14::typelist<int, cxx14::typelist<double> > plain_table;
typedef cxx14::typelist<const int, cxx14::typelist<volatile double> > cv_elems;
typedef cxx14::typelist<int &, cxx14::typelist<const int &> > ref_elems;
typedef cxx14::typelist<int(int), cxx14::typelist<int[3]> > fn_arr_elems;
typedef cxx14::typelist<int vtest::MemberHolder::*> member_ptr_elems;

template <typename TL>
struct const_tables
{
  typedef const TL c;
  typedef volatile TL v;
  typedef const volatile TL cv;
};

} // namespace

// CONTRACT: variadic:3
// CONTRACT: variadic:4
// cv 限定类型表的 tuple_size 转发：长度与无限定表一致，三种 cv 组合都可读。
TEST(VariadicConstVolatile, CvTableTupleSize)
{
  typedef const_tables<plain_table>::c ctl;
  typedef const_tables<plain_table>::v vtl;
  typedef const_tables<plain_table>::cv cvtl;
  typedef cvtl cv_tl;

  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<ctl>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<vtl>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<cv_tl>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<plain_table>::value));

  // 深表 + cv 组合：cv 不改变长度（64 元）。
  typedef cxx14::typelist<int, cxx14::typelist<char> > deep_seed;
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<const deep_seed>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<volatile deep_seed>::value));
}

// CONTRACT: variadic:5
// CONTRACT: variadic:6
// cv 限定类型表的 tuple_element：元素加相同顶层 cv；引用/函数元素经 typedef
// 引入 cv 时按 C++98 规则忽略（保持原引用/函数类型）；数组元素加顶层 cv。
TEST(VariadicConstVolatile, CvTableTupleElement)
{
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const plain_table>::type,
               const int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, volatile plain_table>::type,
               volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const volatile plain_table>::type,
               const volatile double>::value));

  // 元素已带 cv 时幂等/合并（const(volatile double) = const volatile double）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const cv_elems>::type,
               const int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const cv_elems>::type,
               const volatile double>::value));
  // volatile 表 + 已 volatile 元素：加 volatile 幂等（不额外加 const）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, volatile cv_elems>::type,
               volatile double>::value));

  // 引用元素：顶层 cv 不存在，保持引用类型（cv 经 typedef 引入时被忽略）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const ref_elems>::type,
               int &>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const ref_elems>::type,
               const int &>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, volatile ref_elems>::type,
               int &>::value));

  // 函数元素：C++98 不能给函数类型加 cv（契约 §6 限制）→ 类型不变。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const fn_arr_elems>::type,
               int(int)>::value));

  // 数组元素：加顶层 cv（const int[3]）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const fn_arr_elems>::type,
               const int[3]>::value));

  // 成员指针元素：顶层 cv 加在成员指针自身上。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const member_ptr_elems>::type,
               int vtest::MemberHolder::* const>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const volatile member_ptr_elems>::type,
               int vtest::MemberHolder::* const volatile>::value));
}

// CONTRACT: variadic:7
// CONTRACT: variadic:8
// CONTRACT: variadic:9
// CONTRACT: variadic:11
// cv 限定类型表的 contains / index_of 转发：表级 cv 不改变恒等匹配结果。
TEST(VariadicConstVolatile, CvTableContainsIndexOf)
{
  typedef const_tables<cv_elems>::c ctl;
  typedef const_tables<cv_elems>::v vtl;
  typedef const_tables<cv_elems>::cv cv_tl;

  EXPECT_TRUE((cxx14::contains<ctl, const int>::value));
  EXPECT_TRUE((cxx14::contains<vtl, volatile double>::value));
  EXPECT_TRUE((cxx14::contains<cv_tl, const int>::value));
  // 表级 cv 不会让元素变成 const（恒等匹配，不忽略 cv）。
  EXPECT_TRUE((!cxx14::contains<ctl, int>::value));

  EXPECT_EQ(1u, vtest::meta_value(cxx14::index_of<ctl, volatile double>::value));
  EXPECT_EQ(0u, vtest::meta_value(cxx14::index_of<vtl, const int>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::index_of<cv_tl, int>::value)); // 未命中 = 表长
  EXPECT_EQ(2u, vtest::meta_value(cxx14::index_of<ctl, int>::npos));
}

// CONTRACT: variadic:20
// CONTRACT: variadic:21
// CONTRACT: variadic:22
// cv 元素 / 引用元素的构造转发形参矩阵（paramN 类型）。
TEST(VariadicConstVolatile, CvElementForwardParams)
{
  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<const int> > c_const_elem;
  EXPECT_TRUE((cxx14::is_same<c_const_elem::param1, const int &>::value));

  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<volatile int> > c_vol_elem;
  EXPECT_TRUE((cxx14::is_same<c_vol_elem::param1,
                              const volatile int &>::value));

  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<const volatile int> > c_cv_elem;
  EXPECT_TRUE((cxx14::is_same<c_cv_elem::param1,
                              const volatile int &>::value));

  typedef cxx14::variadic::construct<
      vtest::RefTarget, cxx14::typelist<int &> > c_ref;
  EXPECT_TRUE((cxx14::is_same<c_ref::param1, int &>::value));

  typedef cxx14::variadic::construct<
      ConstRefTarget, cxx14::typelist<const int &> > c_cref;
  EXPECT_TRUE((cxx14::is_same<c_cref::param1, const int &>::value));

  // 数组元素：const A(&)[N]。
  typedef cxx14::variadic::construct<
      vtest::ArrayTarget, cxx14::typelist<int[4]> > c_arr;
  EXPECT_TRUE((cxx14::is_same<c_arr::param1, const int (&)[4]>::value));

  // 函数元素：R(&)(A...)，函数类型不加 cv。
  typedef cxx14::variadic::construct<
      vtest::FnCall, cxx14::typelist<int(int)> > c_fn;
  EXPECT_TRUE((cxx14::is_same<c_fn::param1, int (&)(int)>::value));

  // 成员指针元素：const 引用到 const 成员指针。
  typedef cxx14::variadic::construct<
      vtest::MemberPointerTarget,
      cxx14::typelist<int vtest::MemberHolder::*> > c_mem;
  EXPECT_TRUE((cxx14::is_same<
               c_mem::param1,
               int vtest::MemberHolder::* const &>::value));

  // cv 表本身不是 construct 的输入（契约 §6：construct 要求无限定表）；
  // 这里只锁定“有限定表 + cv 元素”的 paramN 结果不丢 cv。
  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<const volatile int> > c_cv2;
  EXPECT_TRUE((cxx14::is_same<c_cv2::param1,
                              const volatile int &>::value));
}

// CONTRACT: variadic:17
// CONTRACT: variadic:19
// const 实参按 const A& 转发：const 左值可构造，目标按值形参恰好一次拷贝。
TEST(VariadicConstVolatile, ConstArgumentsConstruct)
{
  const int const_value = 7;
  typedef cxx14::typelist<const int> const_int_list;

  ReadOnlyTarget *p =
      cxx14::variadic::construct<ReadOnlyTarget, const_int_list>::apply(
          const_value);
  EXPECT_EQ(7, p->value);
  delete p;

  // in_place 路径同样接受 const 左值。
  vtest::storage<ReadOnlyTarget> storage;
  ReadOnlyTarget *q =
      cxx14::variadic::construct<ReadOnlyTarget, const_int_list>::in_place(
          storage.address(), const_value);
  EXPECT_EQ(storage.address(), static_cast<void *>(q));
  EXPECT_EQ(7, q->value);
  q->~ReadOnlyTarget();

  // 值元素 + const 左值：const A& 绑定，不额外拷贝（CopyCounter 拷贝一次）。
  const vtest::CopyCounter source(42);
  typedef cxx14::typelist<vtest::CopyCounter> copy_list;
  vtest::reset_copy_ctor_count();
  vtest::CopySink1 *sink =
      cxx14::variadic::construct<vtest::CopySink1, copy_list>::apply(source);
  EXPECT_EQ(1, vtest::copy_ctor_count());
  EXPECT_EQ(42, sink->value);
  delete sink;
}

// CONTRACT: variadic:22
// const 引用元素：const int& 只读绑定到原对象，不写穿。
TEST(VariadicConstVolatile, ConstReferenceElementConstruct)
{
  int value = 11;
  const int &const_ref = value;
  typedef cxx14::typelist<const int &> cref_list;

  ConstRefTarget *p =
      cxx14::variadic::construct<ConstRefTarget, cref_list>::apply(const_ref);
  EXPECT_TRUE(p->pointer == &value);
  EXPECT_EQ(11, *p->pointer);
  delete p;
}

// CONTRACT: variadic:25
// volatile 元素：typelist<volatile int> → const volatile int&，可绑定 volatile
// 原对象与非 volatile 对象（只读访问）。
TEST(VariadicConstVolatile, VolatileElementConstruct)
{
  volatile int volatile_value = 9;
  int plain_value = 8;

  typedef cxx14::typelist<volatile int> vol_list;
  vtest::VolatileTarget *pv =
      cxx14::variadic::construct<vtest::VolatileTarget, vol_list>::apply(
          volatile_value);
  EXPECT_EQ(9, pv->read_value);
  delete pv;

  vtest::VolatileTarget *pp =
      cxx14::variadic::construct<vtest::VolatileTarget, vol_list>::apply(
          plain_value);
  EXPECT_EQ(8, pp->read_value);
  delete pp;

  // const volatile 元素同样只读绑定。
  const volatile int cv_value = 6;
  typedef cxx14::typelist<const volatile int> cv_list;
  vtest::VolatileTarget *pcv =
      cxx14::variadic::construct<vtest::VolatileTarget, cv_list>::apply(
          cv_value);
  EXPECT_EQ(6, pcv->read_value);
  delete pcv;
}

// CONTRACT: variadic:20
// CONTRACT: variadic:26
// cv 常量载体作常量表达式使用（类内 static const 的合法读取面）：
// 不 ODR-use（不绑引用/不取地址），只作编译期常量。
TEST(VariadicConstVolatile, StaticConstCarrierConstantExpression)
{
  enum
  {
    plain_size = cxx14::tuple_size<plain_table>::value,
    const_size = cxx14::tuple_size<const plain_table>::value,
    volatile_size = cxx14::tuple_size<volatile plain_table>::value,
    cv_size = cxx14::tuple_size<const volatile plain_table>::value,
    has_const_int = cxx14::contains<cv_elems, const int>::value ? 1 : 0,
    vol_index = cxx14::index_of<cv_elems, volatile double>::value
  };

  EXPECT_EQ(2, (int)plain_size);
  EXPECT_EQ(2, (int)const_size);
  EXPECT_EQ(2, (int)volatile_size);
  EXPECT_EQ(2, (int)cv_size);
  EXPECT_EQ(1, (int)has_const_int);
  EXPECT_EQ(1, (int)vol_index);

  // 常量表达式可用作数组边界（ODR-use 边界：只作编译期常量）。
  char const_sized[plain_size == 2 ? 1 : -1];
  char cv_sized[cv_size == 2 ? 1 : -1];
  EXPECT_EQ(1u, (unsigned)sizeof(const_sized));
  EXPECT_EQ(1u, (unsigned)sizeof(cv_sized));

  // 空表长度载体同样可作常量表达式（tuple_size<null_type>::value 的合法读取面）。
  enum
  {
    empty_size = cxx14::tuple_size<cxx14::null_type>::value
  };
  EXPECT_EQ(0, (int)empty_size);
}

// CONTRACT: variadic:16
// cv 限定类型表作为 const/volatile 引用传递时，查询载体仍可用（const 载体
// 的 const 调用面；不要求 construct/变换——契约 §6 的 B 边界）。
template <typename TL>
::std::size_t table_size_const_ref(const TL &)
{
  return cxx14::tuple_size<TL>::value;
}

template <typename TL>
::std::size_t table_size_volatile_ref(volatile TL &)
{
  return cxx14::tuple_size<volatile TL>::value;
}

TEST(VariadicConstVolatile, ConstTableAsTemplateArgument)
{
  const plain_table table = plain_table();
  EXPECT_EQ(2u, (unsigned)table_size_const_ref(table));

  const cv_elems cv_table = cv_elems();
  EXPECT_EQ(2u, (unsigned)table_size_const_ref(cv_table));

  // volatile 表通过 volatile 引用传入（不拷贝 volatile 对象）。
  volatile plain_table volatile_table;
  EXPECT_EQ(2u, (unsigned)table_size_volatile_ref(volatile_table));
}
