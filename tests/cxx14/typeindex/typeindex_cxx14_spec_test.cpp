// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// typeindex · C++14 标准模式测试（1.1.5 异常规范审计）
//
// 1.1.5 P0：C++14 中 type_index 的构造、六个比较、hash_code()、name() 以及
// hash<type_index>::operator() 共 10 处均为**无条件 noexcept**；C++98 档必须
// 映射为 throw()（函数体只做指针操作、宿主 type_info 委托与 _Hash_impl 算术
// 哈希，确实不抛）。本 TU 在 C++14 标准模式下逐项对拍 std：
//   * 10 处 noexcept(表达式) 两侧一致；
//   * 3 项派生 nothrow trait（构造自 const type_info&/type_info&、赋值自
//     const type_info&）一致（1.1.3/1.1.4 登记 P1 的收口）；
//   * 隐式特殊成员与 hash 函子 trait 不回归；
//   * 成员函数指针类型带 throw() 可直接绑定并调用（锁定声明本身，避免只靠
//     表达式探针在旧编译器上退化）。
//
// 对拍口径：同一表达式/同一实参下 noexcept(cxx14::...) 与 noexcept(std::...)
// 逐值一致；不比较 hash 数值（契约 B2）。分类行来源：
// docs/test-contract/typeindex.md §1（A1–A12/A16 异常保证列）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；旧编译器
// 不注册本目录（tests/cxx14/README.md）。只经公开聚合头。

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace
{

// 标准档自检：本 TU 必须以 C++14 标准模式编译（tests/cxx14/README.md）。
namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：循环体 constexpr 为 C++14 新增（C++11 不允许），
// 不依赖任何配置宏；旧标准模式编译即失败。
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

// ---- 编译期矩阵：10 处无条件 noexcept 与 std 逐项一致（P0 回归核心） ----
static_assert(
    noexcept(cxx14_ti(::std::declval<const ::std::type_info &>()))
        == noexcept(std_ti(::std::declval<const ::std::type_info &>())),
    "type_index(const type_info&) 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() == ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() == ::std::declval<const std_ti &>()),
    "operator== 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() != ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() != ::std::declval<const std_ti &>()),
    "operator!= 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() < ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() < ::std::declval<const std_ti &>()),
    "operator< 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() <= ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() <= ::std::declval<const std_ti &>()),
    "operator<= 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() > ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() > ::std::declval<const std_ti &>()),
    "operator> 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>() >= ::std::declval<const cxx14_ti &>())
        == noexcept(::std::declval<const std_ti &>() >= ::std::declval<const std_ti &>()),
    "operator>= 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>().hash_code())
        == noexcept(::std::declval<const std_ti &>().hash_code()),
    "hash_code() 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti &>().name())
        == noexcept(::std::declval<const std_ti &>().name()),
    "name() 的异常规范必须与 std 一致（C++98 throw()）");
static_assert(
    noexcept(::std::declval<const cxx14_ti_hash &>()(::std::declval<const cxx14_ti &>()))
        == noexcept(::std::declval<const std_ti_hash &>()(::std::declval<const std_ti &>())),
    "hash<type_index>::operator() 的异常规范必须与 std 一致（C++98 throw()）");

// ---- 编译期矩阵：3 项派生 nothrow trait（1.1.3/1.1.4 P1 登记）修后与 std 一致 ----
static_assert(
    ::cxx14::is_nothrow_constructible<cxx14_ti, const ::std::type_info &>::value
        == ::std::is_nothrow_constructible<std_ti, const ::std::type_info &>::value,
    "is_nothrow_constructible<type_index, const type_info&> 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_constructible<cxx14_ti, ::std::type_info &>::value
        == ::std::is_nothrow_constructible<std_ti, ::std::type_info &>::value,
    "is_nothrow_constructible<type_index, type_info&> 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_assignable<cxx14_ti &, const ::std::type_info &>::value
        == ::std::is_nothrow_assignable<std_ti &, const ::std::type_info &>::value,
    "is_nothrow_assignable<type_index&, const type_info&> 必须与 std 一致");

// ---- 编译期矩阵：特殊成员与 hash 函子 trait 不回归 ----
static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14_ti>::value
        == ::std::is_nothrow_default_constructible<std_ti>::value,
    "type_index 的默认构造 trait 必须与 std 一致（两侧均不可默认构造）");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14_ti>::value
        == ::std::is_nothrow_copy_constructible<std_ti>::value,
    "type_index 的拷贝构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_constructible<cxx14_ti>::value
        == ::std::is_nothrow_move_constructible<std_ti>::value,
    "type_index 的移动构造 trait 必须与 std 一致（平凡可拷贝）");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<cxx14_ti>::value
        == ::std::is_nothrow_copy_assignable<std_ti>::value,
    "type_index 的拷贝赋值 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_assignable<cxx14_ti>::value
        == ::std::is_nothrow_move_assignable<std_ti>::value,
    "type_index 的移动赋值 trait 必须与 std 一致（平凡可拷贝）");
