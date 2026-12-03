// ===========================================================================
// neg_unique_ptr_known_bound_array.cpp —— make_unique<T[N]>（已知长度数组）必须
// 被编译期拒绝
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     template<typename _Tp, typename... _Args>
//       typename _MakeUniq<_Tp>::__invalid_type
//       make_unique(_Args&&...) = delete;
// C++98 写成 C 省略号重载 + 依赖型静态断言（有明确错误名便于定位）。
// ===========================================================================
// NEG-EXPECT: static_assertion<false>

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::rvalue<cxx14::unique_ptr<int> > p =
		cxx14::make_unique<int[3]>(); // NEG-LINE: 已知长度数组被禁用
	(void)p;
	return 0;
}
