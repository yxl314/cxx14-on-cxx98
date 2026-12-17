// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：边界与约束的「正向可观察面」。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#27~#29、#33~#41）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>、<cxx14/type_traits/type_traits.hpp>。
// 纯 C++98；无平台/编译器分支。
//
// 说明：本文件的契约行多为「必须编译失败」的硬错边界（元数 9、3 源 tuple_cat、
// 右值 forward_as_tuple / tuple_cat 源、get<T>(tag<tuple>)、tuple<void>、
// tuple<int&> 从右值、隐式构造元数不匹配、get<T> 歧义）。这些「不可用」面由
// tests/negative/tuple/ 的编译失败用例固化；单元测试侧只断言边界内的正向可观察
// 行为（合法形态确实可用），二者合起来锁定边界两侧。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include "unit/tuple/support_tuple_types.hpp"

// CONTRACT: tuple:27 —— pair 的 tuple 接口（tuple_size / tuple_element / get / swap）
TEST(TupleBoundary, PairTupleInterface)
{
  cxx14::pair<int, double> value(1, 2.5);

  EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::pair<int, double> >::value));
  EXPECT_TRUE((cxx14::is_same<int,
    cxx14::tuple_element<0, cxx14::pair<int, double> >::type>::value));
  EXPECT_TRUE((cxx14::is_same<double,
    cxx14::tuple_element<1, cxx14::pair<int, double> >::type>::value));

  EXPECT_EQ(1, cxx14::get<0>(value));
  EXPECT_EQ(2.5, cxx14::get<1>(value));

  cxx14::get<0>(value) = 9;                    // pair 的 get 可写
  EXPECT_EQ(9, value.first);
  cxx14::get<1>(value) = 9.5;
  EXPECT_EQ(9.5, value.second);

  cxx14::pair<int, double> other(3, 4.5);
  cxx14::swap(value, other);
  EXPECT_EQ(3, value.first);
  EXPECT_EQ(4.5, value.second);
  EXPECT_EQ(9, other.first);
  EXPECT_EQ(9.5, other.second);
}

// CONTRACT: tuple:28 —— piecewise_construct_t / piecewise_construct 类型可见
TEST(TupleBoundary, PiecewiseConstructTypeVisible)
{
  const cxx14::piecewise_construct_t &reference = cxx14::piecewise_construct;
  EXPECT_EQ(&cxx14::piecewise_construct, &reference);

  // 显式构造可用（类型是完整类型）
  cxx14::piecewise_construct_t copy(reference);
  (void)copy;
}

// CONTRACT: tuple:29 —— 公开命名空间内的实现辅助名：只经公开行为间接覆盖
TEST(TupleBoundary, ImplementationHelpersReachedThroughPublicBehavior)
{
  // 8 元 make_tuple + tuple_cat + get<I> 的组合会实例化 tuple_types/tuple_arity/
  // tuple_impl_at 等公开命名空间内的实现辅助名（B 类：不承诺跨版本稳定，只测
  // 公开行为）。
  cxx14::tuple<int, int, int, int, int, int, int, int> value =
    cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4),
                     cxx14::make_tuple(5, 6, 7, 8));

  EXPECT_EQ(8u, (cxx14::tuple_size<
    cxx14::tuple<int, int, int, int, int, int, int, int> >::value));
  EXPECT_EQ(1, cxx14::get<0>(value));
  EXPECT_EQ(8, cxx14::get<7>(value));

  int head = 0;
  int tail = 0;
  cxx14::tie(head, cxx14::ignore, cxx14::ignore, cxx14::ignore,
             cxx14::ignore, cxx14::ignore, cxx14::ignore, tail) = value;
  EXPECT_EQ(1, head);
  EXPECT_EQ(8, tail);
}

// CONTRACT: tuple:33 —— 元数 8 是支持上限（9 元为文档化边界）
TEST(TupleBoundary, ArityEightIsSupportedMaximum)
{
  cxx14::tuple<int, int, int, int, int, int, int, int> value(
    1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8u, (cxx14::tuple_size<
    cxx14::tuple<int, int, int, int, int, int, int, int> >::value));
  EXPECT_EQ(1, cxx14::get<0>(value));
  EXPECT_EQ(8, cxx14::get<7>(value));

  cxx14::tuple<int, int, int, int, int, int, int, int> made =
    cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_TRUE(made == value);
}

// CONTRACT: tuple:34 —— tuple_cat 支持 1~2 个源、总元数 <= 8
TEST(TupleBoundary, TupleCatSourceAndArityLimits)
{
  EXPECT_EQ(8, cxx14::get<7>(cxx14::tuple_cat(
    cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6, 7, 8))));

  // 单源与空源（0 和）合法
  EXPECT_EQ(1, cxx14::get<0>(cxx14::tuple_cat(cxx14::make_tuple(1))));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>()) == cxx14::tuple<>());
  EXPECT_EQ(2, cxx14::get<1>(cxx14::tuple_cat(cxx14::tuple<>(),
                                               cxx14::make_tuple(1, 2))));

  // 3 源 / 总元数 9 为文档化边界（negative：neg_tuple_cat_three_sources.cpp、
  // neg_tuple_cat_total_arity9.cpp）
}

