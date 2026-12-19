// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container · C++14 标准模式测试（1.1.5 A 复审：noexcept/throw/异常规范）。
//
// 对拍口径：`noexcept(cxx14::<expr>)` 与 `noexcept(std::<expr>)` 在无条件
// noexcept 面上的缺口必须清零（P0）；C++14 为**条件** noexcept 的接口
// （swap 族、关联容器 / deque 的移动构造与移动赋值、list/forward_list/
// unordered_* 默认构造等）按 1.1.5 口径「默认省略 + 报告 B 类」保持
// 潜在可抛，用负向 `static_assert(!noexcept(...))` 守卫不得被误标为
// 无条件 throw()/noexcept（否则用户 functor/T 抛出会 terminate）。
//
// 覆盖条目（docs/验证/1.1.5/container.md）：
//   A-CONTAINER-1.1.5-001 deque::shrink_to_fit noexcept + 失败吞异常；
//   A-CONTAINER-1.1.5-002 _Hashtable 及 unordered_* 的 tag 移动构造 noexcept；
//   A-CONTAINER-1.1.5-003 list/forward_list 分配器构造与 tag 移动构造 noexcept；
//   A-CONTAINER-1.1.5-004 array/vector/vector<bool>/deque/list/forward_list/
//     map/set/unordered_* 的无条件观察器/访问器/clear/容量查询等 noexcept；
//   A-CONTAINER-1.1.5-005 detail/container/allocated_ptr.hpp 构造 noexcept。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）。只经公开
// 聚合头（allocated_ptr 经 container.hpp 传递可见，不直接包含 detail 头）。

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace
{

template <typename T>
using tag_of = cxx14::tag<T>;

// `std::declval` 简写：noexcept 语境不求值，仅需表达式合法。
using std::declval;

// ===========================================================================
// 1. 无条件 noexcept 正向静态断言（P0 修复面；对照 C++14 无条件 noexcept）
// ===========================================================================

// array：C++14 [array.overview] 观察器/迭代器/访问/swap 均带条件或无条件
// noexcept；其中 size/empty/max_size/begin..crend/front/back/data/operator[] 为
// 无条件 noexcept。
static_assert(noexcept(declval<cxx14::array<int, 3>&>().size()), "array::size");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().size()),
              "array::size const");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().max_size()),
              "array::max_size");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().empty()),
              "array::empty");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().begin()),
              "array::begin");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().begin()),
              "array::begin const");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().end()),
              "array::end");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().end()),
              "array::end const");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().rbegin()),
              "array::rbegin");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().rbegin()),
              "array::rbegin const");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().rend()),
              "array::rend");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().rend()),
              "array::rend const");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().cbegin()),
              "array::cbegin");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().cend()),
              "array::cend");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().crbegin()),
              "array::crbegin");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().crend()),
              "array::crend");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().front()),
              "array::front");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().front()),
              "array::front const");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().back()),
              "array::back");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().back()),
              "array::back const");
static_assert(noexcept(declval<cxx14::array<int, 3>&>().data()),
              "array::data");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>().data()),
              "array::data const");
static_assert(noexcept(declval<cxx14::array<int, 3>&>()[0]),
              "array::operator[]");
static_assert(noexcept(declval<const cxx14::array<int, 3>&>()[0]),
              "array::operator[] const");
// array::swap 在 C++14 为条件 noexcept（noexcept(swap(declval<T&>(), declval<T&>()))）→ B：保持
// 潜在可抛，负向守卫。
static_assert(!noexcept(declval<cxx14::array<int, 3>&>().swap(
                  declval<cxx14::array<int, 3>&>())),
              "array::swap must stay potentially-throwing (conditional)");

