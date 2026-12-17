// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归：HUNT-EX-N1 —— 消费方 `pair`/`tuple` 元素为 cxx14 命名空间内的类
// （典型：cxx14 容器迭代器）且无定制 swap 时，成员/自由 swap 必须可编译。
//
// 缺陷原貌（R1 `f0f1875f` 引入的消费方可见回归，由 example/cpp-sort 复验发现）：
// `move_detail::element_swap_dispatch` 的「无定制入口」兜底也做无限定 ADL swap；
// 元素若在 cxx14 命名空间（`cxx14::vector<int>::iterator`），ADL 同时找到
// `cxx14::swap` 泛型与 `std::swap` 泛型 → 重载决议二义：
//   error: call to 'swap' is ambiguous
// 旧基线 `eaa82dc` PASS、R1 后至 `fbe61649` FAIL；std::pair 对等价宿主类型可用。
//
// 修复：兜底分支改用限定 `::std::swap`（C++14 [pairs]/[tuple.swap] 对「无定制
// swap」元素解析到 std::swap 泛型的等价表达）；「探测到元素 ADL 定制 swap」的
// 分支仍走无限定两阶段查找，定制 swap 必须被调用（R1-C8-01/02/03 语义不变）。
//
// 只使用公开接口；纯 C++98、gtest；无平台/编译器分支。

#include <gtest/gtest.h>

#include <string>

#include <cxx14/container/container.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

namespace hunt_ex_n1
{
int adl_calls = 0;

// C++14 std::pair 对等价类型的合法 swappable 元素：仅 tag 移动构造 + ADL 定制
// swap，不可拷贝/拷贝赋值（C++98 用 private 声明表达）。
struct AdlOnly
{
  int value;

  explicit AdlOnly(int v = 0) : value(v) {}

  AdlOnly(const cxx14::tag<AdlOnly> &marker) : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  // 拷贝构造/拷贝赋值：声明但不定义（C++14 等价类型为 deleted）。放在 public
  // 区是为兼容旧编译器（g++ 4.4 等）的 C++98 语义：访问检查不参与 SFINAE，
  // private 成员会让库内 `has_tag_assign`/ADL swap 探针变成硬错误；这与
  // tests/regression/tuple(|utility)/hunt_r1_c8_03_test.cpp 的旧编译器边界同因同治。
  AdlOnly(const AdlOnly &);
  AdlOnly &operator=(const AdlOnly &);
};

void swap(AdlOnly &lhs, AdlOnly &rhs)
{
  ++adl_calls;
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}
} // namespace hunt_ex_n1

// REGRESSION: HUNT-EX-N1
TEST(UtilityRegression, HuntExN1PairSwapWithCxx14IteratorElement)
{
  typedef cxx14::vector<int>::iterator iterator;

  cxx14::vector<int> left;
  cxx14::vector<int> right;
  left.push_back(1);
  right.push_back(2);

  iterator left_begin = left.begin();
  iterator right_begin = right.begin();

  cxx14::pair<iterator, long> a(left_begin, 10);
  cxx14::pair<iterator, long> b(right_begin, 20);

  // 成员 swap 与自由 swap 都必须可编译（修复前此处二义）。
  a.swap(b);
  EXPECT_TRUE(a.first == right_begin);
  EXPECT_TRUE(b.first == left_begin);
  EXPECT_EQ(20, a.second);
  EXPECT_EQ(10, b.second);

  cxx14::swap(a, b);
  EXPECT_TRUE(a.first == left_begin);
  EXPECT_TRUE(b.first == right_begin);
  EXPECT_EQ(10, a.second);
  EXPECT_EQ(20, b.second);
}

// REGRESSION: HUNT-EX-N1
TEST(UtilityRegression, HuntExN1TupleSwapWithCxx14IteratorElement)
{
  typedef cxx14::vector<int>::iterator iterator;

  cxx14::vector<int> values;
  values.push_back(0);
  iterator begin = values.begin();
  iterator end = values.end();

  cxx14::tuple<iterator> a(begin);
  cxx14::tuple<iterator> b(end);

  a.swap(b);
  EXPECT_TRUE(cxx14::get<0>(a) == end);
  EXPECT_TRUE(cxx14::get<0>(b) == begin);

  cxx14::swap(a, b);
  EXPECT_TRUE(cxx14::get<0>(a) == begin);
  EXPECT_TRUE(cxx14::get<0>(b) == end);
}

// REGRESSION: HUNT-EX-N1
TEST(UtilityRegression, HuntExN1HostStdAndNestedElementsUnaffected)
{
  // 宿主 std 类型（std::string 有更特化 std::swap）：仍经 ADL 定制路径，值正确。
  cxx14::pair<std::string, int> a(std::string("left"), 1);
  cxx14::pair<std::string, int> b(std::string("right"), 2);
  a.swap(b);
  EXPECT_EQ("right", a.first);
  EXPECT_EQ("left", b.first);
  EXPECT_EQ(2, a.second);
  EXPECT_EQ(1, b.second);

  // 嵌套 pair（成员 swap 递归）：值正确。
  cxx14::pair<cxx14::pair<int, int>, long> nested_a(
      cxx14::pair<int, int>(1, 2), 3);
  cxx14::pair<cxx14::pair<int, int>, long> nested_b(
      cxx14::pair<int, int>(4, 5), 6);
  nested_a.swap(nested_b);
  EXPECT_EQ(4, nested_a.first.first);
  EXPECT_EQ(2, nested_b.first.second);
  EXPECT_EQ(3, nested_b.second);
}

// REGRESSION: HUNT-EX-N1
TEST(UtilityRegression, HuntExN1CustomAdlSwapStillInvoked)
{
  // R1-C8-01 语义不变：元素的 ADL 定制 swap 必须被调用（而非 std::swap 兜底）。
  hunt_ex_n1::AdlOnly x(1);
  hunt_ex_n1::AdlOnly y(2);
  cxx14::tag<hunt_ex_n1::AdlOnly> tx(x);
  cxx14::tag<hunt_ex_n1::AdlOnly> ty(y);

  cxx14::pair<hunt_ex_n1::AdlOnly, int> a(tx, 10);
  cxx14::pair<hunt_ex_n1::AdlOnly, int> b(ty, 20);

  hunt_ex_n1::adl_calls = 0;
  a.swap(b);
  EXPECT_EQ(1, hunt_ex_n1::adl_calls);
  EXPECT_EQ(2, a.first.value);
  EXPECT_EQ(1, b.first.value);

  hunt_ex_n1::adl_calls = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(1, hunt_ex_n1::adl_calls);
  EXPECT_EQ(1, a.first.value);
  EXPECT_EQ(2, b.first.value);
}
