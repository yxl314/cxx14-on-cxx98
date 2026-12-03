// ===========================================================================
// neg_shared_ptr_void_deref.cpp —— shared_ptr<void> 不能解引用
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//   element_type& operator*() const noexcept;
// 对 void 形成 void& 是非法的；C++11 标准里 shared_ptr<void> 只用于持有
// 类型擦除的所有权，不提供解引用语义。
// ===========================================================================
// NEG-EXPECT: void value not ignored|not a pointer-to-object|cannot initialize a variable of type 'int' with an rvalue of type
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::shared_ptr<void> p;
	int x = *p; // NEG-LINE: void 不能被解引用
	return x;
}