// vector / vector<bool>：1.1.5 P0 补 cbegin/cend/crbegin/crend throw()
// （C++14 无条件 noexcept 对位）。
#define CXX14_ASSERT_VECTOR_NOEXCEPT(Cls)                                     \
  static_assert(noexcept(declval<Cls&>().cbegin()), #Cls "::cbegin");         \
  static_assert(noexcept(declval<const Cls&>().cbegin()),                     \
                #Cls "::cbegin const");                                       \
  static_assert(noexcept(declval<Cls&>().cend()), #Cls "::cend");             \
  static_assert(noexcept(declval<const Cls&>().cend()), #Cls "::cend const"); \
  static_assert(noexcept(declval<Cls&>().crbegin()), #Cls "::crbegin");       \
  static_assert(noexcept(declval<const Cls&>().crbegin()),                    \
                #Cls "::crbegin const");                                      \
  static_assert(noexcept(declval<Cls&>().crend()), #Cls "::crend");           \
  static_assert(noexcept(declval<const Cls&>().crend()), #Cls "::crend const")

CXX14_ASSERT_VECTOR_NOEXCEPT(cxx14::vector<int>);
CXX14_ASSERT_VECTOR_NOEXCEPT(cxx14::vector<bool>);
#undef CXX14_ASSERT_VECTOR_NOEXCEPT

static_assert(noexcept(declval<cxx14::vector<int>&>().size()), "vector::size");
static_assert(noexcept(declval<cxx14::vector<int>&>().max_size()),
              "vector::max_size");
static_assert(noexcept(declval<cxx14::vector<int>&>().capacity()),
              "vector::capacity");
static_assert(noexcept(declval<cxx14::vector<int>&>().empty()),
              "vector::empty");
static_assert(noexcept(declval<cxx14::vector<int>&>().begin()), "vector::begin");
static_assert(noexcept(declval<cxx14::vector<int>&>().end()), "vector::end");
static_assert(noexcept(declval<cxx14::vector<int>&>().rbegin()),
              "vector::rbegin");
static_assert(noexcept(declval<cxx14::vector<int>&>().rend()), "vector::rend");
static_assert(noexcept(declval<cxx14::vector<int>&>().front()),
              "vector::front");
static_assert(noexcept(declval<cxx14::vector<int>&>().back()),
              "vector::back");
static_assert(noexcept(declval<cxx14::vector<int>&>().data()), "vector::data");
static_assert(noexcept(declval<cxx14::vector<int>&>().get_allocator()),
              "vector::get_allocator");
static_assert(noexcept(declval<cxx14::vector<int>&>().pop_back()),
              "vector::pop_back");
static_assert(noexcept(declval<cxx14::vector<int>&>().clear()),
              "vector::clear");
static_assert(noexcept(declval<cxx14::vector<int>&>().swap(
                  declval<cxx14::vector<int>&>())),
              "vector::swap");
static_assert(noexcept(declval<cxx14::vector<int>&>()[0]),
              "vector::operator[]");
static_assert(noexcept(declval<cxx14::vector<bool>&>().size()),
              "vector<bool>::size");
static_assert(noexcept(declval<cxx14::vector<bool>&>().empty()),
              "vector<bool>::empty");
// 注：C++14 [vector.bool] 仅把 get_allocator() 列为无条件 noexcept（其余
// 观察器随 [container.requirements] 为无条件 noexcept）；operator[] 按代理引用
// 语义未列入无条件 noexcept。当前 cxx14 两项均为非 noexcept：
//   * operator[]：与标准一致（std 亦为 0）；
//   * get_allocator()：标准要求 noexcept，当前 cxx14 与 std 均为 0，
//     属既有实现缺陷（非 1.1.5 引入；1.1.5 范围仅 container 模块，已在报告
//     登记并回报 lead 协调 memory/container 归属后另行修复）。
static_assert(noexcept(declval<cxx14::vector<bool>&>().clear()),
              "vector<bool>::clear");
static_assert(noexcept(declval<cxx14::vector<bool>&>().swap(
                  declval<cxx14::vector<bool>&>())),
              "vector<bool>::swap");
// at() 抛出 out_of_range，绝不 noexcept（负向守卫：不得误标）。
static_assert(!noexcept(declval<cxx14::vector<int>&>().at(0)),
              "vector::at must stay potentially-throwing");
static_assert(!noexcept(declval<cxx14::array<int, 3>&>().at(0)),
              "array::at must stay potentially-throwing");

// deque：C++14 无条件 noexcept 面（含 1.1.5 P0 的 shrink_to_fit）。
#define CXX14_ASSERT_DEQUE_NOEXCEPT(Ops)                                      \
  static_assert(noexcept(declval<cxx14::deque<int>&>().get_allocator()),      \
                "deque::get_allocator");                                      \
  static_assert(noexcept(declval<cxx14::deque<int>&>().begin()),              \
                "deque::begin");                                              \
  static_assert(noexcept(declval<const cxx14::deque<int>&>().begin()),        \
                "deque::begin const");                                        \
  static_assert(noexcept(declval<cxx14::deque<int>&>().end()), "deque::end"); \
  static_assert(noexcept(declval<cxx14::deque<int>&>().rbegin()),             \
                "deque::rbegin");                                             \
  static_assert(noexcept(declval<cxx14::deque<int>&>().rend()),               \
                "deque::rend");                                               \
  static_assert(noexcept(declval<const cxx14::deque<int>&>().cbegin()),       \
                "deque::cbegin");                                             \
  static_assert(noexcept(declval<const cxx14::deque<int>&>().cend()),         \
                "deque::cend");                                               \
  static_assert(noexcept(declval<const cxx14::deque<int>&>().crbegin()),      \
                "deque::crbegin");                                            \
  static_assert(noexcept(declval<const cxx14::deque<int>&>().crend()),        \
                "deque::crend");                                              \
  static_assert(noexcept(declval<cxx14::deque<int>&>().size()),               \
                "deque::size");                                               \
  static_assert(noexcept(declval<cxx14::deque<int>&>().max_size()),           \
                "deque::max_size");                                           \
  static_assert(noexcept(declval<cxx14::deque<int>&>().empty()),              \
                "deque::empty");                                              \
  static_assert(noexcept(declval<cxx14::deque<int>&>().front()),              \
                "deque::front");                                              \
  static_assert(noexcept(declval<const cxx14::deque<int>&>().front()),        \
                "deque::front const");                                        \
  static_assert(noexcept(declval<cxx14::deque<int>&>().back()),               \
                "deque::back");                                               \
  static_assert(noexcept(declval<const cxx14::deque<int>&>().back()),         \
                "deque::back const");                                         \
  static_assert(noexcept(declval<cxx14::deque<int>&>().pop_front()),          \
                "deque::pop_front");                                          \
  static_assert(noexcept(declval<cxx14::deque<int>&>().pop_back()),           \
                "deque::pop_back");                                           \
  static_assert(noexcept(declval<cxx14::deque<int>&>().clear()),              \
                "deque::clear");                                              \
  static_assert(noexcept(declval<cxx14::deque<int>&>().swap(                  \
                    declval<cxx14::deque<int>&>())),                          \
                "deque::swap");                                               \
  static_assert(noexcept(declval<cxx14::deque<int>&>()[0]),                   \
                "deque::operator[]");                                         \
  static_assert(noexcept(declval<cxx14::deque<int>&>().shrink_to_fit()),      \
                "deque::shrink_to_fit");                                      \
  Ops

CXX14_ASSERT_DEQUE_NOEXCEPT(;)
#undef CXX14_ASSERT_DEQUE_NOEXCEPT
// 注：deque 的移动构造在 C++14 非无条件 noexcept（std::deque 移动构造亦非
// noexcept）→ B，不纳入正向断言。
static_assert(!std::is_nothrow_constructible<cxx14::deque<int>,
                                             tag_of<cxx14::deque<int>>>::value,
              "deque tag move ctor must stay potentially-throwing");

// list：无条件 noexcept 面（get_allocator/迭代器/size/empty/front/back/pop/
// clear/swap/reverse/splice）+ 1.1.5 P0 的分配器构造与 tag 移动构造（A-003）。
static_assert(noexcept(declval<cxx14::list<int>&>().get_allocator()),
              "list::get_allocator");
static_assert(noexcept(declval<cxx14::list<int>&>().begin()), "list::begin");
static_assert(noexcept(declval<cxx14::list<int>&>().end()), "list::end");
static_assert(noexcept(declval<cxx14::list<int>&>().rbegin()), "list::rbegin");
static_assert(noexcept(declval<cxx14::list<int>&>().rend()), "list::rend");
static_assert(noexcept(declval<const cxx14::list<int>&>().cbegin()),
              "list::cbegin");
static_assert(noexcept(declval<const cxx14::list<int>&>().cend()),
              "list::cend");
static_assert(noexcept(declval<const cxx14::list<int>&>().crbegin()),
              "list::crbegin");
static_assert(noexcept(declval<const cxx14::list<int>&>().crend()),
              "list::crend");
static_assert(noexcept(declval<cxx14::list<int>&>().size()), "list::size");
static_assert(noexcept(declval<cxx14::list<int>&>().max_size()),
              "list::max_size");
static_assert(noexcept(declval<cxx14::list<int>&>().empty()), "list::empty");
static_assert(noexcept(declval<cxx14::list<int>&>().front()), "list::front");
static_assert(noexcept(declval<cxx14::list<int>&>().back()), "list::back");
static_assert(noexcept(declval<cxx14::list<int>&>().pop_front()),
              "list::pop_front");
static_assert(noexcept(declval<cxx14::list<int>&>().pop_back()),
              "list::pop_back");
static_assert(noexcept(declval<cxx14::list<int>&>().clear()), "list::clear");
static_assert(noexcept(declval<cxx14::list<int>&>().reverse()),
              "list::reverse");
static_assert(noexcept(declval<cxx14::list<int>&>().swap(
                  declval<cxx14::list<int>&>())),
              "list::swap");
static_assert(noexcept(declval<cxx14::list<int>&>().splice(
                  declval<cxx14::list<int>::const_iterator>(),
                  declval<cxx14::list<int>&>())),
              "list::splice");
static_assert(noexcept(declval<cxx14::list<int>&>().splice(
                  declval<cxx14::list<int>::const_iterator>(),
                  declval<cxx14::list<int>&>(),
                  declval<cxx14::list<int>::const_iterator>())),
              "list::splice single");
static_assert(noexcept(declval<cxx14::list<int>&>().splice(
                  declval<cxx14::list<int>::const_iterator>(),
                  declval<cxx14::list<int>&>(),
                  declval<cxx14::list<int>::const_iterator>(),
                  declval<cxx14::list<int>::const_iterator>())),
              "list::splice range");
static_assert(std::is_nothrow_constructible<cxx14::list<int>,
                                            cxx14::container::allocator<int>>::value,
              "list allocator ctor");
static_assert(std::is_nothrow_constructible<cxx14::list<int>,
                                            tag_of<cxx14::list<int>>>::value,
              "list tag move ctor");
// list 默认构造在 C++14 为条件 noexcept（分配器默认构造）→ B。
static_assert(!std::is_nothrow_default_constructible<cxx14::list<int>>::value,
              "list default ctor must stay potentially-throwing (conditional)");

// forward_list：无条件 noexcept 面 + 1.1.5 P0 分配器构造与 tag 移动构造。
static_assert(noexcept(declval<cxx14::forward_list<int>&>().get_allocator()),
              "forward_list::get_allocator");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().before_begin()),
              "forward_list::before_begin");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().begin()),
              "forward_list::begin");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().end()),
              "forward_list::end");
static_assert(noexcept(declval<const cxx14::forward_list<int>&>().cbegin()),
              "forward_list::cbegin");
static_assert(noexcept(declval<const cxx14::forward_list<int>&>().cend()),
              "forward_list::cend");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().empty()),
              "forward_list::empty");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().max_size()),
              "forward_list::max_size");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().clear()),
              "forward_list::clear");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().reverse()),
              "forward_list::reverse");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().swap(
                  declval<cxx14::forward_list<int>&>())),
              "forward_list::swap");
