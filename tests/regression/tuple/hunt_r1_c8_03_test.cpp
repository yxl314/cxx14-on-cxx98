// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 回归：HUNT-R1-C8-03 —— 「合法 swappable 类型」（tag 移动构造 + 用户
// 自定义 swap + 私有拷贝构造/拷贝赋值）作为 tuple 元素时，tuple::swap 必须可编译
// 并调用自定义 swap（与 C++14 std::tuple 对等价类型的行为一致）。
//
// 只用公开聚合头；纯 C++98；无平台/编译器/语言标准分支。
//
// 缺陷形态（修复前）：该类型无 tag 赋值入口，元素分派落入
// `swap_dispatch<true,false>` 的拷贝赋值混合路径，实例化到私有
// `X& X::operator=(const X&)` 而硬错（move.hpp:887/888），即使类型提供了
// 自定义 swap（C++14 中「移动构造 + 不可赋值 + 自定义 swap」是合法 swappable）。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>

namespace hunt_r1_c8_tuple_c803
{

// 合法 swappable 元素：不可拷贝/不可拷贝赋值，只有 tag 移动构造与自定义 swap。
class swap_only
{
public:
  int value;

  explicit swap_only(int v = 0) : value(v) {}

  swap_only(const cxx14::tag<swap_only> &marker) : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  // 拷贝构造/拷贝赋值：声明但不定义（C++14 等价类型为 deleted）。
  // 放在 public 区是为兼容旧编译器（g++ 4.4/5.4、clang 3.4/3.8）的 C++98 语义：
  // 访问检查不参与 SFINAE，私有成员会让库内 is_assignable 探针变成硬错误
  // （现代编译器 C++98 档与 C++11+ 均已修正为 SFINAE 友好）。这与契约
  // tuple.md/utility.md 的 B 类旧编译器边界登记一致：本用例在旧编译器上
  // 验证「不可用赋值 + 自定义 ADL swap」路径，私有赋值形态仅在支持访问检查
  // 参与 SFINAE 的编译器上可用。
  swap_only(const swap_only &);
  swap_only &operator=(const swap_only &);

};

int &custom_swap_calls()
{
  static int calls = 0;
  return calls;
}

// 元素的 ADL 定制 swap：tuple 元素交换必须命中本函数（而非拷贝赋值）。
void swap(swap_only &lhs, swap_only &rhs)
{
  ++custom_swap_calls();
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}

} // namespace hunt_r1_c8_tuple_c803

// REGRESSION: HUNT-R1-C8-03
TEST(TupleRegression, HuntR1C803SwapOnlyElementIsSwappable)
{
  using hunt_r1_c8_tuple_c803::custom_swap_calls;
  using hunt_r1_c8_tuple_c803::swap_only;

  swap_only x(1);
  swap_only y(2);
  cxx14::tag<swap_only> tx(x);
  cxx14::tag<swap_only> ty(y);
  cxx14::tuple<swap_only> a(tx);
  cxx14::tuple<swap_only> b(ty);

  custom_swap_calls() = 0;
  a.swap(b);

  // 可编译 + 自定义 swap 被调用 + 值正确交换。
  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(2, cxx14::get<0>(a).value);
  EXPECT_EQ(1, cxx14::get<0>(b).value);

  // 自由 swap(tuple&,tuple&) 委托成员 swap，同样可用。
  custom_swap_calls() = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(1, cxx14::get<0>(a).value);
  EXPECT_EQ(2, cxx14::get<0>(b).value);
}

// REGRESSION: HUNT-R1-C8-03
TEST(TupleRegression, HuntR1C803SwapOnlyElementWithBuiltinElement)
{
  using hunt_r1_c8_tuple_c803::custom_swap_calls;
  using hunt_r1_c8_tuple_c803::swap_only;

  swap_only p(3);
  swap_only q(4);
  cxx14::tag<swap_only> tp(p);
  cxx14::tag<swap_only> tq(q);
  cxx14::tuple<swap_only, int> a(tp, 10);
  cxx14::tuple<swap_only, int> b(tq, 20);

  custom_swap_calls() = 0;
  a.swap(b);

  // 仅自定义 swap 元素走定制路径，内建元素正常交换。
  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(4, cxx14::get<0>(a).value);
  EXPECT_EQ(3, cxx14::get<0>(b).value);
  EXPECT_EQ(20, cxx14::get<1>(a));
  EXPECT_EQ(10, cxx14::get<1>(b));
}
