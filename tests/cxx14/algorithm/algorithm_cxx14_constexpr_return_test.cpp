// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · C++14 标准模式 constexpr / auto / 返回类型契约断言（1.1.6 属性族审计）
//
// 口径：N4140 [alg.min.max] 与 GCC 6.4 libstdc++（_GLIBCXX14_CONSTEXPR）把
// min/max/minmax 及 min_element/max_element/minmax_element 声明为 constexpr；
// 其余 <algorithm>/<numeric> 公开 API 在 C++14 标准中均非 constexpr，但返回
// 类型（按值/按引用/迭代器/输出迭代器/void/bool/pair/函数对象/数值）各有约定。
// 本 TU 在 C++14 模式直接对拍宿主 std 的 constexpr 求值与运行期语义，并覆盖
// auto / decltype(auto) / 尾置返回类型的推导点；不写平台/编译器条件分支
// （tests/cxx14 目录规则：允许 std 对拍，禁测试侧宏）。
// 覆盖契约行：algorithm:79-84（min/max/min_element/max_element/minmax_element/minmax）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级），只经公开聚合头。

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>
#include <type_traits>
#include <utility>

namespace
{

// ---- 编译期数据与函数对象 ----

constexpr int kData[] = {3, 1, 4, 1, 5, 9, 2, 6};
constexpr int kExtremes[] = {0, -2147483647 - 1, 2147483647, 0};
constexpr int kA = 10;
constexpr int kB = 20;

struct ConstexprGreater
{
  constexpr bool operator()(int a, int b) const { return a > b; }
};

// 字面类型：验证 min/max/minmax 与 *_element 族对用户 constexpr 类型的
// constexpr 求值（constexpr 构造函数 + constexpr operator<）。
struct LiteralValue
{
  int value;
  constexpr LiteralValue(int x) : value(x) {}
  constexpr bool operator<(const LiteralValue& other) const
  {
    return value < other.value;
  }
};

constexpr LiteralValue kLiterals[] = {
    LiteralValue(7), LiteralValue(2), LiteralValue(9), LiteralValue(2)};

// ---- 运行期函数对象/引擎（用于返回类型与语义对拍） ----

struct CountingFunctor
{
  int calls;
  CountingFunctor() : calls(0) {}
  void operator()(int) { ++calls; }
};

struct IsOdd
{
  bool operator()(int x) const { return (x & 1) != 0; }
};

struct CountingGen
{
  int operator()() const { return 5; }
};

struct DoubleOp
{
  int operator()(int x) const { return x * 2; }
};

struct AddOp
{
  int operator()(int a, int b) const { return a + b; }
};

struct MulOp
{
  int operator()(int a, int b) const { return a * b; }
};

struct FixedEngine
{
  unsigned long operator()(unsigned long n) const
  {
    return n == 0 ? 0ul : 1ul % n;
  }
};

// 不可拷贝的 const 对象：验证 minmax 返回 pair<const T&, const T&>（C++14
// 语义）；若按值返回则要求可拷贝、此类型无法调用。
struct NonCopyable
{
  int value;
  explicit NonCopyable(int x) : value(x) {}
  NonCopyable(const NonCopyable&) = delete;
  NonCopyable& operator=(const NonCopyable&) = delete;
  bool operator<(const NonCopyable& other) const { return value < other.value; }
};

// ---- C++14 推导点：尾置返回类型 / auto 返回 / decltype(auto) 返回 ----
//
// 命名空间作用域 lambda：其返回类型推导结果与 TEST 体内调用点完全一致。

// 尾置返回类型：显式以 decltype 复述 API 的 pair<It, It> 返回类型。
const auto kTrailingMinmaxElement = [](const int* first, const int* last)
    -> decltype(cxx14::minmax_element(first, last))
{
  return cxx14::minmax_element(first, last);
};

// C++14 auto 返回类型推导：返回 pair<const T&, const T&> 不丢引用成员。
const auto kAutoMinmax = [](const int& a, const int& b)
{
  return cxx14::minmax(a, b);
};

// decltype(auto) 返回 + 引用绑定：自定义比较器路径同样保持 const T&。
const auto kDecltypeAutoMinmaxComp = [](const int& a, const int& b) -> decltype(auto)
{
  return cxx14::minmax(a, b, ConstexprGreater());
};

// ============================================================================
// 一、constexpr 求值（编译期断言）
// ============================================================================

// min / max（契约行 #79/#80；实现归属 detail/container/algorithm.hpp，跨模块 X-1）。
static_assert(cxx14::min(kA, kB) == 10, "min must be constexpr");
static_assert(cxx14::max(kA, kB) == 20, "max must be constexpr");
static_assert(cxx14::min(kA, kB) == std::min(kA, kB), "min vs std::min");
static_assert(cxx14::max(kA, kB) == std::max(kA, kB), "max vs std::max");
static_assert(cxx14::min(kA, kB, ConstexprGreater()) == 20,
              "min(comp) must be constexpr");
static_assert(cxx14::max(kA, kB, ConstexprGreater()) == 10,
              "max(comp) must be constexpr");
static_assert(cxx14::min(kA, kB, ConstexprGreater()) ==
                  std::min(kA, kB, ConstexprGreater()),
              "min(comp) vs std::min(comp)");
static_assert(cxx14::max(kA, kB, ConstexprGreater()) ==
                  std::max(kA, kB, ConstexprGreater()),
              "max(comp) vs std::max(comp)");

static_assert(cxx14::min(kLiterals[0], kLiterals[1]).value == 2,
              "min(literal type) must be constexpr");
static_assert(cxx14::max(kLiterals[0], kLiterals[1]).value == 7,
              "max(literal type) must be constexpr");

// minmax（契约行 #84）：返回 pair<const T&, const T&>，逐成员绑定实参对象。
constexpr cxx14::pair<const int&, const int&> kMinMax = cxx14::minmax(kA, kB);
static_assert(kMinMax.first == 10, "minmax.first");
static_assert(kMinMax.second == 20, "minmax.second");
static_assert(&kMinMax.first == &kA, "minmax.first must reference a");
static_assert(&kMinMax.second == &kB, "minmax.second must reference b");

constexpr cxx14::pair<const int&, const int&> kMinMaxGreater =
    cxx14::minmax(kA, kB, ConstexprGreater());
static_assert(kMinMaxGreater.first == 20, "minmax(comp).first");
static_assert(kMinMaxGreater.second == 10, "minmax(comp).second");
static_assert(&kMinMaxGreater.first == &kB,
              "minmax(comp).first must reference b");
static_assert(&kMinMaxGreater.second == &kA,
              "minmax(comp).second must reference a");

static_assert(cxx14::minmax(kA, kB).first == std::minmax(kA, kB).first,
              "minmax vs std::minmax first");
static_assert(cxx14::minmax(kA, kB).second == std::minmax(kA, kB).second,
              "minmax vs std::minmax second");
static_assert(cxx14::minmax(kA, kB, ConstexprGreater()).first ==
                  std::minmax(kA, kB, ConstexprGreater()).first,
              "minmax(comp) vs std::minmax(comp) first");
static_assert(cxx14::minmax(kA, kB, ConstexprGreater()).second ==
                  std::minmax(kA, kB, ConstexprGreater()).second,
              "minmax(comp) vs std::minmax(comp) second");

// min_element / max_element（契约行 #81/#82）。
constexpr const int* kMinElem = cxx14::min_element(kData, kData + 8);
static_assert(kMinElem == kData + 1, "min_element must be constexpr");
constexpr const int* kMaxElem = cxx14::max_element(kData, kData + 8);
static_assert(kMaxElem == kData + 5, "max_element must be constexpr");
constexpr const int* kMinElemGreater =
    cxx14::min_element(kData, kData + 8, ConstexprGreater());
static_assert(kMinElemGreater == kData + 5,
              "min_element(comp) must be constexpr");
constexpr const int* kMaxElemGreater =
    cxx14::max_element(kData, kData + 8, ConstexprGreater());
static_assert(kMaxElemGreater == kData + 1,
              "max_element(comp) must be constexpr");

static_assert(cxx14::min_element(kData, kData + 8) ==
                  std::min_element(kData, kData + 8),
              "min_element vs std::min_element");
static_assert(cxx14::max_element(kData, kData + 8) ==
                  std::max_element(kData, kData + 8),
              "max_element vs std::max_element");
static_assert(cxx14::min_element(kData, kData + 8, ConstexprGreater()) ==
                  std::min_element(kData, kData + 8, ConstexprGreater()),
              "min_element(comp) vs std::min_element(comp)");
static_assert(cxx14::max_element(kData, kData + 8, ConstexprGreater()) ==
                  std::max_element(kData, kData + 8, ConstexprGreater()),
              "max_element(comp) vs std::max_element(comp)");

// minmax_element（契约行 #83）：返回 pair<It, It>，并列时取首个最小、最后一个最大。
constexpr cxx14::pair<const int*, const int*> kMinMaxElem =
    cxx14::minmax_element(kData, kData + 8);
static_assert(kMinMaxElem.first == kData + 1, "minmax_element.first");
static_assert(kMinMaxElem.second == kData + 5, "minmax_element.second");
constexpr cxx14::pair<const int*, const int*> kMinMaxElemGreater =
    cxx14::minmax_element(kData, kData + 8, ConstexprGreater());
static_assert(kMinMaxElemGreater.first == kData + 5,
              "minmax_element(comp).first");
static_assert(kMinMaxElemGreater.second == kData + 3,
              "minmax_element(comp).second (last occurrence of minimum)");
static_assert(cxx14::minmax_element(kData, kData + 8).first ==
                  std::minmax_element(kData, kData + 8).first,
              "minmax_element vs std first");
static_assert(cxx14::minmax_element(kData, kData + 8).second ==
                  std::minmax_element(kData, kData + 8).second,
              "minmax_element vs std second");
static_assert(cxx14::minmax_element(kData, kData + 8, ConstexprGreater()).first ==
                  std::minmax_element(kData, kData + 8, ConstexprGreater()).first,
              "minmax_element(comp) vs std first");
static_assert(cxx14::minmax_element(kData, kData + 8, ConstexprGreater()).second ==
                  std::minmax_element(kData, kData + 8, ConstexprGreater()).second,
              "minmax_element(comp) vs std second");

// 空区间：全部返回 last（minmax_element 为 {last, last}）。
static_assert(cxx14::min_element(kData, kData) == kData,
              "min_element(empty) == last");
static_assert(cxx14::max_element(kData, kData) == kData,
              "max_element(empty) == last");
static_assert(cxx14::min_element(kData, kData, ConstexprGreater()) == kData,
              "min_element(empty, comp) == last");
static_assert(cxx14::max_element(kData, kData, ConstexprGreater()) == kData,
              "max_element(empty, comp) == last");
static_assert(cxx14::minmax_element(kData, kData).first == kData,
              "minmax_element(empty).first == last");
static_assert(cxx14::minmax_element(kData, kData).second == kData,
              "minmax_element(empty).second == last");
static_assert(cxx14::minmax_element(kData, kData, ConstexprGreater()).first == kData,
              "minmax_element(empty, comp).first == last");
static_assert(cxx14::minmax_element(kData, kData, ConstexprGreater()).second == kData,
              "minmax_element(empty, comp).second == last");

// 极端值与并列值：INT_MIN / INT_MAX 与重复 0；字面类型上的 constexpr 求值。
static_assert(cxx14::min_element(kExtremes, kExtremes + 4) == kExtremes + 1,
              "min_element extremes");
static_assert(cxx14::max_element(kExtremes, kExtremes + 4) == kExtremes + 2,
              "max_element extremes");
static_assert(cxx14::minmax_element(kExtremes, kExtremes + 4).first == kExtremes + 1,
              "minmax_element extremes first");
static_assert(cxx14::minmax_element(kExtremes, kExtremes + 4).second == kExtremes + 2,
              "minmax_element extremes second");
static_assert(cxx14::min_element(kLiterals, kLiterals + 4) == kLiterals + 1,
              "min_element literal type");
static_assert(cxx14::max_element(kLiterals, kLiterals + 4) == kLiterals + 2,
              "max_element literal type");
static_assert(cxx14::minmax_element(kLiterals, kLiterals + 4).first == kLiterals + 1,
              "minmax_element literal first");
static_assert(cxx14::minmax_element(kLiterals, kLiterals + 4).second == kLiterals + 2,
              "minmax_element literal second");

// ============================================================================
// 二、返回类型静态断言（契约行 #79-#84 + 全部公开返回族）
// ============================================================================

// #79-#84：min / max / min_element / max_element / minmax_element / minmax。
static_assert(std::is_same<decltype(cxx14::min(kA, kB)), const int&>::value,
              "min -> const T&");
static_assert(std::is_same<decltype(cxx14::max(kA, kB)), const int&>::value,
              "max -> const T&");
static_assert(std::is_same<decltype(cxx14::min(kA, kB, ConstexprGreater())),
                           const int&>::value,
              "min(comp) -> const T&");
static_assert(std::is_same<decltype(cxx14::max(kA, kB, ConstexprGreater())),
                           const int&>::value,
              "max(comp) -> const T&");
static_assert(std::is_same<decltype(cxx14::minmax(kA, kB)),
                           cxx14::pair<const int&, const int&>>::value,
              "minmax -> pair<const T&, const T&>");
static_assert(std::is_same<decltype(cxx14::minmax(kA, kB, ConstexprGreater())),
                           cxx14::pair<const int&, const int&>>::value,
              "minmax(comp) -> pair<const T&, const T&>");
static_assert(std::is_same<decltype(cxx14::min_element(kData, kData + 8)),
                           const int*>::value,
              "min_element -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::max_element(kData, kData + 8)),
                           const int*>::value,
              "max_element -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::minmax_element(kData, kData + 8)),
                           cxx14::pair<const int*, const int*>>::value,
              "minmax_element -> pair<It, It>");
static_assert(std::is_same<decltype(cxx14::min_element(
                               std::declval<int*>(), std::declval<int*>())),
                           int*>::value,
              "min_element mutable -> It");
static_assert(std::is_same<decltype(cxx14::max_element(
                               std::declval<int*>(), std::declval<int*>())),
                           int*>::value,
              "max_element mutable -> It");
static_assert(std::is_same<decltype(cxx14::minmax_element(
                               std::declval<int*>(), std::declval<int*>())),
                           cxx14::pair<int*, int*>>::value,
              "minmax_element mutable -> pair<It, It>");

// 函数对象返回、输出迭代器返回、迭代器返回、void 返回、pair 返回。
static_assert(std::is_same<decltype(cxx14::for_each(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<CountingFunctor>())),
                           CountingFunctor>::value,
              "for_each -> Function");
static_assert(std::is_same<decltype(std::for_each(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<CountingFunctor>())),
                           CountingFunctor>::value,
              "std::for_each -> Function (对拍)");
static_assert(std::is_same<decltype(cxx14::copy(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>())),
                           int*>::value,
              "copy -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::copy_if(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>(), std::declval<IsOdd>())),
                           int*>::value,
              "copy_if -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::transform(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>(), std::declval<DoubleOp>())),
                           int*>::value,
              "transform -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::generate_n(
                               std::declval<int*>(), 3, std::declval<CountingGen>())),
                           int*>::value,
              "generate_n -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::remove(
                               std::declval<int*>(), std::declval<int*>(), 3)),
                           int*>::value,
              "remove -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::unique(
                               std::declval<int*>(), std::declval<int*>())),
                           int*>::value,
              "unique -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::rotate(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<int*>())),
                           int*>::value,
              "rotate -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::reverse_copy(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<int*>())),
                           int*>::value,
              "reverse_copy -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::merge(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>())),
                           int*>::value,
              "merge -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::set_union(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>())),
                           int*>::value,
              "set_union -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::search(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), std::declval<const int*>())),
                           const int*>::value,
              "search -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::search_n(
                               std::declval<const int*>(), std::declval<const int*>(),
                               2, 3)),
                           const int*>::value,
              "search_n -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::find_end(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), std::declval<const int*>())),
                           const int*>::value,
              "find_end -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::find_first_of(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), std::declval<const int*>())),
                           const int*>::value,
              "find_first_of -> InputIterator");
