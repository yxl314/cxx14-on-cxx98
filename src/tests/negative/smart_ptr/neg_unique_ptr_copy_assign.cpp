// ===========================================================================
// neg_unique_ptr_copy_assign.cpp —— unique_ptr 的拷贝赋值必须被拒绝
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     unique_ptr& operator=(const unique_ptr&) = delete;
// ===========================================================================
// NEG-EXPECT: private|deleted

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> a(new int(1));
	cxx14::unique_ptr<int> b(new int(2));
	b = a; // NEG-LINE: 拷贝赋值被禁用
	return 0;
}
