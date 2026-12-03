/* ===========================================================================
 * 类型萃取 C++14 差分测试（BUG-TT-012 修复版）。
 *
 * 结构：
 *   - type_traits_cxx14_diff_std_ref.cpp 用 **C++14** 编译，只 include
 *     <type_traits>，导出 std 参考结果表；
 *   - type_traits_cxx14_diff_impl.cpp    用 **C++98** 编译，只 include
 *     <cxx14/type_traits/type_traits.hpp>，导出被测实现结果表；
 *   - 本 TU（C++98）在运行期逐项比对两张表。
 *
 * 旧版把 cxx14 实现和 std 参考放进同一个 C++14 TU：被测实现被迫用 C++14
 * 语义编译，"移植实现依赖 C++11 语义/内建"的缺陷（BUG-TT-003/005 一类）
 * 会假通过。现在 cxx14 侧固定 C++98 口径，差异会真实暴露。
 *
 * 已知跨方言差异（**不允许静默通过**）：C++98 语言语义与 C++14 std 存在
 * 少量不可消除的差异，必须登记在下方 tt_known_divergences 表中：既要核对
 * "C++98 侧期望值"和"C++14 std 期望值"，也要求清单里每一条都真实出现在
 * 结果表里（清单过期/差异消失都会失败），从而同时防"掩盖回归"和"清单漂移"。
 * =========================================================================== */

#include <gtest/gtest.h>

#include "type_traits_cxx14_diff_cases.hpp"

#include <cstdio>
#include <cstring>

namespace
{

/* 已知跨方言差异：名字、C++98 cxx14 侧期望值、C++14 std 参考期望值、理由。
 * 新增一条必须有明确的语言/实现边界理由（见 reports/fix_type_traits.md）。 */
struct tt_known_divergence
{
	const char *name;
	int cxx14_value;
	int std_value;
	const char *reason;
};

const tt_known_divergence tt_known_divergences[] = {
	{ "assign_const_member", 1, 0,
	  "BUG-TT-003：含 const 成员的类，C++98 的隐式拷贝赋值是'已声明、定义在 odr-use "
	  "时才 ill-formed'，未求值赋值表达式在 C++98 语义下合法（std C++14 因 deleted 判假）；"
	  "C++98 语言无法在不触发硬错误的前提下观测 deleted 语义" },
	{ "copy_assign_ref_member", 1, 0,
	  "BUG-TT-003：含引用成员的类，理由同上（C++98 无 deleted 函数概念）" },
};

const std::size_t tt_known_count =
	sizeof(tt_known_divergences) / sizeof(tt_known_divergences[0]);

const tt_known_divergence *tt_find_known(const char *name)
{
	for (std::size_t i = 0; i < tt_known_count; ++i)
	{
		if (std::strcmp(tt_known_divergences[i].name, name) == 0)
		{
			return &tt_known_divergences[i];
		}
	}
	return 0;
}

} // namespace

TEST(TypeTraitsCxx14Diff, matrix_matches_std)
{
	const tt_diff_case *std_cases = tt_diff_std_cases();
	const tt_diff_case *cxx14_cases = tt_diff_cxx14_cases();
	const int std_count = tt_diff_std_count();
	const int cxx14_count = tt_diff_cxx14_count();

	ASSERT_TRUE(std_cases != 0);
	ASSERT_TRUE(cxx14_cases != 0);
	/* 用例表规模下限：防止空表/被裁剪后测试毫无意义地通过。 */
	ASSERT_GT(std_count, 100);
	ASSERT_EQ(std_count, cxx14_count);

	int equal_count = 0;
	int known_seen = 0;
	int mismatch_count = 0;

	for (int i = 0; i < std_count; ++i)
	{
		const char *name = std_cases[i].name;
		/* 两张表来自同一 .inc、顺序必须一致；顺带发现用例名重复问题。 */
		ASSERT_STREQ(name, cxx14_cases[i].name);
		for (int j = i + 1; j < std_count; ++j)
		{
			ASSERT_STRNE(name, std_cases[j].name) << "用例名重复: " << name;
		}

		const tt_known_divergence *known = tt_find_known(name);
		if (known != 0)
		{
			EXPECT_EQ(known->cxx14_value, cxx14_cases[i].value)
				<< "已知差异的 C++98 侧值漂移: " << name;
			EXPECT_EQ(known->std_value, std_cases[i].value)
				<< "已知差异的 C++14 std 侧值漂移: " << name;
			++known_seen;
			std::printf("KNOWN  %-32s cxx14=%d std=%d  (%s)\n", name,
			            cxx14_cases[i].value, std_cases[i].value,
			            known->reason);
			continue;
		}

		if (std_cases[i].value != cxx14_cases[i].value)
		{
			++mismatch_count;
			EXPECT_EQ(std_cases[i].value, cxx14_cases[i].value)
				<< "C++98 实现与 C++14 std 不一致（未登记为已知差异）: "
				<< name;
		}
		else
		{
			++equal_count;
		}
	}

	/* 清单里的每条已知差异都必须真实出现，避免"清单过期掩盖回归"。 */
	EXPECT_EQ((int)tt_known_count, known_seen)
		<< "已知差异清单中有条目未在用例表中出现（清单过期）";

	std::printf(
		"type_traits C++14 差分：用例 %d 条，一致 %d 条，已知跨方言差异 %d 条，"
		"未登记不一致 %d 条\n",
		std_count, equal_count, known_seen, mismatch_count);

	EXPECT_EQ(0, mismatch_count);
}
