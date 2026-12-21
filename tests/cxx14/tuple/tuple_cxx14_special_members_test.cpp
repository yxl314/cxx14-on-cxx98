// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] 自 tests/unit/tuple/special_members_test.cpp 迁出的 C++14 精确类类型 trait / 特殊成员测试；
// 仅在现代 C++14 标准模式下构建运行（旧 C++98 编译器不注册）。
//
// tuple 单元测试：1.1.3 属性族「特殊成员 / default-delete / 访问控制 / 默认实参」。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒、纯 C++98）：
//   * 拷贝/移动/析构等特殊成员：拷贝构造、拷贝赋值（含自赋值、const 源）、
//     tag 移动构造/赋值、转换构造/赋值、pair 互操作构造/赋值、`tuple<>` 与
//     派生类特殊成员；
//   * **默认实参越权防护（1.1.3 P0 回归）**：`enable_if` 形参由
//     `int* = 0` 改为类类型默认实参后，C++14 禁止的多参构造
//     （`tuple<int>(1, 0)`、`tuple<int,int>(1, 2, 0)`、转换/pair/tag 多参）与
//     `tuple_cat(t, 0)` 均不可调用；合法单参/多参形态保持可用；
//   * **拷贝赋值参与约束（1.1.3 P0 回归）**：const 元素、const 引用元素、
//     不可赋值元素、含 const 元素的 pair 源等形态与 std 一致地不可赋值
//     （traits 层锁定）；可赋值 tuple / 引用元素 tuple 仍可赋值；
//   * 默认构造/零初始化、平凡性与布局（trivial / standard-layout / sizeof）；
//   * 访问控制（黑盒）：元素经私有基类存储，仅 `get`/`swap` 公开可达；
//   * pair 互操作与 tag 载体的特殊成员边界。
//
// 本文件不锁定既有 B 边界（K7-B 默认构造 trait、K7-C 同型短路 trait、
// 移动构造 move-only 的 tag 载体边界），登记见 docs/验证/1.1.3/tuple.md。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

namespace
{

struct no_default
{
  explicit no_default(int) { }
};

struct no_assign
{
  no_assign() { }
  no_assign(const no_assign &) { }
private:
  no_assign &operator=(const no_assign &);
};

struct no_copy
{
  no_copy() { }
private:
  no_copy(const no_copy &);
};

struct tag_movable
{
  int value;
  tag_movable() : value(0) { }
  explicit tag_movable(int v) : value(v) { }
  tag_movable(const tag_movable &other) : value(other.value) { }
  tag_movable &operator=(const tag_movable &other)
  {
    value = other.value;
    return *this;
  }
  explicit tag_movable(const cxx14::tag<tag_movable> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  tag_movable &operator=(const cxx14::tag<tag_movable> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, int> t2;
typedef cxx14::tuple<int, long, double> t3;

} // namespace

// 构造 arity / 默认实参越权防护（1.1.3 P0 回归）。
TEST(TupleSpecial, ConstructorArityStrictness)
{
  /* 合法形态保持可用 */
  EXPECT_TRUE((cxx14::is_constructible<t1, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<t2, int, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<t1, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14::tuple<long>, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_constructible<t2, const cxx14::pair<int, int> &>::value));
  EXPECT_TRUE((cxx14::is_constructible<t1, const cxx14::tag<t1> &>::value));

  /* C++14 禁止的多参形态（经默认实参越权）：全部不可构造 */
  EXPECT_FALSE((cxx14::is_constructible<t1, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, int, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, int, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, const t1 &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<long>, const t1 &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, const cxx14::pair<int, int> &,
                                        int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, const cxx14::tag<t1> &, int>::value));
}

// 拷贝/移动赋值参与约束（1.1.3 P0 回归）：与 C++14 的 deleted 语义对齐。
TEST(TupleSpecial, CopyAssignmentParticipation)
{
  /* 可赋值：普通 tuple、引用元素 tuple、tuple<> */
  EXPECT_TRUE((cxx14::is_copy_assignable<t1>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<t2>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::tuple<int &> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::tuple<> >::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, t1>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14::tuple<int &> &,
                                    const cxx14::tuple<int &> &>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<t1>::value));

  /* 不可赋值：const 元素、const 引用元素、不可赋值元素、含 const 元素的 pair 源 */
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int, int> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int &> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<no_assign> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<no_assign, int> >::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int> &,
                                     const cxx14::tuple<const int> &>::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int> &,
                                     cxx14::tuple<const int> >::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int &> &,
                                     const cxx14::tuple<const int &> &>::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<no_assign> &,
                                     const cxx14::tuple<no_assign> &>::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int, int> &,
                                     const cxx14::pair<const int, int> &>::value));
  EXPECT_FALSE((cxx14::is_move_assignable<cxx14::tuple<const int> >::value));
  EXPECT_FALSE((cxx14::is_move_assignable<cxx14::tuple<const int &> >::value));
}

// 默认构造：合法元素值初始化（零），tuple<> 可默认构造；布局/平凡性。
TEST(TupleSpecial, DefaultConstructionAndLayout)
{
  t1 default_value;
  t2 pair_default;
  cxx14::tuple<double, int> mixed_default;

  EXPECT_EQ(0, cxx14::get<0>(default_value));
  EXPECT_EQ(0, cxx14::get<0>(pair_default));
  EXPECT_EQ(0, cxx14::get<1>(pair_default));
  EXPECT_EQ(0.0, cxx14::get<0>(mixed_default));
  EXPECT_EQ(0, cxx14::get<1>(mixed_default));

  cxx14::tuple<> empty;
  (void)empty;

  EXPECT_TRUE((cxx14::is_default_constructible<t1>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<t2>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14::tuple<> >::value));
  EXPECT_FALSE((cxx14::is_trivially_default_constructible<t1>::value));
  EXPECT_FALSE((cxx14::is_trivial<t1>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<t1>::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::tuple<> >::value));
  EXPECT_EQ(sizeof(int), sizeof(t1));
  EXPECT_EQ(2 * sizeof(int), sizeof(t2));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::tuple<>)));
}
