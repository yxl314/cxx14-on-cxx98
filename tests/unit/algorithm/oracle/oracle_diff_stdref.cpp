/* ===========================================================================
 * algorithm 双标准 oracle 差分 —— **std:: 参考侧**（C++14 独立编译）。
 *
 * 与 oracle_diff_test.cpp（cxx14 侧，C++98）共享同一张场景表
 * （oracle/algo_scenarios.inc，通过 ALG 宏切换 std:: / cxx14::），
 * 各自求值后运行期逐项比对「场景名 + int 摘要值」。
 *
 * 参考侧铁律：只 include 标准库头 + 本 oracle 目录资产（禁止 cxx14 头）。
 * =========================================================================== */

#include <algorithm>
#include <numeric>

#include "oracle_diff_cases.hpp"

#define ALG std
#include "algo_scenarios.inc"
#undef ALG

#define TT_CASE(__fn) {#__fn, __fn()},
static const TT_ORACLE_CASE tt_algo_std_table[] = {TT_SCENARIOS(TT_CASE)};
#undef TT_CASE

extern "C" const TT_ORACLE_CASE *tt_algo_std_cases(void)
{
	return tt_algo_std_table;
}

extern "C" int tt_algo_std_count(void)
{
	return (int)(sizeof(tt_algo_std_table) / sizeof(tt_algo_std_table[0]));
}
