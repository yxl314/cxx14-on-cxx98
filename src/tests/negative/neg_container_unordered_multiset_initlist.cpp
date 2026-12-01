// cxx14 以 C++98 为基线，不实现 initializer_list 构造（C 类不可诚实模拟）：
// unordered_multiset<int> s = {1,2,3}; 必须编译失败（GCC 6.4 原文在
// __cplusplus>=201103L 块内，本库跳过）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: (could not convert|no matching function|braces around initializer|invalid conversion)
int main()
{
	cxx14::unordered_multiset<int> s = {1, 2, 3}; // NEG-LINE: 未实现 initializer_list 构造
	return static_cast<int>(s.size());
}
