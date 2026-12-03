/* 双标准 oracle 参考侧（C++14 std::atomic）：与 atomic_diff_test.cpp 共享用例表。 */
#include <atomic>
#include <climits>
#include <cstddef>

#include "atomic_diff_cases.hpp"

namespace
{

#define ATOMIC_DIFF_ENTRY(__nm, __rtn, __aux) \
	{#__nm, atomic_diff_##__nm, __rtn, __aux},
static const ATOMIC_DIFF_CASE atomic_std_table[] = {
    ATOMIC_DIFF_CASE_LIST(ATOMIC_DIFF_ENTRY)};
#undef ATOMIC_DIFF_ENTRY

const int atomic_std_count
    = static_cast<int>(sizeof(atomic_std_table) / sizeof(atomic_std_table[0]));

} // namespace

extern "C" int atomic_diff_std_count(void) { return atomic_std_count; }

extern "C" const char *atomic_diff_std_name(int __i)
{
	return atomic_std_table[__i].name;
}

extern "C" long atomic_diff_std_check(int __i)
{
	return atomic_std_table[__i].check;
}

extern "C" long atomic_diff_std_aux_check(int __i)
{
	return atomic_std_table[__i].aux_check;
}

extern "C" long atomic_diff_std_run(int __i, long *__aux)
{
	return atomic_std_table[__i].run(__aux);
}
