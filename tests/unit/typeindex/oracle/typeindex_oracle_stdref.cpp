/* typeindex 模块 · oracle 双标准差分 std:: 参考侧（-std=c++14 编译）：本 TU 只用
 * C++14 标准库（<typeindex> 等）独立求值共享用例表，与被测侧 typeindex_oracle_test.cpp
 * （-std=c++98 + <cxx14/typeindex>）运行期逐项比对，避免 C++14 语义掩盖 C++98 口径问题。
 * 黑盒铁律：本文件不得 include 任何 <cxx14/...>。 */

#define TI_ORACLE_USE_STD 1

#include "typeindex_oracle_cases.hpp"

#define TI_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const TI_ORACLE_CASE ti_oracle_cases[] = {
	TI_ORACLE_EQUAL_CASES(TI_ORACLE_CASE)
};
#undef TI_ORACLE_CASE

extern "C" const TI_ORACLE_CASE *ti_oracle_std_cases(void)
{
	return ti_oracle_cases;
}

extern "C" int ti_oracle_std_count(void)
{
	return (int)(sizeof(ti_oracle_cases) / sizeof(ti_oracle_cases[0]));
}
