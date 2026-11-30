// 范围访问契约：begin/end 只接受容器或数组；标量必须拒绝（GCC C++17 分支同）。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: no matching function
int main()
{
	int* p = cxx14::begin(42); // NEG-LINE: 标量无 begin()
	return p != 0;
}
