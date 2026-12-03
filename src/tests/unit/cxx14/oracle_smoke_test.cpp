/* ===========================================================================
 * Phase 0 oracle 双标准差分示例 —— **被测 cxx14 侧**（gtest TU，C++98 编译）。
 *
 * 本 TU 由 CMake GLOB 自动注册为 cxx14_test_unit_cxx14_oracle_smoke_test；
 * oracle/oracle_smoke_stdref.cpp 会被自动识别、用 C++14 编译成参考库并链接，
 * oracle/ 目录本身自动加入 include 路径（无需任何 CMake 清单）。
 *
 * 黑盒铁律：只 include 公开聚合头（本示例用伞头），不 include detail。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstring>

#include "oracle_smoke_cases.hpp"

namespace
{

struct TT_ORACLE_LOCAL_CASE
{
	const char *name;
	int value;
};

#define TT_LOCAL_CASE(name, expr) { #name, (int)(expr) },
static const TT_ORACLE_LOCAL_CASE tt_local_cases[] = {
	TT_LOCAL_CASE(is_same_int_int, (cxx14::is_same<int, int>::value))
	TT_LOCAL_CASE(is_same_int_long, (cxx14::is_same<int, long>::value))
	TT_LOCAL_CASE(is_void_void, (cxx14::is_void<void>::value))
	TT_LOCAL_CASE(is_void_int, (cxx14::is_void<int>::value))
	TT_LOCAL_CASE(is_const_const_int, (cxx14::is_const<const int>::value))
	TT_LOCAL_CASE(is_const_int, (cxx14::is_const<int>::value))
	TT_LOCAL_CASE(remove_const_type,
	              (cxx14::is_same<cxx14::remove_const<const int>::type, int>::value))
	TT_LOCAL_CASE(decay_array,
	              (cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value))
	TT_LOCAL_CASE(ms_wchar_signed,
	              (cxx14::is_signed<cxx14::make_signed<wchar_t>::type>::value))
	TT_LOCAL_CASE(ms_wchar_width,
	              (sizeof(cxx14::make_signed<wchar_t>::type) == sizeof(wchar_t)))
};
#undef TT_LOCAL_CASE

const int tt_local_count =
	(int)(sizeof(tt_local_cases) / sizeof(tt_local_cases[0]));

} // namespace

/* 双标准差分：cxx14（C++98 编译）与 std（C++14 编译参考库）逐项一致。 */
TEST(OracleDualStandard, SmokeCasesMatchStd)
{
	const TT_ORACLE_CASE *std_cases = tt_oracle_std_cases();
	const int std_count = tt_oracle_std_count();
	ASSERT_EQ(tt_local_count, std_count);
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(tt_local_cases[i].name, std_cases[i].name) << "case #" << i;
		EXPECT_EQ(tt_local_cases[i].value, std_cases[i].value) << tt_local_cases[i].name;
	}
}

/* 框架自检：GLOB 注册、oracle 链接、gtest_main 都真实生效（非空测试）。 */
TEST(OracleDualStandard, ScaffoldingWorks)
{
	EXPECT_TRUE((cxx14::is_same<int, int>::value));
	EXPECT_FALSE((cxx14::is_same<int, long>::value));
}