static_assert(
    ::cxx14::is_nothrow_destructible<cxx14_ti>::value
        == ::std::is_nothrow_destructible<std_ti>::value,
    "type_index 的析构 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_default_constructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_default_constructible<std_ti_hash>::value,
    "hash<type_index> 的默认构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_copy_constructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_copy_constructible<std_ti_hash>::value,
    "hash<type_index> 的拷贝构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_constructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_move_constructible<std_ti_hash>::value,
    "hash<type_index> 的移动构造 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_copy_assignable<cxx14_ti_hash>::value
        == ::std::is_nothrow_copy_assignable<std_ti_hash>::value,
    "hash<type_index> 的拷贝赋值 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_move_assignable<cxx14_ti_hash>::value
        == ::std::is_nothrow_move_assignable<std_ti_hash>::value,
    "hash<type_index> 的移动赋值 trait 必须与 std 一致");
static_assert(
    ::cxx14::is_nothrow_destructible<cxx14_ti_hash>::value
        == ::std::is_nothrow_destructible<std_ti_hash>::value,
    "hash<type_index> 的析构 trait 必须与 std 一致");

} // namespace

// 运行期对拍：10 处 noexcept 表达式与 std 逐项一致，且值语义不变。
TEST(TypeIndexCxx14Spec, TenNoexceptExpressionsMatchStd)
{
  const ::std::type_info &int_info = typeid(int);
  const ::std::type_info &long_info = typeid(long);
  const cxx14_ti a(int_info);
  const cxx14_ti b(int_info);
  const cxx14_ti c(long_info);
  const std_ti sa(int_info);
  const std_ti sb(int_info);
  const std_ti sc(long_info);
  const cxx14_ti_hash h;
  const std_ti_hash sh;

  EXPECT_TRUE(noexcept(cxx14_ti(int_info)));
  EXPECT_TRUE(noexcept(std_ti(int_info)));
  EXPECT_EQ(noexcept(cxx14_ti(int_info)), noexcept(std_ti(int_info)));
  EXPECT_EQ(noexcept(a == b), noexcept(sa == sb));
  EXPECT_EQ(noexcept(a != b), noexcept(sa != sb));
  EXPECT_EQ(noexcept(a < c), noexcept(sa < sc));
  EXPECT_EQ(noexcept(a <= c), noexcept(sa <= sc));
  EXPECT_EQ(noexcept(a > c), noexcept(sa > sc));
  EXPECT_EQ(noexcept(a >= c), noexcept(sa >= sc));
  EXPECT_EQ(noexcept(a.hash_code()), noexcept(sa.hash_code()));
  EXPECT_EQ(noexcept(a.name()), noexcept(sa.name()));
  EXPECT_EQ(noexcept(h(a)), noexcept(sh(sa)));

  // throw()/noexcept 声明不改变宿主委托结果（顺序方向随宿主，只对拍不硬编码）。
  EXPECT_EQ(a == b, sa == sb);
  EXPECT_EQ(a != c, sa != sc);
  EXPECT_EQ(a < c, sa < sc);
  EXPECT_EQ(a <= c, sa <= sc);
  EXPECT_EQ(a > c, sa > sc);
  EXPECT_EQ(a >= c, sa >= sc);
  EXPECT_EQ(h(a), a.hash_code());
  EXPECT_TRUE(a.name() != 0);
}

