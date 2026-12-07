/* ===========================================================================
 * sequence_oracle_stdref.cpp —— 序列容器 oracle 双标准差分 **std:: 参考侧**。
 *
 * 由 CMake 按约定（oracle/<name>_stdref.cpp ↔ <name>_test.cpp）用 **C++14**
 * 独立编译成 STATIC 库，链接进 sequence_oracle_test；被测侧用 C++98 编译
 * cxx14:: 实现。两侧求值同一张用例表，运行期逐项比对。
 *
 * 本 TU 只允许 include 标准库头与 oracle/ 目录内资产（不得 include cxx14 头）。
 * =========================================================================== */
#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <list>
#include <vector>

#include "sequence_oracle_cases.hpp"

#define SEQ_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SEQ_ORACLE_CASE seq_oracle_cases_std[] = {
	SEQ_ORACLE_CASE_LIST(std)
};
#undef SEQ_ORACLE_CASE

extern "C" const SEQ_ORACLE_CASE *
seq_oracle_std_cases(void)
{
	return seq_oracle_cases_std;
}

extern "C" int
seq_oracle_std_count(void)
{
	return (int)(sizeof(seq_oracle_cases_std) / sizeof(seq_oracle_cases_std[0]));
}
