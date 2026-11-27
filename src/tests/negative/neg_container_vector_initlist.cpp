// cxx14 以 C++98 为基线，不实现 initializer_list 构造/赋值/insert
// （GCC 6.4 原文在 __cplusplus>=201103L 块内）。花括号初始化必须编译失败；
// 这是刻意保留的接口边界（见 docs/容器_vector_array_对齐.md）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: (could not convert|no matching function|braces around initializer|invalid conversion)
int main()
{
	cxx14::vector<int> v = {1, 2, 3}; // NEG-LINE: 未实现 initializer_list 构造
	return static_cast<int>(v.size());
}
