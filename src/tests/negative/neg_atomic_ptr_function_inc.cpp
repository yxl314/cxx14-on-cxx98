// 回归（bug 修复 #1）：函数指针的 ++/-- 同样必须 ill-formed。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: static_check
int main()
{
	cxx14::atomic<int (*)(int)> p(0);
	++p; // NEG-LINE: 函数指针不支持 ++
	return 0;
}
