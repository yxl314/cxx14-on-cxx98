// ===========================================================================
// neg_shared_ptr_incompatible_pointer.cpp —— 不能从「不兼容类型的裸指针」
// 构造 shared_ptr
//
// 规格来源：GCC 6.4 bits/shared_ptr.h 的模板构造函数
//     template<typename _Yp, ...> explicit shared_ptr(_Yp* __p)
// 要求 _Yp* 能隐式转换到 element_type*；double* 到 int* 不成立。
// ===========================================================================
// NEG-EXPECT: cannot convert .*double\s*\*|lvalue of type 'double\s*\*'

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new double(1.5)); // NEG-LINE: 指针类型不兼容
	(void)p;
	return 0;
}
