#ifndef CXX14_TESTS_ALGORITHM_ORACLE_DIFF_CASES_HPP
#define CXX14_TESTS_ALGORITHM_ORACLE_DIFF_CASES_HPP 1

/* ===========================================================================
 * algorithm 双标准 oracle 差分（值级）—— 共享声明 + 纯 C++98 摘要工具。
 *
 * 机制（docs/test-spec.md §3）：
 *   - 被测侧 oracle_diff_test.cpp：-std=c++98，调用 cxx14:: 算法；
 *   - 参考侧 oracle/oracle_diff_stdref.cpp：-std=c++14，调用 std:: 算法；
 *   - 两侧 include 同一份 `algo_scenarios.inc`（用 ALG 宏切换命名空间），
 *     各自求值得到 {name,value} 表，运行期逐项比对名称 + 摘要值。
 * 本文件只允许 C++98 语法（被测 TU 是 C++98）。
 * =========================================================================== */

struct TT_ORACLE_CASE
{
	const char *name;
	int value;
};

/* 参考侧导出（C 链接，避免两种方言的 name mangling 差异） */
extern "C" const TT_ORACLE_CASE *tt_algo_std_cases(void);
extern "C" int tt_algo_std_count(void);

/* int 序列摘要：确定性、无符号运算（无 UB），两侧逐位相同 */
inline int tt_digest(const int *__p, int __n)
{
	unsigned long __s = 0;
	for (int __i = 0; __i < __n; ++__i)
		__s = __s * 131u + (unsigned long)(__p[__i] + 1000000) + 1u;
	return (int)(__s & 0x7fffffffu);
}

#endif /* CXX14_TESTS_ALGORITHM_ORACLE_DIFF_CASES_HPP */
