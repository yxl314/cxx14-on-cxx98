// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] 自 tests/unit/tuple/const_test.cpp 迁出的 C++14 精确类类型 trait / 特殊成员测试；
// 仅在现代 C++14 标准模式下构建运行（旧 C++98 编译器不注册）。
//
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
// 本模块在 C++14 公开面（C++14 <tuple>）没有 volatile 成员函数、mutable
// 成员、const/non-const 成员重载对（tuple 的 const 面全部经自由 `get` 与
// `tuple_element/tuple_size` 暴露），对照见 docs/验证/1.1.1/tuple.md。

#include <gtest/gtest.h>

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

// const 对象/const 引用的赋值与构造边界（traits 层，避免编译失败用例）。
TEST(TupleConst, ConstObjectTraitMatrix)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<const t1>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<const t1>::value));
  EXPECT_FALSE((cxx14::is_assignable<const t1 &, const t1 &>::value));
  EXPECT_FALSE((cxx14::is_assignable<const t1 &, t1>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, t1>::value));

  /* 引用元素可赋值（C++14 is_assignable 语义） */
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
