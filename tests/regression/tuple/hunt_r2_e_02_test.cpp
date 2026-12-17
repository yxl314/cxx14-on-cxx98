// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/tuple/hunt_r2_e_02_test.cpp
//
// HUNT-R2-E-02（P3，A 类 SFINAE 参与约束缺失）：tuple 的转换构造/赋值/
// 默认构造/1 元转发构造只约束元数，未按 [tuple.cnstr] 约束元素可构造性/
// 可赋值性 -> 公开 trait 假阳性，且改变 SFINAE 重载决议。
//
// 缺陷形态（修复前）：
//   * is_constructible<tuple<int,int>, pair<int*,int*>>   = 1（std = 0）
//   * is_constructible<tuple<int,int>, tuple<int*,int*>>  = 1（std = 0）
//   * is_convertible<pair<int*,int*>, tuple<int,int>>     = 1（std = 0）
//   * is_convertible<tuple<int*,int*>, tuple<int,int>>    = 1（std = 0）
//   * is_assignable<tuple<int,int>&, pair<int*,int*>>     = 1（std = 0）
//   * is_assignable<tuple<int,int>&, tuple<int*,int*>>    = 1（std = 0）
//   * is_default_constructible<tuple<NoDef>>              = 1（std = 0）
//   * is_constructible<tuple<Empty>, int>                 = 1（std = 0）
//   * `pick(pair<int*,int*>)` 误选 tuple 转换路径（1；std 回退 `...` 得 2）。
// 根因：转换 ctor/赋值只以元数 enable_if 约束；重载可行后函数体才逐元素
// 初始化/赋值（硬错发生在体内，SFINAE 看不到）；默认 ctor / 转发 ctor 无约束。
//
// 修复：按 C++14 _TC::_ConstructibleTuple/_ImplicitlyConvertibleTuple 与各
// operator= 的 enable_if 同构，逐元素加 is_constructible/is_assignable 参与
// 约束（复用 pair 模块已验证的 detail 探针；条件 explicit 仍为已登记的 B 类
// 近似）。默认构造用“类类型形参默认实参”间接约束（C++98 无函数模板默认
// 模板实参）。
//
// 回归判据：上述 trait 与 std 对齐（0/1 双向），SFINAE 分派回退 `...`；
// 同时合法构造/转换/赋值/默认构造（1 的一方）不回退。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

namespace hunt_r2_e_02
{

// 空类：不可由 int 构造。
struct empty
{
};

// SFINAE 观测点：按 is_convertible 二选一（等价于“可行/回退”重载分派；
// 不用省略号兜底——C++98/Clang 严格档禁止把非 POD 实参传给可变参数函数）。
template <typename T>
typename cxx14::enable_if<
    cxx14::is_convertible<T, cxx14::tuple<int, int> >::value, int>::type
pick(T)
{
  return 1;
}

template <typename T>
typename cxx14::enable_if<
    !cxx14::is_convertible<T, cxx14::tuple<int, int> >::value, int>::type
pick(T)
{
  return 2;
}

// ---------------------------------------------------------------------------
// 构造 / 转换：不可构造形态必须从重载集移除（trait 为 0），与 std 一致。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-E-02
TEST(TupleRegression, HuntR2E02ConversionConstructTraitsMatchStd)
{
  typedef cxx14::tuple<int, int> target;

  // pair 互操作（拷贝 / tag 载体）与 tuple 转换构造（拷贝 / tag 载体）。
  EXPECT_FALSE((cxx14::is_constructible<target, cxx14::pair<int *, int *> >::value));
  EXPECT_FALSE((cxx14::is_constructible<target, cxx14::pair<int *, int> >::value));
  EXPECT_FALSE((cxx14::is_constructible<target, cxx14::tuple<int *, int *> >::value));

  // 隐式转换（is_convertible）同口径。
  EXPECT_FALSE((cxx14::is_convertible<cxx14::pair<int *, int *>, target>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tuple<int *, int *>, target>::value));

  // 合法形态必须保留（bool/int、short/long 等可隐式转换元素）。
  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::pair<int, int> >::value));
  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::pair<bool, char> >::value));
  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::tuple<long, short> >::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::pair<int, int>, target>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::tuple<long, long>, target>::value));

  // 元素可构造但不可隐式转换（explicit 目标 ctor）属已登记的 B 类近似：
  // 这里只锁定“参与与否”不受影响（可构造为真）。
  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::tuple<int, int> >::value));
}

