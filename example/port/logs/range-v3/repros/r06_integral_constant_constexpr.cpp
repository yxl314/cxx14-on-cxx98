// B 类（C++98 语义边界）：cxx14::integral_constant 的转换运算符/operator() 非
// constexpr，不能出现在常量表达式中；range-v3 的 meta::bool_ 大量以
// `meta::bool_<(bool)...>` / `Trait{}` 形式参与 requires 常量语境 → 必须保留
// 宿主 std::integral_constant / true_type / false_type。
// 实测：g++ 15.2 -std=c++14 -> static assertion failed（非 constexpr 转换）
#include <type_traits>
#include <cxx14/cxx14.hpp>
int main()
{
    static_assert(std::true_type{}(), "std: constexpr operator()");
    static_assert(cxx14::true_type{}(), "cxx14: 非 constexpr -> FAIL");
    return 0;
}
