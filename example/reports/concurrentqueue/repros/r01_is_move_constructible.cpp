// R01（C 类·库缺口）：cxx14::is_move_constructible 按 C++98「移动即拷贝」约定实现，
// 与 is_copy_constructible 同值；对 C++11 move-only 类型判 false，故 CQ 无法用它判定
// “元素可移动”，必须改用 is_constructible<T, T&&>。
// 编译：g++ -std=c++11 -I<worktree>/include -fsyntax-only r01_is_move_constructible.cpp
#include <cxx14/cxx14.hpp>
struct MoveOnly {
	MoveOnly() {}
	MoveOnly(MoveOnly&&) {}
	MoveOnly& operator=(MoveOnly&&) { return *this; }
	MoveOnly(MoveOnly const&) = delete;
	MoveOnly& operator=(MoveOnly const&) = delete;
};
static_assert(!cxx14::is_copy_constructible<MoveOnly>::value, "copy must be false");
static_assert(cxx14::is_move_constructible<MoveOnly>::value, "EXPECTED move constructible, but cxx14 says false");
int main() {}
