// C++14 [atomics.types.pointer]：void* 无元素尺寸，原子算术 ill-formed。
// 本库在指针偏移处用编译期断言拒绝（诊断含 static_check）。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: static_check|incomplete type|undefined template
int main()
{
	cxx14::atomic<void*> p(static_cast<void*>(0));
	p.fetch_add(1); // NEG-LINE: void* 原子没有合法的 +n 语义
	return 0;
}