// 运行期对拍：3 项派生 nothrow trait 已由 0 翻 1 并两侧一致；特殊成员/hash 函子不回归。
TEST(TypeIndexCxx14Spec, DerivedNothrowTraitsMatchStd)
{
  EXPECT_TRUE((
      ::cxx14::is_nothrow_constructible<cxx14_ti, const ::std::type_info &>::value));
  EXPECT_TRUE((
      ::std::is_nothrow_constructible<std_ti, const ::std::type_info &>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_constructible<cxx14_ti, ::std::type_info &>::value),
      (::std::is_nothrow_constructible<std_ti, ::std::type_info &>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_assignable<cxx14_ti &, const ::std::type_info &>::value),
      (::std::is_nothrow_assignable<std_ti &, const ::std::type_info &>::value));
  EXPECT_FALSE((::std::is_nothrow_default_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_default_constructible<cxx14_ti>::value),
      (::std::is_nothrow_default_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_constructible<cxx14_ti>::value),
      (::std::is_nothrow_copy_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_constructible<cxx14_ti>::value),
      (::std::is_nothrow_move_constructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_assignable<cxx14_ti>::value),
      (::std::is_nothrow_copy_assignable<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_assignable<cxx14_ti>::value),
      (::std::is_nothrow_move_assignable<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_destructible<cxx14_ti>::value),
      (::std::is_nothrow_destructible<std_ti>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_default_constructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_default_constructible<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_constructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_copy_constructible<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_constructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_move_constructible<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_copy_assignable<cxx14_ti_hash>::value),
      (::std::is_nothrow_copy_assignable<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_move_assignable<cxx14_ti_hash>::value),
      (::std::is_nothrow_move_assignable<std_ti_hash>::value));
  EXPECT_EQ(
      (::cxx14::is_nothrow_destructible<cxx14_ti_hash>::value),
      (::std::is_nothrow_destructible<std_ti_hash>::value));
}

// 运行期对拍：带 throw() 的成员函数指针可绑定并调用（直接锁声明本身的函数类型）。
TEST(TypeIndexCxx14Spec, ThrowSpecMemberPointersBindAndCall)
{
  // C++14 中 throw() 仍合法且等价 noexcept(true)；若 10 处声明缺 throw()，
  // Clang 会在下列绑定处报 target exception specification is not superset
  // of source（GCC 宽容窄化），故本测试是声明层面的直接正探针。
  bool (cxx14_ti::*eq)(const cxx14_ti &) const throw() = &cxx14_ti::operator==;
  bool (cxx14_ti::*ne)(const cxx14_ti &) const throw() = &cxx14_ti::operator!=;
  bool (cxx14_ti::*lt)(const cxx14_ti &) const throw() = &cxx14_ti::operator<;
  bool (cxx14_ti::*le)(const cxx14_ti &) const throw() = &cxx14_ti::operator<=;
  bool (cxx14_ti::*gt)(const cxx14_ti &) const throw() = &cxx14_ti::operator>;
  bool (cxx14_ti::*ge)(const cxx14_ti &) const throw() = &cxx14_ti::operator>=;
  ::std::size_t (cxx14_ti::*hc)() const throw() = &cxx14_ti::hash_code;
  const char *(cxx14_ti::*nm)() const throw() = &cxx14_ti::name;
  ::std::size_t (cxx14_ti_hash::*fn)(const cxx14_ti &) const throw() =
      &cxx14_ti_hash::operator();

  const cxx14_ti a(typeid(int));
  const cxx14_ti b(typeid(int));
  const cxx14_ti c(typeid(double));
  const cxx14_ti_hash h;

  EXPECT_TRUE((a.*eq)(b));
  EXPECT_FALSE((a.*ne)(b));
  EXPECT_TRUE((a.*lt)(c) || (c.*lt)(a));
  EXPECT_EQ((a.*lt)(c), !(c.*lt)(a));
  EXPECT_TRUE((a.*le)(b));
  EXPECT_TRUE((a.*ge)(b));
  EXPECT_EQ((b.*gt)(a), (a.*lt)(b));
  EXPECT_EQ((a.*hc)(), (b.*hc)());
  EXPECT_EQ((a.*hc)(), (h.*fn)(a));
  EXPECT_TRUE((a.*nm)() != 0);
}
