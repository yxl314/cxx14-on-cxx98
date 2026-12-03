/* ===========================================================================
 * Phase 0 oracle 双标准差分示例 —— **std:: 参考侧**。
 *
 * 本 TU 由 CMake 按约定（oracle/<name>_stdref.cpp ↔ <name>_test.cpp）用
 * **C++14** 独立编译成 STATIC 库，再链接进同名 gtest 目标；被测 cxx14 实现
 * 侧（<name>_test.cpp）用 **C++98** 编译。两侧各自求值同一张用例表，运行期
 * 比对——这样 C++98 交付口径下的缺陷不会被 C++14 语义掩盖。
 *
 * 复制模板时把 tt_oracle_case 换成自己模块的前缀，用例表按需扩展。
 * =========================================================================== */

#include <type_traits>

#include "oracle_smoke_cases.hpp"

#define TT_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const TT_ORACLE_CASE tt_oracle_cases[] = {
	TT_ORACLE_CASE(is_same_int_int, (std::is_same<int, int>::value))
	TT_ORACLE_CASE(is_same_int_long, (std::is_same<int, long>::value))
	TT_ORACLE_CASE(is_void_void, (std::is_void<void>::value))
	TT_ORACLE_CASE(is_void_int, (std::is_void<int>::value))
	TT_ORACLE_CASE(is_const_const_int, (std::is_const<const int>::value))
	TT_ORACLE_CASE(is_const_int, (std::is_const<int>::value))
	TT_ORACLE_CASE(remove_const_type,
	               (std::is_same<std::remove_const<const int>::type, int>::value))
	TT_ORACLE_CASE(decay_array,
	               (std::is_same<std::decay<int[3]>::type, int *>::value))
	TT_ORACLE_CASE(ms_wchar_signed,
	               (std::is_signed<std::make_signed<wchar_t>::type>::value))
	TT_ORACLE_CASE(ms_wchar_width,
	               (sizeof(std::make_signed<wchar_t>::type) == sizeof(wchar_t)))
};
#undef TT_ORACLE_CASE

extern "C" const TT_ORACLE_CASE *tt_oracle_std_cases(void)
{
	return tt_oracle_cases;
}

extern "C" int tt_oracle_std_count(void)
{
	return (int)(sizeof(tt_oracle_cases) / sizeof(tt_oracle_cases[0]));
}
