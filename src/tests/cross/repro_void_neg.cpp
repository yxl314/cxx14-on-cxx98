// ===========================================================================
// 负向约束缺口候选：GCC libstdc++ 的 shared_ptr/cons/void_neg.cc 要求
// `shared_ptr<void> p((void*)nullptr)` 是编译错误（dg-error）。
// 本库当前接受该代码；本文件用于复现「应拒绝却通过」。
//
//   g++ -std=c++98 -I src/include -fsyntax-only src/tests/cross/repro_void_neg.cpp
//   当前：编译通过（0）；GCC libstdc++ C++11：编译错误。
// 归属：shared_ptr 模块 owner（把构造函数约束补严 / 或明确记录为不模拟负向）。
// ===========================================================================
#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::shared_ptr<void> p((void *)0);
	(void)p;
	return 0;
}
