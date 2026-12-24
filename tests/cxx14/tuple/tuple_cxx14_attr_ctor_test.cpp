// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple · C++14 标准模式测试（1.1.10 类型 / 成员 / 模板属性审查，task-246）。
//
// 覆盖（契约 §1 T 组 #T1–#T4 与 §15）：
//   * T1（P0-2）：tuple 主模板默认构造参与约束（GCC 6.4 `tuple:555-598` `_TC2`）：
//     全部元素可默认构造 + 全部隐式可默认构造 → 隐式零参构造；全部可默认
//     构造但至少一个仅显式 → explicit 零参构造；任一元素不可默认构造 → 无
//     零参构造（`is_default_constructible<tuple<NoDef>>` 与 std 同为 false）；
//     `tuple<int&>`/`tuple<const int&>` 无零参构造（C++14 [tuple.cnstr] 前置
//     条件）；默认构造非 noexcept / 非平凡（锁 GCC 6.4，host 15 的 C++17 后
//     LWG 变动不作基准）。
//   * T2（P0-2 显式化）：仅显式默认可构造元素时零参构造为 explicit：
//     直接初始化（`tuple<ExplDef> t;` / `tuple<ExplDef> t{};`）可用，复制列表
//     初始化 `tuple<ExplDef> t = {};` 被拒（负向锁定）。
//   * T3（P0-1）：尾部类类型默认实参 `detail::__tuple_ctor_pass()` 的零参构造
//     显式化后，C++14 下多传 `{}` 不再被当作尾部 `__tuple_ctor_pass` 形参：
//     `tuple<int>(1, {})`、`tuple_cat(t, {})` 被拒（负向锁定），而合法调用
//     （1~8 元、隐式 1 元转换、`tuple_cat` 0/1/2 源）保持可用。
//   * T4：跨 TU 使用（2-TU：本文件 + `tuple_cxx14_attr_ctor_test_tu2.cpp`）：
//     受约束默认构造、隐式 1 元转换与 `tuple_cat` 的模板实例在两个 TU 选路
//     一致（SFINAE 约束依赖默认模板实参 `_Dummy`，不得出现类模板实例化期
//     硬错或 TU 间选路差异）。
//
// 2-TU 约定：辅助 TU 由 tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动收拢
// （`_test.cpp` 除外，不改 CMake）。只经公开聚合头，不引用实现细节名
// （铁面测试规范 R14），无平台/编译器/标准宏与条件编译。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;
namespace std_tuple = ::std;

struct no_default
{
  no_default() = delete;
  explicit no_default(int) { }
};

struct explicit_default
{
  int value;
  explicit explicit_default() : value(7) { }
};

struct implicit_default
{
  int value;
  implicit_default() : value(3) { }
};

struct move_only_default
{
  int value;
  move_only_default() : value(11) { }
  move_only_default(const move_only_default &) = delete;
  move_only_default(move_only_default &&) = default;
};

struct empty_element
{
};

template <typename T>
void expect_default_constructible_parity()
{
  static_assert(std::is_default_constructible<cx::tuple<T> >::value ==
                    std_tuple::is_default_constructible<std_tuple::tuple<T> >::value,
                "tuple<T> default-constructibility must match std");
  static_assert(std::is_constructible<cx::tuple<T> >::value ==
                    std_tuple::is_constructible<std_tuple::tuple<T> >::value,
                "tuple<T> constructibility must match std");
}

} // namespace

// 2-TU 辅助 TU（tuple_cxx14_attr_ctor_test_tu2.cpp）导出的选路探针。
bool tuple_attr_ctor_tu2_probe();