static_assert(std::is_same<decltype(cxx14::lower_bound(
                               std::declval<const int*>(), std::declval<const int*>(), 3)),
                           const int*>::value,
              "lower_bound -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::upper_bound(
                               std::declval<const int*>(), std::declval<const int*>(), 3)),
                           const int*>::value,
              "upper_bound -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::equal_range(
                               std::declval<const int*>(), std::declval<const int*>(), 3)),
                           cxx14::pair<const int*, const int*>>::value,
              "equal_range -> pair<It, It>");
static_assert(std::is_same<decltype(cxx14::mismatch(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>())),
                           cxx14::pair<const int*, const int*>>::value,
              "mismatch -> pair<It1, It2>");
static_assert(std::is_same<decltype(cxx14::partition(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<IsOdd>())),
                           int*>::value,
              "partition -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::stable_partition(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<IsOdd>())),
                           int*>::value,
              "stable_partition -> ForwardIterator");
static_assert(std::is_same<decltype(cxx14::partition_copy(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<IsOdd>())),
                           cxx14::pair<int*, int*>>::value,
              "partition_copy -> pair<Out1, Out2>");

static_assert(std::is_same<decltype(cxx14::binary_search(
                               std::declval<const int*>(), std::declval<const int*>(), 3)),
                           bool>::value,
              "binary_search -> bool");
