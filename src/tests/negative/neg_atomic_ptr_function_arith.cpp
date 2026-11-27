// 回归（bug 修复 #1）：函数指针无元素尺寸，atomic<T*>::fetch_add 必须 ill-formed。
// 注意：GCC 对“函数指针算术”只给 -Wpointer-arith 警告、不报错（GNU 扩展），
// 本库用 is_complete_object_type 在 static_check 处硬拒绝，三编译器诊断稳定。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: static_check
int main()
{
	cxx14::atomic<void (*)()> p(0);
	p.fetch_add(1); // NEG-LINE: 函数指针不支持 +n
	return 0;
}
