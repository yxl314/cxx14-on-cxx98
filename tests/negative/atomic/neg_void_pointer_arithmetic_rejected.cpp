// ===========================================================================
// neg_void_pointer_arithmetic_rejected.cpp —— atomic<void*> 指针算术必须拒绝
//
// [atomics.types.generic] 指针特化：fetch_add/fetch_sub 以 sizeof(T) 为单位，
// void/函数/不完整类型指针的算术在标准中即 ill-formed；本库以静态检查拒绝。
// ===========================================================================
// NEG-EXPECT: incomplete type|invalid use of incomplete|void

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<void *> p(0);
	const void *old = p.fetch_add(1); // NEG-LINE: void* 算术非法
	(void)old;
	return 0;
}
