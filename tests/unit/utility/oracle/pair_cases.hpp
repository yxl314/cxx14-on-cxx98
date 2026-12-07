#ifndef CXX14_TESTS_UTILITY_PAIR_CASES_HPP
#define CXX14_TESTS_UTILITY_PAIR_CASES_HPP 1

/* ===========================================================================
 * utility 模块双标准 oracle 差分「pair 契约」共享声明（Phase 0 机制）。
 *
 * 被测侧：pair_test.cpp（gtest，C++98，include <cxx14/utility/utility.hpp>）
 * 参考侧：oracle/pair_stdref.cpp（C++14，只 include <utility>/<type_traits>）
 * 两侧各自按同一张用例名表求值，运行期逐项比对（名字 + 值）。
 *
 * 本文件被 C++98 侧的 gtest TU include，必须是纯 C++98 语法。
 * 已知差异（B 类）不放等值比对表：由 ut_pair_std_no_def_default_ctor()
 * 单独导出 std 侧期望值，测试里两侧期望都写死（双向核对）。
 * =========================================================================== */

struct UT_PAIR_CASE
{
	const char *name;
	int value;
};

extern "C" const UT_PAIR_CASE *ut_pair_std_cases(void);
extern "C" int ut_pair_std_count(void);

/* 已知差异：pair<NoDef,int> 的默认构造可用性。
 *   std C++14 : is_default_constructible = 0（_PCC 约束）
 *   cxx14     : 1（C++98 表达不了函数模板默认实参约束，头注释记为 C++98 语言边界）
 * 返回 std 侧期望值，供被测侧断言“std=0 而本库=1”这一登记在契约里的差异。 */
extern "C" int ut_pair_std_no_def_default_ctor(void);

#endif /* CXX14_TESTS_UTILITY_PAIR_CASES_HPP */
