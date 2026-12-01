// C 类（不提供）：非成员 `size` 属 C++17 设施（GCC 6.4 bits/range_access.h 的
// C++17 分支），超出 C++14 目标范围（docs/cxx14兼容说明.md §13 “C++17 及以后
// 一律排除”）。本用例证明 `cxx14::size` 不存在。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	int a[2] = {0, 0};
	return cxx14::size(a); // NEG-LINE: C++17 非成员 size 不提供
}
