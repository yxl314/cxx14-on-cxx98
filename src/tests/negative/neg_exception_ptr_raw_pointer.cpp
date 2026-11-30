// C++14 [propagation]：exception_ptr 不能由裸指针隐式/显式构造（GCC 6.4 原文
// 的 explicit exception_ptr(void*) 是私有实现细节，不属于公开接口）。
#include <cxx14/error/error.hpp>

// NEG-EXPECT: private|no matching|no viable conversion|cannot convert
int main()
{
	int x = 0;
	cxx14::exception_ptr ep(&x); // NEG-LINE: 裸指针构造必须被拒绝
	return ep ? 0 : 1;
}
