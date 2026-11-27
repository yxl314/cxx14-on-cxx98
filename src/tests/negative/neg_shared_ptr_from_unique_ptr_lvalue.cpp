// ===========================================================================
// neg_shared_ptr_from_unique_ptr_lvalue.cpp —— shared_ptr 只能接管 unique_ptr
// 的右值（C++11 移动来源），不能从 unique_ptr 左值“拷贝”所有权
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//   template<typename _Yp, typename _Del>
//     shared_ptr(unique_ptr<_Yp, _Del>&&) noexcept;
// C++98 移植用 rvalue<unique_ptr<T> > 表示右值来源；左值必须编译失败，
// 否则两个智能指针会同时认为自己拥有对象。
// ===========================================================================
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::unique_ptr<int> u(new int(1));
	cxx14::shared_ptr<int> sp(u); // NEG-LINE: 左值 unique_ptr 不能被接管
	return sp.use_count();
}
