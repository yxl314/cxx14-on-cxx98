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

/* BUG/D 类宿主边界探针（task-137）：参考侧 libstdc++ 是否实现
 * system_category() 的 POSIX errno → generic 条件映射（C++14 [syserr] 要求）。
 *   - 现代 libstdc++（≥6）：1（system code 与 generic condition 等价映射成立）；
 *   - libstdc++ 5.4（ubuntu16 实测）：0（default_error_condition/equivalence 不映射）。
 * 本函数由 C++14 参考侧 TU 实现，使测试 TU（C++98）无需硬编码宿主机版本。 */
extern "C" int err_se_std_has_posix_system_mapping(void);

#endif /* CXX14_TESTS_ERROR_SYSTEM_ERROR_CASES_HPP */