static_assert(std::is_same<decltype(cxx14::includes(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), std::declval<const int*>())),
                           bool>::value,
              "includes -> bool");
static_assert(std::is_same<decltype(cxx14::equal(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>())),
                           bool>::value,
              "equal -> bool");
static_assert(std::is_same<decltype(cxx14::is_partitioned(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<IsOdd>())),
                           bool>::value,
              "is_partitioned -> bool");
static_assert(std::is_same<decltype(cxx14::next_permutation(
                               std::declval<int*>(), std::declval<int*>())),
                           bool>::value,
              "next_permutation -> bool");

static_assert(std::is_same<decltype(cxx14::sort(
                               std::declval<int*>(), std::declval<int*>())),
                           void>::value,
              "sort -> void");
static_assert(std::is_same<decltype(cxx14::stable_sort(
                               std::declval<int*>(), std::declval<int*>())),
                           void>::value,
              "stable_sort -> void");
static_assert(std::is_same<decltype(cxx14::partial_sort(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<int*>())),
                           void>::value,
              "partial_sort -> void");
static_assert(std::is_same<decltype(cxx14::nth_element(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<int*>())),
                           void>::value,
              "nth_element -> void");
static_assert(std::is_same<decltype(cxx14::reverse(
                               std::declval<int*>(), std::declval<int*>())),
                           void>::value,
              "reverse -> void");
