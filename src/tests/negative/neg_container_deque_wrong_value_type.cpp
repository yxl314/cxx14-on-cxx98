// 元素类型不匹配的插入必须编译失败：deque<int>::push_back 只接受 int
// （不做指针→整数之类的非法隐式转换）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: invalid conversion|no matching function
int main()
{
	cxx14::deque<int> d;
	d.push_back("not an int"); // NEG-LINE: 类型不匹配
	return 0;
}
