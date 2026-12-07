/* 双标准 oracle 参考侧（C++14 std）：与 move_diff_test.cpp 共享用例表。 */
#include <algorithm>
#include <cstddef>
#include <utility>

/* task-154：参考侧（C++14 std）显式声明语言侧，见 cases.hpp 的侧判定说明。 */
#define MV_ORACLE_USE_STD 1
#include "move_diff_cases.hpp"

#define ALG std
#include "move_diff_cases.inc"
#undef ALG

namespace
{

#define MV_ENTRY(__nm, __chk) {#__nm, mv_case_##__nm, __chk},
static const MV_DIFF_CASE mv_std_table[] = {MV_DIFF_LIST(MV_ENTRY)};
#undef MV_ENTRY

const int mv_std_count = (int)(sizeof(mv_std_table) / sizeof(mv_std_table[0]));

} // namespace

extern "C" int mv_diff_std_count(void) { return mv_std_count; }

extern "C" const char *mv_diff_std_name(int __i) { return mv_std_table[__i].name; }

extern "C" int mv_diff_std_check(int __i) { return mv_std_table[__i].check; }

extern "C" long mv_diff_std_run(int __i, long *__aux)
{
	return mv_std_table[__i].run(__aux);
}