static_assert(std::is_same<decltype(cxx14::shuffle(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<FixedEngine&>())),
                           void>::value,
              "shuffle -> void");
static_assert(std::is_same<decltype(cxx14::generate(
                               std::declval<int*>(), std::declval<int*>(),
                               std::declval<CountingGen>())),
                           void>::value,
              "generate -> void");

// <numeric> 返回族。
static_assert(std::is_same<decltype(cxx14::accumulate(
                               std::declval<const int*>(), std::declval<const int*>(), 0)),
                           int>::value,
              "accumulate -> T");
static_assert(std::is_same<decltype(cxx14::accumulate(
                               std::declval<const int*>(), std::declval<const int*>(),
                               0, std::declval<AddOp>())),
                           int>::value,
              "accumulate(binop) -> T");
static_assert(std::is_same<decltype(cxx14::inner_product(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), 0)),
                           int>::value,
              "inner_product -> T");
static_assert(std::is_same<decltype(cxx14::inner_product(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<const int*>(), 0,
                               std::declval<AddOp>(), std::declval<MulOp>())),
                           int>::value,
              "inner_product(2 binops) -> T");
static_assert(std::is_same<decltype(cxx14::partial_sum(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>())),
                           int*>::value,
              "partial_sum -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::partial_sum(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>(), std::declval<AddOp>())),
                           int*>::value,
              "partial_sum(binop) -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::adjacent_difference(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>())),
                           int*>::value,
              "adjacent_difference -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::adjacent_difference(
                               std::declval<const int*>(), std::declval<const int*>(),
                               std::declval<int*>(), std::declval<AddOp>())),
                           int*>::value,
              "adjacent_difference(binop) -> OutputIterator");
