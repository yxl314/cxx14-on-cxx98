#include <cxx14/cxx14.hpp>
#include <type_traits>
#include <cstdio>
int main(){
  printf("is_integral<char16_t>: cxx14=%d std=%d\n", (int)cxx14::is_integral<char16_t>::value, (int)std::is_integral<char16_t>::value);
  printf("is_integral<char32_t>: cxx14=%d std=%d\n", (int)cxx14::is_integral<char32_t>::value, (int)std::is_integral<char32_t>::value);
  printf("is_signed<char16_t>: cxx14=%d std=%d\n", (int)cxx14::is_signed<char16_t>::value, (int)std::is_signed<char16_t>::value);
  return 0; }
