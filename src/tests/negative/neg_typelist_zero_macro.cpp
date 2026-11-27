// ===========================================================================
// neg_typelist_zero_macro.cpp —— 不提供 CXX14_TYPELIST_0（空表用 null_type）
//
// 规格来源：C++98 变参宏无法区分"零实参"与"一个空实参"（参考工程也有同样
// 约束并给出负例）；空类型表请直接写 cxx14::null_type，不要用 0 元宏。
// ===========================================================================
// NEG-EXPECT: 'CXX14_TYPELIST_0' was not declared|use of undeclared identifier 'CXX14_TYPELIST_0'

#include <cxx14/variadic/variadic.hpp>

int main()
{
	CXX14_TYPELIST_0() *p = 0; // NEG-LINE: CXX14_TYPELIST_0 不存在
	(void)p;
	return 0;
}
