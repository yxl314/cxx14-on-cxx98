#ifndef CXX14_TESTS_UTILITY_EXCHANGE_CASES_HPP
#define CXX14_TESTS_UTILITY_EXCHANGE_CASES_HPP 1

/* ===========================================================================
 * utility 模块双标准 oracle 差分「exchange 契约」共享声明（Phase 0 机制）。
 *
 * 被测侧：exchange_test.cpp（C++98，include <cxx14/utility/utility.hpp>）
 * 参考侧：oracle/exchange_stdref.cpp（C++14 std::exchange，[utility.exchange]）
 *
 * std::exchange(obj, new_value)：返回旧值、把 new_value 赋给 obj；自交换
 * （new_value 即 obj）时返回旧值且对象保持原值（[utility.exchange] 语义，
 * C++14 起）。本库另有 tag 载体形态承接 move-only（C++98 近似，B 类），
 * 只在单元测试里覆盖（std 侧无对应签名，不进差分表）。
 * =========================================================================== */

struct UT_EXCHANGE_CASE
{
	const char *name;
	int value;
};

extern "C" const UT_EXCHANGE_CASE *ut_exchange_std_cases(void);
extern "C" int ut_exchange_std_count(void);

#endif /* CXX14_TESTS_UTILITY_EXCHANGE_CASES_HPP */