// ---------------------------------------------------------------------------
// 赋值：不可赋值形态必须从重载集移除（trait 为 0），与 std 一致。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-E-02
TEST(TupleRegression, HuntR2E02ConversionAssignTraitsMatchStd)
{
  typedef cxx14::tuple<int, int> target;

  EXPECT_FALSE(
      (cxx14::is_assignable<target &, cxx14::pair<int *, int *> >::value));
  EXPECT_FALSE(
      (cxx14::is_assignable<target &, cxx14::tuple<int *, int *> >::value));

  EXPECT_TRUE((cxx14::is_assignable<target &, cxx14::pair<int, int> >::value));
  EXPECT_TRUE((cxx14::is_assignable<target &, cxx14::pair<short, char> >::value));
  EXPECT_TRUE(
      (cxx14::is_assignable<target &, cxx14::tuple<long, short> >::value));

  // 合法转换赋值可用且结果正确（不回退）。
  target t(0, 0);
  cxx14::pair<short, short> p(static_cast<short>(5), static_cast<short>(6));
  t = p;
  EXPECT_EQ(5, cxx14::get<0>(t));
  EXPECT_EQ(6, cxx14::get<1>(t));

  cxx14::tuple<long, long> u(7, 8);
  t = u;
  EXPECT_EQ(7, cxx14::get<0>(t));
  EXPECT_EQ(8, cxx14::get<1>(t));
}

// ---------------------------------------------------------------------------
// 1 元转发构造：元素不可构造时不参与重载（std 为 0）。
//
// 注 1：默认构造的 is_default_constructible 对齐属 C++98 语言边界（无函数模板
// 默认模板实参/无 =delete，零参 ctor 的参与无法做依赖元素的 SFINAE；退化写法
// 在 Clang 上是硬错误），保持无约束并在 tuple.md 登记 B 边界，故此处不锁
// is_default_constructible<tuple<NoDef>> 的值。
// 注 2：无内建 is_constructible 的老编译器档，库对**类元素目标**的参与判定
// 退化为宽松（B 类近似，见 tuple.hpp 的 __tuple_safe_probe_target 注释），
// 本用例因此用非类元素目标（int <- empty）锁定「逐元素可构造性约束」这一
// 修复机制（该形态在精确档与老编译器近似档都应与 std 同为 0）。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-E-02
TEST(TupleRegression, HuntR2E02ForwardConstructTraitsMatchStd)
{
  // empty 不可由 int 构造 -> 1 元转发构造不参与（std 为 0）。
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<int>, empty>::value));

  // 合法默认构造 / 转发构造保留且语义正确（不回退）。
  cxx14::tuple<int, int> t;
  EXPECT_EQ(0, cxx14::get<0>(t));
  EXPECT_EQ(0, cxx14::get<1>(t));

  EXPECT_TRUE((cxx14::is_constructible<cxx14::tuple<int>, int>::value));
  cxx14::tuple<int> one(9);
  EXPECT_EQ(9, cxx14::get<0>(one));
}

// ---------------------------------------------------------------------------
// SFINAE 重载决议：`pick(pair<int*,int*>)` 必须回退到 `...`（std 一致）。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-E-02
TEST(TupleRegression, HuntR2E02SfinaeDispatchMatchesStd)
{
  EXPECT_EQ(2, pick(cxx14::pair<int *, int *>()));
  EXPECT_EQ(2, pick(cxx14::tuple<int *, int *>()));

  // 可转换形态仍走 tuple 转换路径（1）。
  EXPECT_EQ(1, pick(cxx14::pair<int, int>()));
  EXPECT_EQ(1, pick(cxx14::tuple<long, long>()));
}

// ---------------------------------------------------------------------------
// 引用元素：不可从“值 tuple/pair 的 const 引用元素”构造（std 为 0），
// 而“引用元素 -> 值元素”可构造（复制）——约束不得过度放宽/收紧。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-R2-E-02
TEST(TupleRegression, HuntR2E02ReferenceElementConstructibility)
{
  typedef cxx14::tuple<int &, int &> ref_target;

  EXPECT_FALSE((cxx14::is_constructible<ref_target,
                                         cxx14::tuple<int, int> >::value));
  EXPECT_FALSE((cxx14::is_constructible<ref_target,
                                         cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_constructible<ref_target,
                                         cxx14::tuple<const int &, const int &> >::value));

  EXPECT_TRUE((cxx14::is_constructible<ref_target,
                                        cxx14::tuple<int &, int &> >::value));

  typedef cxx14::tuple<int, int> value_target;
  EXPECT_TRUE((cxx14::is_constructible<value_target,
                                        cxx14::tuple<int &, int &> >::value));
}

} // namespace hunt_r2_e_02
