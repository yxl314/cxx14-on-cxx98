// ===========================================================================
// neg_shared_ptr_implicit_from_raw.cpp —— shared_ptr 的裸指针构造是 explicit
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//     template<typename _Yp> explicit shared_ptr(_Yp* __p);
// ===========================================================================
// NEG-EXPECT: no viable conversion|non-scalar type .*shared_ptr|conversion from .*int

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p = new int(1); // NEG-LINE: 拷贝初始化拒绝 explicit 构造
	(void)p;
	return 0;
}
