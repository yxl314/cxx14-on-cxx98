// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 explicit / safe-bool / 隐式转换 / move-only 1.1.4 回归测试。
//
// 对照 C++14：
//   * 安全 bool：`error_code`/`error_condition`/`exception_ptr` 以成员函数指针
//     安全 bool 近似 `explicit operator bool`：`if`/`!`/`static_cast<bool>`/
//     `bool b = x`（B）/`x == 0`（B 副作用）可用；`int i = x`、`x == 1`、
//     `x + 1` 被拒绝；`is_convertible<X, bool>` 为 1（B，std 为 0）。
//   * 隐式转换矩阵：`errc` 仅可转 `error_condition`（不可转 `error_code`）；
//     `error_code` 可隐式转 `system_error`；`condition` 与 `code` 互不转换；
//     自定义枚举经 `is_error_code_enum`/`is_error_condition_enum` 特化。
//   * `exception_ptr`：`0`/`NULL`/`nullptr`（C++14 模式）可构造/赋值/比较；
//     `false`/`true`/`1`/`void*` 不可转换；`void*` 比较重载是 `p == 0` 的
//     C++98 载体（HUNT-R1-C7-01），附带任意指针可比较（B 副作用，登记 P1）。
//   * `_Nested_exception` 构造 explicit（C++14 同）；`nested_exception` 拷贝
//     非 explicit；无 bool 转换。
//   * move-only：error 模块无 move-only 类型；`exception_ptr` move 由
//     `tag<exception_ptr>` 载体承担（源搬空）；其余类型 C++98 以拷贝承担。
//   * `errc` 是 scoped enum 的 struct 模拟（B #17）：`errc::_enum` 值可隐式转
//     int、`errc` 非枚举类型；负向用例锁定 `errc e = errc::x` 拒绝。
//
// 契约行：docs/test-contract/error.md #5 / #6 / #7 / #14 / #17 / #19 / #22 /
//         #23 / #26。
// 只包含公开聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/error/error.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

enum code_enum
{
  code_enum_a = 1
};

enum condition_enum
{
  condition_enum_b = 2
};

inline cxx14::error_code make_error_code(code_enum)
{
  return cxx14::error_code(1, cxx14::generic_category());
}

inline cxx14::error_condition make_error_condition(condition_enum)
{
  return cxx14::error_condition(2, cxx14::generic_category());
}

struct Payload
{
  int value;
  explicit Payload(int __v) : value(__v) {}
};

} // namespace

namespace cxx14
{

template <>
struct is_error_code_enum<code_enum> : public true_type
{
};

template <>
struct is_error_condition_enum<condition_enum> : public true_type
{
};

} // namespace cxx14

// CONTRACT: error:22
// CONTRACT: error:23
// error_code / error_condition 安全 bool：bool 上下文全部可用；`int`/算术/
// `== 1` 被拒绝（trait 可观测）；`x == 0`/`x == NULL`/`x != 0` 是安全 bool 的
// 已知 B 副作用（C++14 无此比较，登记 P1）。
TEST(ErrorExplicitSafeBool, ErrorCodeConditionSafeBool)
{
  cxx14::error_code zero;
  cxx14::error_code code(EINVAL, cxx14_test_error::alternate_category());
  cxx14::error_condition zero_cond;
  cxx14::error_condition cond(EAGAIN,
                              cxx14_test_error::other_category());

  EXPECT_FALSE(static_cast<bool>(zero));
  EXPECT_TRUE(static_cast<bool>(code));
  EXPECT_FALSE(static_cast<bool>(zero_cond));
  EXPECT_TRUE(static_cast<bool>(cond));

  if (zero)
    FAIL() << "0 值 error_code 的 if 判空应为假";
  if (!code)
    FAIL() << "非 0 值 error_code 的 !x 应为假";

  // B 边界（C++98 无 explicit 转换函数）：bool 初始化仍可编译。
  bool b_zero = zero;
  bool b_code = code;
  EXPECT_FALSE(b_zero);
  EXPECT_TRUE(b_code);

  // 条件/逻辑上下文。
  const bool flag = true;
  EXPECT_EQ(0, zero ? 1 : 0);
  EXPECT_EQ(1, code ? 1 : 0);
  EXPECT_FALSE(zero && flag);
  EXPECT_TRUE(code && flag);

  // trait：可转 bool（B），不可转 int/void*（与 C++14 explicit 语义的近似边界）。
  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_code, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_code, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_code, void *>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_condition, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_condition, int>::value));

  // 安全 bool 的 B 副作用：与空指针常量比较可编译且语义为「空值相等」。
  EXPECT_TRUE(zero == 0);
  EXPECT_TRUE(0 == zero);
  EXPECT_FALSE(zero != 0);
  EXPECT_FALSE(code == 0);
  EXPECT_TRUE(code != 0);
  EXPECT_TRUE(zero == NULL);
  EXPECT_TRUE(zero_cond == 0);
  EXPECT_FALSE(cond == 0);
}

