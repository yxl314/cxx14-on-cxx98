// GAP-4: cxx14::integral_constant 缺 constexpr operator()/转换（C++11 语义），
//        不能替换 std::true_type/false_type 用于常量表达式调用形态。
#include <cxx14/cxx14.hpp>
constexpr bool b = cxx14::true_type{}();
static_assert(b, "");
int main() {}
