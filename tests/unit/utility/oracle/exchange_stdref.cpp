/* ===========================================================================
 * utility 模块双标准 oracle 差分 —— exchange 的 **std:: 参考侧（C++14）**。
 * =========================================================================== */

#include <utility>

#include "exchange_cases.hpp"

namespace
{

int case_old_value()
{
	int v = 1;
	return std::exchange(v, 5);
}

int case_new_value()
{
	int v = 1;
	std::exchange(v, 5);
	return v;
}

int case_self_exchange_old()
{
	int v = 7;
	return std::exchange(v, v);
}

int case_self_exchange_state()
{
	int v = 7;
	std::exchange(v, v);
	return v;
}

int case_long_value()
{
	long v = 10;
	long old = std::exchange(v, 20L);
	return (int)(old + v);
}

} // namespace

#define UT_EXCHANGE_CASE(name, expr) { #name, (int)(expr) },
static const UT_EXCHANGE_CASE ut_exchange_cases[] = {
	UT_EXCHANGE_CASE(exchange_old_value, (case_old_value()))
	UT_EXCHANGE_CASE(exchange_new_value, (case_new_value()))
	UT_EXCHANGE_CASE(exchange_self_old, (case_self_exchange_old()))
	UT_EXCHANGE_CASE(exchange_self_state, (case_self_exchange_state()))
	UT_EXCHANGE_CASE(exchange_long_sum, (case_long_value()))
};
#undef UT_EXCHANGE_CASE

extern "C" const UT_EXCHANGE_CASE *ut_exchange_std_cases(void)
{
	return ut_exchange_cases;
}

extern "C" int ut_exchange_std_count(void)
{
	return (int)(sizeof(ut_exchange_cases) / sizeof(ut_exchange_cases[0]));
}
