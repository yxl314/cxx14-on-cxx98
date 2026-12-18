// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple/const 单元测试：1.1.1 属性族「const-volatile-mutable」的 const 面。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒、纯 C++98）：
//   * const tuple 对象上的 `get<I>` / `get<T>`：返回 `const 元素&`、引用元素
//     不因对象 const 而变 const（写穿）、高位下标（get<7>）、嵌套 tuple、
//     EBO 空元素；
//   * 元素类型本身带 cv 的形态：`tuple<const T>`、`tuple<const T&>`、
//     `tuple<volatile T>`、`tuple<const volatile T>`；
//   * const tuple 的值语义：从 const 左值拷贝构造/拷贝赋值/转换构造、
//     `tie` 赋值接受 const 源、比较六件套、`tuple_cat` 接受 const 源并保留
//     引用/const 元素类型；
//   * const pair 对象：first/second 读取、get<0>/get<1> const 引用、引用元素
//     写穿、从 const 拷贝/转换；
//   * `tuple_size` / `tuple_element` 的 const/volatile/cv 转发（含引用元素）；
//   * const 对象不可赋值、const 引用不可写等否定形态（traits 层）；
//   * const `get` 不复制类元素（拷贝计数为 0）；
//   * `make_tuple` / `forward_as_tuple` / `tie` / `ignore` 的 const 实参形态。
//
// 本模块在 C++14 公开面（GCC 6.4 <tuple>）没有 volatile 成员函数、mutable
// 成员、const/non-const 成员重载对（tuple 的 const 面全部经自由 `get` 与
// `tuple_element/tuple_size` 暴露），对照见 docs/验证/1.1.1/tuple.md。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include "unit/tuple/support_tuple_types.hpp"

namespace
{

// 拷贝计数类型：验证 const get 不复制元素（纯 C++98，计数用函数内局部静态量，
// 头/测试 TU 内唯一实例）。
struct copy_counted
{
  int value;
  copy_counted() : value(0) { }
  copy_counted(const copy_counted &other) : value(other.value)
  {
    ++copies();
  }
  copy_counted &operator=(const copy_counted &other)
  {
    value = other.value;
    return *this;
  }
  static int &copies()
  {
    static int count = 0;
    return count;
  }
};

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, long, double> t3;
typedef cxx14::tuple<int, int, int, int, int, int, int, int> t8;

} // namespace

// const tuple 对象上的 get<I>：返回 const 元素引用；非 const 对象仍可写。
TEST(TupleConst, ConstObjectGetByIndex)
{
  t3 value(1, 2L, 3.5);
  const t3 &const_value = value;

  const int *p0 = &cxx14::get<0>(const_value);
  const long *p1 = &cxx14::get<1>(const_value);
  const double *p2 = &cxx14::get<2>(const_value);
  EXPECT_EQ(1, *p0);
  EXPECT_EQ(2L, *p1);
  EXPECT_EQ(3.5, *p2);

  int *mutable_p0 = &cxx14::get<0>(value);
  *mutable_p0 = 11;
  EXPECT_EQ(11, cxx14::get<0>(value));

  const t3 copied = value;
  EXPECT_EQ(11, cxx14::get<0>(copied));

  t8 eight(0, 1, 2, 3, 4, 5, 6, 7);
  const t8 &const_eight = eight;
  const int *p7 = &cxx14::get<7>(const_eight);
  EXPECT_EQ(7, *p7);
}

// const tuple 对象上的 get<T>（按类型）：返回 const 引用；引用元素按类型取仍可写穿。
TEST(TupleConst, ConstObjectGetByType)
{
  const t3 value(5, 6L, 7.5);
  const long &by_long = cxx14::get<long>(value);
  const double &by_double = cxx14::get<double>(value);
  EXPECT_EQ(6L, by_long);
  EXPECT_EQ(7.5, by_double);

  int referent = 1;
  const cxx14::tuple<int &> reference_value(referent);
  int &by_reference = cxx14::get<int &>(reference_value);
  by_reference = 9;
  EXPECT_EQ(9, referent);
}

// 元素类型带 cv：const 元素只读、const 引用元素只读、volatile 元素保留 volatile。
TEST(TupleConst, ConstElementTypes)
{
  const int const_referent = 7;
  const cxx14::tuple<const int &> const_reference_value(const_referent);
  const int &const_reference = cxx14::get<0>(const_reference_value);
  EXPECT_EQ(7, const_reference);

  const cxx14::tuple<const int> const_element_value(5);
  const int *const_element_pointer = &cxx14::get<0>(const_element_value);
  EXPECT_EQ(5, *const_element_pointer);
  const int copied_out = cxx14::get<0>(const_element_value);
  EXPECT_EQ(5, copied_out);

  const cxx14::tuple<volatile int> volatile_element_value;
  const volatile int *volatile_element_pointer =
      &cxx14::get<0>(volatile_element_value);
  EXPECT_EQ(0, *volatile_element_pointer);

  const cxx14::tuple<const volatile int> cv_element_value;
  const volatile int *cv_element_pointer = &cxx14::get<0>(cv_element_value);
  EXPECT_EQ(0, *cv_element_pointer);
}

