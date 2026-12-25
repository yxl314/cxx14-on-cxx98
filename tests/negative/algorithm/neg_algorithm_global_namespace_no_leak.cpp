#include <cxx14/algorithm/algorithm.hpp>

int main()
{
  int __values[3] = {3, 1, 2};
  ::sort(__values, __values + 3);
  return __values[0];
}
