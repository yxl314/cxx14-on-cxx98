// ===========================================================================
// neg_copy_constructor_private.cpp —— atomic 不可拷贝构造
//
// [atomics.types.operations]：atomic<T> 既不可拷贝构造也不可拷贝赋值；
// 本库以私有未定义函数封印（C++98 无 = delete，形制差异、可见行为等价）。
// ===========================================================================
// NEG-EXPECT: private|within this context|no matching constructor|cannot convert

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic<int> b(a); // NEG-LINE: 拷贝构造被封印
	(void)b;
	return 0;
}
