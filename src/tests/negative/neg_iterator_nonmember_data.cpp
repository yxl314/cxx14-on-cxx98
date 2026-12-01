// C 类（不提供）：非成员 `data` 属 C++17 设施（GCC 6.4 bits/range_access.h 的
// C++17 分支），超出 C++14 目标范围。本用例证明 `cxx14::data` 不存在。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	int a[2] = {0, 0};
	return cxx14::data(a) != 0; // NEG-LINE: C++17 非成员 data 不提供
}