static_assert(noexcept(declval<cxx14::forward_list<int>&>().splice_after(
                  declval<cxx14::forward_list<int>::const_iterator>(),
                  declval<cxx14::forward_list<int>&>())),
              "forward_list::splice_after");
static_assert(std::is_nothrow_constructible<
                  cxx14::forward_list<int>, cxx14::container::allocator<int>>::value,
              "forward_list allocator ctor");
static_assert(std::is_nothrow_constructible<
                  cxx14::forward_list<int>, tag_of<cxx14::forward_list<int>>>::value,
              "forward_list tag move ctor");
static_assert(
    !std::is_nothrow_default_constructible<cxx14::forward_list<int>>::value,
    "forward_list default ctor must stay potentially-throwing (conditional)");

// 关联容器（map/multimap/set/multiset）：无条件 noexcept 面 + 负向守卫。
#define CXX14_ASSERT_ASSOC_NOEXCEPT(Cls)                                      \
  static_assert(noexcept(declval<Cls&>().get_allocator()),                    \
                #Cls "::get_allocator");                                      \
  static_assert(noexcept(declval<Cls&>().begin()), #Cls "::begin");           \
  static_assert(noexcept(declval<const Cls&>().begin()),                      \
                #Cls "::begin const");                                        \
  static_assert(noexcept(declval<Cls&>().end()), #Cls "::end");               \
  static_assert(noexcept(declval<Cls&>().rbegin()), #Cls "::rbegin");         \
  static_assert(noexcept(declval<Cls&>().rend()), #Cls "::rend");             \
  static_assert(noexcept(declval<const Cls&>().cbegin()), #Cls "::cbegin");   \
  static_assert(noexcept(declval<const Cls&>().cend()), #Cls "::cend");       \
  static_assert(noexcept(declval<const Cls&>().crbegin()), #Cls "::crbegin"); \
  static_assert(noexcept(declval<const Cls&>().crend()), #Cls "::crend");     \
  static_assert(noexcept(declval<Cls&>().size()), #Cls "::size");             \
  static_assert(noexcept(declval<Cls&>().max_size()), #Cls "::max_size");     \
  static_assert(noexcept(declval<Cls&>().empty()), #Cls "::empty");           \
  static_assert(noexcept(declval<Cls&>().clear()), #Cls "::clear")

#define CXX14_ASSERT_ASSOC_SWAP_NOT_NOEXCEPT(Cls)                             \
  static_assert(!noexcept(declval<Cls&>().swap(declval<Cls&>())),             \
                #Cls "::swap must stay potentially-throwing (conditional)")

typedef cxx14::map<int, int> IntMap;
typedef cxx14::multimap<int, int> IntMultiMap;
typedef cxx14::set<int> IntSet;
typedef cxx14::multiset<int> IntMultiSet;
CXX14_ASSERT_ASSOC_NOEXCEPT(IntMap);
CXX14_ASSERT_ASSOC_NOEXCEPT(IntMultiMap);
CXX14_ASSERT_ASSOC_NOEXCEPT(IntSet);
CXX14_ASSERT_ASSOC_NOEXCEPT(IntMultiSet);
#undef CXX14_ASSERT_ASSOC_NOEXCEPT

CXX14_ASSERT_ASSOC_SWAP_NOT_NOEXCEPT(IntMap);
CXX14_ASSERT_ASSOC_SWAP_NOT_NOEXCEPT(IntMultiMap);
CXX14_ASSERT_ASSOC_SWAP_NOT_NOEXCEPT(IntSet);
CXX14_ASSERT_ASSOC_SWAP_NOT_NOEXCEPT(IntMultiSet);
#undef CXX14_ASSERT_ASSOC_SWAP_NOT_NOEXCEPT
// map/set 的移动构造在 C++14 为条件 noexcept（Compare 拷贝）→ B：不得误标。
static_assert(!std::is_nothrow_constructible<
                  cxx14::map<int, int>, tag_of<cxx14::map<int, int>>>::value,
              "map tag move ctor must stay potentially-throwing (conditional)");
static_assert(!std::is_nothrow_constructible<
                  cxx14::set<int>, tag_of<cxx14::set<int>>>::value,
              "set tag move ctor must stay potentially-throwing (conditional)");

// 无序关联容器：无条件 noexcept 面 + 负向守卫 + 1.1.5 P0 tag 移动构造（A-002）。
#define CXX14_ASSERT_UNORDERED_NOEXCEPT(Cls)                                  \
  static_assert(noexcept(declval<Cls&>().get_allocator()),                    \
                #Cls "::get_allocator");                                      \
  static_assert(noexcept(declval<Cls&>().begin()), #Cls "::begin");           \
  static_assert(noexcept(declval<const Cls&>().begin()),                      \
                #Cls "::begin const");                                        \
  static_assert(noexcept(declval<Cls&>().end()), #Cls "::end");               \
  static_assert(noexcept(declval<const Cls&>().cbegin()), #Cls "::cbegin");   \
  static_assert(noexcept(declval<const Cls&>().cend()), #Cls "::cend");       \
  static_assert(noexcept(declval<Cls&>().size()), #Cls "::size");             \
  static_assert(noexcept(declval<Cls&>().max_size()), #Cls "::max_size");     \
  static_assert(noexcept(declval<Cls&>().empty()), #Cls "::empty");           \
  static_assert(noexcept(declval<Cls&>().clear()), #Cls "::clear");           \
  static_assert(noexcept(declval<Cls&>().bucket_count()),                     \
                #Cls "::bucket_count");                                       \
  static_assert(noexcept(declval<Cls&>().max_bucket_count()),                 \
                #Cls "::max_bucket_count");                                   \
  static_assert(noexcept(declval<Cls&>().load_factor()),                      \
                #Cls "::load_factor");                                        \
  static_assert(noexcept(declval<Cls&>().max_load_factor()),                  \
                #Cls "::max_load_factor");                                    \
  static_assert(std::is_nothrow_constructible<Cls, tag_of<Cls>>::value,       \
                #Cls " tag move ctor");                                       \
  static_assert(!noexcept(declval<Cls&>().swap(declval<Cls&>())),             \
                #Cls "::swap must stay potentially-throwing (conditional)")

typedef cxx14::unordered_map<int, int> IntUMap;
typedef cxx14::unordered_multimap<int, int> IntUMultiMap;
typedef cxx14::unordered_set<int> IntUSet;
typedef cxx14::unordered_multiset<int> IntUMultiSet;
CXX14_ASSERT_UNORDERED_NOEXCEPT(IntUMap);
CXX14_ASSERT_UNORDERED_NOEXCEPT(IntUMultiMap);
CXX14_ASSERT_UNORDERED_NOEXCEPT(IntUSet);
CXX14_ASSERT_UNORDERED_NOEXCEPT(IntUMultiSet);
#undef CXX14_ASSERT_UNORDERED_NOEXCEPT

// 容器适配器：swap 在 C++14 标准为条件 noexcept（__is_nothrow_swappable）→ B。
static_assert(!noexcept(declval<cxx14::stack<int>&>().swap(
                  declval<cxx14::stack<int>&>())),
              "stack::swap must stay potentially-throwing (conditional)");
static_assert(!noexcept(declval<cxx14::queue<int>&>().swap(
                  declval<cxx14::queue<int>&>())),
              "queue::swap must stay potentially-throwing (conditional)");
static_assert(!noexcept(declval<cxx14::priority_queue<int>&>().swap(
                  declval<cxx14::priority_queue<int>&>())),
              "priority_queue::swap must stay potentially-throwing (conditional)");

// allocated_ptr：1.1.5 P0 A-005，契约无条件 noexcept。
// （经 container.hpp 传递可见；不直接包含 detail 头。）
typedef cxx14::detail::container::__allocated_ptr<
    cxx14::container::allocator<int> >
    AllocatedPtr;
static_assert(noexcept(AllocatedPtr(declval<cxx14::container::allocator<int>&>(),
                                    static_cast<int*>(0))),
              "allocated_ptr raw ctor");
static_assert(std::is_nothrow_constructible<AllocatedPtr, const AllocatedPtr&>::value,
              "allocated_ptr takeover copy ctor");
// 模板 `_Ptr` 构造非无条件 noexcept（pointer_traits::pointer_to 可能抛）→
// 保持潜在可抛（负向守卫，A-005 说明）。
static_assert(!std::is_nothrow_constructible<
                  AllocatedPtr, cxx14::container::allocator<int>&,
                  const AllocatedPtr&>::value,
              "allocated_ptr template _Ptr ctor must stay potentially-throwing");

// ===========================================================================
// 2. 运行期：无条件 throw() 体内不得有可抛用户操作（异常传播/吞异常语义）
// ===========================================================================

struct ArmedLess
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  bool operator()(int a, int b) const
  {
    if (armed())
      throw std::runtime_error("ArmedLess: compare");
    return a < b;
  }
};

struct ArmedHash
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  std::size_t operator()(int key) const
  {
    if (armed())
      throw std::runtime_error("ArmedHash: hash");
    return static_cast<std::size_t>(key);
  }
};

struct ArmedSwap
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  int value;
  ArmedSwap(int v = 0) : value(v) { }
  ArmedSwap(const ArmedSwap& o) : value(o.value)
  {
    if (armed())
      throw std::runtime_error("ArmedSwap: copy");
  }
  ArmedSwap& operator=(const ArmedSwap& o)
  {
    if (armed())
      throw std::runtime_error("ArmedSwap: assign");
    value = o.value;
    return *this;
  }
  void swap(ArmedSwap& o)
  {
    if (armed())
      throw std::runtime_error("ArmedSwap: swap");
    int t = value;
    value = o.value;
    o.value = t;
  }
};

TEST(ContainerNoexceptCxx14A, ThrowingComparatorInMapInsertPropagates)
{
  // map::insert 依赖比较器；误标 throw() 会让用户比较器抛出 -> terminate。
  ArmedLess::armed() = false;
  cxx14::map<int, int, ArmedLess> m;
  m.insert(std::make_pair(1, 10));
  ArmedLess::armed() = true;
  bool threw = false;
  try
    {
      m.insert(std::make_pair(2, 20));
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedLess::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
}

TEST(ContainerNoexceptCxx14A, ThrowingHashInUnorderedInsertPropagates)
{
  ArmedHash::armed() = false;
  cxx14::unordered_map<int, int, ArmedHash> m;
  m.insert(std::make_pair(1, 10));
  ArmedHash::armed() = true;
  bool threw = false;
  try
    {
      m.insert(std::make_pair(2, 20));
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedHash::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
}

TEST(ContainerNoexceptCxx14A, ThrowingElementSwapInArrayPropagates)
{
  // array::swap 为条件 noexcept（B：未标 throw()）；元素 swap 抛出应传播。
  ArmedSwap::armed() = false;
  cxx14::array<ArmedSwap, 2> a = {{ArmedSwap(1), ArmedSwap(2)}};
  cxx14::array<ArmedSwap, 2> b = {{ArmedSwap(3), ArmedSwap(4)}};
  ArmedSwap::armed() = true;
  bool threw = false;
  try
    {
      a.swap(b);
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedSwap::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(2), a.size());
}

// ===========================================================================
// 3. 运行期：tag 移动构造 O(1) 窃取与源对象可复用（C++14 模式再验证）
// ===========================================================================

TEST(ContainerNoexceptCxx14A, TagMoveStealsNodesAndBucketsCxx14Mode)
{
  cxx14::list<int> l;
  for (int i = 0; i < 4; ++i)
    l.push_back(i);
  cxx14::list<int> moved(cxx14::move(l));
  EXPECT_TRUE(l.empty());
  EXPECT_EQ(static_cast<std::size_t>(4), moved.size());
  EXPECT_EQ(0, moved.front());
  EXPECT_EQ(3, moved.back());
  l.push_back(9);
  EXPECT_EQ(9, l.front());

  cxx14::unordered_map<int, int> m;
  for (int i = 0; i < 30; ++i)
    m.insert(std::make_pair(i, i * 2));
  const std::size_t bc = m.bucket_count();
  cxx14::unordered_map<int, int> moved_map(cxx14::move(m));
  EXPECT_EQ(bc, moved_map.bucket_count());
  EXPECT_EQ(static_cast<std::size_t>(30), moved_map.size());
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), m.bucket_count());
  m.insert(std::make_pair(7, 14));
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
  EXPECT_EQ(14, moved_map.find(7)->second);
}

} // namespace