static_assert(std::is_same<decltype(cxx14::iota(
                               std::declval<int*>(), std::declval<int*>(), 1)),
                           void>::value,
              "iota -> void");

// ============================================================================
// 三、运行期断言：编译期结果对拍 + 引用身份 + auto/decltype(auto) 推导
// ============================================================================

// CONTRACT: algorithm:79
// CONTRACT: algorithm:80
// CONTRACT: algorithm:81
// CONTRACT: algorithm:82
// CONTRACT: algorithm:83
// CONTRACT: algorithm:84
TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)
{
  // min / max：默认比较器与自定义比较器，返回值对拍。
  EXPECT_EQ(cxx14::min(kA, kB), std::min(kA, kB));
  EXPECT_EQ(cxx14::max(kA, kB), std::max(kA, kB));
  EXPECT_EQ(cxx14::min(kA, kB, ConstexprGreater()),
            std::min(kA, kB, ConstexprGreater()));
  EXPECT_EQ(cxx14::max(kA, kB, ConstexprGreater()),
            std::max(kA, kB, ConstexprGreater()));

  // minmax 返回 pair<const T&, const T&>：两个成员必须分别绑定实参对象本身。
  cxx14::pair<const int&, const int&> mm = cxx14::minmax(kA, kB);
  std::pair<const int&, const int&> smm = std::minmax(kA, kB);
  EXPECT_EQ(&mm.first, &kA);
  EXPECT_EQ(&mm.second, &kB);
  EXPECT_EQ(&smm.first, &kA);
  EXPECT_EQ(&smm.second, &kB);

  // 自定义比较器：Greater 语义下首成员为较大者。
  cxx14::pair<const int&, const int&> mmg =
      cxx14::minmax(kA, kB, ConstexprGreater());
  std::pair<const int&, const int&> smmg =
      std::minmax(kA, kB, ConstexprGreater());
  EXPECT_EQ(&mmg.first, &kB);
  EXPECT_EQ(&mmg.second, &kA);
  EXPECT_EQ(&smmg.first, &kB);
  EXPECT_EQ(&smmg.second, &kA);

  // 相等实参：两成员都绑定到同一对象。
  cxx14::pair<const int&, const int&> mmeq = cxx14::minmax(kA, kA);
  EXPECT_EQ(&mmeq.first, &kA);
  EXPECT_EQ(&mmeq.second, &kA);
  EXPECT_EQ(&cxx14::min(kA, kA), &kA);
  EXPECT_EQ(&cxx14::max(kA, kA), &kA);

  // 不可拷贝的 const 类型：按引用返回才可调用（C++14 语义）。
  const NonCopyable n1(1);
  const NonCopyable n2(2);
  cxx14::pair<const NonCopyable&, const NonCopyable&> nmm =
      cxx14::minmax(n1, n2);
  std::pair<const NonCopyable&, const NonCopyable&> snmm =
      std::minmax(n1, n2);
  EXPECT_EQ(&nmm.first, &n1);
  EXPECT_EQ(&nmm.second, &n2);
  EXPECT_EQ(&snmm.first, &n1);
  EXPECT_EQ(&snmm.second, &n2);
}

