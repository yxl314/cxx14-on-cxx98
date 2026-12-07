// ===========================================================================
// neg_unique_ptr_implicit_from_raw.cpp —— unique_ptr 的裸指针构造是 explicit，
// 不允许从裸指针隐式转换（否则 shared_ptr/unique_ptr 重载会互相偷换）
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     explicit unique_ptr(pointer __p) noexcept;
// ===========================================================================
// NEG-EXPECT: no viable conversion|non-scalar type .*unique_ptr|conversion from .*int

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> p = new int(1); // NEG-LINE: 拷贝初始化拒绝 explicit 构造
	(void)p;
	return 0;
}
