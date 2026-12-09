#include <cxx14/cxx14.hpp>
#include <type_traits>
#include <cstdio>
int main(){ printf("is_unsigned<char16_t>: cxx14=%d std=%d; is_unsigned<char32_t>: cxx14=%d std=%d\n",
 (int)cxx14::is_unsigned<char16_t>::value, (int)std::is_unsigned<char16_t>::value,
 (int)cxx14::is_unsigned<char32_t>::value, (int)std::is_unsigned<char32_t>::value); return 0; }