// CONTRACT: error:5
// CONTRACT: error:7
// exception_ptr 安全 bool + 空值比较：0/0 反向/!=0/NULL/nullptr 全方向可用；
// `bool b = p` 为 B；`int i = p` 不可转换；`void*` 比较重载（HUNT-R1-C7-01）
// 的 B 副作用：任意指针可比较，且非空 p 与任何指针都不相等。
TEST(ErrorExplicitSafeBool, ExceptionPtrSafeBoolAndNullComparisons)
{
  cxx14::exception_ptr empty;
  cxx14::exception_ptr full = cxx14::make_exception_ptr(5);

  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(static_cast<bool>(full));
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!full);

  bool b_empty = empty;
  bool b_full = full;
  EXPECT_FALSE(b_empty);
  EXPECT_TRUE(b_full);

  EXPECT_TRUE((cxx14::is_convertible<cxx14::exception_ptr, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::exception_ptr, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::exception_ptr, void *>::value));

  // 空值比较：四个方向 + NULL + (void*)0。
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(0 != empty);
  EXPECT_TRUE(empty == NULL);
  EXPECT_TRUE(NULL == empty);
  EXPECT_FALSE(full == 0);
  EXPECT_TRUE(full != 0);
  EXPECT_FALSE(full == NULL);
  EXPECT_TRUE(empty == (void *)0);
  EXPECT_TRUE((void *)0 == empty);

  // B 副作用（C++14 不允许任意指针比较；登记 P1）：非空 p 与对象指针不相等，
  // 空 p 与对象指针也不相等（仅空指针值相等）。
  int object = 0;
  EXPECT_FALSE(empty == &object);
  EXPECT_FALSE(&object == empty);
  EXPECT_FALSE(full == &object);
  EXPECT_TRUE(full != &object);

  // 拷贝/赋值保持同一异常对象。
  cxx14::exception_ptr copy(full);
  EXPECT_TRUE(copy == full);
  cxx14::exception_ptr assigned;
  assigned = full;
  EXPECT_TRUE(assigned == full);
}

// CONTRACT: error:5
// exception_ptr 显式/隐式转换边界：nullptr_t（C++14 模式）与 0/NULL 可构造，
// void*/int/bool 不可；直接初始化 `p(0)` 是 C++98 空值惯用写法（C++14 因
// 私有 explicit void* 构造而拒绝，登记 B/P2）。
TEST(ErrorExplicitSafeBool, ExceptionPtrConversionBoundaries)
{
  // trait 矩阵（与 C++14 std 一致；nullptr_t 行仅在 C++14 模式探针中可测，
  // C++98 目标档无 std::nullptr_t 类型，见验证报告对拍矩阵）。
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_convertible<bool, cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_convertible<void *, cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::exception_ptr, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::exception_ptr, int>::value));

  // 0/NULL 空值构造与赋值（C++98 惯用写法）。
  cxx14::exception_ptr from_zero(0);
  cxx14::exception_ptr from_zero_copy = 0;
  cxx14::exception_ptr from_null = NULL;
  EXPECT_FALSE(from_zero);
  EXPECT_FALSE(from_zero_copy);
  EXPECT_FALSE(from_null);
  EXPECT_TRUE(from_zero == from_zero_copy);
  EXPECT_TRUE(from_zero == from_null);

  cxx14::exception_ptr assigned;
  assigned = 0;
  EXPECT_FALSE(assigned);
  assigned = NULL;
  EXPECT_FALSE(assigned);
}

// CONTRACT: error:22
// CONTRACT: error:23
// CONTRACT: error:26
// 隐式转换矩阵：errc 仅可转 error_condition；error_code 可隐式转 system_error；
// code/condition 互不转换；自定义枚举经 trait 特化接入（构造与赋值）。
TEST(ErrorExplicitSafeBool, ConversionMatrix)
{
  EXPECT_TRUE((cxx14::is_convertible<cxx14::errc,
                                     cxx14::error_condition>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::errc,
                                      cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_code,
                                      cxx14::error_condition>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_condition,
                                      cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_code,
                                     cxx14::system_error>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::system_error>::value));
  EXPECT_FALSE((cxx14::is_convertible<const char *,
                                      cxx14::system_error>::value));

  // errc → error_condition（不可隐式转 error_code）。
  cxx14::error_condition cond = cxx14::errc::bad_file_descriptor;
  EXPECT_EQ(static_cast<int>(cxx14::errc::bad_file_descriptor), cond.value());
  EXPECT_TRUE(cond.category() == cxx14::generic_category());
  cxx14::error_condition assigned_cond;
  assigned_cond = cxx14::errc::invalid_argument;
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
            assigned_cond.value());

  // 自定义枚举：构造与 DR 804 赋值。
  cxx14::error_code code = code_enum_a;
  EXPECT_EQ(1, code.value());
  cxx14::error_code assigned_code;
  assigned_code = code_enum_a;
  EXPECT_EQ(1, assigned_code.value());
  cxx14::error_condition custom_cond = condition_enum_b;
  EXPECT_EQ(2, custom_cond.value());
  cxx14::error_condition assigned_custom_cond;
  assigned_custom_cond = condition_enum_b;
  EXPECT_EQ(2, assigned_custom_cond.value());

  // error_code → system_error 隐式转换（非 explicit）与拷贝赋值。
  cxx14::system_error se = code;
  EXPECT_EQ(1, se.code().value());
  cxx14::system_error se_assigned;
  se_assigned = code;
  EXPECT_EQ(1, se_assigned.code().value());
}

