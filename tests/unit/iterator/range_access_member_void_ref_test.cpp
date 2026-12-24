// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试（C++98 目标）：成员-only range 的 C++98 档访问器返回类型
// 边界（契约 #13/#45；1.1.10 类型/成员/模板属性复核）。
//
// 1.1.10 后：
//   * C++11+ 档用 decltype 精确推导（void/引用/按值不完整类型均可探测），
//     见 tests/cxx14/iterator/iterator_cxx14_range_access_member_types_test.cpp；
//   * C++98 档无 decltype，成员档返回类型取 CXX14_TYPEOF（__typeof__）：
//     成员返回 void 时经逗号 sizeof 探针可调用（本文件锁定）；
//     成员返回引用时 __typeof__ 按 C 语义剥除引用、按值返回（B 类边界，
//     本文件仅验证按值可用与可观察遍历等价，不伪造引用语义）。
// 只经公开聚合头，纯 C++98、无条件编译。

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

namespace
{

// 8 个访问器成员均返回 void 的成员-only range（C++98 档经逗号 sizeof 探针）。
struct member_void_range
{
  int begin_calls;
  int end_calls;
  int rbegin_calls;
  int rend_calls;
  mutable int cbegin_calls;
  mutable int cend_calls;
  mutable int crbegin_calls;
  mutable int crend_calls;

  member_void_range()
    : begin_calls(0), end_calls(0), rbegin_calls(0), rend_calls(0),
      cbegin_calls(0), cend_calls(0), crbegin_calls(0), crend_calls(0)
  {
  }

  void begin() { ++begin_calls; }
  void end() { ++end_calls; }
  void begin() const { ++cbegin_calls; }
  void end() const { ++cend_calls; }
  void rbegin() { ++rbegin_calls; }
  void rend() { ++rend_calls; }
  void rbegin() const { ++crbegin_calls; }
  void rend() const { ++crend_calls; }
};

// 成员返回引用的成员-only range：C++98 档 __typeof__ 剥除引用后按值返回
// （值返回不改变可观察遍历语义；引用保留仅在 C++11+ 档，见 cxx14 用例）。
struct member_ref_range
{
  int *first;
  int *last;

  int *&begin() { return first; }
  int *&end() { return last; }
  int *const &begin() const { return first; }
  int *const &end() const { return last; }
  int *&rbegin() { return first; }
  int *&rend() { return last; }
  int *const &rbegin() const { return first; }
  int *const &rend() const { return last; }
};

} // namespace

// CONTRACT: iterator:45
// CONTRACT: iterator:28
TEST(RangeAccessMemberVoidRef, VoidMemberReturnsAreCallableInCxx98)
{
  member_void_range range;

  cxx14::begin(range);
  cxx14::end(range);
  cxx14::rbegin(range);
  cxx14::rend(range);
  cxx14::cbegin(range);
  cxx14::cend(range);
  cxx14::crbegin(range);
  cxx14::crend(range);

  EXPECT_EQ(1, range.begin_calls);
  EXPECT_EQ(1, range.end_calls);
  EXPECT_EQ(1, range.rbegin_calls);
  EXPECT_EQ(1, range.rend_calls);
  EXPECT_EQ(1, range.cbegin_calls);
  EXPECT_EQ(1, range.cend_calls);
  EXPECT_EQ(1, range.crbegin_calls);
  EXPECT_EQ(1, range.crend_calls);

  // const 对象走 const 成员重载：8 个访问器仍可调用。
  const member_void_range const_range = member_void_range();
  cxx14::begin(const_range);
  cxx14::end(const_range);
  cxx14::rbegin(const_range);
  cxx14::rend(const_range);
  cxx14::cbegin(const_range);
  cxx14::cend(const_range);
  cxx14::crbegin(const_range);
  cxx14::crend(const_range);
  EXPECT_EQ(2, const_range.cbegin_calls);
  EXPECT_EQ(2, const_range.cend_calls);
  EXPECT_EQ(2, const_range.crbegin_calls);
  EXPECT_EQ(2, const_range.crend_calls);
}

// CONTRACT: iterator:45
// CONTRACT: iterator:28
TEST(RangeAccessMemberVoidRef, ReferenceMemberReturnsAreValueUsableInCxx98)
{
  int values[3] = {7, 8, 9};
  member_ref_range range;
  range.first = values;
  range.last = values + 3;

  // C++98 档：成员返回的引用经 CXX14_TYPEOF 剥除后按值返回，可正常读取与遍历。
  int *first = cxx14::begin(range);
  int *last = cxx14::end(range);
  int *rfirst = cxx14::rbegin(range);
  int *rlast = cxx14::rend(range);
  int *cfirst = cxx14::cbegin(range);
  int *clast = cxx14::cend(range);
  int *crfirst = cxx14::crbegin(range);
  int *crlast = cxx14::crend(range);

  EXPECT_EQ(values, first);
  EXPECT_EQ(values + 3, last);
  EXPECT_EQ(values, rfirst);
  EXPECT_EQ(values + 3, rlast);
  EXPECT_EQ(values, cfirst);
  EXPECT_EQ(values + 3, clast);
  EXPECT_EQ(values, crfirst);
  EXPECT_EQ(values + 3, crlast);
  EXPECT_EQ(3, cxx14::distance(first, last));
  EXPECT_EQ(7, *first);
}
