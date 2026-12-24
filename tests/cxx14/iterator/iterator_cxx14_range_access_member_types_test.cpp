// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator · C++14 标准模式 · 1.1.10 类型/成员/模板属性复核：成员-only range
// 访问器返回类型精确化（B9 成员兜底的 C++11+ 档）。
//
// 1.1.10 审计结论：C++14 档成员-only range 的 begin/end/cbegin/cend/rbegin/
// rend/crbegin/crend 返回类型由平台推导改为 `decltype(成员调用)`（与
// [iterator.range] 24.7 及 GCC 6.4 `bits/range_access.h` 一致）；C++98 档保持
// `CXX14_TYPEOF` + 逗号 `sizeof` 探针。修复前 C++14 档成员 begin() 返回
// `void` 或按值不完整类型时，`sizeof(void)`/表达式探针导致硬错误/无匹配；
// 修复后：
//   * 成员返回 `void`：8 个访问器均可用，decltype 为 void；
//   * 成员按值返回不完整类型：8 个访问器的 decltype 均精确给出该不完整类型
//     （[expr.call] 允许未求值调用；实际调用仍要求完整类型，负向 #16/#17 锁定）；
//   * 成员返回引用：decltype 保留引用（非 const 访问器得 `T*&`，const 访问器
//     得 `T* const&`）；
//   * 嵌套 `iterator` typedef 仍优先于成员兜底（既有 B9 语义不变）。
// 契约：`docs/test-contract/iterator.md`（#13、#45）；证据见
// `docs/验证/1.1.10/iterator.md`。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

// 成员全返回 void 的 range（8 个访问器各一成员重载；调用计数用 mutable）。
struct void_member_range
{
  mutable int begin_calls;
  mutable int end_calls;
  mutable int cbegin_calls;
  mutable int cend_calls;
  mutable int rbegin_calls;
  mutable int rend_calls;
  mutable int crbegin_calls;
  mutable int crend_calls;

  void_member_range()
    : begin_calls(0), end_calls(0), cbegin_calls(0), cend_calls(0),
      rbegin_calls(0), rend_calls(0), crbegin_calls(0), crend_calls(0)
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

// 成员按值返回不完整类型的 range（类型不需要完整即可参与 decltype/探测）。
struct incomplete_element;
struct incomplete_member_range
{
  incomplete_element begin();
  incomplete_element end();
  incomplete_element begin() const;
  incomplete_element end() const;
  incomplete_element rbegin();
  incomplete_element rend();
  incomplete_element rbegin() const;
  incomplete_element rend() const;
};

// 成员返回引用的 range：非 const 成员返回 int*&，const 成员返回 int* const&。
struct ref_member_range
{
  int *data;
  int *last;