// CONTRACT: error:14
// nested_exception / _Nested_exception 转换属性：`_Nested_exception` 构造
// explicit（C++14 同）；`nested_exception` 拷贝非 explicit、无 bool 转换。
TEST(ErrorExplicitSafeBool, NestedExceptionConversions)
{
  EXPECT_FALSE((cxx14::is_convertible<Payload,
                                      cxx14::_Nested_exception<Payload> >::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<cxx14::_Nested_exception<Payload>,
                                       const Payload &>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::nested_exception,
                                     cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::nested_exception,
               const cxx14::nested_exception &>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::nested_exception, bool>::value));

  // 直接构造（显式构造可用）与拷贝；nested_ptr 语义不变。
  Payload payload(4);
  cxx14::_Nested_exception<Payload> wrapper(payload);
  const Payload *inner = dynamic_cast<const Payload *>(&wrapper);
  ASSERT_TRUE(inner != 0);
  EXPECT_EQ(4, inner->value);
  EXPECT_FALSE(wrapper.nested_ptr()); // 构造于 catch 外：无内层异常

  cxx14::nested_exception empty;
  cxx14::nested_exception copied(empty);
  EXPECT_TRUE(copied.nested_ptr() == empty.nested_ptr());
}

// CONTRACT: error:17
// errc 是 scoped enum 的 struct 模拟（B）：`errc` 非枚举类型、`errc::_enum`
// 值可隐式转 int（C++14 enum class 不允许）；trait 与转换面与 C++14 对齐。
TEST(ErrorExplicitSafeBool, ErrcScopedEnumBoundary)
{
  EXPECT_FALSE((cxx14::is_enum<cxx14::errc>::value)); // B：struct 模拟
  EXPECT_TRUE((cxx14::is_class<cxx14::errc>::value)); // B：struct 模拟
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::errc>::value));

  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<const cxx14::errc>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<int>::value));
  EXPECT_TRUE((cxx14::is_error_code_enum<code_enum>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<condition_enum>::value));

  // B 副作用：errc::_enum 是未限定枚举，值可隐式转 int（C++14 enum class 禁止）。
  int raw = cxx14::errc::bad_file_descriptor;
  EXPECT_EQ(static_cast<int>(cxx14::errc::bad_file_descriptor), raw);
  EXPECT_TRUE(cxx14::errc::bad_file_descriptor ==
              cxx14::errc::bad_file_descriptor);
}

// CONTRACT: error:5
// CONTRACT: error:6
// move-only / 移动语义：error 模块无 move-only 类型；`exception_ptr` move 由
// `tag<exception_ptr>` 载体承担（源搬空、目标接管、可重抛）；拷贝与自赋值安全。
// 其余类型（error_code/condition/system_error/nested_exception）无 tag 载体，
// C++98 以拷贝承担（`cxx14::move` 不直接可消费，B/P2 登记）。
TEST(ErrorExplicitSafeBool, ExceptionPtrMoveCarrierAndTraits)
{
  EXPECT_TRUE((cxx14::is_move_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::exception_ptr>::value));

  // tag 移动构造：源搬空、目标接管并可重抛原异常。
  cxx14::exception_ptr source = cxx14::make_exception_ptr(7);
  cxx14::exception_ptr moved = cxx14::move(source);
  EXPECT_FALSE(source);
  EXPECT_TRUE(moved);
  bool caught = false;
  try
    {
      cxx14::rethrow_exception(moved);
    }
  catch (int value)
    {
      caught = (value == 7);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught);

  // tag 移动赋值：目标取源、源变空。
  cxx14::exception_ptr assigned_source = cxx14::make_exception_ptr(9);
  cxx14::exception_ptr target;
  target = cxx14::move(assigned_source);
  EXPECT_FALSE(assigned_source);
  EXPECT_TRUE(target);

  // 自移动/自赋值安全（tag 构造临时后 swap）。
  cxx14::exception_ptr &self = target;
  target = cxx14::move(self);
  EXPECT_TRUE(target);

  // 其它 error 类型：可拷贝、无 move-only 约束（C++98 拷贝路径）。
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::system_error>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_condition>::value));
}
