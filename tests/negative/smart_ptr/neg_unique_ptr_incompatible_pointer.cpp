// ===========================================================================
// neg_unique_ptr_incompatible_pointer.cpp —— unique_ptr<A> 不能从 B* 构造
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//   explicit unique_ptr(pointer __p) noexcept;  // pointer = A*
// 要求 B* 能隐式转 A*；无关类型必须编译失败。
// ===========================================================================
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { int a; };
struct B { int b; };
int main()
{
	cxx14::unique_ptr<A> p(new B); // NEG-LINE: 不兼容裸指针
	return 0;
}