// CONTRACT: tuple:35 —— forward_as_tuple 只接受左值实参
TEST(TupleBoundary, ForwardAsTupleLvalueOnly)
{
  int value = 1;
  cxx14::tuple<int &> forwarded = cxx14::forward_as_tuple(value);
  cxx14::get<0>(forwarded) = 2;
  EXPECT_EQ(2, value);

  long wide = 3;
  cxx14::tuple<long &> forwarded_wide = cxx14::forward_as_tuple(wide);
  cxx14::get<0>(forwarded_wide) = 4;
  EXPECT_EQ(4, wide);

  // 右值实参为文档化边界（negative：neg_forward_as_tuple_rvalue.cpp）
}

// CONTRACT: tuple:36 —— tuple_cat 只接受左值源 tuple
TEST(TupleBoundary, TupleCatLvalueSources)
{
  cxx14::tuple<int, long> left(1, 2);
  cxx14::tuple<double> right(3.5);

  cxx14::tuple<int, long, double> combined = cxx14::tuple_cat(left, right);
  EXPECT_EQ(1, cxx14::get<0>(combined));
  EXPECT_EQ(2, cxx14::get<1>(combined));
  EXPECT_EQ(3.5, cxx14::get<2>(combined));

  // 右值源为文档化边界（negative：neg_tuple_cat_rvalue_source.cpp）
}

// CONTRACT: tuple:37 —— get<T> 提供左值/const 左值形态
TEST(TupleBoundary, GetTypeLvalueForm)
{
  cxx14::tuple<int, long> value(1, 2);
  int &by_int = cxx14::get<int>(value);
  by_int = 11;
  EXPECT_EQ(11, cxx14::get<0>(value));

  const cxx14::tuple<int, long> &const_value = value;
  const int &const_int = cxx14::get<int>(const_value);
  EXPECT_EQ(11, const_int);

  // get<T>(tag<tuple>) 为文档化边界（negative：
  // neg_get_type_on_tag_tuple_not_provided.cpp）
}

// CONTRACT: tuple:38 —— 元素类型必须可存储（void 为编译期约束）
TEST(TupleBoundary, ElementTypesMustBeStorable)
{
  cxx14::tuple<int> builtin(1);
  EXPECT_EQ(1, cxx14::get<0>(builtin));

  int pointee = 0;
  cxx14::tuple<int *> pointer(&pointee);
  EXPECT_EQ(&pointee, cxx14::get<0>(pointer));

  cxx14::tuple<tuple_test_support::empty1> empty;
  (void)empty;

  cxx14::tuple<const int> const_value(2);
  EXPECT_EQ(2, cxx14::get<0>(const_value));

  // tuple<void> 为编译期约束（negative：neg_void_element.cpp）
}

// CONTRACT: tuple:39 —— tuple<int&> 只能从左值构造（引用绑定规则）
TEST(TupleBoundary, ReferenceElementBindsLvalue)
{
  int value = 1;
  cxx14::tuple<int &> reference(value);
  cxx14::get<0>(reference) = 2;
  EXPECT_EQ(2, value);

  // 拷贝/移动构造都绑定同一 referent
  cxx14::tuple<int &> copy(reference);
  cxx14::get<0>(copy) = 3;
  EXPECT_EQ(3, value);

  // 右值实参为编译期约束（negative：neg_reference_element_from_rvalue.cpp）
}

// CONTRACT: tuple:40 —— 1 元逐元素构造可隐式转换
TEST(TupleBoundary, SingleElementImplicitConstruction)
{
  cxx14::tuple<int> from_int = 1;
  EXPECT_EQ(1, cxx14::get<0>(from_int));

  cxx14::tuple<long> from_long = 2L;
  EXPECT_EQ(2, cxx14::get<0>(from_long));

  cxx14::tuple<int> from_short = static_cast<short>(3);
  EXPECT_EQ(3, cxx14::get<0>(from_short));

  // 元数不匹配的隐式构造为编译期约束（negative：
  // neg_elementwise_ctor_not_implicit.cpp）
}

// CONTRACT: tuple:41 —— get<T> 要求 T 恰出现一次
TEST(TupleBoundary, GetTypeRequiresUniqueOccurrence)
{
  cxx14::tuple<int, long, double> value(1, 2, 3.5);
  EXPECT_EQ(1, cxx14::get<int>(value));
  EXPECT_EQ(2, cxx14::get<long>(value));
  EXPECT_EQ(3.5, cxx14::get<double>(value));

  // 重复类型为编译期错误（negative：neg_get_type_ambiguous.cpp）
  // 缺失类型为编译期错误（negative：neg_get_type_missing.cpp）
}
