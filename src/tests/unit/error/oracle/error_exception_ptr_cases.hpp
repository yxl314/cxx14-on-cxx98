#ifndef CXX14_TESTS_ERROR_EXCEPTION_PTR_CASES_HPP
#define CXX14_TESTS_ERROR_EXCEPTION_PTR_CASES_HPP 1

/* error 模块双标准 oracle 差分：exception_ptr / nested_exception 用例表声明。
 *
 * 被测侧 error_exception_ptr_test.cpp 用 -std=c++98 编译 cxx14 公开壳；
 * 参考侧 oracle/error_exception_ptr_stdref.cpp 用 -std=c++14 编译 std::。
 * 两侧各自求值同一张「名字 → int」用例表，运行期逐项比对。
 * 本文件必须是纯 C++98 语法（被测 TU 是 C++98）。 */

struct ERR_EP_CASE
{
	const char *name;
	int value;
};

extern "C" const ERR_EP_CASE *err_ep_std_cases(void);
extern "C" int err_ep_std_count(void);

#endif /* CXX14_TESTS_ERROR_EXCEPTION_PTR_CASES_HPP */
