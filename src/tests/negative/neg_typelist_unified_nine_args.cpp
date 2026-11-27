// ===========================================================================
// neg_typelist_unified_nine_args.cpp —— CXX14_TYPELIST(...) 计数入口上限 8
//
// 规格来源：统一入口按实参个数分派到 CXX14_TYPELIST_1..8；9 个实参分派到
// 不存在的 CXX14_TYPELIST_9，必须编译失败（固定元数宏与 construct 的上限
// 同为 8，三者边界一致）。
// ===========================================================================
// NEG-EXPECT: CXX14_TYPELIST_9|not declared|use of undeclared

#include <cxx14/variadic/variadic.hpp>

typedef CXX14_TYPELIST(int, int, int, int, int, int, int, int, int)
	nine_args; // NEG-LINE: 超出 8 元上限

int main()
{
	return static_cast<int>(cxx14::tuple_size<nine_args>::value);
}
