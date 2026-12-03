#ifndef CXX14_TESTS_UTILITY_MAKE_PAIR_CASES_HPP
#define CXX14_TESTS_UTILITY_MAKE_PAIR_CASES_HPP 1

/* ===========================================================================
 * utility 模块双标准 oracle 差分「make_pair 契约」共享声明（Phase 0 机制）。
 *
 * 被测侧：make_pair_test.cpp（gtest，C++98，include <cxx14/utility/utility.hpp>）
 * 参考侧：oracle/make_pair_stdref.cpp（C++14，只 include <utility>/<functional>）
 *
 * 契约要点（[pairs] 20.3 / [utility] 20.2 make_pair 的 C++14 分支）：
 *   - 按值形参天然 decay 数组/函数/顶层 cv；
 *   - 返回 pair<decay_and_strip<T1>, decay_and_strip<T2>>，其中
 *     reference_wrapper<T> 解包为 T&（C++14 语义；GCC 6.4 C++98 分支不剥，
 *     本库按 C++14 补正）。
 * 类型契约用“模板实参推导探测函数”验证（C++98 不可用 decltype）：
 *   template<class T1,class T2> int f(cxx14::pair<T1,T2>) 从实参精确推导 T1/T2。
 * 本文件被 C++98 gtest TU include，必须是纯 C++98 语法。
 * =========================================================================== */

struct UT_MAKE_PAIR_CASE
{
	const char *name;
	int value;
};

extern "C" const UT_MAKE_PAIR_CASE *ut_make_pair_std_cases(void);
extern "C" int ut_make_pair_std_count(void);

#endif /* CXX14_TESTS_UTILITY_MAKE_PAIR_CASES_HPP */