TEST(AlgorithmCxx14ConstexprReturn, ConstexprElementAlgorithms)
{
  // 默认比较器：结果与 std 对拍，min 取首个最小、max 取首个最大。
  EXPECT_EQ(cxx14::min_element(kData, kData + 8),
            std::min_element(kData, kData + 8));
  EXPECT_EQ(cxx14::max_element(kData, kData + 8),
            std::max_element(kData, kData + 8));

  auto mm = cxx14::minmax_element(kData, kData + 8);
  auto smm = std::minmax_element(kData, kData + 8);
  static_assert(std::is_same<decltype(mm), cxx14::pair<const int*, const int*>>::value,
                "minmax_element -> pair<It, It>");
  EXPECT_EQ(mm.first, smm.first);
  EXPECT_EQ(mm.second, smm.second);
  EXPECT_EQ(mm.first, kData + 1);
  EXPECT_EQ(mm.second, kData + 5);

  // 自定义比较器（Greater）：minmax_element 取 {最大, 最后出现的最小}。
  auto mmg = cxx14::minmax_element(kData, kData + 8, ConstexprGreater());
  auto smmg = std::minmax_element(kData, kData + 8, ConstexprGreater());
  EXPECT_EQ(mmg.first, smmg.first);
  EXPECT_EQ(mmg.second, smmg.second);
  EXPECT_EQ(mmg.first, kData + 5);
  EXPECT_EQ(mmg.second, kData + 3);

  // 并列值：字面类型上的运行期对拍（2 出现两次，min 取首个、max 取最后一个）。
  EXPECT_EQ(cxx14::min_element(kLiterals, kLiterals + 4),
            std::min_element(kLiterals, kLiterals + 4));
  EXPECT_EQ(cxx14::max_element(kLiterals, kLiterals + 4),
            std::max_element(kLiterals, kLiterals + 4));
  auto lmm = cxx14::minmax_element(kLiterals, kLiterals + 4);
  auto slmm = std::minmax_element(kLiterals, kLiterals + 4);
  EXPECT_EQ(lmm.first, kLiterals + 1);
  EXPECT_EQ(lmm.second, kLiterals + 2);
  EXPECT_EQ(lmm.first, slmm.first);
  EXPECT_EQ(lmm.second, slmm.second);

  // 空区间：全部返回 last（minmax_element 为 {last, last}）。
  EXPECT_EQ(cxx14::min_element(kData, kData), kData);
  EXPECT_EQ(cxx14::max_element(kData, kData), kData);
  EXPECT_EQ(cxx14::min_element(kData, kData, ConstexprGreater()), kData);
  EXPECT_EQ(cxx14::max_element(kData, kData, ConstexprGreater()), kData);
  auto emm = cxx14::minmax_element(kData, kData);
  EXPECT_EQ(emm.first, kData);
  EXPECT_EQ(emm.second, kData);
  auto emmg = cxx14::minmax_element(kData, kData, ConstexprGreater());
  EXPECT_EQ(emmg.first, kData);
  EXPECT_EQ(emmg.second, kData);

  // 极端值：INT_MIN / INT_MAX 与重复 0。
  EXPECT_EQ(cxx14::min_element(kExtremes, kExtremes + 4),
            std::min_element(kExtremes, kExtremes + 4));
  EXPECT_EQ(cxx14::max_element(kExtremes, kExtremes + 4),
            std::max_element(kExtremes, kExtremes + 4));
  auto emm2 = cxx14::minmax_element(kExtremes, kExtremes + 4);
  auto semm2 = std::minmax_element(kExtremes, kExtremes + 4);
  EXPECT_EQ(emm2.first, kExtremes + 1);
  EXPECT_EQ(emm2.second, kExtremes + 2);
  EXPECT_EQ(emm2.first, semm2.first);
  EXPECT_EQ(emm2.second, semm2.second);
}