  int *&begin() { return data; }
  int *&end() { return last; }
  int *const &begin() const { return data; }
  int *const &end() const { return last; }
  int *&rbegin() { return data; }
  int *&rend() { return last; }
  int *const &rbegin() const { return data; }
  int *const &rend() const { return last; }
};

// 同时有嵌套 typedef 与成员：typedef 优先（既有 B9 语义）。
struct typedef_priority_range
{
  typedef int *iterator;
  long *begin();
  long *end();
};

// 仅 begin 成员的 range：begin 可命中但 end 无匹配（既有负向 #6 语义）。
struct begin_only_range
{
  int *data;
  int *begin() { return data; }
};

struct not_a_range
{
  int value;
};

struct probe_yes
{
  char pad[2];
};
struct probe_no
{
  char pad;
};

template <typename T>
struct type_tag
{
  typedef int type;
};

// 任意类型（含 void/引用/不完整类型）均可绑定到 type_tag<T>::type*。
template <typename T>
probe_yes has_begin(int,
                    typename type_tag<decltype(cxx14::begin(*(T *)0))>::type * = 0);
template <typename T>
probe_no has_begin(...);

template <typename T>
probe_yes has_end(int,
                  typename type_tag<decltype(cxx14::end(*(T *)0))>::type * = 0);
template <typename T>
probe_no has_end(...);

template <typename T>
probe_yes has_cbegin(int,
                     typename type_tag<decltype(cxx14::cbegin(*(const T *)0))>::type * = 0);
template <typename T>
probe_no has_cbegin(...);

template <typename T>
probe_yes has_crend(int,
                    typename type_tag<decltype(cxx14::crend(*(const T *)0))>::type * = 0);
template <typename T>
probe_no has_crend(...);

// --- 成员返回 void：decltype 精确为 void -----------------------------------

static_assert(
    std::is_same<decltype(cxx14::begin(*(void_member_range *)0)), void>::value,
    "1.1.10: 成员 begin() 返回 void 时 cxx14::begin 返回 void");
static_assert(
    std::is_same<decltype(cxx14::end(*(void_member_range *)0)), void>::value,
    "1.1.10: 成员 end() 返回 void 时 cxx14::end 返回 void");
static_assert(std::is_same<decltype(cxx14::cbegin(*(void_member_range *)0)),
                           void>::value,
              "1.1.10: 成员 const begin() 返回 void 时 cxx14::cbegin 返回 void");
static_assert(std::is_same<decltype(cxx14::cend(*(void_member_range *)0)),
                           void>::value,
              "1.1.10: 成员 const end() 返回 void 时 cxx14::cend 返回 void");
static_assert(std::is_same<decltype(cxx14::rbegin(*(void_member_range *)0)),
                           void>::value,
              "1.1.10: 成员 rbegin() 返回 void 时 cxx14::rbegin 返回 void");
static_assert(std::is_same<decltype(cxx14::rend(*(void_member_range *)0)),
                           void>::value,
              "1.1.10: 成员 rend() 返回 void 时 cxx14::rend 返回 void");
static_assert(std::is_same<decltype(cxx14::crbegin(*(void_member_range *)0)),
                           void>::value,
              "1.1.10: 成员 const rbegin() 返回 void 时 cxx14::crbegin 返回 void");
static_assert(std::is_same<decltype(cxx14::crend(*(void_member_range *)0)),
                           void>::value,
              "1.1.10: 成员 const rend() 返回 void 时 cxx14::crend 返回 void");

// --- 成员按值返回不完整类型：decltype 精确给出该类型且不要求完整 ----------

static_assert(
    std::is_same<decltype(cxx14::begin(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::begin 的 decltype 精确");
static_assert(
    std::is_same<decltype(cxx14::end(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::end 的 decltype 精确");
static_assert(
    std::is_same<decltype(cxx14::cbegin(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::cbegin 的 decltype 精确");
static_assert(
    std::is_same<decltype(cxx14::cend(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::cend 的 decltype 精确");
static_assert(
    std::is_same<decltype(cxx14::rbegin(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::rbegin 的 decltype 精确");
static_assert(
    std::is_same<decltype(cxx14::rend(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::rend 的 decltype 精确");
static_assert(
    std::is_same<decltype(cxx14::crbegin(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::crbegin 的 decltype 精确");
static_assert(
    std::is_same<decltype(cxx14::crend(*(incomplete_member_range *)0)),
                 incomplete_element>::value,
    "1.1.10: 成员按值返回不完整类型时 cxx14::crend 的 decltype 精确");

// SFINAE 探测：不完整返回类型可探测（不硬错误），非 range 仍为无匹配。
static_assert(sizeof(has_begin<incomplete_member_range>(0)) == 2,
              "1.1.10: 不完整按值返回的成员 begin 可被探测");
static_assert(sizeof(has_end<incomplete_member_range>(0)) == 2,
              "1.1.10: 不完整按值返回的成员 end 可被探测");
static_assert(sizeof(has_cbegin<incomplete_member_range>(0)) == 2,
              "1.1.10: 不完整按值返回的成员 const begin 可被探测");
static_assert(sizeof(has_crend<incomplete_member_range>(0)) == 2,
              "1.1.10: 不完整按值返回的成员 const rend 可被探测");
static_assert(sizeof(has_begin<void_member_range>(0)) == 2,
              "1.1.10: 返回 void 的成员 begin 可被探测");
static_assert(sizeof(has_crend<void_member_range>(0)) == 2,
              "1.1.10: 返回 void 的成员 const rend 可被探测");
static_assert(sizeof(has_begin<not_a_range>(0)) == 1,
              "B9: 非 range 的 cxx14::begin 保持 SFINAE 无匹配");
static_assert(sizeof(has_end<not_a_range>(0)) == 1,
              "B9: 非 range 的 cxx14::end 保持 SFINAE 无匹配");
static_assert(sizeof(has_begin<begin_only_range>(0)) == 2,
              "B9: 仅 begin 成员命中 begin");
static_assert(sizeof(has_end<begin_only_range>(0)) == 1,
              "B9: 缺 end 成员时 cxx14::end 保持无匹配");

// --- 成员返回引用：保留引用 -------------------------------------------------

static_assert(std::is_same<decltype(cxx14::begin(*(ref_member_range *)0)),
                           int *&>::value,
              "1.1.10: 成员 begin() 返回 int*& 时 decltype 保留引用");
static_assert(std::is_same<decltype(cxx14::end(*(ref_member_range *)0)),
                           int *&>::value,
              "1.1.10: 成员 end() 返回 int*& 时 decltype 保留引用");
static_assert(std::is_same<decltype(cxx14::cbegin(*(ref_member_range *)0)),
                           int *const &>::value,
              "1.1.10: 成员 const begin() 返回 int* const& 时 decltype 保留引用");
static_assert(std::is_same<decltype(cxx14::cend(*(ref_member_range *)0)),
                           int *const &>::value,
              "1.1.10: 成员 const end() 返回 int* const& 时 decltype 保留引用");
static_assert(std::is_same<decltype(cxx14::rbegin(*(ref_member_range *)0)),
                           int *&>::value,
              "1.1.10: 成员 rbegin() 返回 int*& 时 decltype 保留引用");
static_assert(std::is_same<decltype(cxx14::crbegin(*(ref_member_range *)0)),
                           int *const &>::value,
              "1.1.10: 成员 const rbegin() 返回 int* const& 时 decltype 保留引用");

// 嵌套 typedef 优先：即使成员 begin 返回 long*，返回类型取 typedef iterator。
static_assert(std::is_same<decltype(cxx14::begin(*(typedef_priority_range *)0)),
                           int *>::value,
              "B9: 嵌套 iterator typedef 优先于成员 begin 返回类型");
static_assert(std::is_same<decltype(cxx14::end(*(typedef_priority_range *)0)),
                           int *>::value,
              "B9: 嵌套 iterator typedef 优先于成员 end 返回类型");

} // namespace

// CONTRACT: iterator:45
// CONTRACT: iterator:28
TEST(IteratorCxx14RangeMemberTypes, VoidMemberReturnsAreCallableAndVoid)
{
  void_member_range nonconst;
  const void_member_range const_range = nonconst;

  cxx14::begin(nonconst);
  cxx14::end(nonconst);
  cxx14::rbegin(nonconst);
  cxx14::rend(nonconst);
  cxx14::cbegin(nonconst);
  cxx14::cend(nonconst);
  cxx14::crbegin(nonconst);
  cxx14::crend(nonconst);
  cxx14::begin(const_range);
  cxx14::end(const_range);
  cxx14::rbegin(const_range);
  cxx14::rend(const_range);
  cxx14::cbegin(const_range);
  cxx14::cend(const_range);
  cxx14::crbegin(const_range);
  cxx14::crend(const_range);

  // 非 const 对象：8 个访问器各命中一次非 const 成员或 const 成员（c*/cr*）。
  EXPECT_EQ(1, nonconst.begin_calls);
  EXPECT_EQ(1, nonconst.end_calls);
  EXPECT_EQ(1, nonconst.rbegin_calls);
  EXPECT_EQ(1, nonconst.rend_calls);
  EXPECT_EQ(1, nonconst.cbegin_calls);
  EXPECT_EQ(1, nonconst.cend_calls);
  EXPECT_EQ(1, nonconst.crbegin_calls);
  EXPECT_EQ(1, nonconst.crend_calls);
  EXPECT_EQ(0, const_range.begin_calls);
  EXPECT_EQ(0, const_range.end_calls);
  EXPECT_EQ(0, const_range.rbegin_calls);
  EXPECT_EQ(0, const_range.rend_calls);
  // const 对象：begin/end/rbegin/rend 也落到 const 成员重载。
  EXPECT_EQ(2, const_range.cbegin_calls);
  EXPECT_EQ(2, const_range.cend_calls);
  EXPECT_EQ(2, const_range.crbegin_calls);
  EXPECT_EQ(2, const_range.crend_calls);
  EXPECT_EQ(0, const_range.begin_calls);
  EXPECT_EQ(0, const_range.end_calls);
}

// CONTRACT: iterator:45
// CONTRACT: iterator:28
TEST(IteratorCxx14RangeMemberTypes, ReferenceMemberReturnsKeepReferenceAndValue)
{
  int values[3] = {11, 22, 33};
  ref_member_range range;
  range.data = values;
  range.last = values + 3;

  int *&b = cxx14::begin(range);
  int *&e = cxx14::end(range);
  int *&rb = cxx14::rbegin(range);
  int *&re = cxx14::rend(range);
  int *const &cb = cxx14::cbegin(range);
  int *const &ce = cxx14::cend(range);
  int *const &crb = cxx14::crbegin(range);
  int *const &cre = cxx14::crend(range);

  EXPECT_EQ(values, b);
  EXPECT_EQ(values + 3, e);
  EXPECT_EQ(values, rb);
  EXPECT_EQ(values + 3, re);
  EXPECT_EQ(values, cb);
  EXPECT_EQ(values + 3, ce);
  EXPECT_EQ(values, crb);
  EXPECT_EQ(values + 3, cre);

  // 引用语义：经返回引用改写成员。
  int other[3] = {44, 55, 66};
  cxx14::begin(range) = other;
  cxx14::end(range) = other + 3;
  EXPECT_EQ(other, range.data);
  EXPECT_EQ(other + 3, range.last);
  EXPECT_EQ(44, *cxx14::begin(range));
}

// CONTRACT: iterator:45
// CONTRACT: iterator:28
TEST(IteratorCxx14RangeMemberTypes, NonRangeAndMissingMembersStaySfinaeFriendly)
{
  not_a_range value;
  value.value = 1;
  static_assert(sizeof(has_begin<not_a_range>(0)) == 1,
                "非 range 不得命中 begin");
  static_assert(sizeof(has_end<not_a_range>(0)) == 1,
                "非 range 不得命中 end");
  EXPECT_EQ(1, value.value);

  begin_only_range only;
  int data[2] = {0, 0};
  only.data = data;
  EXPECT_EQ(data, cxx14::begin(only));
}
