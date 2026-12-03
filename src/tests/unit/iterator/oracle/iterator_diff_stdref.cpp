/* 双标准 oracle 参考侧（C++14 std）：与 iterator_diff_test.cpp 共享用例表。 */
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <numeric>

#define ALG std
#include "iterator_diff_cases.inc"
#undef ALG

namespace
{

#define ITD_ENTRY(__nm, __chk) {#__nm, __nm, __chk},
static const IT_DIFF_CASE itd_std_table[] = {IT_DIFF_LIST(ITD_ENTRY)};
#undef ITD_ENTRY

const int itd_std_count = (int)(sizeof(itd_std_table) / sizeof(itd_std_table[0]));

} // namespace

extern "C" int it_diff_std_count(void) { return itd_std_count; }

extern "C" const char *it_diff_std_name(int __i) { return itd_std_table[__i].name; }

extern "C" int it_diff_std_check(int __i) { return itd_std_table[__i].check; }

extern "C" long it_diff_std_run(int __i, long *__aux)
{
	return itd_std_table[__i].run(__aux);
}
