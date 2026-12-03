/* ===========================================================================
 * typeindex 模块 · oracle 双标准差分 **被测侧**（gtest，-std=c++98 编译）
 *
 * 用同一张共享用例表（oracle/typeindex_oracle_cases.hpp）在 cxx14 侧求值，
 * 与 C++14 std:: 参考侧（oracle/typeindex_oracle_stdref.cpp 链接进来的静态库）
 * 逐项比对：名称一致 + int 值一致。
 *
 * 只对拍标准不变量/等价关系/name 稳定性/hash 与 hash_code 的关系；
 * **不比较 hash_code 具体数值**（数值跨实现不承诺，见契约 §2）。
 * 黑盒：只 include 模块聚合头 + oracle 共享资产。
 * =========================================================================== */

#include <cxx14/typeindex/typeindex.hpp>

#include <gtest/gtest.h>

#include "typeindex_oracle_cases.hpp"

namespace
{

#define TI_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const TI_ORACLE_CASE ti_local_cases[] = {
	TI_ORACLE_EQUAL_CASES(TI_ORACLE_CASE)
};
#undef TI_ORACLE_CASE

const int ti_local_count =
	(int)(sizeof(ti_local_cases) / sizeof(ti_local_cases[0]));

} // namespace

/* 双标准差分：cxx14（C++98）与 std（C++14）对同一张用例表逐项一致。 */
TEST(TypeIndexOracle, DualStandardInvariantsMatchStd)
{
	const TI_ORACLE_CASE *std_cases = ti_oracle_std_cases();
	const int std_count = ti_oracle_std_count();

	/* 哨兵：防止用例表被意外截断后「空表也 PASS」。 */
	EXPECT_GE(ti_local_count, 20);
	EXPECT_GE(std_count, 20);
	ASSERT_EQ(ti_local_count, std_count);

	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(ti_local_cases[i].name, std_cases[i].name)
			<< "case #" << i;
		EXPECT_EQ(ti_local_cases[i].value, std_cases[i].value)
			<< ti_local_cases[i].name;
	}
}

/* 框架自检（非空测试 + 链接真实生效）。 */
TEST(TypeIndexOracle, ScaffoldingWorks)
{
	EXPECT_EQ(1, (int)(cxx14::type_index(typeid(int)) ==
	                   cxx14::type_index(typeid(int))));
	EXPECT_EQ(1, (int)(cxx14::type_index(typeid(int)) !=
	                   cxx14::type_index(typeid(double))));
}
