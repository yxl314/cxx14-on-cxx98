#ifndef CXX14_TESTS_CHRONO_ORACLE_CASES_HPP
#define CXX14_TESTS_CHRONO_ORACLE_CASES_HPP 1

/* ===========================================================================
 * chrono 模块双标准 oracle 差分「契约」共享声明（Phase 0 机制）。
 *
 * 被测侧：oracle_contract_test.cpp（gtest，C++98，include cxx14 聚合头）
 * 参考侧：oracle/oracle_contract_stdref.cpp（C++14，只 include std 头）
 * 两侧按同一张用例名表求值，运行期逐项比对（名字 + int 值）。
 *
 * 本文件被 C++98 侧 include，必须是纯 C++98 语法。
 * 约定：value 一律折算为 int（超过 int 可表示范围的值用布尔判定折算 0/1），
 * 这样两侧类型不同（cxx14::intmax_t vs std::intmax_t）也能安全对拍。
 * 已知差异：无（4 条历史缺陷修复后全部等值）；实现定义边界（时钟源/别名）
 * 不放入等值表，由单元测试按 B 类边界断言，见契约 §2。
 * =========================================================================== */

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
