#include <cxx14/tuple/tuple.hpp>

void case_implicit()
{
  cxx14::tuple<int, int> t = 1;
  (void)t;
}