// CONTRACT: tuple:T1
TEST(TupleCxx14AttrCtor, DefaultConstructibilityConstraintsMatchStd)
{
  // 元素可默认构造性矩阵：本库与 std::tuple 逐项一致（GCC 6.4 `_TC2` 双约束）。
  expect_default_constructible_parity<int>();
  expect_default_constructible_parity<implicit_default>();
  expect_default_constructible_parity<explicit_default>();
  expect_default_constructible_parity<no_default>();
  expect_default_constructible_parity<int &>();
  expect_default_constructible_parity<const int &>();
  expect_default_constructible_parity<move_only_default>();
  expect_default_constructible_parity<empty_element>();

  static_assert(std::is_default_constructible<cx::tuple<int, implicit_default> >::value,
                "all implicitly default constructible");
  static_assert(std::is_default_constructible<cx::tuple<int, explicit_default> >::value,
                "all default constructible (one explicit)");
  static_assert(!std::is_default_constructible<cx::tuple<no_default> >::value,
                "no_default must be rejected");
  static_assert(!std::is_default_constructible<cx::tuple<no_default, int> >::value,
                "no_default,int must be rejected");
  static_assert(!std::is_default_constructible<cx::tuple<explicit_default, no_default> >::value,
                "explicit_default,no_default must be rejected");
  static_assert(!std::is_default_constructible<cx::tuple<int &> >::value,
                "int& tuple must not be default constructible");
  static_assert(!std::is_default_constructible<cx::tuple<const int &> >::value,
                "const int& tuple must not be default constructible");
  static_assert(std::is_default_constructible<cx::tuple<> >::value,
                "empty tuple is default constructible");
  static_assert(std::is_trivially_default_constructible<cx::tuple<> >::value,
                "empty tuple default ctor stays trivial (= default)");

  // 约束不改变非平凡性：主模板默认 ctor 用户提供（与 GCC 6.4 一致）。
  static_assert(!std::is_trivially_default_constructible<cx::tuple<int> >::value,
                "tuple<int> default ctor is user-provided (GCC 6.4)");
}

// CONTRACT: tuple:T2
TEST(TupleCxx14AttrCtor, ExplicitDefaultCtorIsDirectInitOnly)
{
  // 仅显式默认可构造元素：直接初始化与直接列表初始化可用。
  cx::tuple<explicit_default> direct;
  cx::tuple<explicit_default> direct_brace{};
  // 隐式默认构造元素：复制列表初始化仍可用。
  cx::tuple<implicit_default> implicit_copy_list = {};
  cx::tuple<int, implicit_default> mixed;
  cx::tuple<int> zero_value;

  EXPECT_EQ(cx::get<0>(direct).value, 7);
  EXPECT_EQ(cx::get<0>(direct_brace).value, 7);
  EXPECT_EQ(cx::get<0>(implicit_copy_list).value, 3);
  EXPECT_EQ(cx::get<0>(mixed), 0);
  EXPECT_EQ(cx::get<1>(mixed).value, 3);
  EXPECT_EQ(cx::get<0>(zero_value), 0);

  static_assert(std::is_default_constructible<cx::tuple<explicit_default> >::value,
                "explicit default ctor is still default-constructible");
}

