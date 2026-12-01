// C 类/范围外（不提供）：`bool_constant` 是 C++17 接口（C++14 目标范围外），
// 且本库已统一迁移到 `integral_constant<bool, B>`
// （docs/cxx14模拟-01-类型萃取.md §3）。本用例证明 `cxx14::bool_constant` 不存在。
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	cxx14::bool_constant<true> b; // NEG-LINE: C++17 bool_constant 不存在
	(void)b;
	return 0;
}
