// C++14 [associative.reqmts]：容器赋值只接受同类型容器（拷贝/移动），
// 不存在从单个元素值赋值的重载。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no match for
int main()
{
	cxx14::set<int> s;
	s = 42; // NEG-LINE: 单元素值不能赋给容器
	return 0;
}