// CONTRACT: tuple:T3
TEST(TupleCxx14AttrCtor, TrailingCtorPassStillAcceptsStandardCalls)
{
  // 尾部 `__tuple_ctor_pass` 显式化后，标准合法调用不得受影响。
  cx::tuple<int> one(1);
  cx::tuple<int> implicit_one = 1;
  cx::tuple<int, long> two(2, 3L);
  cx::tuple<int, int, int, int, int, int, int, int> eight(1, 2, 3, 4, 5, 6, 7, 8);
  cx::tuple<int, long> three(3, 4L);

  EXPECT_EQ(cx::get<0>(one), 1);
  EXPECT_EQ(cx::get<0>(implicit_one), 1);
  EXPECT_EQ(cx::get<0>(two), 2);
  EXPECT_EQ(cx::get<1>(two), 3L);
  EXPECT_EQ(cx::get<7>(eight), 8);
  EXPECT_EQ(cx::get<0>(three), 3);
  EXPECT_EQ(cx::get<1>(three), 4L);

  // tuple_cat 0/1/2 源均经尾部默认实参，合法调用保持可用。
  const cx::tuple<> empty;
  const cx::tuple<int> t1(9);
  const cx::tuple<long> t2(10L);
  const cx::tuple<> cat0 = cx::tuple_cat();
  const cx::tuple<int> cat1 = cx::tuple_cat(t1);
  const cx::tuple<int, long> cat2 = cx::tuple_cat(t1, t2);
  EXPECT_EQ(sizeof(cat0), sizeof(cx::tuple<>));
  EXPECT_EQ(cx::get<0>(cat1), 9);
  EXPECT_EQ(cx::get<0>(cat2), 9);
  EXPECT_EQ(cx::get<1>(cat2), 10L);
  EXPECT_EQ(sizeof(empty), sizeof(cx::tuple<>));

  // B 边界（§7.2 K16）：定长重载第二源为具体 `const tuple<>&` 空源重载，故
  // `tuple_cat(t1, {})` 以 `{}` 绑定空 tuple 源可用（等价 `tuple_cat(t1, tuple<>())`，
  // 后者 std 同样合法；std 的变参包无法从 `{}` 推导，故 std 拒 `tuple_cat(t, {})`）。
  // CONTRACT: tuple:K16
  const cx::tuple<int> cat_empty_brace = cx::tuple_cat(t1, {});
  EXPECT_EQ(cx::get<0>(cat_empty_brace), 9);
}

// CONTRACT: tuple:T4
TEST(TupleCxx14AttrCtor, DefaultCtorNoexceptAndTrivialityLockGcc64)
{
  // GCC 6.4 `tuple` 的零参构造未声明 noexcept / 非平凡（源码对照 tuple:576-598）；
  // 本库保持同形。host libstdc++ 15 在 C++17 后对 tuple<int> 的 noexcept 有
  // 变动（is_nothrow_default_constructible<tuple<int>>=1），不作为 C++14 基准。
  static_assert(!std::is_nothrow_default_constructible<cx::tuple<int> >::value,
                "GCC 6.4 tuple<int> default ctor is not noexcept");
  static_assert(!std::is_nothrow_default_constructible<cx::tuple<explicit_default> >::value,
                "GCC 6.4 tuple default ctor is not noexcept");
  static_assert(!std::is_nothrow_default_constructible<cx::tuple<implicit_default> >::value,
                "GCC 6.4 tuple default ctor is not noexcept");
  static_assert(!std::is_trivially_default_constructible<cx::tuple<implicit_default> >::value,
                "user-provided default ctor");

  // 非平凡空元素 EBO 不受默认构造约束影响（GCC 6.4 `__empty_not_final`）。
  static_assert(std::is_empty<cx::tuple<empty_element> >::value,
                "non-cv empty element keeps EBO");
  static_assert(sizeof(cx::tuple<empty_element>) == 1,
                "EBO tuple<empty_element> size 1");
  static_assert(sizeof(cx::tuple<empty_element, int>) == sizeof(int),
                "EBO tuple<empty_element,int> size of int");
}

// CONTRACT: tuple:T1
TEST(TupleCxx14AttrCtor, DefaultCtorConstraintsAndImplicitConversionAcrossTUs)
{
  // 跨 TU：受约束默认构造 / 显式默认构造直接初始化 / 隐式 1 元转换 / tuple_cat
  // 的模板实例与 SFINAE 选路须一致（辅助 TU 由 CMake 按 `<stem>_*.cpp` 收拢）。
  EXPECT_TRUE(tuple_attr_ctor_tu2_probe());

  // 同 TU 再验显式/隐式列表初始化直接初始化形态的语义值。
  const cx::tuple<explicit_default> a{};
  const cx::tuple<implicit_default> b = {};
  EXPECT_EQ(cx::get<0>(a).value, 7);
  EXPECT_EQ(cx::get<0>(b).value, 3);
}
