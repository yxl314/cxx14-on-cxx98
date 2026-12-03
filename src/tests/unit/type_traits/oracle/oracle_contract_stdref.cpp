/* ===========================================================================
 * type_traits 模块 · oracle 双标准差分（std:: 参考侧，-std=c++14）
 *
 * 本 TU 只 include 标准库头与本 oracle 目录资产（不得 include <cxx14/...>），
 * 用 C++14 std:: 语义独立求值共享用例表，导出 {名字, 值} 数组供被测侧运行期比对。
 * =========================================================================== */

#define TT_ORACLE_USE_STD 1
#include "oracle_contract_cases.hpp"

#define TT_ORACLE_EQUAL_ENTRY(name, expr) { #name, (int)(expr) },
static const tt_oracle_case tt_oracle_cases[] = {
#include "oracle_contract_equal.inc"
};
#undef TT_ORACLE_EQUAL_ENTRY

#define TT_ORACLE_KNOWN_DIFF_ENTRY(name, expr, sv, cv, reason) \
	{ #name, (int)(expr), (int)(sv), (int)(cv), reason },
static tt_oracle_known_diff_case tt_oracle_known_diffs[] = {
#include "oracle_contract_known_diff.inc"
};
#undef TT_ORACLE_KNOWN_DIFF_ENTRY

extern "C" const struct tt_oracle_case *
tt_oracle_std_cases(void)
{
	return tt_oracle_cases;
}

extern "C" int
tt_oracle_std_count(void)
{
	return (int)(sizeof(tt_oracle_cases) / sizeof(tt_oracle_cases[0]));
}

extern "C" const struct tt_oracle_known_diff_case *
tt_oracle_std_known_diffs(void)
{
	return tt_oracle_known_diffs;
}

extern "C" int
tt_oracle_std_known_diff_count(void)
{
	return (int)(sizeof(tt_oracle_known_diffs) / sizeof(tt_oracle_known_diffs[0]));
}
