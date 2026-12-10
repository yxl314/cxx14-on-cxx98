// C 类：integral_constant::operator() 非 constexpr（C++98 无法声明），
// `Trait{}()` 不能用于常量表达式；cpp-sort 的 checkers 改为 `Trait::value`。
// 期望：编译失败。
#include <cxx14/cxx14.hpp>

template<bool B> struct S {};
struct Tr { typedef cxx14::integral_constant<bool, true> is_x; };
S<Tr::is_x{}()> s;
int main() {}