TEST(AlgorithmCxx14ConstexprReturn, AutoAndDecltypeAutoDeduction)
{
  // auto 推导：迭代器返回族的类型不因 auto 而退化。
  auto it = cxx14::min_element(kData, kData + 8);
  static_assert(std::is_same<decltype(it), const int*>::value,
                "auto min_element -> const int*");
  EXPECT_EQ(it, kData + 1);

  auto mm = cxx14::minmax_element(kData, kData + 8);
  static_assert(std::is_same<decltype(mm), cxx14::pair<const int*, const int*>>::value,
                "auto minmax_element -> pair<It, It>");
  EXPECT_EQ(mm.first, kData + 1);
  EXPECT_EQ(mm.second, kData + 5);

  // decltype(auto) 保留引用：min 必须推导为 const int& 而非按值 int。
  decltype(auto) min_ref = cxx14::min(kA, kB);
  static_assert(std::is_same<decltype(min_ref), const int&>::value,
                "decltype(auto) min -> const int&");
  EXPECT_EQ(&min_ref, &kA);

  decltype(auto) max_ref = cxx14::max(kA, kB);
  static_assert(std::is_same<decltype(max_ref), const int&>::value,
                "decltype(auto) max -> const int&");
  EXPECT_EQ(&max_ref, &kB);

  // 尾置返回类型（命名空间作用域 lambda）：返回类型与 API 一致。
  static_assert(std::is_same<decltype(kTrailingMinmaxElement(kData, kData + 8)),
                             cxx14::pair<const int*, const int*>>::value,
                "trailing return minmax_element -> pair<It, It>");
  EXPECT_EQ(kTrailingMinmaxElement(kData, kData + 8).first, kData + 1);

  // C++14 auto 返回类型推导：pair 的两个引用成员保持绑定。
  static_assert(std::is_same<decltype(kAutoMinmax(kA, kB)),
                             cxx14::pair<const int&, const int&>>::value,
                "auto return minmax -> pair<const T&, const T&>");
  EXPECT_EQ(&kAutoMinmax(kA, kB).first, &kA);
  EXPECT_EQ(&kAutoMinmax(kA, kB).second, &kB);

  // decltype(auto) 返回 + 引用绑定：自定义比较器路径保持 const T&。
  static_assert(std::is_same<decltype(kDecltypeAutoMinmaxComp(kA, kB)),
                             cxx14::pair<const int&, const int&>>::value,
                "decltype(auto) return minmax(comp) -> pair<const T&, const T&>");
  EXPECT_EQ(&kDecltypeAutoMinmaxComp(kA, kB).first, &kB);
  EXPECT_EQ(&kDecltypeAutoMinmaxComp(kA, kB).second, &kA);

  // 函数对象按值返回：for_each 返回最终状态副本（对拍 std）。
  int vals[] = {1, 2, 3};
  CountingFunctor cf = cxx14::for_each(vals, vals + 3, CountingFunctor());
  CountingFunctor sf = std::for_each(vals, vals + 3, CountingFunctor());
  static_assert(std::is_same<decltype(cf), CountingFunctor>::value,
                "for_each -> Function");
  EXPECT_EQ(cf.calls, 3);
  EXPECT_EQ(sf.calls, 3);
}

TEST(AlgorithmCxx14ConstexprReturn, PairReturningFamilies)
{
  // equal_range / mismatch / partition_copy / minmax_element 的 pair 返回族。
  int sorted[] = {1, 3, 3, 5, 7};
  auto er = cxx14::equal_range(sorted, sorted + 5, 3);
  static_assert(std::is_same<decltype(er), cxx14::pair<int*, int*>>::value,
                "equal_range -> pair<It, It>");
  EXPECT_EQ(er.first, sorted + 1);
  EXPECT_EQ(er.second, sorted + 3);

  auto mmis = cxx14::mismatch(sorted, sorted + 5, sorted);
  static_assert(std::is_same<decltype(mmis), cxx14::pair<int*, int*>>::value,
                "mismatch -> pair<It1, It2>");
  EXPECT_EQ(mmis.first, sorted + 5);
  EXPECT_EQ(mmis.second, sorted + 5);

  int mixed[] = {1, 2, 3, 4, 5};
  int odds[5] = {0, 0, 0, 0, 0};
  int evens[5] = {0, 0, 0, 0, 0};
  int std_odds[5] = {0, 0, 0, 0, 0};
  int std_evens[5] = {0, 0, 0, 0, 0};
  auto pc = cxx14::partition_copy(mixed, mixed + 5, odds, evens, IsOdd());
  auto spc = std::partition_copy(mixed, mixed + 5, std_odds, std_evens, IsOdd());
  static_assert(std::is_same<decltype(pc), cxx14::pair<int*, int*>>::value,
                "partition_copy -> pair<Out1, Out2>");
  EXPECT_EQ(pc.first, odds + 3);
  EXPECT_EQ(pc.second, evens + 2);
  EXPECT_EQ(spc.first - std_odds, 3);
  EXPECT_EQ(spc.second - std_evens, 2);
  EXPECT_EQ(odds[0], 1);
  EXPECT_EQ(odds[1], 3);
  EXPECT_EQ(odds[2], 5);
  EXPECT_EQ(evens[0], 2);
  EXPECT_EQ(evens[1], 4);

  auto same = cxx14::minmax_element(mixed, mixed + 5);
  auto ssame = std::minmax_element(mixed, mixed + 5);
  EXPECT_EQ(same.first, ssame.first);
  EXPECT_EQ(same.second, ssame.second);

  // 排序/重排返回 void：以 auto 变量初始化验证表达式为 void 返回值。
  static_assert(std::is_same<decltype(cxx14::sort(mixed, mixed + 5)), void>::value,
                "sort -> void");
  static_assert(std::is_same<decltype(cxx14::reverse(mixed, mixed + 5)), void>::value,
                "reverse -> void");
  cxx14::reverse(mixed, mixed + 5);
  EXPECT_EQ(mixed[0], 5);
  EXPECT_EQ(mixed[4], 1);
  cxx14::sort(mixed, mixed + 5);
  EXPECT_EQ(mixed[0], 1);
  EXPECT_EQ(mixed[4], 5);
}

