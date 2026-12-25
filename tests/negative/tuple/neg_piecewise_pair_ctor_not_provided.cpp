#include <cxx14/tuple/tuple.hpp>

void case_piecewise()
{
  cxx14::tuple<int, int> t(cxx14::piecewise_construct, cxx14::tuple<int>(1),
                           cxx14::tuple<int>(2));
  (void)t;
}
