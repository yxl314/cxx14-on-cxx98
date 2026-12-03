#ifndef CXX14_TESTS_ERROR_SYSTEM_ERROR_CASES_HPP
#define CXX14_TESTS_ERROR_SYSTEM_ERROR_CASES_HPP 1

/* error 模块双标准 oracle 差分：<system_error> 契约用例表声明。
 * 被测侧 error_system_error_test.cpp（C++98 cxx14），参考侧
 * oracle/error_system_error_stdref.cpp（C++14 std::）。纯 C++98 语法。 */

struct ERR_SE_CASE
{
	const char *name;
	int value;
};

extern "C" const ERR_SE_CASE *err_se_std_cases(void);
extern "C" int err_se_std_count(void);

#endif /* CXX14_TESTS_ERROR_SYSTEM_ERROR_CASES_HPP */
