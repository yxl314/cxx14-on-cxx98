#include <cxx14/tuple/tuple.hpp>

void case_get_oob()
{
  cxx14::tuple<int, int> t(1, 2);
  (void)cxx14::get<3>(t);
}
