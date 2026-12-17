// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归：BUG-TT-R2-001 —— common_type<枚举, 非枚举> 实例化在 GCC 严格档触发头内告警。
//
// 背景（round2 发现）：common_type 2 元实现用条件表达式
// `false ? declval<A>() : declval<B>()` 取公共类型；当一操作数为枚举、另一为非枚举
// 时，GCC（>= 4.6，实测 GCC 16.2）在 -Wextra 下告警
// "enumerated and non-enumerated type in conditional expression"；项目严格档
// （-Wall -Wextra -Werror）下用户 TU 只要实例化 common_type<枚举, 算术> 就编译失败
// （C++98/C++14 两档均复现；Clang/MSVC 无该告警）。
//
// 修复：在 type_traits.hpp 的条件表达式 typedef 定义处开最小 GCC 诊断窗
// （能力宏 CXX14_TT_COMMON_TYPE_ENUM_EXTRA_DIAG；诊断 pragma 只对定义处生效）。
//
// 本用例由 CMake 以 -std=c++98 编译（回归目录同单元测试纪律）：
//   * 编译期：上述实例化若重新触发告警，-Werror 使本 TU 构建失败（回归即红）；
//   * 运行期：断言公共类型结果与 std 语义一致（枚举按整型提升参与常用算术转换）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

namespace
{

enum hunt_r2_enum_a
{
	hunt_r2_a0,
	hunt_r2_a1
};

enum hunt_r2_enum_b
{
	hunt_r2_b0
};

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithIntegerOperandIsIntegerType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, long>::type with_long;
	typedef cxx14::common_type<hunt_r2_enum_a, unsigned long>::type with_ulong;
	typedef cxx14::common_type<hunt_r2_enum_a, int>::type with_int;
	typedef cxx14::common_type<const hunt_r2_enum_a&, long>::type with_cref;

	EXPECT_TRUE((cxx14::is_same<with_long, long>::value));
	EXPECT_TRUE((cxx14::is_same<with_ulong, unsigned long>::value));
	EXPECT_TRUE((cxx14::is_same<with_int, int>::value));
	EXPECT_TRUE((cxx14::is_same<with_cref, long>::value));
}

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithFloatingOperandIsFloatingType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, double>::type with_double;
	typedef cxx14::common_type<hunt_r2_enum_a, float>::type with_float;

	EXPECT_TRUE((cxx14::is_same<with_double, double>::value));
	EXPECT_TRUE((cxx14::is_same<with_float, float>::value));
}

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithItselfKeepsEnumType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, hunt_r2_enum_a>::type with_self;

	EXPECT_TRUE((cxx14::is_same<with_self, hunt_r2_enum_a>::value));
}

} // namespace
