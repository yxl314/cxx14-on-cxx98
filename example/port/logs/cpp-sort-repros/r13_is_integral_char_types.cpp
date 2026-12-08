// GAP-13（本库覆盖缺口）：C++98 基线的类别判定表不含 C++11 的 char16_t/char32_t，
// 故 cxx14::is_integral<char16_t> == false，而 std::is_integral<char16_t> == true。
// C++14 消费方用它替换 std::is_integral 会改变行为（cpp-sort is_ska_sortable 实测 3 断言失败）。
#include <cxx14/cxx14.hpp>
#include <type_traits>
static_assert(std::is_integral<char16_t>::value, "host std: true");
static_assert(cxx14::is_integral<char16_t>::value,
              "cxx14::is_integral<char16_t> 实际为 false（C++11 字符类型未覆盖）");
int main() {}
