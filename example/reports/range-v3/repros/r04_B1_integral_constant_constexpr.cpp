// B1（库缺陷/语言分支缺失）：cxx14::integral_constant 的转换运算符/operator()
// 非 constexpr → C++14 消费方不能用对象字面量参与常量表达式（std 可以）。
#include <cxx14/cxx14.hpp>
constexpr bool ok1 = cxx14::true_type::value;   // OK
constexpr bool bad = cxx14::true_type{};        // 期望编译失败
int main() { return bad ? 0 : 1; }
