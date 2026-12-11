// B5（原库缺陷/语言分支缺失）：cxx14::integral_constant 的转换运算符/
// operator() 曾非 constexpr → C++14 消费方不能用对象字面量参与常量表达式。
// R4 类型萃取内建化后：C++11+ 档成员声明为 constexpr（CXX14_TT_CXX11_CONSTEXPR），
// 本 TU 现可编译并运行（NOT-REPRODUCED）。
#include <cxx14/cxx14.hpp>
constexpr bool ok1 = cxx14::true_type::value;   // OK
constexpr bool bad = cxx14::true_type{};        // 期望编译失败
int main() { return bad ? 0 : 1; }