// const tuple<int&> 的引用元素写穿：对象 const 不使引用元素变 const（C++14 语义）。
TEST(TupleConst, ConstReferenceElementWriteThrough)
{
  int first = 1;
  int second = 2;
  cxx14::tuple<int &, int &> references(first, second);
  const cxx14::tuple<int &, int &> &const_references = references;

  EXPECT_EQ(1, cxx14::get<0>(const_references));
  cxx14::get<0>(const_references) = 11;
  cxx14::get<1>(const_references) = 22;
  EXPECT_EQ(11, first);
  EXPECT_EQ(22, second);

  /* 经 const 引用取到的 int& 可继续绑定到普通 int& */
  int &written = cxx14::get<0>(const_references);
  written = 33;
  EXPECT_EQ(33, first);
}

// const tuple 的值语义：从 const 左值拷贝/转换构造与赋值、tie 赋值、比较。
TEST(TupleConst, ConstTupleValueSemantics)
{
  const t3 source(3, 4L, 5.5);

  cxx14::tuple<int, long, double> copied(source);
  EXPECT_EQ(3, cxx14::get<0>(copied));
  EXPECT_EQ(4L, cxx14::get<1>(copied));

  cxx14::tuple<long, long, double> converted(source);
  EXPECT_EQ(3L, cxx14::get<0>(converted));

  cxx14::tuple<int, long, double> assigned(0, 0L, 0.0);
  assigned = source;
  EXPECT_EQ(5.5, cxx14::get<2>(assigned));

  int first = 0;
  long second = 0;
  cxx14::tie(first, second) = cxx14::make_tuple(8, 9L);
  EXPECT_EQ(8, first);
  EXPECT_EQ(9L, second);

  const cxx14::tuple<int, long> const_source(10, 11L);
  cxx14::tie(first, second) = const_source;
  EXPECT_EQ(10, first);
  EXPECT_EQ(11L, second);

  const cxx14::tuple<int, long> lhs(1, 2L);
  const cxx14::tuple<int, long> rhs(1, 3L);
  EXPECT_TRUE(lhs != rhs);
  EXPECT_TRUE(lhs < rhs);
  EXPECT_TRUE(lhs <= rhs);
  EXPECT_TRUE(rhs > lhs);
  EXPECT_TRUE(rhs >= lhs);
  EXPECT_TRUE((lhs == cxx14::tuple<int, long>(1, 2L)));
}

// const tuple 源进入 tuple_cat：值/引用/const 元素类型均保留。
TEST(TupleConst, ConstTupleCat)
{
  const t1 first(1);
  const cxx14::tuple<double, long> second(2.5, 3L);

  cxx14::tuple<int, double, long> combined =
      cxx14::tuple_cat(first, second);
  EXPECT_EQ(1, cxx14::get<0>(combined));
  EXPECT_EQ(2.5, cxx14::get<1>(combined));
  EXPECT_EQ(3L, cxx14::get<2>(combined));

  int referent = 4;
  const cxx14::tuple<int &> reference_source(referent);
  cxx14::tuple<int &> reference_result = cxx14::tuple_cat(reference_source);
  cxx14::get<0>(reference_result) = 5;
  EXPECT_EQ(5, referent);

  const cxx14::tuple<const int> const_element_source(6);
  cxx14::tuple<const int> const_element_result =
      cxx14::tuple_cat(const_element_source);
  EXPECT_EQ(6, cxx14::get<0>(const_element_result));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::tuple<const int> >::type,
                              const int>::value));
}

// const pair 对象：成员与 tuple 接口 get 的 const 形态、引用元素写穿、const 源转换。
TEST(TupleConst, ConstPairObject)
{
  const cxx14::pair<int, double> value(1, 2.5);
  EXPECT_EQ(1, value.first);
  EXPECT_EQ(2.5, value.second);

  const int &first = cxx14::get<0>(value);
  const double &second = cxx14::get<1>(value);
  EXPECT_EQ(1, first);
  EXPECT_EQ(2.5, second);

  int x = 1;
  int y = 2;
  const cxx14::pair<int &, int &> references(x, y);
  cxx14::get<0>(references) = 7;
  cxx14::get<1>(references) = 8;
  EXPECT_EQ(7, x);
  EXPECT_EQ(8, y);

  const int referent = 9;
  const cxx14::pair<const int &, int> const_reference_pair(referent, 10);
  const int &const_referent = cxx14::get<0>(const_reference_pair);
  EXPECT_EQ(9, const_referent);

  cxx14::pair<int, double> copied(value);
  EXPECT_EQ(1, copied.first);
  cxx14::pair<long, double> converted(value);
  EXPECT_EQ(1L, converted.first);
}

