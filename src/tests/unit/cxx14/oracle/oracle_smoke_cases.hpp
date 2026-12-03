#ifndef CXX14_TESTS_ORACLE_SMOKE_CASES_HPP
#define CXX14_TESTS_ORACLE_SMOKE_CASES_HPP 1

/* ===========================================================================
 * Phase 0 双标准 oracle 差分「最小可复制示例」的共享声明。
 *
 * 用途：证明骨架与 CMake 约定可用，并给 18 个模块任务一个照抄模板。
 * 约定（详见 docs/test-spec.md「oracle 双标准差分」）：
 *   - 被测侧：<name>_test.cpp（gtest，-std=c++98，include cxx14 公开头）
 *   - 参考侧：oracle/<name>_stdref.cpp（-std=c++14，只 include <type_traits>）
 *   - 共享用例：oracle/<name>_cases.hpp（或 .inc，纯 C++98 语法，可被两侧
 *     include；oracle/ 整目录会被 CMake 自动加进被测 TU 的 include 路径）
 *   - 两侧各自把同一张用例表的求值结果导出为 {名字, 值} 数组，运行期逐项比对。
 *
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
