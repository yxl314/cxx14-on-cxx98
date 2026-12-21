// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式：std::nullptr_t 的复合类型分类与 std 精确对拍。
//
// 回归：BUG-TT-R2-002 —— 无 __is_* 内建的回退路径（GCC/MSVC；Clang 走内建）在
// C++11+ 标准模式下漏判 std::nullptr_t：
//   std：is_fundamental/is_scalar<nullptr_t> 为真、is_compound<nullptr_t> 为假，
//   回退路径原判为 假/假/真（与 std 逐值不一致）。
// 修复：C++11+ 档回退组合补 detail::is_null_pointer_cxx11（含 cv 形态）；
//   is_compound 由 !is_fundamental 自动修正。C++98 档 nullptr_t 不可拼写、
//   特化不出现，行为逐字不变（另见 regression 目录 C++98 非回归面）。
//
// 编译标准：-std=c++14（由 tests/CMakeLists.txt 源文件级 COMPILE_FLAGS 覆盖构建
// 矩阵的全局 -std=c++98）。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <cstddef>
#include <type_traits>

#include "support_strict_checks.hpp"

// common_type 的枚举/非枚举组合（同 BUG-TT-R2-001 的 C++14 档编译覆盖）。

namespace
{

enum std14_nullptr_enum
{
	std14_nullptr_e0
};

// std::nullptr_t 及其 cv 形态的复合分类（[meta.unary.comp]/[basic.types]）。
STRICT_VALUE_EQ(is_fundamental, std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, const std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, volatile std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, const volatile std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, const std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, const volatile std::nullptr_t);
STRICT_VALUE_EQ(is_compound, std::nullptr_t);
STRICT_VALUE_EQ(is_compound, const std::nullptr_t);
STRICT_VALUE_EQ(is_object, std::nullptr_t);
STRICT_VALUE_EQ(is_object, const std::nullptr_t);
STRICT_VALUE_EQ(is_arithmetic, std::nullptr_t);
STRICT_VALUE_EQ(is_integral, std::nullptr_t);
STRICT_VALUE_EQ(is_pointer, std::nullptr_t);
STRICT_VALUE_EQ(is_enum, std::nullptr_t);
STRICT_VALUE_EQ(is_void, std::nullptr_t);

// BUG-TT-R2-001 的 C++14 档编译覆盖：非 GCC 档也不得产生告警/错误。
STRICT_TYPE_EQ(common_type, std14_nullptr_enum, long);

// TT-002 修复后 GCC 严格档下本 TU 的 -Wextra 编译不得失败 → 文件可编译即证据；
// 运行期再断言一次实际可读值（防止测试被误裁）。
TEST(TypeTraitsCxx14NullptrComposite, CompositeCategoryPredicatesMatchStd)
{
	EXPECT_TRUE(cxx14::is_fundamental<std::nullptr_t>::value);
	EXPECT_TRUE(cxx14::is_scalar<std::nullptr_t>::value);
	EXPECT_FALSE(cxx14::is_compound<std::nullptr_t>::value);
	EXPECT_TRUE(cxx14::is_object<std::nullptr_t>::value);
	EXPECT_FALSE(cxx14::is_arithmetic<std::nullptr_t>::value);
}

TEST(TypeTraitsCxx14NullptrComposite, CommonTypeEnumArithmeticIsExact)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<std14_nullptr_enum, long>::type,
	                            long>::value));
}

} // namespace
