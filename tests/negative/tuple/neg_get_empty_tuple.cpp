#include <cxx14/tuple/tuple.hpp>

void case_get_empty()
{
  cxx14::tuple<> t;
  (void)cxx14::get<0>(t);
}
