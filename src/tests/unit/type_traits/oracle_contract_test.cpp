/* ===========================================================================
 * type_traits 模块 · oracle 双标准差分（被测 cxx14 侧，-std=c++98）
 *
 * 同一张用例表（oracle/oracle_contract_cases.hpp）在本 TU 里用 **C++98 + cxx14**
 * 求值，在 oracle/oracle_contract_stdref.cpp 里用 **C++14 + std::** 求值；运行期
 * 逐项比对。这样 C++98 交付口径下的缺陷不会被 C++14 语义掩盖（历史教训：
 * BUG-TT-003/005 曾因“被测实现与 std 同在 C++14 TU”而假通过）。
 *
 * A 类用例：两侧 ::value 必须逐项一致（400 项）。
 * B 类已知方言差异：双向写死（std 期望 / C++98 期望），差异消失或扩散均 FAIL。
 *
 * 黑盒铁律：只 include 公开聚合头，不 include 私有 detail 头。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstring>

#include "oracle_contract_cases.hpp"

namespace
{

struct local_equal_case
{
	const char *name;
	int value;
};

struct local_known_diff_case
{
	const char *name;
	int actual;
	int std_value;
	int cxx98_value;
	const char *reason;
};

#define TT_ORACLE_EQUAL_ENTRY(name, expr) { #name, (int)(expr) },
static const local_equal_case local_equal_cases[] = {
#include "oracle_contract_equal.inc"
};
#undef TT_ORACLE_EQUAL_ENTRY

#define TT_ORACLE_KNOWN_DIFF_ENTRY(name, expr, sv, cv, reason) \
	{ #name, (int)(expr), (int)(sv), (int)(cv), reason },
static const local_known_diff_case local_known_diff_cases[] = {
#include "oracle_contract_known_diff.inc"
};
#undef TT_ORACLE_KNOWN_DIFF_ENTRY

const int local_equal_count =
	(int)(sizeof(local_equal_cases) / sizeof(local_equal_cases[0]));
const int local_known_diff_count =
	(int)(sizeof(local_known_diff_cases) / sizeof(local_known_diff_cases[0]));

} // namespace

/* A 类契约：同一用例在 C++98/cxx14 与 C++14/std 下的 ::value 必须一致。 */
TEST(TypeTraitsOracle, AClassValuesMatchStd)
{
	const tt_oracle_case *std_cases = tt_oracle_std_cases();
	const int std_count = tt_oracle_std_count();
	ASSERT_EQ(local_equal_count, std_count);
	/* 用例表规模哨兵：表被意外清空/截断时立即失败（不是覆盖率数字游戏）。 */
	ASSERT_GT(local_equal_count, 300);

	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(local_equal_cases[i].name, std_cases[i].name)
			<< "case #" << i;
		EXPECT_EQ(local_equal_cases[i].value, std_cases[i].value)
			<< local_equal_cases[i].name;
	}
}

/* B 类已知方言差异：std 侧期望与 C++98 侧期望都写死在用例表里，双向核对。
 * 若实现“修好了”（C++98 侧值变成 std 值）→ 本测试 FAIL（差异消失，需同步更新
 * 契约与用例表）；若实现漂移出新差异 → 本测试 FAIL（差异扩散）。 */
TEST(TypeTraitsOracle, KnownDialectDifferencesAreDoubleChecked)
{
	const tt_oracle_known_diff_case *std_cases =
		tt_oracle_std_known_diffs();
	const int std_count = tt_oracle_std_known_diff_count();
	ASSERT_EQ(local_known_diff_count, std_count);
	ASSERT_GT(local_known_diff_count, 3);

	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(local_known_diff_cases[i].name, std_cases[i].name)
			<< "case #" << i;
		/* 该差异必须真实存在（两侧期望不同），否则清单失去意义。 */
		EXPECT_NE(local_known_diff_cases[i].std_value,
			  local_known_diff_cases[i].cxx98_value)
			<< local_known_diff_cases[i].name;
		/* C++98 侧实际值 == 契约登记的 C++98 期望。
		 * 例外：MSVC 编译器始终启用 C++11 语义（CXX14_COMPILER_MSVC），
		 * deleted 隐式赋值可被内建精确判定，cxx14 侧 = std 侧；这是契约
		 * §2.1 登记的合法方言差异，不是回归。 */
		bool cxx98_side_ok =
			(local_known_diff_cases[i].actual
			 == local_known_diff_cases[i].cxx98_value);
#if CXX14_COMPILER_MSVC
		cxx98_side_ok = cxx98_side_ok
			|| (local_known_diff_cases[i].actual
			    == local_known_diff_cases[i].std_value);
#endif
		EXPECT_TRUE(cxx98_side_ok) << local_known_diff_cases[i].name;
		/* std C++14 侧实际值 == 契登记的 std 期望（参考侧独立验证）。 */
		EXPECT_EQ(std_cases[i].actual, std_cases[i].std_value)
			<< local_known_diff_cases[i].name;
		EXPECT_STREQ(local_known_diff_cases[i].reason, std_cases[i].reason);
	}
}
