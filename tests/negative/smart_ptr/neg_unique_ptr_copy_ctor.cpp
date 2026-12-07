// ===========================================================================
// neg_unique_ptr_copy_ctor.cpp —— unique_ptr 的拷贝构造必须被拒绝
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     unique_ptr(const unique_ptr&) = delete;
// C++98 用「private 声明 + 不定义」替代 = delete，所以这里期望的是
// 「不可访问」类错误（GCC 4.4 / GCC 15 / Clang 都能命中）。
// ===========================================================================
// NEG-EXPECT: private|deleted

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> a(new int(1));
	cxx14::unique_ptr<int> b(a); // NEG-LINE: 拷贝构造被禁用
	(void)b;
	return 0;
}
