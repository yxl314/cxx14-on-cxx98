// R06（B 类·语言边界）：cxx14::move 不接受临时量/字面量（C++98 无右值引用实参形态），
// 故泛型容器的完美转发位置（enqueue(U&&) / 定长 emplace 参数）必须改写为
// “定长 const 引用实参 + 显式 tag 意图”，不能 1:1 移植 std::forward。
// 编译：g++ -std=c++11 -I<worktree>/include -fsyntax-only r06_move_no_temporary.cpp
#include <cxx14/cxx14.hpp>
struct T { T() {} T(T&&) {} };
int main() {
	T y(cxx14::move(T()));	// EXPECTED: no matching overload for rvalue temporary
	(void)y;
}
