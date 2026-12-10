// 负向约束复现：GCC libstdc++ 的 shared_ptr/cons/void_neg.cc 要求
// `shared_ptr<void> p((void*)nullptr)` 是编译错误（dg-error）。本库在
// shared_ptr_base.hpp 的裸指针构造函数里用两条编译期拒绝
// （CXX14_STATIC_ASSERT_DEPENDENT: !is_void<_Tp1> / _Sp_complete_size>0）恢复同一约束。
// 本文件语义是「应拒绝」，不允许放宽成「接受」。
//   g++ -std=c++98 -I include -fsyntax-only \
//       tests/integration/composite/cross/repro_void_neg.cpp
//   预期：编译错误（invalid use of incomplete type 'cxx14::detail::static_assertion<false>'）。
#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::shared_ptr<void> p((void *)0);
	(void)p;
	return 0;
}
