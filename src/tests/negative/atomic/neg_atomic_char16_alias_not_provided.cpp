// ===========================================================================
// neg_atomic_char16_alias_not_provided.cpp —— atomic_char16_t 不提供
//
// C 类：C++98 无 char16_t 字符类型，[atomics.types.generic]/表 146 的
// atomic_char16_t 别名无法诚实兑现（同样适用 atomic_char32_t）。
// ===========================================================================
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_char16_t c(0); // NEG-LINE: C++98 无 char16_t 底座类型
	(void)c;
	return 0;
}
