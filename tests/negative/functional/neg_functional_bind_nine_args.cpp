#include <cxx14/functional/functional.hpp>

int NegAdd(int __a, int __b) { return __a + __b; }

int main()
{
  cxx14::bind(&NegAdd, 1, 2, 3, 4, 5, 6, 7, 8, 9);
  return 0;
}
