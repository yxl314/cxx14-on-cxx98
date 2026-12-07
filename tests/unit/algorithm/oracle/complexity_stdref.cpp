/* ===========================================================================
 * algorithm 复杂度契约实测 —— **std:: 参考侧**（C++14 独立编译）。
 *
 * 与 complexity_test.cpp（cxx14 侧，C++98）共享同一张场景表
 * （oracle/complexity_scenarios.inc，ALG 宏切换 std:: / cxx14::）。
 * 参考侧只 include 标准库 + 本 oracle 目录资产。
 * =========================================================================== */

#include <algorithm>
#include <numeric>

#include "complexity_cases.hpp"

#define ALG std
#include "complexity_scenarios.inc"
#undef ALG

namespace
{

struct TT_CPLX_CASE
{
	const char *name;
	void (*run)(long *, long *, unsigned long *);
	int check;
};

#define TTC_CASE(__nm, __fn, __check) {#__nm, __fn, __check},
static const TT_CPLX_CASE tt_std_table[] = {
    TT_COMPLEXITY_SCENARIOS(TTC_CASE)};
#undef TTC_CASE

const int tt_std_count_total =
	(int)(sizeof(tt_std_table) / sizeof(tt_std_table[0]));

} // namespace

extern "C" int tt_complexity_std_count(void)
{
	return tt_std_count_total;
}

extern "C" const char *tt_complexity_std_name(int __i)
{
	return tt_std_table[__i].name;
}

extern "C" int tt_complexity_std_check(int __i)
{
	return tt_std_table[__i].check;
}

extern "C" void tt_complexity_std_run(int __i, long *__primary, long *__aux,
                                      unsigned long *__checksum)
{
	tt_std_table[__i].run(__primary, __aux, __checksum);
}
