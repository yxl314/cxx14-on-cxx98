#include <cxx14/algorithm/algorithm.hpp>

int main()
{
  int __a = 1;
  long __b = 2;
  int __r = cxx14::min(__a, __b);
  return __r + static_cast<int>(cxx14::max(__a, __b));
}
