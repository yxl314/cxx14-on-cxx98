#ifndef CXX14_TESTS_ORACLE_SMOKE_CASES_HPP
#define CXX14_TESTS_ORACLE_SMOKE_CASES_HPP 1

/* ===========================================================================
 * 双标准 oracle 差分「最小可复制示例」的共享声明：同一张用例表（纯 C++98 语法）
 * 在两侧各自求值——被测侧 <name>_test.cpp（gtest，-std=c++98，include cxx14 公开
 * 头），参考侧 oracle/<name>_stdref.cpp（-std=c++14，只 include <type_traits>）——
 * 运行期逐项比对 {名字, 值}。
 * 本文件禁止出现 C++11 及以上语法（被测 TU 是 C++98）。
 * =========================================================================== */

struct TT_ORACLE_CASE
{
	const char *name;
	int value;
};

extern "C" const TT_ORACLE_CASE *tt_oracle_std_cases(void);
extern "C" int tt_oracle_std_count(void);

#endif /* CXX14_TESTS_ORACLE_SMOKE_CASES_HPP */
