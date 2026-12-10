// R05（C 类·语言边界）：cxx14::is_rvalue_reference 恒 false（C++98 无右值引用类型）。
// CQ 原 noexcept 宏依赖它区分“移动/拷贝”分支；移植后该 4 处宏调用改为
// portstd::ctor_nothrow/move_assign_nothrow（按元素实际能力分派），不再依赖此 trait。
// 编译：g++ -std=c++14 -I<worktree>/include -fsyntax-only r05_is_rvalue_reference.cpp
#include <cxx14/cxx14.hpp>
static_assert(cxx14::is_rvalue_reference<int&&>::value, "EXPECTED true for int&&, cxx14 says false");
int main() {}