TEST(AlgorithmCxx14ConstexprReturn, NumericFamilies)
{
  int src[] = {1, 2, 3, 4};
  int dst[4] = {0, 0, 0, 0};
  int std_dst[4] = {0, 0, 0, 0};

  // accumulate：返回类型为初始值类型（此处 int），默认与自定义二元运算对拍。
  int acc = cxx14::accumulate(src, src + 4, 0);
  static_assert(std::is_same<decltype(acc), int>::value, "accumulate -> T");
  EXPECT_EQ(acc, 10);
  EXPECT_EQ(acc, std::accumulate(src, src + 4, 0));
  EXPECT_EQ(cxx14::accumulate(src, src + 4, 100, AddOp()),
            std::accumulate(src, src + 4, 100, AddOp()));

  // inner_product：返回类型为初始值类型，默认与双二元运算对拍。
  int ip = cxx14::inner_product(src, src + 4, src, 0);
  static_assert(std::is_same<decltype(ip), int>::value, "inner_product -> T");
  EXPECT_EQ(ip, 30);
  EXPECT_EQ(ip, std::inner_product(src, src + 4, src, 0));
  EXPECT_EQ(cxx14::inner_product(src, src + 4, src, 100, AddOp(), MulOp()),
            std::inner_product(src, src + 4, src, 100, AddOp(), MulOp()));

  // partial_sum：返回输出迭代器末尾，结果对拍 std（{1, 3, 6, 10}）。
  auto ps = cxx14::partial_sum(src, src + 4, dst);
  auto sps = std::partial_sum(src, src + 4, std_dst);
  static_assert(std::is_same<decltype(ps), int*>::value,
                "partial_sum -> OutputIterator");
  EXPECT_EQ(ps, dst + 4);
  EXPECT_EQ(sps, std_dst + 4);
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(dst[i], std_dst[i]);
  }
  EXPECT_EQ(dst[0], 1);
  EXPECT_EQ(dst[3], 10);

  // adjacent_difference：返回输出迭代器末尾，结果对拍 std（{1, 1, 1, 1}）。
  auto ad = cxx14::adjacent_difference(src, src + 4, dst);
  auto sad = std::adjacent_difference(src, src + 4, std_dst);
  static_assert(std::is_same<decltype(ad), int*>::value,
                "adjacent_difference -> OutputIterator");
  EXPECT_EQ(ad, dst + 4);
  EXPECT_EQ(sad, std_dst + 4);
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(dst[i], std_dst[i]);
  }
  EXPECT_EQ(dst[0], 1);
  EXPECT_EQ(dst[3], 1);

  // iota：返回 void，顺序填充（对拍 std 的结果数组）。
  int iota_arr[4] = {0, 0, 0, 0};
  int std_iota_arr[4] = {0, 0, 0, 0};
  EXPECT_TRUE((std::is_same<decltype(cxx14::iota(iota_arr, iota_arr + 4, 5)),
                            void>::value));
  cxx14::iota(iota_arr, iota_arr + 4, 5);
  std::iota(std_iota_arr, std_iota_arr + 4, 5);
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(iota_arr[i], std_iota_arr[i]);
  }
  EXPECT_EQ(iota_arr[0], 5);
  EXPECT_EQ(iota_arr[3], 8);

  // generate_n：返回输出迭代器末尾，填充 3 个元素。
  int gen_arr[3] = {0, 0, 0};
  auto g = cxx14::generate_n(gen_arr, 3, CountingGen());
  static_assert(std::is_same<decltype(g), int*>::value,
                "generate_n -> OutputIterator");
  EXPECT_EQ(g, gen_arr + 3);
  EXPECT_EQ(gen_arr[0], 5);
  EXPECT_EQ(gen_arr[1], 5);
  EXPECT_EQ(gen_arr[2], 5);
}

} // namespace
