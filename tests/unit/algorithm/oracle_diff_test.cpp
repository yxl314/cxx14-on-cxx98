/* ===========================================================================
 * algorithm 双标准 oracle 差分（值级）—— **被测 cxx14 侧**（-std=c++98）。
 *
 * 机制：同一张场景表（oracle/algo_scenarios.inc）两侧各按自己的标准编译：
 *   - 本 TU：ALG = cxx14（-std=c++98）；
 *   - oracle/oracle_diff_stdref.cpp：ALG = std（-std=c++14）→ STATIC 库链接。
 * 运行期逐项比对场景名 + int 摘要值；不一致即 FAIL（说明 C++98 交付口径下
 * 的公开语义与 C++14 标准实现不等价，且不可能被同一 TU 的 C++14 语义掩盖）。
 *
 * 覆盖：排序族/堆族/二分/归并/集合/极值/字典序/排列/查找族/复制族/变换填充/
 * 去重/反转旋转/划分族/有序性/不等长重载/排列判定/数值族（29 组场景）。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include "oracle_diff_cases.hpp"

#define ALG cxx14
#include "algo_scenarios.inc"
#undef ALG

namespace
{

struct TT_LOCAL_CASE
{
	const char *name;
	int value;
};

#define TT_CASE(__fn) {#__fn, __fn()},
static const TT_LOCAL_CASE tt_local_table[] = {TT_SCENARIOS(TT_CASE)};
#undef TT_CASE

const int tt_local_count =
	(int)(sizeof(tt_local_table) / sizeof(tt_local_table[0]));

} // namespace

TEST(AlgorithmOracleDiff, Cxx14MatchesStdValues)
{
	const TT_ORACLE_CASE *std_cases = tt_algo_std_cases();
	const int std_count = tt_algo_std_count();

	ASSERT_EQ(tt_local_count, std_count);
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(tt_local_table[i].name, std_cases[i].name)
		    << "case #" << i;
		EXPECT_EQ(tt_local_table[i].value, std_cases[i].value)
		    << tt_local_table[i].name;
	}
}

/* 框架自检：场景表确实覆盖多组算法（非空测试） */
TEST(AlgorithmOracleDiff, ScenarioTableIsSubstantial)
{
	EXPECT_TRUE(tt_local_count >= 20);
	EXPECT_TRUE(tt_algo_std_count() >= 20);
}
