#ifndef CXX14_TESTS_CHRONO_ORACLE_CASES_HPP
#define CXX14_TESTS_CHRONO_ORACLE_CASES_HPP 1

/* chrono 模块双标准 oracle 差分「契约」共享声明：被测侧 oracle_contract_test.cpp（C++98）
 * 与参考侧 oracle/oracle_contract_stdref.cpp（C++14）按同一张用例名表求值，运行期逐项比对
 * 名字 + int 值（value 一律折算为 int，两侧类型不同也能安全对拍）。本文件被 C++98 侧
 * include，必须是纯 C++98 语法。实现定义边界（时钟源/别名）不放入等值表，按 B 类边界断言。 */

struct CHRONO_CASE_ENTRY
{
	const char *name;
	int value;
};

extern "C" const CHRONO_CASE_ENTRY *chrono_std_cases(void);
extern "C" int chrono_std_count(void);

/* 两侧共用的表项宏：名字 + int 求值。 */
#define CHRONO_CASE_TABLE_ENTRY(name, expr) { #name, (int)(expr) },

#endif /* CXX14_TESTS_CHRONO_ORACLE_CASES_HPP */
