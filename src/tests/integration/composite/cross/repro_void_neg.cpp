// ===========================================================================
// 负向约束复现：GCC libstdc++ 的 shared_ptr/cons/void_neg.cc 要求
// `shared_ptr<void> p((void*)nullptr)` 是编译错误（dg-error）。
// 本库已在 shared_ptr_base.hpp 的裸指针构造函数里恢复两条编译期拒绝
// （CXX14_STATIC_ASSERT_DEPENDENT: !is_void<_Tp1> / _Sp_complete_size>0），
// 因此本探针现在**必须编译失败**；早期版本曾静默接受，记录为负向约束缺口。
//
//   g++ -std=c++98 -I src/include -fsyntax-only \
//       src/tests/integration/composite/cross/repro_void_neg.cpp
//   预期：编译错误（invalid use of incomplete type
//         'cxx14::detail::static_assertion<false>'）；GCC libstdc++ 同为 dg-error。
// 门禁：CTest cxx14_cross_compile_fail_repro_void_neg 断言「编译失败且输出含
//       static_assertion」。若某天又编译通过（约束回退），该 gate 立即失败；
//       本文件语义是「应拒绝」，不允许放宽成「接受」。
// ===========================================================================
#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::shared_ptr<void> p((void *)0);
	(void)p;
	return 0;
}
