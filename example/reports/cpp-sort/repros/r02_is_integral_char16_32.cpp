// A 类：is_integral/is_signed/is_unsigned 不覆盖 C++11 字符类型。
// 期望：编译失败。cpp-sort tests/sorters/ska_sorter.cpp 中
// is_ska_sortable<char16_t>/<char32_t> 的 3 条断言即由它导致。
#include <cxx14/cxx14.hpp>

static_assert(cxx14::is_integral<char16_t>::value, "is_integral<char16_t>");
static_assert(cxx14::is_integral<char32_t>::value, "is_integral<char32_t>");
int main() {}