// tuple_size / tuple_element 的 const/volatile/cv 转发（含引用元素与 pair）。
TEST(TupleConst, CvTupleTraits)
{
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::tuple<int> >::type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, volatile cxx14::tuple<int> >::type,
      volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const volatile cxx14::tuple<int> >::type,
      const volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::tuple<int &> >::type, int &>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::tuple<const int &> >::type,
      const int &>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::pair<int, double> >::type,
      const int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<1, const cxx14::pair<int &, double> >::type,
      const double>::value));

  EXPECT_EQ(3u, (cxx14::tuple_size<const t3>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<volatile t3>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<const volatile t3>::value));
  EXPECT_EQ(2u, (cxx14::tuple_size<const cxx14::pair<int, double> >::value));
}

// const 对象/const 引用的赋值与构造边界（traits 层，避免编译失败用例）。
TEST(TupleConst, ConstObjectTraitMatrix)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<const t1>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<const t1>::value));
  EXPECT_FALSE((cxx14::is_assignable<const t1 &, const t1 &>::value));
  EXPECT_FALSE((cxx14::is_assignable<const t1 &, t1>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, t1>::value));

  /* 引用元素可赋值（std::is_assignable<tuple<int&>&, const tuple<int&>&> 为真） */
  EXPECT_TRUE((cxx14::is_assignable<cxx14::tuple<int &> &,
                                    const cxx14::tuple<int &> &>::value));

  /* 元素 const 的 tuple 可拷贝构造（std 同） */
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::tuple<const int> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
     cxx14::tuple<const int &> >::value));

  /* const pair 同口径 */
  EXPECT_TRUE((cxx14::is_copy_constructible<const cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_assignable<const cxx14::pair<int, int> &,
                                     const cxx14::pair<int, int> &>::value));
}

// const get 不复制类元素（引用语义）：拷贝计数保持 0，且返回同一子对象。
TEST(TupleConst, ConstGetDoesNotCopyClassElement)
{
  copy_counted::copies() = 0;
  cxx14::tuple<copy_counted> value;
  const cxx14::tuple<copy_counted> &const_value = value;

  const copy_counted &element = cxx14::get<0>(const_value);
  EXPECT_EQ(0, copy_counted::copies());
  EXPECT_EQ(&cxx14::get<0>(const_value), &element);

  const copy_counted *element_pointer = &cxx14::get<0>(const_value);
  EXPECT_EQ(element_pointer, &element);
}

// const tuple 的嵌套与 EBO 空元素：get 返回 const 子对象引用。
TEST(TupleConst, ConstNestedAndEbo)
{
  cxx14::tuple<cxx14::tuple<int>, int> nested(cxx14::tuple<int>(1), 2);
  const cxx14::tuple<cxx14::tuple<int>, int> &const_nested = nested;
  const cxx14::tuple<int> &inner = cxx14::get<0>(const_nested);
  EXPECT_EQ(1, cxx14::get<0>(inner));
  EXPECT_EQ(2, cxx14::get<1>(const_nested));

  cxx14::tuple<tuple_test_support::empty1> empty_value;
  const cxx14::tuple<tuple_test_support::empty1> &const_empty = empty_value;
  const tuple_test_support::empty1 *element_pointer =
      &cxx14::get<0>(const_empty);
  EXPECT_TRUE(element_pointer != 0);

  tuple_test_support::empty1 &mutable_element =
      cxx14::get<0>(empty_value);
  EXPECT_EQ(element_pointer, &mutable_element);
}

// make_tuple / forward_as_tuple / tie / ignore 的 const 实参形态。
TEST(TupleConst, MakeTieForwardAsTupleConst)
{
  const int constant = 5;

  cxx14::tuple<int> made = cxx14::make_tuple(constant);
  EXPECT_EQ(5, cxx14::get<0>(made));

  const int &forwarded = cxx14::get<0>(cxx14::forward_as_tuple(constant));
  EXPECT_EQ(5, forwarded);
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, cxx14::tuple<const int &> >::type,
      const int &>::value));

  const int tied_value = 6;
  cxx14::tuple<const int &> tied = cxx14::tie(tied_value);
  EXPECT_EQ(6, cxx14::get<0>(tied));

  /* ignore 是 const 对象，operator= 为 const 成员（GCC 6.4 同款） */
  cxx14::ignore = 42;
}
