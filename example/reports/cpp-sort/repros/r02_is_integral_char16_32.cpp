#include <cxx14/cxx14.hpp>

static_assert(cxx14::is_integral<char16_t>::value, "is_integral<char16_t>");
static_assert(cxx14::is_integral<char32_t>::value, "is_integral<char32_t>");
int main() {}
