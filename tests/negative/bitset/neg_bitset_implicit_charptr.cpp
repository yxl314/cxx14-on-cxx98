#include <cxx14/bitset/bitset.hpp>

int main()
{
  cxx14::bitset<8> __b = "10101010";
  return __b.test(0) ? 0 : 1;
}
